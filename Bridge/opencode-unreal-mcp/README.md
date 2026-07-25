# Unreal OpenCoder MCP bridge

This local stdio MCP server lets OpenCode call Unreal Editor tools exposed by the
`UnrealOpenCoderBridge` module.

## Initial tools

- `ue_health`
- `ue_get_editor_state`

## OpenCode configuration

Merge the `mcp.unreal-opencoder` object from `opencode.mcp.jsonc` into the
project's `opencode.json` or `opencode.jsonc`.

The Unreal Editor must be running with the plugin enabled. The default local
bridge port is `32123`. Override it with:

- Unreal Editor argument: `-UnrealOpenCoderPort=32124`
- MCP environment variable: `UNREAL_OPENCODER_PORT=32124`
