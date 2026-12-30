# Provenance

## Game input (not in this repository)

- Teenage Mutant Ninja Turtles, GameCube `GTFEA4`, SHA-256 of `main.dol`: `4ee8c5edd8b542e2f5b58730f90f1eb5d9dd07ada43a7201db1db80d59850207`

`build.py` checks the game ID and `main.dol` before it uses a disc.

## Finished programs, version 0.1.2

| System | File | SHA-256 |
| :--- | :--- | :--- |
| Linux x86-64 | `teenage-mutant-ninja-turtles-gtfea4-linux-x86_64.run` | `a7d0f098887ed9bf36031c41cd5789e859f42cbef7773f80c35d50dd1c785a05` |
| Windows x64 | `teenage-mutant-ninja-turtles-gtfea4-windows-x86_64.exe` | `d7326b918e79cff530fc0725df29fc05db780e14a19c868397a49c6605d8d35e` |
| Android arm64 | `teenage-mutant-ninja-turtles-gtfea4-android-arm64.apk` | `03c07917a45a0fb47d617eaacad66c227409f697edbec0608a7024089c6a1d88` |

These record how the programs were made. They don't say how far the game has been played.

## Parts fetched when building

| Part | Source | Revision |
| :--- | :--- | :--- |
| Host | https://github.com/thebabyhippo303/Kami-No-Shinden | `5edcd97a8040bb4d02544514998df20b15785244` |
| Renderer | https://github.com/thebabyhippo303/eye-of-providence | `v0.1.24` |
| Lifter | https://github.com/thebabyhippo303/Nimbus-Lifter | `66c75eb4c045be1be1324e05ce33ac24fa9ce8c0` |
| SDL 3.4.10 | https://github.com/libsdl-org/SDL | `12b34280415ec8418c864408b93d008a20a6530687ee613d60bfbd20411f2785` (archive SHA-256) |

## Third-party files in this repository

| File | What it is | License |
| :--- | :--- | :--- |
| `launcher/src/stb_truetype.h` | Font drawing, by Sean Barrett | MIT or Unlicense |
| `launcher/src/tnrp_fonts.inc` | The Lato font, by Łukasz Dziedzic | OFL-1.1 |
| `launcher/import/src/launcher/vendor/zstd` | zstd, for compressed discs and the program's own package, by Meta Platforms, Inc. and affiliates | BSD-3-Clause |
| `launcher/import/src/launcher/vendor/lzma` | LZMA SDK, for 7z archives and compressed discs, by Igor Pavlov | LZMA-SDK-9.22 |
| `launcher/import/src/launcher/vendor/bzip2` | bzip2, for compressed discs, by Julian R Seward | bzip2-1.0.6 |
| `launcher/import/src/third_party/unrar` | UnRAR 7.3.2, opens RAR archives. It may not be used to make a RAR archiver, by Alexander Roshal | LicenseRef-UnRAR |

The icons are drawn by a program from the game's name and code. They contain no game art.
