# Ardia Companion Design Direction

Material Design 3 Expressive dark assistant built from the Stitch reference screens in
`stitch_ardia_companion_desktop_ui.zip`. The conversation is the primary surface, with cool
slate tonal containers, bold pill shapes, one blue primary accent, and soft orchid tertiary
for reasoning. Arabic and English share the same component layout and mirror with RTL.

Dial: ENERGY 2 / RHYTHM 1 / MOTION 2

## Identity

- Product: Ardia Companion, a floating native desktop assistant beside the Ardia browser.
- Mood: calm, confident, tactile desktop utility. Closer to a compact Gemini-style assistant
  than to a dashboard.
- Motif: a blue live dot, a centered product title in the top bar, pill controls, and a rounded
  composer with a subtle blue-violet hairline.
- One focal point per screen: the conversation on chat, the tab context on detail.

## Palette

Material 3 dark tonal roles from the Stitch design system:

- Canvas: `#171717` (`surface`).
- Text: `#E5E2E1` (`on-surface`), muted `#B4B2B8`, subtle `#929098`.
- Tonal containers: `#111114` lowest, `#1B1B20` low, `#212128` container, `#2B2B34` high,
  `#353540` highest.
- Outlines: `#3E3E4A`, subtle hairline `#2C2C35`.
- Primary: `#4C8DFF`, on-primary `#001A42`, primary container `#193566`, on-container `#D6E3FF`.
- Secondary: `#B8C7E8`, container `#2D3B56`, on-container `#DCE5FA`.
- Tertiary: `#D7B9FF`, container `#3B2954`, on-container `#EEDBFF`.
- Error: `#FF5451`, on-error `#410004`, error container `#4A1216`, on-error-container `#FFDAD7`.
- Notch: `#0A0A0A` with `#E5E2E1` text.

Blue marks live state, primary actions, selection, and the active send button. Orchid is
reserved for reasoning and the thinking control. Neutral surfaces carry hierarchy.

## Typography

- Plus Jakarta Sans: window title, active tab title, control labels, section labels, buttons,
  compact metadata. Weights 500, 600, 700.
- Inter: conversation prose, composer text, input values, descriptions. Weight 400 and 500.
- Source Code Pro: code blocks, inline code, URLs, shortcuts, and monospace values.
- Noto Sans Arabic: Arabic UI and Arabic content. Arabic text always selects Noto regardless
  of the UI language.
- Minimum text size is 12px. Sentence case everywhere. No uppercase eyebrows.

## Shapes And Spacing

- Radii: 12px for list rows, cards, inputs, and menu items; 18px for popovers, modals,
  user-turn washes, suggestion cards, and inline media; 26px for the composer and modal
  shells; full pill for buttons, chips, tab bar, segmented tracks, and the send button.
- Spacing scale: 4, 8, 12, 16, 24.
- Layout: 48px top bar, 36px active tab bar with 16px side margins, flexible conversation,
  pill control row, rounded composer, 36px footer.
- Window defaults to 450x700 and resizes from 400x560 to 1200x1600.

## Component Reasons

- Top bar: circular 32px window controls (close, minimize, maximize/restore, pin), centered
  product title "Ardia Companion", and circular new-chat and menu actions. Maximize expands to
  the work area; restore returns to the previous size. Pin uses a filled blue tonal circle when
  active. No macOS traffic-light dots.
- Active tab bar: a full-width tonal pill under the header with a blue live dot, active tab
  title, tab count badge, and chevron. It opens the compact tabs overlay and keeps the tab
  title readable after the top bar became a fixed product title.
- Tabs overlay: anchored under the active tab bar, 12px side margins, tonal panel with
  search/filter pill, refresh, copy URL, open URL, and rows with favicon, tab title, URL,
  active/pinned states, and a dedicated Tab detail action. No centered modal.
- Start screen: greeting hero with heading and contextual subtitle, with no leading icon. Three
  bottom-anchored suggestion cards carry the summary, grouping, and comparison actions. The
  blue wash is applied at app level behind the whole window, header through footer.
- Controls: three 34px pills in one row: tab context, model, and thinking level. 15px icons,
  sentence-case labels, muted text, and chevron-down affordance.
- Composer: one 26px-radius surface with a subtle blue-tinted hairline and soft elevation.
  Attachment chips sit inside the top of the surface in secondary-container pills. Input text
  is Inter 14px on a 22px line, one to five lines. A 36px circular attach button sits at the
  start of the bottom action row; a primary blue 36px circular send button with an up arrow
  sits at the end. While streaming, send becomes a neutral stop button.
- Footer and status bar: footer holds fold/back control and 8px readiness dot with backend
  status. A 26px lowest-container status bar below it runs along the bottom edge with compact
  live CPU/RAM/GPU readouts for the Ardia browser. Metrics use quiet 12px labels with semibold
  values and `--` when stale or offline. Window sizing moved from the bottom-right grip to the
  header maximize/restore control; edge strips remain for free resizing and show native
  horizontal resize arrows on the left edge and vertical resize arrows on the bottom edge.
- Conversation turns: user turns sit in a low-container wash with 18px radius, a small "You"
  label, and a right-aligned time. Assistant turns sit directly on the canvas with no bubble.
- Thinking: a full orchid-container pill with sparkle glyph and chevron. Expanded reasoning
  text sits under the pill on the canvas in body-sm muted type.
- Tool steps: flat, full-width low-container rows with 12px radius, a blue check-circle for
  completed work, spinner while running, error glyph on failure, tool name plus the first
  line of the captured summary, and state text. Expanding a row reveals a lowest-container
  detail block in Source Code Pro with the summary, input JSON, output, and error sections when
  present. Rows with no payload yet show an explicit waiting message instead of blank space.
- Markdown: body 14px on a 22px line. Headings step down from 22px. Links use light blue with
  underline. Inline code sits in a rounded container chip. Code blocks use a 18px container
  with Source Code Pro 13px, language label, and a quiet copy button. Tables sit in a rounded
  low-container with tonal header text and hairline row rules. Quotes use a blue left rule
  and muted text. Lists use muted markers and drawn task checkboxes.
- Inline images: 18px rounded card with a hairline outline, image area, a footer with alt
  text and Copy URL, and a fade-in once loaded. Loading and failure states use the same
  container radius; failure offers Retry and Open for remote sources.
- Answer actions: compact text pills for Copy, Retry, and Edit with 15px icons, muted labels,
  and tonal hover. Sources are clickable tonal pills with a favicon or dot.
- Hamburger menu: top-right anchored popover below the header, 240px wide, tonal container,
  hairline outline, 18px radius, and 36px rows with quiet shortcut hints. Clear chat is the
  only error-tone row and sits after the final divider.
- Model picker: anchored sheet above the composer. A pill search field and circular reload
  button form the top row. Providers are section labels; rows show short model names,
  secondary metadata only when useful, a Loaded marker, and a primary-container selected
  state with a blue check. Result count stays in a quiet footer. Height follows visible rows
  up to the available space.
- Context and thinking popovers: compact anchored menus with 36px rows. Context rows carry
  icons for active tab, all tabs, or no context. Selected rows use primary-container fill
  and a blue check.
- Settings: single 26px modal surface with 18px title and circular close action. Tabs sit in
  a full-pill segmented track; active tab uses primary container. General rows sit on low
  containers; Connections and Quality check reuse tonal rows with state-colored icons.
- Tab detail: dedicated view with back arrow, centered blue-dot title, and open-in-Ardia
  action. It shows the active tab pill, tab title, monospace URL, three pill actions (Attach
  to chat, Copy URL, Focus tab), a 2x2 tonal metadata grid, extracted Markdown card with
  Copy, and recent tool activity rows. Footer matches the chat shell.
- Window controls: all four edges and four corners resize the free floating window from that
  side while the opposite edge stays fixed. Edges show horizontal or vertical resize cursors;
  corners show diagonal resize cursors. Minimize sends the standard window-manager iconify
  request and restores through the taskbar/dock. A separate notch button toggles the 48x196
  side capsule flush to the right screen edge; clicking it restores the full window.
- Motion: popovers and modals fade and rise 6 to 8px with Blood SETTLE; close fades out. Rows
  and buttons use SNAP curves. Chat wheel scrolling uses a speed gain of 3.6x for
  discrete wheel detents and 2.4x for precise trackpad input so long answers move quickly
  without changing motion curves. Dragging Markdown answer text selects at character boundaries
  across wrapped lines with a blue tonal highlight, then floats a tonal pill with Copy, Search,
  and Ask about this near the selection top. Interactive controls use tactile tonal state changes.
  No bounce-heavy choreography, infinite decorative animation, or list stagger. Reduced motion
  stays instant.
- Inline images load asynchronously with Pillow in a detached helper, capped at 12 MiB,
  24 megapixels, and 720px output. Raw bytes stay out of conversation JSON.
- YouTube insight popup: a compact tonal card anchored near the top of the content area with
  the video title, language-aware key points or comment summary, and quiet Ask follow-up,
  Open tab, and Dismiss actions. It never covers the composer or replaces the conversation,
  and Dismiss hides it for the current video.

## Tool Architecture

The companion exposes two MCP and CLI tools over the same schema definitions printed by
`--tools`:

- `observe` is read-only and returns one bounded snapshot of workspace state (windows,
  profiles, tabs, groups, bookmarks and folders, splits, media) plus the selected page mode:
  `off`, `summary`, `blocks`, or `media`. Blocks carry stable evidence anchors (ref,
  selector, text quote, frame, bbox, snapshot generation), exact text search returns matching
  blocks with context, and output declares `truncated`/`coverage` signals with an
  `observation_id`.
- `apply` takes an ordered write plan validated statically before execution. Operations cover
  tabs, groups, windows, splits, bookmarks, page actions, and media. Each operation returns a
  receipt; later operations can use `$op.field` references. A plan may carry `dry_run`,
  `plan_id`, `observation_id`, and `because`. Execution stops on the first failure with no
  rollback and no blind retry after an unknown outcome.

The default agent loop is one `observe` call, reasoning, then zero or one `apply` call. Extra
calls need a typed reason such as `expand_truncated`, `disambiguate`, `refresh_stale`,
`reconcile_outcome`, or `approval_granted`. Page writes reuse anchors from the observation:
`page.highlight` and `page.reveal` target an observed block rather than a guessed selector.
The prompt and `apply` description carry strict per-op field rules (`tab.move` uses `group`,
`tab.pin` uses `as`, `group.pin` takes `group` only, `media.seek` takes `seconds` and
`relative`) so models do not invent fields. A successful receipt is authoritative: report it
and stop instead of re-observing, and repair a validation error in at most one follow-up
`apply` call. Local Strata models use a restricted OpenCode agent that exposes only the two
companion tools, with `codemode: false` on the MCP server so the tools arrive as direct
functions. Their focused local prompt keeps the same loop and field rules, tells the model
to use compact `observe` calls such as `page=off, include=["tabs"]`, and omits the long
embedded skill and duplicate tool JSON.

The proactive YouTube watcher detects newly opened YouTube video tabs, runs one background
`observe` media read, and opens the insight popup with key points or a comment summary. It is
enabled by default with Settings controls for on/off and key points, comments, or both. Card
actions focus the composer for follow-up, activate the source tab, or dismiss the card.

## Window Morph Process

### Research findings

Sources:
- [Improving Xwayland window resizing](https://blog.vladzahorodnii.com/2024/10/28/improving-xwayland-window-resizing/)
- [GLFW X11 frame synchronization](https://github.com/glfw/glfw/issues/2937)
- [Barebones X11 smooth resizing](https://gist.github.com/andrew-harter/8725e5959979f0db66db4479cfe80e0c)
- [Smooth window compositor notes](https://raw.githubusercontent.com/fursonek/smooth/main/docs/DESIGN.md)

Native window geometry and window pixels are updated asynchronously. On X11 the server
resizes immediately while the client still paints the next frame; under XWayland the
compositor can update position or bounds before the new graphics buffer arrives. That produces
the stretched, cropped, blank, or old-content flash seen during the first resize animation.
The usual fixes are frame synchronization (`_NET_WM_SYNC_REQUEST` plus an XSync counter ack
after repaint), keeping geometry out of the per-frame loop, or moving motion into a compositor
layer. The common rules are: fixed-size rendering surfaces, elapsed-time animation rather than
tick-count animation, and changing visible geometry only in step with the content that matches
it.

### Blood implementation

- `ardia-companion` exports `ARDIA_COMPANION_SHAPED_WINDOW=1` when the X11 borderless shim is
  loaded. The shaped flag identifies the X11 shim path; minimize uses the window manager's
  standard `WM_CHANGE_STATE` iconic request sent through a private `ACMIN` title command.
- The window is free-floating: its position is persisted as `ox`/`oy` in the config, dragging
  the header title area moves it, and all four edges and four corners resize it. Each edge
  anchors the opposite side; maximize fills the work area centered and restores the saved size
  and origin. Position is clamped to the visible work area so the header stays reachable.
- Pointer cursors on the shim path travel through a private `ACCURSOR` title command so the
  shim can select horizontal, vertical, and diagonal X11 cursor glyphs beyond Blood's built-in
  cursor enum.
- Manual edge/corner resizing and header dragging in shaped X11 mode freeze pointer event
  coordinates to the window origin at button press inside the borderless shim, so moving the
  window during a drag cannot feed window motion or queued old-geometry events back into the
  delta. The non-shim fallback calculates screen-relative deltas from the current origin. The
  shim also combines width or height changes with the anchored X/Y position in the same XCB
  configure request during edge drags, avoiding a one-frame bounce from separate resize and move
  requests.
- The X11 shape-mask notch morph is an explicit notch mode toggled from its own header button
  on the shim path and as the minimize fallback without the shim; the main minimize button
  iconifies through the window manager like a normal window.
- Notch morph progress uses closed-form springs (enter 0.3375s bounce 0.32, restore 0.30375s
  bounce 0.45). Reversals preserve current position and velocity, settle time comes from
  `motion.settle_after`, restore overshoot slides past the free origin and springs back, and
  shape geometry allows the overshoot before landing smoothly on the full window or
  screen-edge notch. Maximize and restore use the same closed-form springs (bounce 0.32 enter,
  0.16 exit) to animate window size and origin, clamped to the work area while preserving the
  springy settle.
- Window motion and shape updates travel through `ACFRAME x y sx sy sw sh radius`, so the
  borderless shim moves the window and sets both X11 shape masks in one flush instead of
  separate move and shape commits. `ACSPRING` holds width/height configures during maximize or
  restore and merges them into the following origin configure, removing intermediate geometry
  frames. Rendering itself stays on the GPU through wgpu Vulkan; the flicker was X11
  geometry/shape commit timing rather than CPU rasterization.

## Anti-Slop Decisions

- Gradients appear in the app-level blue wash behind the whole window and the composer border
  tint, directly from the Stitch reference. No gradient text, neon glow, or mesh backgrounds.
- The sparkle glyph is reserved for the thinking pill. The start screen has no decorative badge.
- Native white focus outlines are disabled because they clip against popover edges. Tonal
  selection fills, carets, and hover states carry focus feedback while focus targets and
  keyboard operation stay intact.
- No uppercase mono eyebrows, capsule badges without state, nested bordered cards, or
  decorative status dots. Dots always represent live state or selection.
- No em dash in UI copy or documentation.
