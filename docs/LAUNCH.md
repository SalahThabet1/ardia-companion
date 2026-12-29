# Launch kit

Notes for sharing Ardia Companion `v0.1.0-alpha.1`. This is an experimental alpha, so frame
posts as a fun build log and demo, not as a finished product.

## Assets

- Hero demo: `docs/assets/demo.png` (1600x900 PNG, live app capture composed on a dark
  editorial background).
- Raw app window: `docs/assets/demo-window.png` (500x860 PNG, unedited live capture).
- Edge notch crop: `docs/assets/notch.png` (actual 48x196 notch capture with transparent corners).
- Suggested alt text for the hero: `Ardia Companion floating Blood desktop chat showing a local
  MiniCPM observe/apply tool loop and the 48x196 edge notch side pill`.

The screenshots use only demo data: one `example.com` tab, one short conversation, and no
personal tab titles or account details.

## 30 to 45 second demo recipe

1. Open Ardia in a clean window or profile with one harmless tab, for example `example.com`.
2. Start Companion and point the model picker at `strata/minicpm5-15b-a2.5b-q4_k_m`.
3. Ask: `Open https://example.com in a new tab and report the new tab id from the apply receipt.`
4. Show the two tool rows: `ardia-companion_observe`, then `ardia-companion_apply`.
5. Let the final receipt land. Stop. Do not re-observe after success.
6. Optional closing beat: hit the header notch button to spring the window into the right-edge
   48x196 live pill, show the tabs + CPU/RAM/GPU readout, then click the pill to restore.
7. Optional settings beat: show the local model picker and footer `OpenCode · Ready` state.

Capture from the running app, crop to the actual window or 16:9 canvas, keep the frame quiet,
and avoid personal tabs, email addresses, tokens, or API keys.

## Screenshot notes used here

- Capture the real live window, not a mockup of the UI.
- Use a clean demo state with realistic but non-private data.
- Keep text crisp: PNG for UI captures, dark theme to match the app, and a 1600x900 canvas for
  GitHub and social previews.
- Put the visual proof near the top of the README with descriptive alt text and a relative
  image path.
- Keep the hero around 400 KB and keep the raw capture and notch crop in the repo for reuse.
- Wait for the notch spring animation to fully settle before cropping; the settled notch is
  48x196, not the narrower mid-animation frame.
- A short GIF or video works well after the still image, but a strong still is the minimum.

## GitHub repository metadata

Description:

> Floating native companion for Ardia, built in Blood. A fun alpha experiment in
> observe/apply browser tools, OpenCode MCP, and local MiniCPM models.

Suggested topics:

`blood`, `blood-language`, `ardia`, `opencode`, `local-ai`, `minicpm`, `strata`, `mcp`,
`desktop-app`, `linux`, `llm`, `experimental`

## Social posts

Keep hashtags focused. X works best with a few relevant tags, LinkedIn with a slightly
broader set.

### X / Twitter

> I built Ardia Companion: a floating browser sidekick for Ardia, written in Blood.
>
> One observe/apply loop, OpenCode MCP, and local MiniCPM on a 4 GB GPU. Alpha is open
> source.
>
> https://github.com/SalahThabet1/ardia-companion
>
> #Blood #LocalAI #OpenSource

### LinkedIn

> I built Ardia Companion, a fun alpha experiment in local browser assistance.
>
> It is a floating native desktop sidekick for the Ardia browser, written in Blood. The
> whole browser tool surface is two calls: observe, then zero or one ordered apply plan.
> OpenCode handles the CLI and MCP bridge, and a local MiniCPM5 model runs through Strata on
> a 4 GB GPU.
>
> This is an early alpha, not a finished product. The source, demo screenshot, and setup
> notes are in the repo: https://github.com/SalahThabet1/ardia-companion
>
> #OpenSource #LocalAI #Blood #Ardia #OpenCode #DesktopApp #BuildInPublic

### Reddit / Hacker News / Showcase posts

Use a plain title and put the demo first. Do not use hashtags on Reddit or Hacker News.

- Title: `Show HN: Ardia Companion, a floating Blood desktop sidekick for Ardia with a local MiniCPM tool loop`
- Title: `Ardia Companion alpha: floating desktop companion for Ardia, built in Blood`

Describe what is experimental: the two-tool `observe`/`apply` contract, Blood desktop app,
OpenCode MCP bridge, and 4 GB local model path. Ask for feedback on invalid local-model tool
calls and browser automation ergonomics.

## Research notes

Used while preparing the screenshot and launch copy:

- GitHub README guidance: visuals immediately after the title, real screenshots or short
  GIFs, clear alt text, relative image paths, and short sections.
- Screenshot guides: capture the real app at a clean viewport, use a realistic non-private
  state, export PNG for crisp text, and provide a wide 1600x900 or 1200x630 social crop.
- SemVer prerelease guidance: use `0.1.0-alpha.1` before `0.2.0` / `1.0.0`, tag with a `v`
  prefix on GitHub (`v0.1.0-alpha.1`), and mark the release as a prerelease.
- Social hashtag guidance: keep tags relevant and few on X, slightly broader on LinkedIn,
  and skip hashtags on Reddit/Hacker News.
