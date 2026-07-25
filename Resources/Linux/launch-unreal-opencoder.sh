#!/usr/bin/env bash
set -Eeuo pipefail

MARKER="UNREAL_OPENCODER_LINUX_TUI_LAUNCHER_V1"
SELF="$(readlink -f "$0")"

print_failure_and_hold()
{
    printf '\nUNREAL_OPENCODER_LAUNCH_FAILED\n'
    printf '%s\n' "$*" >&2
    printf '\nPress Enter to close this terminal.'
    read -r _
    exit 1
}

resolve_latest_nvm_binary()
{
    local name="$1"
    local result=""
    if [[ -d "$HOME/.nvm/versions/node" ]]; then
        result="$(
            find "$HOME/.nvm/versions/node" \
                -mindepth 3 -maxdepth 3 \
                -type f -o -type l 2>/dev/null |
            grep "/bin/${name}$" |
            sort -V |
            tail -n 1
        )"
    fi
    printf '%s' "$result"
}

resolve_binary()
{
    local name="$1"
    shift
    local candidate=""

    candidate="$(command -v "$name" 2>/dev/null || true)"
    if [[ -n "$candidate" && -x "$candidate" ]]; then
        printf '%s' "$candidate"
        return 0
    fi

    for candidate in "$@"; do
        if [[ -n "$candidate" && -x "$candidate" ]]; then
            printf '%s' "$candidate"
            return 0
        fi
    done

    candidate="$(resolve_latest_nvm_binary "$name")"
    if [[ -n "$candidate" && -x "$candidate" ]]; then
        printf '%s' "$candidate"
        return 0
    fi

    return 1
}

run_session()
{
    local project_dir="$1"
    local plugin_dir="$2"

    printf '%s\n' "$MARKER"
    printf 'project_dir=%s\n' "$project_dir"
    printf 'plugin_dir=%s\n' "$plugin_dir"
    printf 'editor_bridge=http://127.0.0.1:32123/unreal-opencoder/v1\n'

    local opencode_bin
    local node_bin
    local npm_bin

    opencode_bin="$(
        resolve_binary opencode \
            "$HOME/.opencode/bin/opencode" \
            "$HOME/.local/bin/opencode" \
            "$HOME/.bun/bin/opencode" \
            "/usr/local/bin/opencode" \
            "/usr/bin/opencode" || true
    )"
    [[ -n "$opencode_bin" ]] || \
        print_failure_and_hold "The OpenCode CLI executable was not found."

    local opencode_dir
    opencode_dir="$(dirname "$opencode_bin")"

    node_bin="$(
        resolve_binary node \
            "$opencode_dir/node" \
            "/usr/local/bin/node" \
            "/usr/bin/node" || true
    )"
    [[ -n "$node_bin" ]] || \
        print_failure_and_hold "Node.js was not found. Unreal OpenCoder requires Node 20 or newer."

    npm_bin="$(
        resolve_binary npm \
            "$opencode_dir/npm" \
            "/usr/local/bin/npm" \
            "/usr/bin/npm" || true
    )"
    [[ -n "$npm_bin" ]] || \
        print_failure_and_hold "npm was not found."

    printf 'opencode=%s\n' "$opencode_bin"
    printf 'node=%s\n' "$node_bin"
    printf 'npm=%s\n' "$npm_bin"

    local mcp_root="${plugin_dir}/Bridge/opencode-unreal-mcp"
    local mcp_entry="${mcp_root}/index.mjs"
    local package_json="${mcp_root}/package.json"

    [[ -f "$mcp_entry" ]] || \
        print_failure_and_hold "Unreal MCP server is missing: $mcp_entry"
    [[ -f "$package_json" ]] || \
        print_failure_and_hold "Unreal MCP package manifest is missing: $package_json"

    if [[ ! -d "$mcp_root/node_modules/@modelcontextprotocol/sdk" ]]; then
        printf '\nInstalling Unreal OpenCoder MCP dependencies...\n'
        (
            cd "$mcp_root"
            "$npm_bin" ci --omit=dev
        ) || print_failure_and_hold "npm dependency installation failed."
    fi

    local state_dir="${project_dir}/Saved/UnrealOpenCoder"
    local config_file="${state_dir}/opencode.json"
    local instructions_file="${state_dir}/UNREAL_OPENCODER.md"
    mkdir -p "$state_dir"

    cat > "$instructions_file" <<'INSTRUCTIONS'
# Unreal OpenCoder session

You are the primary OpenCode development agent for the Unreal Engine project
that is the root of this OpenCode session.

The Unreal Editor is already running with the Unreal OpenCoder plugin enabled.

Use normal OpenCode read, edit, search, and shell tools for text/source files.
Use the `unreal-opencoder` MCP tools for authoritative information from the
currently running Unreal Editor.

Always call `ue_health` before relying on editor tools. Use
`ue_get_editor_state` to verify the active project, map, PIE state, and editor
selection. Do not claim an Unreal Editor action succeeded unless a tool result
or build output proves it.
INSTRUCTIONS

    CONFIG_FILE="$config_file" \
    NODE_BIN="$node_bin" \
    MCP_ENTRY="$mcp_entry" \
    MCP_ROOT="$mcp_root" \
    PROJECT_DIR="$project_dir" \
    INSTRUCTIONS_FILE="$instructions_file" \
    python3 <<'PY'
import json
import os
from pathlib import Path

config = {
    "$schema": "https://opencode.ai/config.json",
    "instructions": [os.environ["INSTRUCTIONS_FILE"]],
    "watcher": {
        "ignore": [
            "Binaries/**",
            "DerivedDataCache/**",
            "Intermediate/**",
            "Saved/**",
            ".git/**"
        ]
    },
    "mcp": {
        "unreal-opencoder": {
            "type": "local",
            "command": [
                os.environ["NODE_BIN"],
                os.environ["MCP_ENTRY"]
            ],
            "cwd": os.environ["MCP_ROOT"],
            "enabled": True,
            "timeout": 10000,
            "environment": {
                "UNREAL_OPENCODER_HOST": "127.0.0.1",
                "UNREAL_OPENCODER_PORT": "32123",
                "UNREAL_OPENCODER_PROJECT": os.environ["PROJECT_DIR"]
            }
        }
    }
}

path = Path(os.environ["CONFIG_FILE"])
path.write_text(json.dumps(config, indent=2) + "\n", encoding="utf-8")
PY

    printf 'opencode_config=%s\n' "$config_file"
    printf 'instructions=%s\n' "$instructions_file"

    printf '\nChecking the live Unreal Editor bridge...\n'
    if "$node_bin" -e \
        'fetch("http://127.0.0.1:32123/unreal-opencoder/v1/health")
          .then(async response => {
            const text = await response.text();
            if (!response.ok) throw new Error(text);
            console.log(text);
          })
          .catch(error => {
            console.error(error.message);
            process.exit(1);
          });'
    then
        printf 'editor_bridge=CONNECTED\n'
    else
        printf 'editor_bridge=NOT_REACHABLE\n'
        printf 'OpenCode will still open, but Unreal MCP calls will fail until the editor bridge is available.\n'
    fi

    printf '\nStarting OpenCode TUI for:\n%s\n\n' "$project_dir"
    printf 'Choose or change the model inside OpenCode. Unreal OpenCoder does not manage providers.\n\n'

    cd "$project_dir"
    export OPENCODE_CONFIG="$config_file"
    export UNREAL_OPENCODER_HOST="127.0.0.1"
    export UNREAL_OPENCODER_PORT="32123"
    exec "$opencode_bin" "$project_dir"
}

launch_terminal()
{
    local project_dir="$1"
    local plugin_dir="$2"
    local title="Unreal OpenCoder - $(basename "$project_dir")"

    if command -v gnome-terminal >/dev/null 2>&1; then
        nohup gnome-terminal \
            --title="$title" \
            -- bash "$SELF" --session "$project_dir" "$plugin_dir" \
            >/dev/null 2>&1 &
        return 0
    fi

    if command -v kgx >/dev/null 2>&1; then
        nohup kgx \
            -- bash "$SELF" --session "$project_dir" "$plugin_dir" \
            >/dev/null 2>&1 &
        return 0
    fi

    if command -v ptyxis >/dev/null 2>&1; then
        nohup ptyxis \
            --new-window \
            -- bash "$SELF" --session "$project_dir" "$plugin_dir" \
            >/dev/null 2>&1 &
        return 0
    fi

    if command -v konsole >/dev/null 2>&1; then
        nohup konsole \
            --new-tab \
            -p "tabtitle=$title" \
            -e bash "$SELF" --session "$project_dir" "$plugin_dir" \
            >/dev/null 2>&1 &
        return 0
    fi

    if command -v x-terminal-emulator >/dev/null 2>&1; then
        nohup x-terminal-emulator \
            -T "$title" \
            -e bash "$SELF" --session "$project_dir" "$plugin_dir" \
            >/dev/null 2>&1 &
        return 0
    fi

    return 1
}

if [[ "${1:-}" == "--session" ]]; then
    shift
    [[ "$#" -eq 2 ]] || print_failure_and_hold "Invalid session arguments."
    run_session "$1" "$2"
fi

[[ "$#" -eq 2 ]] || exit 2
PROJECT_DIR="$(readlink -f "$1")"
PLUGIN_DIR="$(readlink -f "$2")"

launch_terminal "$PROJECT_DIR" "$PLUGIN_DIR" || {
    if command -v notify-send >/dev/null 2>&1; then
        notify-send \
            "Unreal OpenCoder" \
            "No supported Linux terminal emulator was found."
    fi
    exit 1
}
