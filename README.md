# Ardia Companion

**Alpha v0.1.0-alpha.1** · A floating native desktop sidekick for the Ardia browser, built in Blood.

[![Status: alpha](https://img.shields.io/badge/status-alpha-orange)](CHANGELOG.md)
[![Built with Blood](https://img.shields.io/badge/built%20with-Blood-4C8DFF)](https://github.com/anomalyco/blood)
[![Runs with Ardia](https://img.shields.io/badge/runs%20with-Ardia-B8C7E8)](https://github.com/ardia-browser/ardia)
[![Local model: MiniCPM](https://img.shields.io/badge/local%20model-MiniCPM%20%2B%20Strata-D7B9FF)](https://github.com/OpenBMB/MiniCPM)
[![License: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE)

![Ardia Companion demo: a floating Blood desktop chat showing a local MiniCPM observe/apply loop and the 48x196 edge notch side pill](docs/assets/demo.png)

Ardia Companion is a fun open alpha experiment. It puts a small native desktop chat next to
Ardia and lets a model actually drive the browser, not just talk about it.

Under the hood it is a test bed for four things at once: **Blood**, **Ardia**, the **OpenCode
CLI**, and **local models**. The local path runs MiniCPM5 15B-A2.5B through Strata on a 4 GB
GPU.

## What it does

- **Sees your tabs.** Watches Ardia's open tabs, shows the active tab, and lets you search and
  switch tabs from a compact overlay.
- **Chats with context.** Streams answers from OpenCode with Markdown, code blocks, inline
  images, screenshots, thinking rows, retries, and editable messages.
- **Actually uses the browser.** The model gets exactly two tools: `observe` to read state,
  then `apply` to run one ordered plan.
- **Runs local.** Ships a focused prompt and restricted OpenCode agent for local MiniCPM, so
  only the two companion tools reach the model.
- **Looks like an app, not a demo page.** Borderless Linux window, custom motion, edge resizing,
  minimize to notch, always-on-top pin, Arabic RTL, and a global summon hotkey.

## Features

- **Floating desktop window + edge notch:** free-floating native Blood UI with borderless X11
  shim, edge and corner resizing, maximize, minimize, and a spring-loaded 48x196 side notch
  that docks the whole app to a live tabs + CPU/RAM/GPU pill. Restore with a click or `Ctrl+Alt+Space`.
- **Two-tool browser API:** `observe` returns bounded workspace and page state with evidence
  anchors. `apply` takes validated typed operations for tabs, groups, windows, splits,
  bookmarks, page actions, and media, with per-op receipts and `$0.field` references.
- **One read, one write:** default loop is `observe` once, reason, then zero or one `apply`.
  Extra calls need a typed reason. A successful receipt is final; do not re-observe to verify.
- **Local model path:** Strata provider, MiniCPM5 15B-A2.5B on 4 GB VRAM, focused local prompt,
  strict field rules, and a `companion-local` agent with only the two tools.
- **Chat that keeps up:** streaming answers, Markdown and tables, inline images, tool step rows,
  source chips, recent chats, drafts, undoable clear, and session reuse.
- **Proactive bits:** YouTube insight watcher, live Ardia CPU/RAM/GPU footer, and a tabs
  detail view with extracted Markdown.
- **Real tests:** 88 Blood tests, a built-tool contract check, and a live Browser/MCP smoke path.

## Try it

Requirements: Linux desktop with X11 or Wayland, [Ardia](https://github.com/ardia-browser/ardia),
[OpenCode](https://opencode.ai), and the [Blood](https://github.com/anomalyco/blood) toolchain.

```sh
git clone https://github.com/SalahThabet1/ardia-companion.git
cd ardia-companion
cc -shared -fPIC -O2 -pthread -o libborderless.so borderless.c -ldl -lxcb -lxcb-shape -lm
blood test
blood build companion.main -o ardia-companion-bin
./ardia-companion
```

Set `"codemode": false` on the `ardia-companion --mcp` server in OpenCode so models receive
`ardia-companion_observe` and `ardia-companion_apply` directly. Full OpenCode, MCP, local Strata,
and environment setup lives in [docs/SETUP.md](docs/SETUP.md).

## Why this exists

This is not a polished commercial browser agent. It is a deliberately small playground for
testing a new language, a browser automation surface, an agent CLI, and a local model together
on ordinary Linux hardware. The whole browser tool surface is two calls, the loop is one read
and at most one write, and the local path is tuned for a 4 GB GPU.

> **Alpha:** interfaces, configuration, and the tool contract can change between alpha tags.
> See [CHANGELOG.md](CHANGELOG.md) for the first release and known limits.

## Docs

- [Features and UI](docs/FEATURES.md): every window control, chat feature, and design rule.
- [Setup and reference](docs/SETUP.md): build, CLI, MCP, OpenCode, Strata, env vars, files.
- [Launch kit](docs/LAUNCH.md): demo recipe, screenshot notes, post copy, hashtags.
- [Design](DESIGN.md): visual system and motion decisions.
- [Tooling plan](TOOLING_PLAN.md): `observe` and `apply` contract.
- [Task list](TASKS.md) and [changelog](CHANGELOG.md).
- [Raw app capture](docs/assets/demo-window.png), [edge notch crop](docs/assets/notch.png), and [hero demo](docs/assets/demo.png).

## Credits

Built with [Blood](https://github.com/anomalyco/blood),
[BloodHeroUI](https://github.com/Porabuild/PoraUI), [Ardia](https://github.com/ardia-browser/ardia),
[OpenCode](https://opencode.ai), [MiniCPM](https://github.com/OpenBMB/MiniCPM), and Strata.
MIT licensed. Go break it and tell me what the local model did wrong.
