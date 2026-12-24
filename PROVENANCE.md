# Provenance

## Game input (not in this repository)

- Teenage Mutant Ninja Turtles (2003), GameCube `GTFEA4`, SHA-256 of `main.dol`: `4ee8c5edd8b542e2f5b58730f90f1eb5d9dd07ada43a7201db1db80d59850207`

`build.py` checks the game ID and `main.dol` before it uses a disc.

## Finished programs, version 0.1.0

| System | File | SHA-256 |
| :--- | :--- | :--- |
| Linux x86-64 | `teenage-mutant-ninja-turtles-gtfea4-linux-x86_64.run` | `4fa8c4a355f9b988582c0254a1d1d0397196f695a37271348c7dbf891601756b` |
| Windows x64 | `teenage-mutant-ninja-turtles-gtfea4-windows-x86_64.exe` | `8f473eb0f4e6b13431d89291c6ae9aaecd60ff8060d2bef3693c12e0b92b3c46` |
| Android arm64 | `teenage-mutant-ninja-turtles-gtfea4-android-arm64.apk` | `973c29b874c46f3fd1e5e5f3ac33f5880aeff65cf032c34a05a7cdf28ef1cf4d` |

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
