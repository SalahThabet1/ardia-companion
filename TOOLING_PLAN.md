# Ardia Companion tooling plan

## Contract

Default agent loop: one read call (`observe`) -> reasoning -> zero or one ordered write call (`apply`). Extra calls need a typed reason such as `expand_truncated`, `disambiguate`, `refresh_stale`, `reconcile_outcome`, or `approval_granted`.

Exposed MCP tools: `observe` (read-only) and `apply` (ordered write plan). `--tools` returns both definitions as a JSON array. Legacy `--call` names (`list_tabs`, `read_tab`, `activate_tab`, `open_url`, `group_tabs`) remain internal compatibility aliases only.

## observe

Read-only observation combining workspace and page state:

- windows, profiles, tabs, groups, bookmarks/folders, splits, media
- tab timing fields including `createdAt`, `lastActiveAt`, and server-computed ages
- page modes: `off`, `summary`, `blocks`, `media`
- blocks include stable evidence anchors: ref, selector, text quote, frame, bbox, snapshot generation
- exact text search returns matching blocks with context
- bounded output with explicit `truncated` / `coverage` signals
- `observation_id`, `observed_at`, domain versions, and signals

Observe input is strict (`additionalProperties: false`), can be called with no arguments, and exposes the page mode enum plus optional targeting and bounds fields.

## apply

Ordered typed operations with preflight validation, per-op receipts, `$op.field` references, optional `dry_run`, `plan_id`, `observation_id`, and `because`. Input is strict (`additionalProperties: false`) and requires the ordered `ops` array.

Operation families and canonical operation names:

- tabs (`tab.*`): `tab.open`, `tab.activate`, `tab.close`, `tab.pin`, `tab.unpin`, `tab.mute`, `tab.unmute`, `tab.sleep`, `tab.wake`, `tab.move` (group/top/window/before/after), `tab.rename`, `tab.icon`, `tab.navigate`, `tab.reload`
- groups (`group.*`): `group.create`, `group.update`, `group.move`, `group.pin`, `group.unpin`, `group.ungroup`, `group.close`, `group.delete`
- windows (`window.*`): `window.create`, `window.close`, `window.focus`, `window.merge`, `window.switch_profile`, `window.set_layout`
- splits (`split.*`): `split.create` (max 3 panes), `split.separate`, `split.remove_tab`, `split.resize`, `split.flip`, `split.set_orientation`
- bookmarks (`bookmark.*`): `bookmark.folder.create`, `bookmark.add`, `bookmark.move`, `bookmark.update`, `bookmark.remove`
- page (`page.*`): `page.click`, `page.fill`, `page.press`, `page.navigate`, `page.wait`, `page.observe`, `page.highlight`, `page.reveal`
- media (`media.*`): `media.play`, `media.pause`, `media.seek`

Plan semantics: static validation first, execute in order, stop on first failure, no rollback, authoritative receipt with updated state digest, no blind retry after unknown outcome.

Field rules are enforced in the tool description and the system prompt: use exact operation names and only that operation's fields. Examples: `tab.move` uses `group` (never `parent` or `container`), `tab.pin` accepts `as: "row"|"tile"`, `group.update` never takes `tabs`/`tabs_shown`, `group.pin` takes only `group`, `split.create` takes 2 or 3 `tabs` plus `orientation`, `media.seek` takes `seconds` and `relative`, and there is no `page.seek`. A successful receipt is final; fix a validation error in at most one follow-up `apply` call.

Page write operations accept evidence anchors from `observe` so `page.highlight` and `page.reveal` act on the observed block rather than a guessed selector. `page.observe` supports the same bounded block output as the top-level observe call.

## Proactive watcher

The YouTube watcher detects newly opened YouTube video tabs, deduplicates per tab and video id, and runs one background `observe` media read. It opens a compact insight popup/card with key points or a comment summary instead of interrupting the conversation. The card can be dismissed for that video, ask a follow-up, or open the source tab. Settings toggle it on or off and choose key points, comments, or both.

## Contract check

`tool_contract_check.py` validates built tool output against this contract. It runs without a live Ardia browser:

```sh
./ardia-companion-bin --tools > /tmp/ardia-tools.json
python3 tool_contract_check.py --tools-json /tmp/ardia-tools.json
python3 tool_contract_check.py ./ardia-companion-bin
```

It checks the exact `observe` and `apply` tool set, schema parsing, required properties, strict `additionalProperties: false`, page mode enum, and operation coverage. `tool_contract_fixture.json` is a reference fixture for the expected output shape.

## Work split

1. `tools.blood`: implement `observe`/`apply` definitions, schemas, parser, compilers, executors, legacy aliases, unit tests.
2. `main.blood` + `config.blood`: prompt workflow update, proactive YouTube watcher and insight popup/card integration.
3. Docs (`README.md`, `DESIGN.md`, `TASKS.md`, `TOOLING_PLAN.md`) plus standalone contract test runner for tool JSON and op vocabulary.
