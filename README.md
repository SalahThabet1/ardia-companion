# Ardia Companion

**Alpha v0.1.0-alpha.1** · A floating native desktop sidekick for the Ardia browser, built in Blood.

[![Status: alpha](https://img.shields.io/badge/status-alpha-orange)](CHANGELOG.md)
[![Built with Blood](https://img.shields.io/badge/built%20with-Blood-4C8DFF)](https://github.com/anomalyco/blood)
[![Runs with Ardia](https://img.shields.io/badge/runs%20with-Ardia-B8C7E8)](https://github.com/anomalyco/ardia)
[![Local model: MiniCPM](https://img.shields.io/badge/local%20model-MiniCPM%20%2B%20Strata-D7B9FF)](https://github.com/OpenBMB/MiniCPM)
[![License: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE)

![Ardia Companion demo: a floating Blood desktop chat beside Ardia showing a local MiniCPM tool loop with observe and apply calls](docs/assets/demo.png)

Ardia Companion is a fun open alpha experiment that tests four things together:

- **Blood**: a real native desktop app with a custom rendered window, motion, Markdown, and MCP.
- **Ardia**: a live browser controlled through one read-only `observe` call and one ordered `apply` plan.
- **OpenCode CLI**: model routing, reusable sessions, streaming NDJSON events, and tool execution.
- **Local models**: a MiniCPM5 15B-A2.5B path served by Strata on a 4 GB GPU.

The app watches Ardia's open tabs, attaches screenshots, uses the active tab as context, and
streams answers from OpenCode. The model drives the browser through the exact public tool
surface `observe` and `apply`: one read, reasoning, then zero or one ordered write plan.
Extra calls need a typed reason.

> **Alpha:** this is an experimental project built to learn from Blood, Ardia, the CLI, and
> local model tool use. Interfaces, configuration, and the tool contract can change between
> alpha tags. See [CHANGELOG.md](CHANGELOG.md).

Raw app capture: [docs/assets/demo-window.png](docs/assets/demo-window.png). Demo recipe,
screenshot notes, and launch hashtags: [docs/LAUNCH.md](docs/LAUNCH.md).

## Why this exists

This is not a polished commercial browser agent. It is a deliberately small playground for
testing what a new language (Blood), a browser automation surface (Ardia), an agent CLI
(OpenCode), and a small local model can do together on ordinary Linux hardware. The whole
browser tool surface is two tools, the default loop is one read and at most one write, and
the local path is tuned to fit a 4 GB GPU.

## Quick start

Requirements: Linux desktop with X11 or Wayland, [Ardia](https://github.com/anomalyco/ardia),
[OpenCode](https://opencode.ai), and the [Blood](https://github.com/anomalyco/blood) toolchain.
For the local model path, run Strata with a MiniCPM model on `127.0.0.1:8080`.

```sh
git clone https://github.com/SalahThabet1/ardia-companion.git
cd ardia-companion
cc -shared -fPIC -O2 -pthread -o libborderless.so borderless.c -ldl -lxcb -lxcb-shape -lm
blood test
blood build companion.main -o ardia-companion-bin
./ardia-companion
```

The companion uses OpenCode with the `ardia-companion --mcp` server. Set `"codemode": false`
on that MCP entry so models receive `ardia-companion_observe` and `ardia-companion_apply` as
direct tools. Full OpenCode, MCP, and local Strata configuration lives in
[CLI and MCP tools](#cli-and-mcp-tools) below.

## UI stack

- **Icons and framework**: BloodHeroUI `v0.2.0` (`hero`, `hero.theme`, `hero.core`) provides
  the vector icon set and reusable Blood GUI primitives.
- **Theme**: Material 3 Expressive dark assistant defined in `DESIGN.md`, following the Stitch
  reference screens. Canvas `#171717`, tonal containers from `#111114` to `#353540`, text
  `#E5E2E1`, blue primary `#4C8DFF`, secondary slate `#B8C7E8`, orchid tertiary `#D7B9FF`,
  and error `#FF5451`. Pills, 18px popover surfaces, 26px modal/composer shells, and restrained
  elevation carry hierarchy.
- **Fonts**: Plus Jakarta Sans for window titles, labels, and buttons; Inter for chat prose
  and inputs; Source Code Pro for code and URLs; Noto Sans Arabic for Arabic UI and content.
  Static instances live in `fonts/` and are registered through `ui.app.Runner.font`.
- **Arabic and RTL**: footer `AR`/`EN` toggles English and Arabic. Layout mirrors to RTL
  (`Style.direction = .RightToLeft`), strings and modals are translated, and the choice
  persists as `lang=ar` in the config.
- **Local model bridge**: `unsloth_bridge.py` reads the local Unsloth Studio API next to
  OpenCode. It lists chat-capable models with loaded/quant/context/reasoning metadata and streams
  OpenAI-compatible replies as the same NDJSON events the transcript consumes.
- **Inline image helper**: `inline_image.py` fetches Markdown image sources and writes bounded
  720px RGBA rasters to the cache. It accepts `http`, `https`, local absolute paths, and `file://`
  URLs, caps inputs at 12 MiB and 24 megapixels, and rejects failures with a marker the UI shows
  as an inline error row. It needs Python 3 with Pillow; the launcher sets
  `ARDIA_COMPANION_INLINE_IMAGES` to the helper path.
- **Borderless window**: `borderless.c` to `libborderless.so` LD_PRELOAD shim sets
  `_MOTIF_WM_HINTS` before X11 map, removing the GNOME/XWayland titlebar while keeping
  always-on-top and normal window controls. The window is free-floating: drag its header title
  area to move it, and its position persists in the config. All four edges and four corners
  resize the window with horizontal, vertical, and diagonal resize cursors. Minimize sends the
  standard window-manager iconify request so the window minimizes and restores through the
  taskbar/dock like a normal window. The shim also registers the global summon hotkey
  (`Ctrl+Alt+Space`) with XGrabKey on X11 and a direct Linux input-device listener on Wayland
  when `/dev/input/event*` is readable (typically membership in the `input` group).
- **Site icons**: `favicon_helper.py` reads Ardia's local `Favicons` cache, falls back to
  fetching favicons, and caches 32x32 RGBA tiles uploaded to the GPU. Missing icons fall
  back to a neutral globe badge.

## Design rules

- `DESIGN.md` holds the visual direction, dials, palette, and reasons for each decision.
- `~/.config/opencode/antislop.md` plus the `antislop*` skills in
  `~/.config/opencode/skills/` are installed globally for OpenCode.
- The UI follows antislop during mode: no em dash text, no decorative icons or badges,
  verified contrast, real behaviors for every control, and no nested bordered boxes.

## Features

- **Live tab watcher and active tab bar**: polls `ardia call list_tabs --json` every 1.5s. The
  header shows a centered product title between circular window controls and chat actions.
  Below it, a tonal active tab pill shows a blue live dot, the active tab title, tab count,
  and a chevron; clicking it opens the compact tabs overlay. Window defaults to 450x700 and
  resizes from 400x560 to 1200x1600.
- **Conversation first**: the chat stream is the focal point on an app-level blue-to-canvas
  wash that runs from header to footer. The start screen shows a greeting heading with no
  icon, a contextual subtitle, and three tonal suggestion cards anchored above the composer.
  After sending, turns sit on the canvas with tonal container washes for user prompts and no
  bubble borders.
- **Composer**: one 26px-radius tonal surface with a blue-tinted hairline. Attachment chips
  sit inside the surface above the auto-growing multiline input. Enter sends; Shift+Enter
  inserts a newline. Up to five lines show before scrolling inside the input. The bottom row
  holds a circular attach button at the start and a primary blue circular up-arrow send at
  the end; while replying, send becomes a stop button. Stop keeps partial text and shows a
  stopped notice.
- **Screenshots**: Ctrl+V pastes a clipboard screenshot as an attachment using `xclip`
  (or `wl-paste` when Wayland is available); text paste still works normally. Dropping an
  image file (or a URI/image selection) onto the window attaches it through the X11 XDND
  hook in `libborderless.so`. Attachments show 32px thumbnails in the composer and on sent
  messages.
- **Errors and drafts**: errors show a plain-language summary, Retry, and expandable
  details. Failed turns restore the draft and attachments when the composer is empty, so
  the message can be edited and sent again.
- **Readiness and controls**: the footer shows readiness as a live dot plus backend status
  (`OpenCode · Ready`, `OpenCode · Offline`, `Ardia · Offline`) with a clickable refresh.
  Context, model, and thinking are 34px pills above the composer with 15px icons. The model
  picker opens as an anchored sheet above the composer with a pill search field, circular
  reload action, provider headings, short model names, and a primary-container selected row
  with blue check. Its height follows visible results up to the available window space, and
  Up/Down, Enter, and Tab/Shift+Tab work from the search field.
- **Retry and edit**: the last answer has a small Retry action, and the last user message
  has an Edit action that loads it into the composer and replaces the turn on send.
- **Persistence and undo**: conversation messages, error details, tool steps, sources, draft
  prompt, attachments, session id, and context mode save to `conversations.json` under the
  cache directory as up to 30 recent chats plus the active chat id. The active snapshot also
  writes `conversation.json` for compatibility, and an existing legacy `conversation.json`
  migrates on load. Relaunch restores the active chat and recents. Clear chat asks for
  confirmation in a modal and shows Undo to restore the snapshot.
- **Recent chats and new chat**: header pencil starts a new chat (saving the current one) and
  header history opens the Recent chats modal. It searches titles, drafts, prompts, and message
  text case-insensitively, marks the current chat, supports Up/Down/Enter and Tab/Shift+Tab
  focus trapping, and restores the chosen conversation with its session and draft.
- **Shortcuts**: `Ctrl+N` new chat, `Ctrl+K` focus the composer, `Ctrl+Shift+C` copy the last
  answer, `Ctrl+.` stop generation, and global `Ctrl+Alt+Space` restores the minimized window
  or summons it from another app, closes any open modal, and focuses the composer.
- **Session reuse and history**: OpenCode session id is captured from stream events and
  passed back with `--session` on later turns, so the CLI keeps its own context. Retry, edit,
  or a fresh session fall back to a structured transcript of the full conversation instead
  of only the last 8 messages.
- **Follow scrolling**: streaming auto-scrolls to the latest content. Mouse wheel detents scroll
  3.6x faster and precise trackpad input scrolls 2.4x faster. Scrolling up pauses follow and
  shows a floating `Latest` pill centered just above the composer. Scrolling back to the bottom
  or clicking the pill re-enables follow and hides it.
- **Selectable chat text**: drag across Markdown answer text to select characters across wrapped
  lines. Selection highlights in blue and opens a floating pill with Copy, Search, and Ask about
  this. Search opens a web query in Ardia; Ask inserts the selected quote into the composer and
  focuses it. Selections clear on send, clear chat, new chat, and after an action.
- **Markdown answers**: assistant answers use a full block and inline renderer: ATX and setext
  headings, paragraphs with soft and hard breaks, ordered, unordered, nested, and task lists,
  blockquotes, thematic breaks, fenced code blocks with language labels and Copy code, GFM
  tables with alignment, inline code, bold, italic, bold italic, strikethrough, escaped
  punctuation, links, autolinks, and inline images. Standalone image lines and images inside
  paragraphs render as rounded images fitted to the message width and capped at 300px high;
  loading shows a quiet placeholder, ready images fade in, and failures show Retry plus Open
  for remote sources. Remote `http/https`, local absolute paths, and `file://` URLs are
  supported for PNG, JPEG, GIF, WebP, and BMP files. Sources are fetched outside the UI thread, decoded and resized to at most 720px
  with 12 MiB and 24 megapixel input caps, and cached under the app cache directory; image
  bytes are never stored in conversation JSON. Images in tables, headings, lists, and quotes
  stay as alt links. Inline runs wrap across lines, measure with matching regular, medium,
  bold, and italic faces, keep RTL line direction, and links open in Ardia. Every answer has
  Copy and Retry actions.
- **Tool steps**: tool events become persistent transcript rows with running, completed,
  failed, or stopped states. Rows show the tool name plus the first captured summary line, and
  expanding reveals a tonal monospace detail block with summary, input JSON, output, and error
  sections when present. Empty payloads show a waiting message instead of a blank panel.
- **Tab context control**: a context chip above the composer opens Active tab, All open tabs,
  or No tab context. Sent messages record source tabs, shown as clickable chips under the
  answer.
- **Footer and resource status bar**: the footer holds fold chat and overall readiness status.
  A separate lowest-container status bar along the bottom edge shows compact
  live CPU/RAM/GPU readouts for the Ardia browser. Readiness is blue when Ardia and the active
  backend (OpenCode or Unsloth Studio) are ready, red when the backend or model is unavailable,
  and muted when only Ardia is offline; clicking refreshes status. Browser metrics come from
  `metrics_helper.py`, a parent-bound daemon that samples the Ardia process tree every second
  from `/proc` and process-level GPU usage from `nvidia-smi pmon` (with sysfs/whole-GPU
  fallback), writing `browser-metrics.json`; the window polls it every second and shows `--`
  when stale or offline. Clear chat lives in the menu, and language and pin live in Settings.
- **Header controls**: close, minimize, notch, maximize, and pin sit in circular buttons at the
  top left of an LTR window; new chat and the hamburger menu sit at the top right. New chat
  saves the current chat and starts an empty composer. Pin turns into a filled primary-container
  circle when active. The hamburger menu is a 240px tonal popover with recent chats, settings,
  quality check, and an error-tone clear chat row. Close quits, minimize iconifies the window
  through the window manager, and the notch button toggles the custom side notch mode.
- **Minimize and notch mode**: the minimize button sends the standard `WM_CHANGE_STATE` iconic
  request to the window manager, so the window hides to the taskbar/dock and restores normally.
  The notch button separately animates the window into the 48x196 side notch flush to the right
  screen edge; clicking the notch restores the full window. The global `Ctrl+Alt+Space` summon
  also activates and restores the window from either minimized state and focuses the composer.
- **Tabs overlay and tab detail**: the active tab pill opens a tonal overlay below it with
  search/filter, refresh, copy URL, open URL, and tab rows with favicon, title, URL, active
  fill, pinned marker, and a Tab detail action. Tab detail is a dedicated view with a back
  arrow, open-in-Ardia action, tab title and URL, Attach to chat, Copy URL and Focus tab
  pills, a 2x2 metadata grid (Tab ID, context tokens, backend, last synced), an extracted
  Markdown card with Copy, and recent tool activity from the transcript.
- **Tabs drawer**: collapsed by default. Toggle from the header title chevron or by clicking
  the `Open tabs` label row. Compact list height keeps the conversation visible; filter, copy
  active URL, open URL, and refresh sit in the header row.
- **Thinking levels**: per-model effort read from `~/.cache/opencode/models.json`
  (`reasoning_options`), selectable as Off, Auto, or effort levels (`low`, `high`, `max`,
  and so on), persisted, and passed as `--model provider/model#level` with `--thinking`.
- **Model selection**: the composer-adjacent model chip opens an anchored popover without a scrim,
  populated by OpenCode and the local Unsloth Studio server. Provider groups use readable
  headings (`OpenCode Go`, `Strata Local`, `Unsloth Studio`, and so on); rows show short names,
  Unsloth rows add local metadata and a Loaded state only where useful, and the current model
  has a check. Search is case-insensitive, Up/Down/Enter/Tab work, and the footer Reload icon
  refreshes both sources. Direct Unsloth turns stream reasoning and text and use the selected
  model's reasoning levels; browser tool execution stays with OpenCode models. Strata models
  run through OpenCode with the `companion-local` agent so only `observe` and `apply` are
  exposed to the local model.
- **Hamburger menu and settings**: the header menu opens a compact top-end popover with New
  chat, Recent chats, Settings, Quality check, and an error-tone Clear chat row, with keyboard
  focus trapping. Settings has General (language, pin, shortcut reference), Connections (Ardia,
  OpenCode, Unsloth, selected model, refresh), and Quality check tabs in a quiet segmented
  track. Quality check reports browser, CLI, local model server, selected model, and global
  shortcut input status with pass/warn/fail rows.
- **Anchored popovers and motion**: menu, model, context, and thinking float above the window
  without a dimmed scrim. They fade and rise 6px with eased Blood motion tokens on open and
  fade out on close; rows use short eased hover and selection changes. Reduce-motion settings
  remain instant, and no decorative loop, bounce, or shimmer is used.
- **Unified controls**: context, model, and thinking selectors share one compact filled control
  style; header actions and modal rows use the same tonal surfaces and selection fills as the
  rest of the app.
- **Image attachments**: paperclip opens a path field plus a `zenity` picker. Up to 3 image
  files per message are sent via `opencode run --file` and shown as removable thumbnail chips.
- **Keyboard focus and announcements**: native white focus outlines are disabled because they
  clipped against popover edges. Focus targets, Tab cycles, Escape dismissal, Enter actions,
  and focus restore stay intact, with tonal selection fills and carets as visible state.
  Completion, stopped generation, and errors are announced through a polite or assertive
  accessibility live region and `Window.a11y_announce`. Shortcuts also fire while a search or
  path field has focus.
- **Open URL and copy URL**: tabs drawer actions open a URL modal or copy the active tab URL
  to the clipboard.
- **Tool surface**: the model uses two tools exposed via CLI, MCP stdio, and the embedded
  prompt: `observe` (read-only workspace/page state) and `apply` (ordered write plan). The
  default loop is one `observe` call, reasoning, then zero or one `apply` call; extra calls
  carry a typed reason such as `expand_truncated`, `disambiguate`, or `refresh_stale`.
  The prompt and `apply` description carry strict per-op field rules, and a successful receipt
  is final: do not re-observe to verify. Legacy `--call` names remain internal compatibility
  aliases.
- **Evidence anchors and highlights**: `observe` blocks carry stable evidence anchors (ref,
  selector, text quote, frame, bbox, snapshot generation) and exact-text search returns
  matching blocks with context. `page.highlight` and `page.reveal` act on those anchors
  instead of guessed selectors.
- **Comprehensive operations**: `apply` covers tabs, groups, windows, splits, bookmarks and
  folders, page actions, and media playback with static preflight validation, per-op
  receipts, `$op.field` references, optional `dry_run`, and stop-on-first-failure order.
- **Proactive YouTube insight popup**: the YouTube watcher detects newly opened YouTube video
  tabs, deduplicates per tab and video id, and runs one background `observe` media read before
  opening a compact insight popup/card. Settings toggle it on or off and choose key points,
  comments, or both. The card can be dismissed for that video, ask a follow-up, or open the
  source tab; it stays out of the conversation flow and does not mutate the page.

## Files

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

## Window controls

- **Window controls**: new chat and hamburger menu icons at top right; close, minimize, notch,
  maximize, and pin icons at top left. The window is free-floating and remembers its position:
  drag the header title area to move it, or use the header maximize/restore control, which
  springs the window size and origin to and from the work area. Drag any edge or corner to
  resize from that side: the opposite edge stays fixed while the dragged edge follows the
  pointer. Hovering edges shows horizontal or vertical resize arrows and corners
  show diagonal resize cursors. Minimize iconifies normally to the taskbar/dock; the notch
  button toggles minimize-to-notch mode instead.
  Global `Ctrl+Alt+Space` restores or summons the window and focuses the composer. Menu holds
  recent chats, settings, quality check, and clear chat.
- **Title and active tab**: the top bar always shows the centered product title. The tonal
  pill below it shows the active tab and opens the tabs overlay. Close the overlay with its
  chevron-up, the active tab pill, or by clicking outside it. The open-in-new action on a
  tab row opens Tab detail; the back arrow or footer control returns to the chat.
- **Footer**: fold chat, status dot with backend label, and the browser resource status bar
  directly underneath. The bottom-right resize grip is replaced by the header size control
  (maximize to the work area, restore previous size). Click status to refresh tabs and model
  sources. Context, model, and thinking pills sit above the composer.
- **Escape** closes an open popover or modal; clicking outside an anchored popover or on a modal backdrop dismisses it.
- **Composer**: paperclip attaches an image; Enter or the send icon sends. Global
  `Ctrl+Alt+Space` summons and focuses the composer from anywhere while the app is running.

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
