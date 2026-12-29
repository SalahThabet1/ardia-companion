# Ardia Companion tooling plan

## Contract

Default agent loop: one read call (`observe`) -> reasoning -> zero or one ordered write call (`apply`). Extra calls need a typed reason such as `expand_truncated`, `disambiguate`, `refresh_stale`, `reconcile_outcome`, or `approval_granted`.

Exposed MCP tools: `observe` (read-only) and `apply` (ordered write plan). Legacy `--call` aliases remain internal compatibility only.

## observe

Read-only observation combining workspace and page state:

- windows, profiles, tabs, groups, bookmarks/folders, splits, media
- tab timing fields including `createdAt`, `lastActiveAt`, and server-computed ages
- page modes: `off`, `summary`, `blocks`, `media`
- blocks include stable anchors: ref, selector, text quote, frame, bbox, snapshot generation
- exact text search returns matching blocks with context
- bounded output with explicit `truncated` / `coverage` signals
- `observation_id`, `observed_at`, domain versions, and signals

## apply

Ordered typed operations with preflight validation, per-op receipts, `$op.field` references, optional `dry_run`, `plan_id`, `observation_id`, and `because`.

Operation families:

- tabs: open, activate, close, pin, unpin, mute, unmute, sleep, wake, move (group/top/window/before/after), rename, icon, navigate, reload
- groups: create, update, move, pin, unpin, ungroup, close, delete
- windows: create, close, focus, merge, switch profile, set layout
- splits: create (max 3 panes), separate, remove tab, resize, flip, orientation
- bookmarks: folder create, add, move, update, remove
- page: click, fill, press, navigate, wait, inline observe, highlight/reveal
- media: play, pause, seek

Plan semantics: static validation first, execute in order, stop on first failure, no rollback, authoritative receipt with updated state digest, no blind retry after unknown outcome.

## Work split

1. `tools.blood`: implement `observe`/`apply` definitions, schemas, parser, compilers, executors, legacy aliases, unit tests.
2. `main.blood` + `config.blood`: prompt workflow update, proactive YouTube watcher and insight popup/card integration.
3. Docs (`README.md`, `DESIGN.md`, `TASKS.md`) plus standalone contract test runner for tool JSON and op vocabulary.
