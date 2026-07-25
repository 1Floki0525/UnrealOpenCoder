# Unreal OpenCoder

Unreal OpenCoder launches the real OpenCode CLI for the active Unreal Engine
5.7.4 project on Linux and connects it to the running editor through a bundled
local MCP bridge.

Provider and model selection remain inside OpenCode. Unreal OpenCoder does not
use the old embedded Autonomix provider/chat interface.

## Requirements

- Linux
- Unreal Engine 5.7.4
- OpenCode CLI
- Node.js and npm

## Install directly into a project

Close the Unreal Editor first.

```bash
mkdir -p /absolute/path/to/Project/Plugins

git clone https://github.com/1Floki0525/UnrealOpenCoder.git \
  /absolute/path/to/Project/Plugins/UnrealOpenCoder
```

Enable **Unreal OpenCoder** in the Plugins window and restart the editor when
requested.

Then select:

```text
Window → Unreal OpenCoder
```

A terminal opens with OpenCode rooted at the current Unreal project. The MCP
dependencies are installed automatically the first time the launcher runs.

## Update

Close the editor and run from the installed plugin directory:

```bash
git pull --ff-only
```

## Avoid duplicate copies

Do not install one copy under `Engine/Plugins` and another under a project's
`Plugins` directory. Unreal Engine must discover only one plugin containing the
`UnrealOpenCoder` module names.

## Attribution

Unreal OpenCoder began as a fork and substantial redesign of Autonomix. The
embedded provider/chat UI was removed and replaced by an external OpenCode CLI
workflow and local Unreal MCP bridge. Existing upstream copyright and license
files remain authoritative.
