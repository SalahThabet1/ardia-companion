# Ardia Companion Task List

Based on the chat assistant UX review subagent report. Work proceeds one item at a time.

## P0: Core chat loop and trust

- [x] 1. Stop generation while streaming, keep partial text, show clear stopped state
- [x] 2. Retry / regenerate last answer
- [x] 3. Edit and resend a user message
- [x] 4. Persist conversations, drafts, and restore on restart; make Clear chat recoverable
- [x] 5. Reuse OpenCode session or structured history instead of flattening to last 8 messages
- [x] 6. Stick-to-bottom scrolling while streaming, jump-to-latest when user scrolls up
- [x] 7. Copy button on assistant messages
- [x] 8. Lightweight Markdown rendering with code blocks and copy
- [x] 9. Persistent tool activity steps with running/done/failed and expandable details
- [x] 10. Explicit context control and source chips for tabs used in each answer

## P1: Composer, errors, and controls

- [x] 11. Auto-grow multiline composer with Shift+Enter newline
- [x] 12. Paste and drop screenshots directly into composer
- [x] 13. Attachment thumbnails and attachment chips on sent user messages
- [x] 14. Preserve draft and attachments after errors
- [x] 15. Human-readable errors with Retry and expandable details
- [x] 16. Status covers Ardia and OpenCode/model readiness before send
- [x] 17. Move model and thinking controls next to composer
- [x] 18. Full model names, case-insensitive search, provider grouping, keyboard navigation in picker
- [x] 19. Move Clear chat out of always-visible row or confirm/undo it
- [x] 20. Raise smallest text to at least 12px and enlarge small hit targets
- [x] 21. Visible focus rings and modal focus trap/restore

## P2: Assistant shell

- [x] 22. New chat action and shortcut
- [x] 23. Recent conversation list and search after persistence
- [x] 24. Global summon and focus shortcut
- [x] 25. Live-region announcements for completion and errors
- [x] 26. Keyboard shortcuts: focus composer, copy last answer, stop generation, new chat

## P3: Settings, menu, and local models

- [x] 27. Unify model, thinking, context, header action, and modal row styling with the app theme
- [x] 28. Add hamburger menu and settings modal with focus trapping, language, pin, shortcuts, and connections
- [x] 29. Add quality check tab and menu action covering Ardia, OpenCode, Unsloth, model, and shortcut input
- [x] 30. Wire Unsloth Studio local models alongside OpenCode with catalog metadata and direct streaming chat
- [x] 31. Refine model, thinking, and recent conversation selection rows

## P4: Markdown rendering

- [x] 32. Full block and inline Markdown renderer with wrapping, emphasis, code, lists, quotes, links, and tables

## P5: Popovers and inline images

- [x] 33. Replace the hamburger menu and model, context, and thinking modals with clean anchored popovers. Use Prompt Kit's component logic and visual restraint as reference without adding a React dependency.
- [x] 34. Show short model names under provider headings, add result-aware picker height, move Reload to a quiet icon, and simplify counts and empty states.
- [x] 35. Add eased fade and rise motion for popovers and modals using Blood motion curves, with fade exit and no bounce or decorative loops.
- [x] 36. Restyle Settings tabs, Recents, and form modals around the same surface, row, and button rules.
- [x] 37. Render Markdown images inline with async fetch and decode, 720px bounded rasters, source cache, fade-in, failure row, Retry, and Open for remote sources.
- [x] 38. Cover image block parsing, mixed-inline splitting, local and remote image loading, failure and retry, and model picker states with tests and live checks.

## P6: Material 3 Expressive redesign

- [x] 39. Adopt the Stitch Material 3 Expressive design system: tonal container palette, Plus Jakarta Sans, Inter, Source Code Pro, and pill controls.
- [x] 40. Rebuild the shell with circular window controls, centered product title, active tab pill, start-screen greeting hero, suggestion cards, rounded composer, and compact footer.
- [x] 41. Restyle the chat transcript: low-container user turn cards with labels and time, orchid thinking pills, flat tool rows, Material Markdown, code blocks, tables, quotes, source pills, and answer actions.
- [x] 42. Restyle the tabs overlay, hamburger menu, model picker, context and thinking popovers, settings segmented tabs, recents, and form modals.
- [x] 43. Add the Tab detail view with context actions, metadata grid, extracted Markdown preview, and recent tool activity.
- [x] 44. Restyle the minimized edge notch and verify English, Arabic RTL, inline images, and tab detail flows.

## P7: Visual corrections and tool detail

- [x] 45. Move the blue wash to app level so it spans the full window, and remove the start-screen sparkle badge.
- [x] 46. Remove native white focus outlines that clipped against popover edges; keep focus targets and tonal state fills.
- [x] 47. Capture tool title, input, output, and error payloads and show a useful summary line plus an expanded monospace detail block for every tool call.
- [x] 48. Animate minimize and restore between the docked window and the right-edge pill notch.
- [x] 49. Lock the main window to the right screen rail, remove header dragging, and keep the right edge anchored while resizing.
- [x] 50. Replace per-frame native window resizing with a fixed-surface X11 shape-mask tween, wall-clock easing, explicit redraw invalidations, and a clipped mini-card fade to remove compositor flicker.
- [x] 51. Speed up chat wheel and trackpad scrolling with adaptive gain.
- [x] 52. Add drag text selection across wrapped Markdown answer lines with a floating Copy, Search, and Ask about this action bar.
- [x] 53. Add constant Ardia browser CPU/RAM/GPU monitoring with a daemon helper, footer status readouts, and notch icon-value rows.
- [x] 54. Replace the bottom-right resize grip with a header maximize/restore window size control while keeping edge-strip resizing.
- [x] 55. Show native horizontal and vertical resize cursors on the left and bottom edge triggers.
- [x] 56. Remove edge-resize flicker by using screen-relative pointer deltas and atomic width plus right-anchored X updates in the borderless shim.
- [x] 57. Stop remaining resize bounce by freezing drag pointer coordinates to the press-time window origin in the borderless shim.
- [x] 58. Remove right-edge docking: restore persisted free window origin, header dragging, and maximize that restores the saved origin.
- [x] 59. Use native window-manager minimize, resize from all four edges and corners with diagonal cursors, and anchor the opposite edge atomically in the borderless shim during drags.
- [x] 60. Add a separate header notch button that toggles the custom side notch mode while keeping normal taskbar minimize on the minimize button.
- [x] 61. Replace the notch morph time tween with closed-form `motion.MORPH` springs that preserve velocity across reversals and settle smoothly.
- [x] 62. Increase notch spring duration by 50 percent and raise bounce on enter and exit.
- [x] 63. Reduce spring duration by 25 percent and animate maximize and restore with the same closed-form springs.
- [x] 64. Make notch-to-window restore springier with overshoot and remove geometry flicker by committing `ACFRAME` window moves with shape masks and merging slide animation size/origin configures with `ACSPRING`.

## P8: Two-tool contract and proactive insights

- [x] 65. Replace the public tool surface with `observe` (read-only) and `apply` (ordered write plan), keeping legacy `--call` names as internal compatibility aliases.
- [x] 66. Combine workspace and page observation with page modes (`off`, `summary`, `blocks`, `media`), stable evidence anchors, exact-text search with context, bounds/truncation signals, and `observation_id`.
- [x] 67. Cover tabs, groups, windows, splits, bookmarks/folders, page actions, and media in the `apply` operation enum with strict schemas, preflight validation, per-op receipts, `$op.field` references, and `dry_run`.
- [x] 68. Add evidence-anchored `page.highlight` and `page.reveal` using observed refs, selectors, text quotes, frames, and snapshot generations.
- [x] 69. Update the model prompt to the one-read/one-write loop with typed reasons for extra calls.
- [x] 70. Add the proactive YouTube watcher and compact insight popup/card with configurable key points or comment summaries, dismissed per video.
- [x] 71. Add the standalone `tool_contract_check.py` contract check and reference fixture for built `--tools` output.
- [x] 72. Add strict per-op field rules and authoritative-receipt prompting, `strata` provider labeling, a restricted `companion-local` OpenCode agent, and a focused local prompt for MiniCPM tool calls.

## Already in place

- [x] Restrained dark visual system and DESIGN.md
- [x] Arabic and English with RTL and Arabic shaping
- [x] Floating window, edge notch, resize, drag, pin
- [x] Compact on-demand tabs drawer
- [x] Streaming text and separate foldable thinking blocks
- [x] Per-model thinking levels and persistence
- [x] Attachment path validation and limits
- [x] Icon controls with accessible labels
