# Provenance

## Game input (not in this repository)

- Teenage Mutant Ninja Turtles, GameCube `GTFEA4`, SHA-256 of `main.dol`: `4ee8c5edd8b542e2f5b58730f90f1eb5d9dd07ada43a7201db1db80d59850207`

`build.py` checks the game ID and `main.dol` before it uses a disc.

## Finished programs, version 0.1.3

| System | File | SHA-256 |
| :--- | :--- | :--- |
| Linux x86-64 | `teenage-mutant-ninja-turtles-gtfea4-linux-x86_64.run` | `ebc5844a59fa827956d26898828d5b959300aabaf2a9564b04b84b26e8d841b7` |
| Windows x64 | `teenage-mutant-ninja-turtles-gtfea4-windows-x86_64.exe` | `c46d6c50518a99623f3e31a7c674035182846333587a073f836c56b536a62c70` |
| Android arm64 | `teenage-mutant-ninja-turtles-gtfea4-android-arm64.apk` | `6b2ecdb4583693dd4857be9e1bcc742396445646aa87aaaba39ef93a7ef1b37d` |

These record how the programs were made. They don't say how far the game has been played.

## Parts fetched when building

| Part | Source | Revision |
| :--- | :--- | :--- |
| Host | https://github.com/thebabyhippo303/Kami-No-Shinden | `6d4b5437bf5b5f779dc0931b54af9e8170af176b` |
| Renderer | https://github.com/thebabyhippo303/eye-of-providence | `v0.1.26` |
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
