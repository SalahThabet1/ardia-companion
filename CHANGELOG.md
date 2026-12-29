# Changelog

All notable changes to Ardia Companion are recorded here. Versions follow
[Semantic Versioning](https://semver.org/), with prerelease tags such as `v0.1.0-alpha.1`.

## [0.1.0-alpha.1] - 2026-12-29

First public alpha. Experimental, Linux-first, and expected to change.

### Added

- Floating native Blood desktop window with custom borderless X11 shim, always-on-top pin,
  edge and corner resizing, maximize, minimize, and a docked edge notch.
- Live Ardia tab watcher, active tab pill, tabs overlay, tab detail view, and clickable source chips.
- Conversation UI with streaming Markdown, code blocks and copy, tables, quotes, task lists,
  inline images, thinking rows, retry and edit actions, recent chats, drafts, and persistence.
- Exact two-tool browser surface: `observe` (read-only snapshot) and `apply` (ordered write plan)
  exposed over CLI, MCP stdio, and the OpenCode prompt.
- Static `apply` preflight validation, per-op receipts, `$0.field` references, `dry_run`,
  `observation_id`, `plan_id`, stop-on-first-failure execution, and a standalone contract check.
- OpenCode CLI bridge with detached jobs, NDJSON streaming, session reuse, attachments, and
  automatic model discovery through `opencode models`.
- Local model paths: direct Unsloth Studio bridge and the Strata local provider for
  MiniCPM5 15B-A2.5B on a 4 GB GPU.
- Focused local prompt and restricted `companion-local` OpenCode agent for local models:
  only `ardia-companion_observe` and `ardia-companion_apply` are exposed, with strict field
  rules, compact observe guidance, and authoritative apply receipts.
- Proactive YouTube insight watcher and compact insight popup for key points or comments.
- Platform helpers for favicons, inline images, Ardia browser metrics, global summon hotkey,
  clipboard image paste, and X11 drag-and-drop.
- `tool_contract_check.py` and `tool_contract_fixture.json` for built tool contract verification.

### Known limitations

- Alpha quality. Expect rough edges and breaking configuration changes before `0.2.0`.
- Linux desktop focused. X11 is preferred; native Wayland works but some window-management
  features differ. macOS and Windows are not packaged yet.
- The local MiniCPM path is tuned for a 4 GB GPU with frozen expert cache and a 65k context.
  Larger prompts or other models may need different Strata settings.
- Local model tool calls are probabilistic. The focused prompt and strict field rules reduce
  invalid `apply` operations, but do not eliminate them.

[0.1.0-alpha.1]: https://github.com/SalahThabet1/ardia-companion/releases/tag/v0.1.0-alpha.1
