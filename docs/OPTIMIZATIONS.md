# Post-Lift Kernel Optimizations (`GTFEA4`)

## Why these live outside the stock lifter pass

During `v0.1.0` bring-up, hot CPU functions in *Teenage Mutant Ninja Turtles* (2003, GameCube USA · `GTFEA4`) were sped up with clean-room, GPL-3.0-licensed hand-written C fast-path kernels applied directly to the freshly lifted C tree outside the stock [Nimbus Lifter](https://github.com/thebabyhippo303/Nimbus-Lifter) pass, plus `#define NIMBUS_OWN_DRAWS 1` and scope-exit draw lifting in `nimbus_hand_gx.h` (because `GTFEA4` uses `GXBegin` and also emits its own shadow draw strip headers at `0x8020B7FC` and `0x8020C8B8`).

To keep the repository 100% reproducible from a legally dumped USA `GTFEA4` disc — with **zero game code or lifted output stored in Git** — every optimization lives cleanly under [`lift/optimizations/`](../lift/optimizations/) under **GPL-3.0-only** (`SPDX-License-Identifier: GPL-3.0-only`) and is applied automatically by [`build.py`](../build.py) immediately after Nimbus Lifter translates `source/` from your disc.

Running `lift/optimizations/apply.py` on a clean stock Nimbus Lifter (`3afce85`) lift of `GTFEA4` reproduces the current optimized source tree (8,822 files, including updated `SOURCE-SHA256SUMS`).

> **Note on `v0.1.0` / `v0.1.1` vs `main`:** In the shipped `v0.1.0` and `v0.1.1` releases, Round 1 (CRI Sofdec YCbCr → RGBA8, poll loop, OS helpers, byte-copy loops, indirect dispatch), the 26 `_savegpr`/`_restgpr` helpers, and the `NIMBUS_OWN_DRAWS` shadow header fix were active, while the 7 Round 2 paired-single vector kernels (`801E1644`, `8020916C`, `8020B63C`, `8020B7FC`, `801A5CA0`, `801B2750`, `801B2358`) fell back to unmodified lifted code because `tmnt1_ps_ready()` checked for host MXCSR FTZ+DAZ (`0x8040`) instead of the default host MXCSR (`0x1F80`). On `main`, `tmnt1_ps_ready()` accepts default host MXCSR (`0x1F80`) as well as flush mode (`0x8040`), with denormal guards/flushes in `tmnt1_ps.h`, `edge.inc`, `loops.inc`, and `idct.inc` so all 7 vector kernels run in real host mode while remaining bit-identical to the lifted code.

## What `lift/optimizations/apply.py` applies

### Added GPL-3.0 headers (`source/funcs/`)
- `tmnt1_os.h` — inline fast paths for `OSDisableInterrupts` (`8014EFE0`), `OSRestoreInterrupts` (`8014F008`), `OSGetTime` (`80152720`), their direct-call leaf thunks, and inline `nimbus_ppc_mftb` / MMIO read helpers.
- `tmnt1_loop.h` — whole-pass fast-path kernel for the background reset-button / DVD drive-status polling thread (`func_800071BC`).
- `tmnt1_rest.h` — inline `ppc_fctiw` fast path for finite values fitting `s32`.
- `tmnt1_ps.h` — x86-64 FMA paired-single vector helpers (`TMNT1_PS`), matrix point transform (`801E1644`), 3-bone skinning (`8020916C`), and architecture-independent `TMNT1_GPR_HELPER` macro for the 26 `_savegpr_N` / `_restgpr_N` helpers.

### Round 1 modifications (13 files)
- `nimbus_hand_gx.h` — enables `#define NIMBUS_OWN_DRAWS 1` and lifts open draws at `ngx_scope_exit` so shadow strips emitted after a `GXBegin` leave as typed draws rather than dropped raw bytes.
- `direct.c` — splits `sagas_dispatch` into a compact hot lookup path and `noinline, cold` fallback helpers.
- `funcs/sagas_dc.h` & `funcs/sagas_dc_thunks.c` — includes `tmnt1_os.h` / `tmnt1_rest.h` and routes the 3 hot OS leaf thunks (`8014EFE0`, `8014F008`, `80152720`).
- `funcs/func_800054F4.c` — guarded `memmove` block-copy fast paths for forward and backward byte-copy loops of 8+ bytes.
- `funcs/func_800071BC.c` — entry wrapper for the `tmnt1_loop_run` poll-loop kernel.
- `funcs/func_8014EFE0.c`, `func_8014F008.c`, `func_801504B4.c`, `func_80152720.c`, `func_80152740.c`, `func_80156464.c` — native fast-path wrappers preserving exact guest registers, flags, memory, stack frames, MMIO read ordering, and cycle downcount.
- `funcs/func_801DA488.c` — vectorized CRI Sofdec YCbCr 4:2:0 → RGBA8 4×4 texel tile kernel.

### Round 2 modifications (33 files)
- `funcs/func_801E1644.c` — matrix point-transform fast path (`tmnt1_points`).
- `funcs/func_8020916C.c` — up-to-3-bone vertex skinning fast path (`tmnt1_skin`).
- `funcs/func_8020B63C.c` & `funcs/func_8020B7FC.c` — shadow outline point and 3-loop fast paths (`tmnt1_edge_point`, `tmnt1_light`, `tmnt1_faces`, `tmnt1_edges`).
- `funcs/func_801A5CA0.c`, `func_801B2358.c`, `func_801B2750.c` — movie IDCT and averaging/adding block-writer kernels.
- `funcs/func_80176AA8.c`..`func_80176AD8.c` (13) & `funcs/func_80176AF4.c`..`func_80176B24.c` (13) — combined `_savegpr_N` / `_restgpr_N` register save/restore helpers (`TMNT1_GPR_HELPER`), avoiding per-register host dispatch trips across 409 call sites.

### Cross-platform behavior
- Every fast path validates all preconditions (finite/normal inputs, rounding mode, RAM bounds) before mutating state and falls back cleanly to the unmodified lifted body otherwise.
- Vector SIMD fast paths (`TMNT1_PS`) are compiled on x86-64 builds with FMA (Linux x86-64 and Windows x64). Android arm64 and older x86-64 builds without FMA compile the unmodified lifted fallback for vector loops while still receiving the GPR helper fix, loop/OS/copy kernels, and shadow header fix.

## Verification & Microbenchmarks

Timed function-by-function against unmodified lifted code (`clang-20 -O2 -mfma`, interleaved on an idle Ryzen 5825U under real host MXCSR `0x1F80`) and verified for exact register, memory, cycle downcount, exit PC, and MMIO read equivalence:
- **Round 1:** 469,686 comparison cases, **0 differences**; 27/27 deliberately mutated negative tests caught.
- **Round 2 (real host mode `0x1F80` + flush mode `0x8040`):** 160,000 comparison cases (20,000 per function / 22,045,181 slices, including denormal-boundary stress inputs), **0 differences**; every vector kernel verified active in real host mode `0x1F80`; 20/20 deliberately mutated negative tests caught (including real-mode usage and denormal guards).
- **Shadow header (`8020B7FC`, `8020C8B8`):** 2,000/2,000 and 207,200/207,200 strips emitted as typed draws (0 raw bytes, 20,000 random draw programs, 0 mismatches).

| Symbol | Role | Stock lifted | Optimized |
| :--- | :--- | ---: | ---: |
| `func_801DA488` | CRI Sofdec YCbCr → RGBA8 (640×448 frame) | 9.59 ms | **0.45 ms** |
| `func_800071BC` | Reset/DVD poll loop (not pressed / held) | 107.2 / 111.0 ns/pass | **8.7 / 11.1 ns/pass** |
| `func_800054F4` | Byte-copy loop (64 bytes) | 123.9 ns | **11.9 ns** |
| `func_801504B4` | `OSGetResetButtonState` | 57.1 ns | **29.9 ns** |
| `func_80152740` | `__OSGetSystemTime` | 29.8 ns | **12.5 ns** |
| `func_80156464` | `DVDGetDriveStatus` | 20.4 ns | **14.5 ns** |
| `func_80152720` | `OSGetTime` | 8.1 ns | **3.4 ns** |
| `func_8014EFE0` / `F008` | `OSDisableInterrupts` / `OSRestoreInterrupts` | 4.4 / 4.7 ns | **3.3 / 4.2 ns** |
| `sagas_dispatch` | Indirect call dispatcher | 7.1 ns | **5.0 ns** |
| `func_801E1644` | Matrix point transform (real mode `0x1F80`) | 5.93 µs | **0.69 µs** |
| `func_8020916C` | 3-bone vertex skinning (real mode `0x1F80`) | 12.03 µs | **5.10 µs** |
| `func_8020B63C` | Shadow outline point (real mode `0x1F80`) | 0.58 µs | **0.22 µs** |
| `func_8020B7FC` | Shadow outline — three loops (real mode `0x1F80`) | 51.47 µs | **24.87 µs** |
| `func_801A5CA0` | Movie inverse transform / IDCT (real mode `0x1F80`) | 3.36 µs | **0.58 µs** |
| `func_801B2750` | Movie block writer (real mode `0x1F80`) | 3.85 µs | **0.16 µs** |
| `func_801B2358` | Movie averaging block writer (real mode `0x1F80`) | 8.01 µs | **0.68 µs** |
| `80176AA8..B24` (26) | `_savegpr_N` / `_restgpr_N` helpers | 0.21 µs | **0.12 µs** |
