<div align="center">

<img src="launcher/icon.png" alt="Teenage Mutant Ninja Turtles (2003) emblem" width="128">

# Teenage Mutant Ninja Turtles (2003)

**Native static recompilation of *Teenage Mutant Ninja Turtles* (2003, GameCube, USA · `GTFEA4`) for Linux x86-64, Windows x64, and Android arm64**

150-200+ FPS Intel arc integrated graphics. 90 on RP5

[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE)
[![Release: v0.1.3](https://img.shields.io/badge/Release-v0.1.3%20(Linux%20%2B%20Windows%20%2B%20Android)-brightgreen)](https://github.com/thebabyhippo303/TMNT-GC-RECOMP/releases/tag/v0.1.3)
[![Platform](https://img.shields.io/badge/platform-Linux%20x86--64%20%7C%20Windows%20x64%20%7C%20Android%20arm64-2f81f7.svg)](#quick-start)
[![Host: Kami-No-Shinden](https://img.shields.io/badge/host-Kami--No--Shinden%206d4b543-8957e5.svg)](https://github.com/thebabyhippo303/Kami-No-Shinden)
[![Lifter: Nimbus Lifter](https://img.shields.io/badge/lifter-Nimbus%20Lifter%2066c75eb-d29922.svg)](https://github.com/thebabyhippo303/Nimbus-Lifter)
[![Renderer: Eye of Providence](https://img.shields.io/badge/renderer-Eye%20of%20Providence%20v0.1.26-0e8a16.svg)](https://github.com/thebabyhippo303/eye-of-providence)
[![Visit nimbusrecomp.org](https://img.shields.io/badge/web-nimbusrecomp.org-ff69b4.svg)](https://nimbusrecomp.org)

</div>

---

> **Playability Status:** Mostly playable according to DecompBuddy standards. A finished playthrough has not been completed yet.

> **Android Touch Controls:** On-screen touch controls are available in every game on Android, and always have been.

---

## Standalone Single-File Releases

This standalone release was built as a streamlined single-file port packaging system for **Linux x86-64 (`.run`)**, **Windows x64 (`.exe`)**, and **Android arm64 (`.apk`)**.

- **More efficient & lightweight:** each game ships as one self-contained standalone launcher instead of a full multi-console hub, with direct intake for `.iso`, `.gcm`, `.nkit.iso`, `.rvz`, `.wia`, `.ciso`, `.gcz`, `.zip`, `.7z`, and `.rar` discs.
- **Pre-built Aurora shader warmup:** ships with a verified initial Aurora shader pipeline table (`initial_pipeline_cache.db`, **55 pipelines**) precompiled at startup so shaders warm up before gameplay begins, while any unseen shaders still compile seamlessly on demand.
- **Same-day upgrades across every port:** because every title shares the same open packaging pipeline, once shader tooling or any new host, renderer, or launcher feature is integrated, **all ports can be updated together quickly** so every game receives the update together.

**Related standalone GameCube ports:**
[Beyblade VForce: Super Tournament Battle](https://github.com/thebabyhippo303/BeyBlade-VForce-GameCube-Recomp) (`GBTE70`) · [Darkened Skye](https://github.com/thebabyhippo303/Darkened-Sky-Recomp) (`GDQE7L`) · [Finding Nemo](https://github.com/thebabyhippo303/Finding-Nemo-Recomp) (`GNEE78`) · [Disney-Pixar Cars](https://github.com/thebabyhippo303/Cars-Recomp-GC-Bringup) (`GKJE78`) · [Hello Kitty Roller Rescue](https://github.com/thebabyhippo303/Hello-Kitty-Roller-Rescue-GC-Recomp) (`GH6EAF`) · [TMNT 3: Mutant Nightmare](https://github.com/thebabyhippo303/TMNT3-GC-RECOMP) (`G3QEA4`) · [Samurai Jack: The Shadow of Aku](https://github.com/thebabyhippo303/Samurai-Jack-The-Shadow-of-Aku-GC-Recomp) (`GJCE8P`) · [BIONICLE Heroes](https://github.com/thebabyhippo303/Bionicle-heros-recomp) (`GVHE4F`) · [Power Rangers: Dino Thunder](https://github.com/thebabyhippo303/Power-Rangers-Dino-Thunder-Recomp) (`GRUE78`) · [BIONICLE](https://github.com/thebabyhippo303/Bionicle-GC-Recomp) (`GVOE69`) · [Teenage Mutant Ninja Turtles (2003)](https://github.com/thebabyhippo303/TMNT-GC-RECOMP) (`GTFEA4`) · [Battalion Wars](https://github.com/thebabyhippo303/Batallion-Wars-recomp) (`G8WE01`) · [Army Men: RTS](https://github.com/thebabyhippo303/Army-Men-RTS-Recomp-) (`GARE5H`) · [Godzilla: Destroy All Monsters Melee](https://github.com/thebabyhippo303/Godzilla-KOAM-GC-Recomp) (`GZDE70`) · [Harvest Moon: A Wonderful Life](https://github.com/thebabyhippo303/Harvest-Moon-AWL-GC-RECOMP) (`GYWEE9`) · [TMNT 2: Battle Nexus](https://github.com/thebabyhippo303/TMNT2-GC-RECOMP) (`GNIEA4`) · [Dragon Ball Z: Sagas, Budokai & Budokai 2](https://github.com/thebabyhippo303/SAGAS-BK-BK2-RECOMP-Rebuilt-on-the-new-Dev-Stack-to-feed-the-other-ports-made-with-it-) (`GZEE70`/`GD7E70`/`GZ3E70`) · **[TNRP GameCube Vault](https://github.com/thebabyhippo303/TNRP-GameCube-Vault)** (all 19 games in one package)

---

A native static-recompilation port of **Teenage Mutant Ninja Turtles** (2003, GameCube, USA, `GTFEA4`) built with the TNRP method and part of **[nimbusrecomp.org](https://nimbusrecomp.org)**: the game's PowerPC code is translated ahead of time to C (**[Nimbus Lifter](https://github.com/thebabyhippo303/Nimbus-Lifter)**), paired with clean-room GPL-3.0 post-lift native kernels, and compiled natively for your system. A clean GPL-3.0 host (**[Kami-No-Shinden](https://github.com/thebabyhippo303/Kami-No-Shinden)**) supplies guest RAM, Flipper device registers, timing and interrupts, controllers, memory card, disc I/O, and audio mixing, while **[Eye of Providence](https://github.com/thebabyhippo303/eye-of-providence) (EoP)** renders graphics directly over Vulkan. There is no emulator and no interpreter anywhere in this project, and no fallback path.

> **No game code or assets are in this repository or in any release.** You must supply your own legally dumped disc of the USA release (`GTFEA4`). The launcher checks the game ID and `main.dol` SHA-256 (`4ee8c5ed…0207`) before launching.

[Quick Start](#quick-start) · [What's in v0.1.3](#whats-in-v013) · [Post-Lift Kernel Optimizations](#post-lift-kernel-optimizations) · [Controls & Hotkeys](#controls--hotkeys) · [Building from Source](#building-from-source) · [License & Provenance](#license--provenance)

---

## Quick Start

### Prebuilt Launchers ([`v0.1.3` on Releases](https://github.com/thebabyhippo303/TMNT-GC-RECOMP/releases/tag/v0.1.3))

Download the standalone launcher for your platform, open it, pick your legally dumped USA `GTFEA4` disc, and press **Play** — no coding or build toolchain required.

| Platform | Download (`v0.1.3`) | Size | How to run |
| :--- | :--- | ---: | :--- |
| **Linux x86-64** | [`teenage-mutant-ninja-turtles-gtfea4-linux-x86_64.run`](https://github.com/thebabyhippo303/TMNT-GC-RECOMP/releases/download/v0.1.3/teenage-mutant-ninja-turtles-gtfea4-linux-x86_64.run) | 116.3 MiB | `chmod +x teenage-mutant-ninja-turtles-gtfea4-linux-x86_64.run && ./teenage-mutant-ninja-turtles-gtfea4-linux-x86_64.run` |
| **Windows x64** | [`teenage-mutant-ninja-turtles-gtfea4-windows-x86_64.exe`](https://github.com/thebabyhippo303/TMNT-GC-RECOMP/releases/download/v0.1.3/teenage-mutant-ninja-turtles-gtfea4-windows-x86_64.exe) | 66.7 MiB | Double-click to launch |
| **Android arm64** | [`teenage-mutant-ninja-turtles-gtfea4-android-arm64.apk`](https://github.com/thebabyhippo303/TMNT-GC-RECOMP/releases/download/v0.1.3/teenage-mutant-ninja-turtles-gtfea4-android-arm64.apk) | 102.7 MiB | Install APK, choose your disc, and tap **Play** |
| **Checksums** | [`SHA256SUMS`](https://github.com/thebabyhippo303/TMNT-GC-RECOMP/releases/download/v0.1.3/SHA256SUMS) | — | Verify download integrity |

**Supported disc formats:** `.iso`, `.gcm`, `.nkit.iso`, `.rvz`, `.wia`, `.ciso`, `.gcz`, `.zip`, `.7z`, and `.rar` (including multi-part `.rar` archives on desktop).

---

## Real-Time AI (A.P.I.S)

Eye of Providence `v0.1.26` integrates **[A.P.I.S — Asynchronous Pyramid Inference Shaders](https://github.com/thebabyhippo303/A.P.I.S-Asynchronous-Pyramid-Inference-Shaders)** for zero-stall real-time 4× texture upscaling directly on the GPU:

- **APIS Scout V2.1 (4×):** lightweight embedded real-time upscaler (~380K folded FP16 parameters) tailored for handhelds, iGPUs, and everyday GPUs.
- **APIS Worker V2 (4×):** higher-quality embedded real-time upscaler (~4.09M folded FP16 parameters) tailored for discrete GPUs.
- **Async off-thread compute & HD-pack lock:** runs on a dedicated worker thread and secondary GPU device so gameplay holds target frame rate without stalls. Press **`F9`** (or open **`F1` → AI**) to cycle **Off → Scout V2.1 → Worker V2 → Off**. When an HD texture pack is loaded, live AI locks off automatically (`Off (HD pack loaded)`).
- **Alpha & format accuracy:** preserves specular/matte alpha masks, dual-IA8 alpha pairing, tiled Wrap/Mirror borders, and skips streaming FMV frames cleanly. See the [A.P.I.S repository](https://github.com/thebabyhippo303/A.P.I.S-Asynchronous-Pyramid-Inference-Shaders) for architecture details, visual comparisons, the technical write-up, and Pack Forge releases.

## What's in `v0.1.3`

- **Three platforms out of the box:** standalone packages for **Linux x86-64**, **Windows x64**, and **Android arm64**.
- **Rumble:** game vibration on controllers and Android handhelds at 33% strength by default; `F1` → Controls → Rumble switches it off or changes the strength.
- **Measured performance:** **135 FPS mean (69 FPS 1% low, 0 slow seconds)** in 3D gameplay and **253–427 FPS** in menus on integrated Intel Arc graphics.
- **Vulkan rendering (1×–6×):** Powered by [Eye of Providence `v0.1.26`](https://github.com/thebabyhippo303/eye-of-providence) with configurable internal resolution scaling, VSync, fullscreen, performance overlay (`F3`), and in-game menu (`F1`).
- **Hand-written native kernels:** Clean-room GPL-3.0 fast paths for the CRI Sofdec movie decoder (~21× faster YCbCr → RGBA8 tile conversion), reset/DVD poll loop, OS helpers, byte-copy loops, indirect dispatch, 26 `_savegpr`/`_restgpr` helpers, and `NIMBUS_OWN_DRAWS` + scope-exit draw lifting for the game's direct shadow draw headers. *(Note: the 7 Round 2 paired-single vector kernels — 3-bone skinning, matrix point transforms, shadow outlines, and movie IDCT/block writers — fell back to lifted code in the `v0.1.0`/`v0.1.2` release builds due to an MXCSR flush-mode check; that check is fixed on `main` in `lift/optimizations/` for source builds and future releases.)*
- **Memory card timing fix (`Kami-No-Shinden 6d4b543`):** EXI memory card DMA transfers take realistic bus duration so saves load and save reliably past the memory card screen.
- **Saves & save states:** Memory card saves and full-state save/load (`F5` / `F7` and `F1` menu).
- **HD texture packs:** Load custom texture packs directly through the launcher.

### Release Stack (`v0.1.3`)

| Component | Source | Revision |
| :--- | :--- | :--- |
| Host | [Kami-No-Shinden](https://github.com/thebabyhippo303/Kami-No-Shinden) | `main @ 6d4b543` |
| Renderer | [Eye of Providence](https://github.com/thebabyhippo303/eye-of-providence) | `v0.1.26` |
| Translator | [Nimbus Lifter](https://github.com/thebabyhippo303/Nimbus-Lifter) | `main @ 66c75eb` |

---

## Post-Lift Kernel Optimizations

This repository includes two rounds of clean-room, GPL-3.0-licensed hand-written C fast-path kernels applied after the stock Nimbus Lifter translation pass (4 added headers and 46 patched files across movie decode, shadow outlines, 3-bone skinning, matrix transforms, 26 register save/restore helpers, OS/copy/poll-loop helpers, indirect dispatch, and `NIMBUS_OWN_DRAWS` shadow draw lifting). In the `v0.1.0`/`v0.1.2` builds, Round 1, the 26 register helpers, and the shadow header fix were active while the 7 Round 2 vector kernels fell back to lifted code under default host MXCSR (`0x1F80`); `main` fixes `tmnt1_ps.h` and its kernels so all 7 vector fast paths execute in real host mode.

Rather than storing any lifted game code in Git, every optimization lives as clean-room GPL-3.0 headers, `.inc` snippets, and an idempotent patch script in [`lift/optimizations/`](lift/optimizations/) that [`build.py`](build.py) applies automatically right after Nimbus Lifter translates your own `GTFEA4` disc. Full before/after timings and equivalence proof details are documented in [`docs/OPTIMIZATIONS.md`](docs/OPTIMIZATIONS.md).

---

## Controls & Hotkeys

GameCube controllers and standard gamepads work out of the box.

| Key | Action |
| :--- | :--- |
| `F1` | Renderer menu (picture, scaling, performance, controls, save states) |
| `F3` | Performance overlay |
| `F5` / `F7` | Save state / load newest state |
| `F11` | Toggle fullscreen |

---

## Building from Source

See [`docs/BUILDING.md`](docs/BUILDING.md) for full build instructions using your own legally dumped `GTFEA4` disc. `build.py` lifts your disc with Nimbus Lifter and automatically runs `lift/optimizations/apply.py` to apply the current post-lift optimizations onto your lifted source tree.

| Path | What it is |
| :--- | :--- |
| `build.py` | Builds from source with your own disc (runs lifter + `lift/optimizations/apply.py`) |
| `lift/` | Translation recipe (`profile.json`, `gx.json`) and GPL-3.0 post-lift kernel optimizations (`lift/optimizations/`) |
| `docs/` | Build instructions (`BUILDING.md`) and post-lift optimization notes (`OPTIMIZATIONS.md`) |
| `launcher/` | Desktop launcher source for Linux and Windows |
| `android/` | Android application source |
| `packaging/`, `tools/` | Single-file packaging scripts |
| `versions.json` | Exact upstream revisions used for `v0.1.3` |

---

## License & Provenance

This repository is licensed under **GPL-3.0-only** ([`LICENSE`](LICENSE)), including all post-lift native kernels under [`lift/optimizations/`](lift/optimizations/). Third-party components and their licenses are listed in [`PROVENANCE.md`](PROVENANCE.md) with full license texts in [`LICENSES/`](LICENSES/).

No game code, assets, or copyrighted materials from *Teenage Mutant Ninja Turtles* (2003) are included. *Teenage Mutant Ninja Turtles* belongs to its respective rights holders, who are not affiliated with this project.
