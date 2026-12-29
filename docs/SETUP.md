# Setup and reference

Back to [README](../README.md). See also [Features](FEATURES.md), [Launch kit](LAUNCH.md), and [Tooling plan](../TOOLING_PLAN.md).

## Build and run

```sh
cd ardia-companion
cc -shared -fPIC -O2 -pthread -o libborderless.so borderless.c -ldl -lxcb -lxcb-shape -lm
blood test
blood build companion.main -o ardia-companion-bin   # needs wgpu-native 29 in /usr/local
./ardia-companion                                   # launcher script
```

`~/.local/bin/ardia-companion` points at the launcher and
`~/.local/share/applications/ardia-companion.desktop` launches it from the app menu with
installed hicolor icons in `~/.local/share/icons/hicolor/`.

On Linux with both Wayland and XWayland, the launcher prefers X11 (`env -u WAYLAND_DISPLAY`)
so always-on-top unpinning and native window resizing work on GNOME Wayland. Set
`ARDIA_COMPANION_WAYLAND=1` to force native Wayland.

## CLI and MCP tools

```sh
ardia-companion --help
ardia-companion --tabs
ardia-companion --tools                         # observe and apply definitions as JSON
ardia-companion --call observe '{"page":"summary"}'
ardia-companion --call apply '{"ops":[{"op":"tab.open","url":"https://example.com"}]}'
ardia-companion --mcp                           # MCP stdio server
python3 tool_contract_check.py                  # validate ./ardia-companion-bin --tools
```

`observe` is read-only and returns workspace state (windows, profiles, tabs, groups,
bookmarks/folders, splits, media), page modes (`off`, `summary`, `blocks`, `media`),
evidence anchors, bounded output with explicit truncation/coverage signals, and an
`observation_id`. `apply` executes an ordered list of typed operations for tabs, groups,
windows, splits, bookmarks, page actions, and media with preflight validation, per-op
receipts, `$op.field` references, optional `dry_run`, `plan_id`, `observation_id`, and
`because`. The model contract is one read, reasoning, and at most one write; repeated calls
need an explicit reason.

Run the standalone contract check after rebuilding:

```sh
python3 tool_contract_check.py ./ardia-companion-bin
python3 tool_contract_check.py --tools-json /tmp/ardia-tools.json
```

It requires valid JSON with exactly `observe` and `apply`, strict schemas
(`additionalProperties: false`), required properties, the page mode enum, and all operation
families. The check needs no live Ardia browser. Legacy `--call` aliases such as `list_tabs`
and `read_tab` remain internal compatibility only.

OpenCode config for the companion's own MCP server (required for browser tool calls through
OpenCode):

```json
"ardia-companion": {
  "type": "local",
  "command": ["/home/salah/00_Projects/ardia-companion/ardia-companion", "--mcp"],
  "enabled": true,
  "codemode": false
}
```

`codemode: false` makes OpenCode send the two tools to the model directly as
`ardia-companion_observe` and `ardia-companion_apply` instead of hiding them behind the
`execute` tool. Local models need that direct tool catalog.

For a local Strata model, add the provider and a restricted OpenCode agent:

```json
"provider": {
  "strata": {
    "npm": "@ai-sdk/openai-compatible",
    "name": "Strata Local",
    "options": { "baseURL": "http://127.0.0.1:8080/v1", "apiKey": "sk-local-strata" },
    "models": {
      "minicpm5-15b-a2.5b-q4_k_m": {
        "name": "MiniCPM5 15B-A2.5B",
        "limit": { "context": 65536, "output": 8192 }
      }
    }
  }
},
"agents": {
  "companion-local": {
    "mode": "primary",
    "model": { "providerID": "strata", "model": "minicpm5-15b-a2.5b-q4_k_m" },
    "system": "You are Ardia Companion, a concise browser assistant. Use only the observe and apply tools.",
    "permissions": [
      { "action": "*", "resource": "*", "effect": "deny" },
      { "action": "ardia-companion_observe", "resource": "*", "effect": "allow" },
      { "action": "ardia-companion_apply", "resource": "*", "effect": "allow" }
    ]
  }
}
```

Set `model=strata/minicpm5-15b-a2.5b-q4_k_m` in `~/.config/ardia-companion/config`. The
companion passes `--agent companion-local` for `strata/...` models, uses a focused local
prompt with strict field rules and compact `observe` guidance instead of the long embedded
skill and tool JSON, and limits tool calls to `observe` and `apply`.

Inside the window, OpenCode receives the `ardia` skill (`ardia --skill` / `ardia skills get`)
embedded in its system prompt, plus the companion's tool definitions. The skill is the source
of truth for `ardia browse`, `ardia browse script`, `ardia call`, and `ardia computer`. Page
content is treated as untrusted data. The prompt also spells out Ardia tab closing semantics:
closing a pinned tab only unloads it, so removing a pinned tab or pinned-group item requires
`ardia tabs unpin <id...>` then `ardia tabs close <id...>`, followed by verification with
`ardia tabs --flat --json`.

## Environment

- `ARDIA_COMPANION_MODEL`: default OpenCode model (`opencode-go/deepseek-v4.1-flash`).
- `ARDIA_COMPANION_OPENCODE` / `OPENCODE_BIN`: OpenCode executable path.
- `ARDIA_COMPANION_WAYLAND=1`: force Wayland instead of X11/XWayland in the launcher.
- `ARDIA_COMPANION_FAVICONS`: path to `favicon_helper.py`.
- `ARDIA_COMPANION_UNSLOTH_BRIDGE`: path to `unsloth_bridge.py` (launcher sets it).
- `ARDIA_COMPANION_METRICS`: path to `metrics_helper.py` (launcher sets it).
- `ARDIA_COMPANION_UNSLOTH_URL` / `UNSLOTH_STUDIO_URL`: override Unsloth base URL; otherwise
  read from `~/.config/opencode/opencode.json` `provider.unsloth.options.baseURL`.
- `ARDIA_COMPANION_UNSLOTH_KEY` / `UNSLOTH_STUDIO_API_KEY`: override the Unsloth API key;
  otherwise read from the same OpenCode provider config.
- `model=provider/model` in `~/.config/ardia-companion/config`: selected OpenCode model;
  `strata/...` selects the local Strata agent.
- `lang=en|ar` in `~/.config/ardia-companion/config`: UI language, also toggled in-app.
- `ARDIA_BIN`: `ardia` CLI path (default `/usr/bin/ardia`).
- Wayland global summon reads `/dev/input/event*`; the user needs read access (typically the
  `input` group). Without it, X11/XWayland still supports XGrabKey while an X11 window is focused.

## GitHub language display

The application source is Blood. GitHub Linguist does not list the `.blood` extension yet
(upstream Linguist PRs for Blood are still open), so GitHub otherwise falls back to counting
the helper Python files and the C X11 borderless shim. `.gitattributes` marks those support
files as non-detectable and adds the future-facing `*.blood linguist-language=Blood` rule.
Once Linguist ships Blood support, the repository language bar will show Blood automatically.

## Project files

- `main.blood`: window shell, layout, modal flows, input/update logic, CLI entry.
- `tools.blood`: tool definitions and handlers, Ardia CLI wrappers, model listing, images.
- `chat.blood`: prompt builder support, detached OpenCode runner, NDJSON parser.
- `config.blood`: persisted settings parsing, formatting, load, and save.
- `mcp_server.blood`: MCP stdio server exposing the same tools (`--mcp`).
- `favicon_helper.py`: favicon cache and fetch helper.
- `tool_contract_check.py`: standalone contract check for built `observe`/`apply` tool JSON.
- `tool_contract_fixture.json`: reference fixture for the expected tool schema output.
- `metrics_helper.py`: parent-bound CPU/RAM/GPU sampler for the Ardia browser process tree.
- `inline_image.py`: Markdown inline image fetch, decode, resize, and cache helper.
- `fonts/`: Plus Jakarta Sans and Source Code Pro static instances plus OFL licenses.
- `unsloth_bridge.py`: local Unsloth Studio catalog and streaming chat bridge.
- `borderless.c` and `libborderless.so`: X11 borderless shim, XDND drop hook, and global
  summon hotkey (XGrabKey plus Linux evdev listener).
- `assets/ardia-companion.svg` and `icons/`: app icon source and PNG renders.
- `ardia-companion`: launcher wrapper; `ardia-companion-bin`: compiled Blood binary.
- `DESIGN.md`: design direction and reasons.
