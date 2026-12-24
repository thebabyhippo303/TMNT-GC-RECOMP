# Provenance

## Game input (not in this repository)

- Teenage Mutant Ninja Turtles (2003), GameCube `GTFEA4`, SHA-256 of `main.dol`: `4ee8c5edd8b542e2f5b58730f90f1eb5d9dd07ada43a7201db1db80d59850207`

`build.py` checks the game ID and `main.dol` before it uses a disc.

## Finished programs, version 0.1.1

| System | File | SHA-256 |
| :--- | :--- | :--- |
| Linux x86-64 | `teenage-mutant-ninja-turtles-gtfea4-linux-x86_64.run` | `dd077955b30361443d19200f68e49f95f70862625ae791cf182eedbca561d3f2` |
| Windows x64 | `teenage-mutant-ninja-turtles-gtfea4-windows-x86_64.exe` | `cbb2f10b35e8649cbd6fcffbf67423fdbfbd9c405a2036be57c26895ab0a9fd6` |
| Android arm64 | `teenage-mutant-ninja-turtles-gtfea4-android-arm64.apk` | `085430f1a0dd3f2c9b45a4e6332d7441cadb0a772f4ae5657233bd2b2e3a7078` |

These record how the programs were made. They don't say how far the game has been played.

## Open-source software in the build

Each upstream project is fetched directly from its public repository at build time (exact commits in `versions.json`):

| Project | Revision | License |
| :--- | :--- | :--- |
| [Kami-No-Shinden](https://github.com/thebabyhippo303/Kami-No-Shinden) | `main @ 5edcd97` | GPL-3.0-only |
| [Eye of Providence](https://github.com/thebabyhippo303/eye-of-providence) | `v0.1.21` | GPL-3.0-only |
| [Nimbus Lifter](https://github.com/thebabyhippo303/Nimbus-Lifter) | `main @ 3afce85` | GPL-3.0-only |
| [SDL3](https://github.com/libsdl-org/SDL) | `3.4.10` | Zlib |

Third-party libraries included in the disc-import helper are listed in [`REUSE.toml`](REUSE.toml) with full texts under [`LICENSES/`](LICENSES/).

## Post-lift native kernels

All hand-written native C kernels, headers, and patch scripts under [`lift/optimizations/`](lift/optimizations/) are clean-room original code licensed under **GPL-3.0-only** (`SPDX-License-Identifier: GPL-3.0-only`). No lifted game code or copyrighted assets are stored in this repository.
