#!/usr/bin/env node

import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

import { McpServer } from "@modelcontextprotocol/sdk/server/mcp.js";
import { StdioServerTransport } from "@modelcontextprotocol/sdk/server/stdio.js";
import { z } from "zod/v4";

const host = process.env.UNREAL_OPENCODER_HOST ?? "127.0.0.1";
const port = Number.parseInt(
  process.env.UNREAL_OPENCODER_PORT ?? "32123",
  10,
);
const baseUrl = `http://${host}:${port}/unreal-opencoder/v1`;

if (!Number.isInteger(port) || port < 1 || port > 65535) {
  throw new Error(
    `Invalid UNREAL_OPENCODER_PORT: ${process.env.UNREAL_OPENCODER_PORT}`,
  );
}

const currentFile = fileURLToPath(import.meta.url);
const mcpRoot = path.dirname(currentFile);
const pluginRoot = path.resolve(mcpRoot, "..", "..");
const schemaRoot = path.join(pluginRoot, "Resources", "ToolSchemas");

async function requestJson(
  requestPath,
  {
    method = "GET",
    body,
    timeoutMs = 120000,
  } = {},
) {
  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), timeoutMs);

  try {
    const response = await fetch(`${baseUrl}${requestPath}`, {
      method,
      headers: {
        Accept: "application/json",
        ...(body === undefined
          ? {}
          : { "Content-Type": "application/json" }),
      },
      body: body === undefined ? undefined : JSON.stringify(body),
      signal: controller.signal,
    });

    const text = await response.text();
    let payload;

    try {
      payload = text.length > 0 ? JSON.parse(text) : {};
    } catch {
      throw new Error(
        `Unreal bridge returned invalid JSON (${response.status}): ${text}`,
      );
    }

    if (!response.ok) {
      const detail =
        payload?.error ??
        payload?.result_message ??
        JSON.stringify(payload);
      throw new Error(
        `Unreal bridge HTTP ${response.status}: ${detail}`,
      );
    }

    return payload;
  } finally {
    clearTimeout(timeout);
  }
}

function toolResult(payload) {
  const isError =
    payload?.ok === false ||
    payload?.success === false;

  return {
    content: [
      {
        type: "text",
        text: JSON.stringify(payload, null, 2),
      },
    ],
    ...(isError ? { isError: true } : {}),
  };
}

function toolError(error) {
  return {
    content: [
      {
        type: "text",
        text:
          error instanceof Error
            ? error.message
            : String(error),
      },
    ],
    isError: true,
  };
}

function schemaTypeToZod(schema) {
  if (!schema || typeof schema !== "object") {
    return z.unknown();
  }

  if (Array.isArray(schema.type)) {
    const variants = schema.type.map((type) =>
      schemaTypeToZod({ ...schema, type }),
    );
    return variants.length === 1
      ? variants[0]
      : z.union(variants);
  }

  if (Array.isArray(schema.enum) && schema.enum.length > 0) {
    const values = schema.enum;
    if (values.every((value) => typeof value === "string")) {
      return z.enum(values);
    }
    const literals = values.map((value) => z.literal(value));
    return literals.length === 1
      ? literals[0]
      : z.union(literals);
  }

  if (Object.hasOwn(schema, "const")) {
    return z.literal(schema.const);
  }

  if (Array.isArray(schema.anyOf) && schema.anyOf.length > 0) {
    const variants = schema.anyOf.map(schemaTypeToZod);
    return variants.length === 1
      ? variants[0]
      : z.union(variants);
  }

  if (Array.isArray(schema.oneOf) && schema.oneOf.length > 0) {
    const variants = schema.oneOf.map(schemaTypeToZod);
    return variants.length === 1
      ? variants[0]
      : z.union(variants);
  }

  let result;

  switch (schema.type) {
    case "string":
      result = z.string();
      break;

    case "integer":
      result = z.number().int();
      break;

    case "number":
      result = z.number();
      break;

    case "boolean":
      result = z.boolean();
      break;

    case "array":
      result = z.array(schemaTypeToZod(schema.items));
      break;

    case "null":
      result = z.null();
      break;

    case "object":
    default: {
      if (
        schema.type !== "object" &&
        !schema.properties &&
        !schema.additionalProperties
      ) {
        result = z.unknown();
        break;
      }

      const properties =
        schema.properties &&
        typeof schema.properties === "object"
          ? schema.properties
          : {};
      const required = new Set(
        Array.isArray(schema.required)
          ? schema.required
          : [],
      );
      const shape = {};

      for (const [name, propertySchema] of Object.entries(properties)) {
        let property = schemaTypeToZod(propertySchema);
        if (!required.has(name)) {
          property = property.optional();
        }
        shape[name] = property;
      }

      result = z.object(shape);

      if (
        schema.additionalProperties &&
        typeof schema.additionalProperties === "object"
      ) {
        result = result.catchall(
          schemaTypeToZod(schema.additionalProperties),
        );
      } else {
        // UE tools often accept future optional fields. Passthrough prevents
        // the MCP adapter from blocking a valid field added by the plugin.
        result = result.passthrough();
      }
      break;
    }
  }

  if (typeof schema.description === "string") {
    result = result.describe(schema.description);
  }

  return result;
}

function loadSchemaTools() {
  const tools = new Map();

  if (!fs.existsSync(schemaRoot)) {
    throw new Error(
      `Unreal OpenCoder tool schema directory is missing: ${schemaRoot}`,
    );
  }

  const files = fs
    .readdirSync(schemaRoot)
    .filter((name) => name.endsWith(".json"))
    .sort();

  for (const fileName of files) {
    const filePath = path.join(schemaRoot, fileName);
    const document = JSON.parse(
      fs.readFileSync(filePath, "utf8"),
    );

    if (!Array.isArray(document.tools)) {
      continue;
    }

    for (const tool of document.tools) {
      if (
        !tool ||
        typeof tool.name !== "string" ||
        tool.name.length === 0
      ) {
        continue;
      }

      tools.set(tool.name, {
        ...tool,
        schemaFile: fileName,
        domain: document.domain ?? "",
      });
    }
  }

  return tools;
}

function annotationsFor(name, metadata) {
  const readOnly = /^(get|list|read|search|find|inspect|capture|validate|analyze|check|query|export)_/.test(
    name,
  );
  const destructive = /(delete|remove|destroy|clear|rename|replace|reset)/.test(
    name,
  );

  return {
    readOnlyHint: readOnly,
    destructiveHint: destructive,
    idempotentHint: readOnly,
    openWorldHint: false,
  };
}

const server = new McpServer(
  {
    name: "unreal-opencoder",
    version: "0.3.0",
  },
  {
    instructions:
      "You are connected to the running Unreal Editor for the current project. " +
      "Use the named Unreal tools for live assets, Blueprints, levels, actors, " +
      "materials, input, animation, PCG, PIE, validation, and editor state. " +
      "Use OpenCode native read/edit/write/bash tools for source and filesystem work. " +
      "Verify editor mutations with readback or compile/validation tools.",
  },
);

server.registerTool(
  "ue_health",
  {
    title: "Unreal OpenCoder health",
    description:
      "Verify the live Unreal Editor bridge, active project, UE version, and registered editor tool count.",
    inputSchema: z.object({}),
    annotations: {
      readOnlyHint: true,
      destructiveHint: false,
      idempotentHint: true,
      openWorldHint: false,
    },
  },
  async () => {
    try {
      return toolResult(
        await requestJson("/health", { timeoutMs: 10000 }),
      );
    } catch (error) {
      return toolError(error);
    }
  },
);

server.registerTool(
  "ue_get_editor_state",
  {
    title: "Get Unreal Editor state",
    description:
      "Read the active project, map, selected actor count, UE version, and PIE state from the running editor.",
    inputSchema: z.object({}),
    annotations: {
      readOnlyHint: true,
      destructiveHint: false,
      idempotentHint: true,
      openWorldHint: false,
    },
  },
  async () => {
    try {
      return toolResult(
        await requestJson("/editor-state", {
          timeoutMs: 10000,
        }),
      );
    } catch (error) {
      return toolError(error);
    }
  },
);

server.registerTool(
  "ue_list_tools",
  {
    title: "List live Unreal tools",
    description:
      "List every editor action currently registered by the Unreal OpenCoder plugin.",
    inputSchema: z.object({}),
    annotations: {
      readOnlyHint: true,
      destructiveHint: false,
      idempotentHint: true,
      openWorldHint: false,
    },
  },
  async () => {
    try {
      return toolResult(
        await requestJson("/tools", { timeoutMs: 10000 }),
      );
    } catch (error) {
      return toolError(error);
    }
  },
);

const genericActionSchema = z.object({
  tool_name: z
    .string()
    .describe("Exact Unreal tool name returned by ue_list_tools."),
  params: z
    .record(z.string(), z.unknown())
    .default({})
    .describe("JSON parameters for the selected Unreal tool."),
});

server.registerTool(
  "ue_preview_action",
  {
    title: "Preview an Unreal action",
    description:
      "Preview a registered Unreal action without executing it.",
    inputSchema: genericActionSchema,
    annotations: {
      readOnlyHint: true,
      destructiveHint: false,
      idempotentHint: true,
      openWorldHint: false,
    },
  },
  async ({ tool_name, params }) => {
    try {
      return toolResult(
        await requestJson("/actions/preview", {
          method: "POST",
          body: {
            tool_name,
            params,
          },
          timeoutMs: 30000,
        }),
      );
    } catch (error) {
      return toolError(error);
    }
  },
);

server.registerTool(
  "ue_execute_action",
  {
    title: "Execute any registered Unreal action",
    description:
      "Execute a live Unreal Editor action by exact tool name. Prefer the individually named tools when available.",
    inputSchema: genericActionSchema,
    annotations: {
      readOnlyHint: false,
      destructiveHint: true,
      idempotentHint: false,
      openWorldHint: false,
    },
  },
  async ({ tool_name, params }) => {
    try {
      return toolResult(
        await requestJson("/actions/execute", {
          method: "POST",
          body: {
            tool_name,
            params,
          },
        }),
      );
    } catch (error) {
      return toolError(error);
    }
  },
);

server.registerTool(
  "ue_undo_action",
  {
    title: "Undo a supported Unreal executor action",
    description:
      "Ask the executor that owns a tool to undo its most recent supported action.",
    inputSchema: z.object({
      tool_name: z.string(),
    }),
    annotations: {
      readOnlyHint: false,
      destructiveHint: true,
      idempotentHint: false,
      openWorldHint: false,
    },
  },
  async ({ tool_name }) => {
    try {
      return toolResult(
        await requestJson("/actions/undo", {
          method: "POST",
          body: {
            tool_name,
            params: {},
          },
          timeoutMs: 30000,
        }),
      );
    } catch (error) {
      return toolError(error);
    }
  },
);

const schemaTools = loadSchemaTools();
let liveCatalog = null;

try {
  liveCatalog = await requestJson("/tools", {
    timeoutMs: 10000,
  });
} catch (error) {
  console.error(
    `[unreal-opencoder] Could not read the live catalog at startup: ${
      error instanceof Error ? error.message : String(error)
    }`,
  );
}

const registeredNames = new Set(
  Array.isArray(liveCatalog?.tools)
    ? liveCatalog.tools
        .map((tool) => tool?.name)
        .filter((name) => typeof name === "string")
    : schemaTools.keys(),
);

const liveMetadata = new Map(
  Array.isArray(liveCatalog?.tools)
    ? liveCatalog.tools
        .filter((tool) => tool && typeof tool.name === "string")
        .map((tool) => [tool.name, tool])
    : [],
);

let dynamicToolCount = 0;

for (const name of [...registeredNames].sort()) {
  const schemaTool = schemaTools.get(name);
  if (!schemaTool) {
    console.error(
      `[unreal-opencoder] No JSON schema found for registered tool: ${name}`,
    );
    continue;
  }

  const metadata = liveMetadata.get(name) ?? {};
  let inputSchema;

  try {
    inputSchema = schemaTypeToZod(
      schemaTool.input_schema ?? { type: "object" },
    );
  } catch (error) {
    console.error(
      `[unreal-opencoder] Schema conversion failed for ${name}; using permissive object input: ${
        error instanceof Error ? error.message : String(error)
      }`,
    );
    inputSchema = z.object({}).passthrough();
  }

  server.registerTool(
    name,
    {
      title:
        schemaTool.title ??
        metadata.display_name ??
        name,
      description:
        schemaTool.description ??
        `Execute the Unreal Editor tool ${name}.`,
      inputSchema,
      annotations: annotationsFor(name, metadata),
    },
    async (params) => {
      try {
        return toolResult(
          await requestJson("/actions/execute", {
            method: "POST",
            body: {
              tool_name: name,
              params,
            },
          }),
        );
      } catch (error) {
        return toolError(error);
      }
    },
  );

  dynamicToolCount += 1;
}

console.error(
  `[unreal-opencoder] Registered ${dynamicToolCount} live Unreal Editor tools from ${schemaTools.size} schemas.`,
);

const transport = new StdioServerTransport();
await server.connect(transport);
