#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Apply the post-lift GTFEA4 native kernel optimizations onto freshly lifted source/.

Run automatically by build.py right after Nimbus Lifter emits source/ from the user's
own legally dumped GameCube USA (GTFEA4) disc. Idempotent: skips files already patched.

What this applies (see docs/OPTIMIZATIONS.md for full benchmarks & equivalence proof):
  - Adds funcs/tmnt1_loop.h, funcs/tmnt1_os.h, funcs/tmnt1_ps.h, funcs/tmnt1_rest.h
  - Enables NIMBUS_OWN_DRAWS and scope-exit lift in nimbus_hand_gx.h (direct shadow draw headers)
  - Splits hot/cold paths in direct.c (sagas_dispatch)
  - Inlines nimbus_ppc_mftb and ppc_fctiw via funcs/sagas_dc.h
  - Wires 3 leaf call thunks in funcs/sagas_dc_thunks.c (8014EFE0, 8014F008, 80152720)
  - Round 1 fast-path kernels: byte copy (800054F4), reset/DVD poll loop (800071BC),
    OS interrupt/timebase/reset/DVD helpers (8014EFE0, 8014F008, 801504B4, 80152720,
    80152740, 80156464), and CRI Sofdec YCbCr->RGBA8 tile kernel (801DA488)
  - Round 2 fast-path kernels: 26 GPR save/restore helpers (80176AA8..AD8, 80176AF4..B24),
    matrix point transform (801E1644), 3-bone skinning (8020916C), shadow outline
    (8020B63C, 8020B7FC), and movie IDCT / block writers (801A5CA0, 801B2358, 801B2750)
  - Recomputes source/SOURCE-SHA256SUMS if present
"""
from __future__ import annotations

import hashlib
import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
KERNELS = HERE / "kernels"


def _read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def _write(path: Path, text: str) -> None:
    path.write_text(text, encoding="utf-8")


def _read_inc(name: str) -> str:
    """Read a GPLv3 .inc snippet (stripping its standalone SPDX banner before splicing)."""
    txt = _read(KERNELS / name)
    if txt.startswith("/* SPDX-License-Identifier:"):
        txt = txt.split("\n", 1)[1]
    return txt


def _replace_once(text: str, old: str, new: str, label: str) -> str:
    count = text.count(old)
    if count != 1:
        raise RuntimeError(f"{label}: expected 1 occurrence of anchor, found {count}")
    return text.replace(old, new, 1)


def _patch_nimbus_hand_gx(src: Path) -> None:
    p = src / "nimbus_hand_gx.h"
    txt = _read(p)
    top = "#define NIMBUS_OWN_DRAWS 1  /* GTFEA4: the game has a GXBegin and also writes draw headers itself (8020B7FC, 8020C8B8) */\n"
    if top not in txt:
        txt = top + txt
    exit_blk = (
        "#ifdef NIMBUS_OWN_DRAWS\n"
        "  /* GTFEA4: a complete GXBegin draw may have the game's own draws behind it (8020B7FC, 8020C8B8). It leaves here, so that\n"
        "     they are decoded with it: outside every scope they could only go on as raw bytes, which the renderer drops. */\n"
        "  if (__builtin_expect(nimbus_gx_draw_open != 0u, 0) && nimbus_gx_lift) nimbus_gx_lift(2);\n"
        "#endif\n"
    )
    if "GTFEA4: a complete GXBegin" not in txt:
        txt = _replace_once(txt, "  (*d)--;\n", "  (*d)--;\n" + exit_blk, "nimbus_hand_gx.h scope exit")
    _write(p, txt)


def _patch_direct_c(src: Path) -> None:
    p = src / "direct.c"
    txt = _read(p)
    if "sd_dispatch_general" in txt:
        return
    anchor = "int sagas_dispatch(CPUState* ctx, u32 address);\nint sagas_dispatch(CPUState* ctx, u32 address) {"
    idx = txt.find(anchor)
    if idx < 0:
        raise RuntimeError("direct.c: sagas_dispatch anchor not found")
    _write(p, txt[:idx] + _read_inc("direct_dispatch.inc"))


def _patch_sagas_dc_h(src: Path) -> None:
    p = src / "funcs/sagas_dc.h"
    txt = _read(p)
    if 'include "tmnt1_os.h"' in txt:
        return
    tail = (
        "/* GTFEA4 kernels: time base reads of the code compiled after this header go through the inline form in tmnt1_os.h\n"
        "   (the runtime in cpu/ is not edited: the app may overwrite it). Its hardware-register read inlines\n"
        "   (tmnt1_mem_read32, tmnt1_ppc_mem_read32_slow) are not mapped here: a function that wants them calls them by name. */\n"
        '#include "tmnt1_os.h"\n'
        "#define nimbus_ppc_mftb tmnt1_ppc_mftb\n"
        '#if __has_include("tmnt1_rest.h")\n'
        '#include "tmnt1_rest.h"\n'
        "#endif\n\n"
        "#endif\n"
    )
    end_idx = txt.rfind("#endif")
    if end_idx < 0:
        raise RuntimeError("funcs/sagas_dc.h: closing #endif not found")
    _write(p, txt[:end_idx] + tail)


def _patch_sagas_dc_thunks(src: Path) -> None:
    p = src / "funcs/sagas_dc_thunks.c"
    txt = _read(p)
    if "tmnt1_dct_8014EFE0" in txt:
        return
    if '#include "sagas_dc.h"' not in txt[:400]:
        txt = '#include "../generated.h"\n#include "sagas_dc.h"\n' + txt
    for addr in ("8014EFE0", "8014F008", "80152720"):
        old = f"{{ static sagas_dc_site_t s; return sagas_dct_gen(ctx, 0x{addr}u, func_{addr}, ret, &s); }}"
        new = f"{{ static sagas_dc_site_t s; return tmnt1_dct_{addr}(ctx, ret, &s, func_{addr}); }}"
        txt = _replace_once(txt, old, new, f"sagas_dc_thunks.c {addr}")
    _write(p, txt)


def _patch_func_800054F4(src: Path) -> None:
    p = src / "funcs/func_800054F4.c"
    txt = _read(p)
    if "loop_8000550C_block" in txt:
        return
    txt = _replace_once(
        txt,
        "static void loop_8000550C(CPUState* ctx) {",
        "static __attribute__((noinline)) void loop_8000550C_orig(CPUState* ctx) {",
        "func_800054F4.c loop_8000550C",
    )
    txt = _replace_once(
        txt,
        "\n\nstatic void loop_80005530(CPUState* ctx) {",
        "\n" + _read_inc("func_800054F4_fwd.inc")
        + "static __attribute__((noinline)) void loop_80005530_orig(CPUState* ctx) {",
        "func_800054F4.c loop_80005530",
    )
    txt = _replace_once(
        txt,
        "\n\nstatic __attribute__((noinline, cold)) void func_800054F4_orig(CPUState* ctx) {",
        "\n" + _read_inc("func_800054F4_bwd.inc")
        + "static __attribute__((noinline, cold)) void func_800054F4_orig(CPUState* ctx) {",
        "func_800054F4.c func_800054F4_orig",
    )
    _write(p, txt)


def _patch_func_800071BC(src: Path) -> None:
    p = src / "funcs/func_800071BC.c"
    txt = _read(p)
    if "tmnt1_loop_run" in txt:
        return
    txt = _replace_once(
        txt,
        '#include "sagas_dc.h"\n',
        '#include "sagas_dc.h"\n#include "tmnt1_loop.h"\n',
        "func_800071BC.c include",
    )
    txt = _replace_once(
        txt,
        "\nvoid func_800071BC(CPUState* ctx) {",
        "\nstatic __attribute__((noinline)) void func_800071BC_lifted(CPUState* ctx) {",
        "func_800071BC.c sig",
    )
    _write(p, txt.rstrip("\n") + "\n\n" + _read_inc("func_800071BC.inc"))


def _patch_append_wrapper(
    src: Path,
    fname: str,
    old_sig: str,
    new_sig: str,
    inc_name: str,
    extra_decl: tuple[str, str] | None = None,
    prefix: str = "",
) -> None:
    p = src / "funcs" / fname
    txt = _read(p)
    if new_sig in txt:
        return
    if extra_decl is not None:
        txt = _replace_once(txt, extra_decl[0], extra_decl[1], f"{fname} decl")
    txt = _replace_once(txt, old_sig, new_sig, f"{fname} sig")
    _write(p, txt.rstrip("\n") + "\n" + prefix + _read_inc(inc_name))


def _patch_replace_wrapper_body(src: Path, fname: str, func_sig: str, replacement: str) -> None:
    p = src / "funcs" / fname
    txt = _read(p)
    if "tmnt1_" in txt:
        return
    idx = txt.find(func_sig)
    if idx < 0:
        raise RuntimeError(f"{fname}: {func_sig!r} not found")
    _write(p, txt[:idx] + replacement)


def _patch_func_801DA488(src: Path) -> None:
    p = src / "funcs/func_801DA488.c"
    txt = _read(p)
    if "tmnt1_yuv_run" in txt:
        return
    txt = _replace_once(
        txt,
        "static __attribute__((noinline, cold)) void func_801DA488_orig(CPUState* ctx) {",
        _read_inc("func_801DA488_yuv.inc")
        + "static __attribute__((noinline, cold)) void func_801DA488_orig(CPUState* ctx) {",
        "func_801DA488.c yuv kernel",
    )
    orig_hook = (
        "label_801DA5B8:\n"
        "    {\n"
        "        const int k = tmnt1_yuv_run(ctx);\n"
        "        if (k == TMNT1_YUV_LEFT) return;\n"
        "        if (k == TMNT1_YUV_ROW_END) goto label_801DA8D4;\n"
        "    }\n"
        "    ctx->pc = 0x801DA5B8u;\n"
        "    ctx->downcount -= 207;"
    )
    txt = _replace_once(
        txt,
        "label_801DA5B8:\n    ctx->pc = 0x801DA5B8u;\n    ctx->downcount -= 207;",
        orig_hook,
        "func_801DA488.c orig loop head",
    )
    fast_hook = (
        "label_801DA5B8:\n"
        "    {\n"
        "        ctx->gpr[5] = r_G5; ctx->gpr[6] = r_G6; ctx->gpr[7] = r_G7; ctx->gpr[9] = r_G9; ctx->gpr[11] = r_G11;\n"
        "        ctx->gpr[26] = r_G26; ctx->gpr[27] = r_G27; ctx->gpr[28] = r_G28; ctx->gpr[29] = r_G29;\n"
        "        ctx->gpr[30] = r_G30; ctx->gpr[31] = r_G31;\n"
        "        const s64 entry_dc = ctx->downcount;   /* this body keeps the count in r_DC until it leaves */\n"
        "        ctx->downcount = r_DC;\n"
        "        const int k = tmnt1_yuv_run(ctx);\n"
        "        if (k == TMNT1_YUV_LEFT) return;\n"
        "        r_DC = ctx->downcount;\n"
        "        ctx->downcount = entry_dc;\n"
        "        r_G18 = ctx->gpr[18]; r_G19 = ctx->gpr[19]; r_G26 = ctx->gpr[26]; r_G27 = ctx->gpr[27];\n"
        "        r_G28 = ctx->gpr[28]; r_G30 = ctx->gpr[30]; r_G31 = ctx->gpr[31];\n"
        "        if (k == TMNT1_YUV_ROW_END) { r_CTR = ctx->ctr; goto label_yuv_row_end; }\n"
        "    }\n"
        "    r_DC -= 207;"
    )
    txt = _replace_once(
        txt,
        "label_801DA5B8:\n    r_DC -= 207;",
        fast_hook,
        "func_801DA488.c fast loop head",
    )
    row_anchor = (
        "    ctx->ctr = r_CTR; ctx->gpr[18] = r_G18; ctx->gpr[19] = r_G19; ctx->gpr[26] = r_G26; ctx->gpr[27] = r_G27; "
        "r_CR = ctx->cr; r_CR0 = r_CR >> 28; r_G0 = ctx->gpr[0]; r_G1 = ctx->gpr[1]; r_G11 = ctx->gpr[11]; "
        "r_G20 = ctx->gpr[20]; r_G21 = ctx->gpr[21]; r_G22 = ctx->gpr[22]; r_G29 = ctx->gpr[29]; "
        "r_G5 = ctx->gpr[5]; r_G6 = ctx->gpr[6]; r_G7 = ctx->gpr[7]; r_G9 = ctx->gpr[9]; r_XER = ctx->xer;\n"
        "label_801DA8D4:"
    )
    txt = _replace_once(
        txt,
        row_anchor,
        "label_yuv_row_end:\n" + row_anchor,
        "func_801DA488.c row end",
    )
    _write(p, txt)


# ---- Round 2: paired-single vector kernels, shadow outlines, skinning, movie IDCT/blocks, GPR helpers ----

def _inc_tmnt1_ps(txt: str) -> str:
    if '#include "tmnt1_ps.h"' in txt:
        return txt
    if '#include "sagas_dc.h"\n' in txt:
        i = txt.index('#include "sagas_dc.h"\n') + len('#include "sagas_dc.h"\n')
    else:
        i = [m.end() for m in re.finditer(r"^#include [^\n]*\n", txt, re.M)][-1]
    return txt[:i] + '#include "tmnt1_ps.h"\n' + txt[i:]


def _before_sig(txt: str, sig: str, code: str, label: str) -> str:
    if txt.count(sig) != 1:
        raise RuntimeError(f"{label}: expected 1 occurrence of {sig!r}, found {txt.count(sig)}")
    i = txt.index(sig) + 1
    return txt[:i] + code + txt[i:]


def _patch_round2_whole(src: Path, addr: str, inc_names: tuple[str, ...], call: str, extra_loop_hdr: bool = False) -> None:
    p = src / f"funcs/func_{addr}.c"
    txt = _read(p)
    if f"func_{addr}_lifted" in txt:
        return
    txt = _inc_tmnt1_ps(txt)
    if extra_loop_hdr:
        txt = _replace_once(txt, '#include "tmnt1_ps.h"\n', '#include "tmnt1_ps.h"\n#include "tmnt1_loop.h"\n', f"{addr} loop hdr")
    sig = f"\nvoid func_{addr}(CPUState* ctx) {{"
    if inc_names:
        code = "".join(_read_inc(n) for n in inc_names)
        txt = _before_sig(txt, sig, code, addr)
    txt = _replace_once(txt, sig, f"\nstatic __attribute__((noinline)) void func_{addr}_lifted(CPUState* ctx) {{", f"{addr} sig")
    txt = (
        txt.rstrip("\n")
        + f"\n\nvoid func_{addr}(CPUState* ctx) {{\n"
        + f"#ifdef TMNT1_PS\n{call}#endif\n"
        + f"    func_{addr}_lifted(ctx);\n"
        + "}\n"
    )
    _write(p, txt)


def _patch_func_801A5CA0(src: Path) -> None:
    p = src / "funcs/func_801A5CA0.c"
    txt = _read(p)
    if "tmnt1_idct" in txt:
        return
    txt = _inc_tmnt1_ps(txt)
    sig = "\nvoid func_801A5CA0(CPUState* ctx) {"
    txt = _before_sig(txt, sig, _read_inc("idct.inc"), "801A5CA0")
    i = txt.index(sig)
    anchor = "label_801A5DD8:\n    r_DC -= 4;\n"
    j = txt.index(anchor, i)
    if txt.count(anchor, i) != 1:
        raise RuntimeError("func_801A5CA0.c: label_801A5DD8 anchor mismatch")
    m = re.search(r"\n            \{ (r_CTR = ctx->ctr;[^\n]*?) goto label_801A6000; \}", txt[i:])
    if not m:
        raise RuntimeError("func_801A5CA0.c: reload anchor not found")
    back = m.group(1)
    hook = (
        "label_801A5DD8:\n"
        "#ifdef TMNT1_PS\n"
        "    ctx->gpr[6] = r_G6; ctx->gpr[7] = r_G7; ctx->gpr[8] = r_G8; ctx->downcount = r_DC;\n"
        "    if (__builtin_expect(tmnt1_idct(ctx), 1)) {\n"
        "        r_DC = ctx->downcount; r_CR = ctx->cr; r_CR0 = r_CR >> 28; r_G0 = ctx->gpr[0]; r_G5 = ctx->gpr[5]; r_G9 = ctx->gpr[9]; r_G31 = ctx->gpr[31];\n"
        f"        {back} goto label_801A6000;\n"
        "    }\n"
        "#endif\n"
        "    r_DC -= 4;\n"
    )
    _write(p, txt[:j] + hook + txt[j + len(anchor):])


def _reload_regs(names: list[str]) -> str:
    out: list[str] = []
    for n in names:
        if n == "CR0":
            continue
        if n == "CR":
            out.append("r_CR = ctx->cr; r_CR0 = r_CR >> 28;")
        elif n in ("LR", "CTR", "XER"):
            out.append(f"r_{n} = ctx->{n.lower()};")
        else:
            field = {"G": "gpr", "F": "fpr", "P": "ps1"}[n[0]]
            out.append(f"r_{n} = ctx->{field}[{n[1:]}];")
    return " ".join(out)


def _patch_func_8020B7FC(src: Path) -> None:
    p = src / "funcs/func_8020B7FC.c"
    txt = _read(p)
    if "tmnt1_light" in txt:
        return
    txt = _inc_tmnt1_ps(txt)
    sig = "\nstatic inline __attribute__((always_inline)) void func_8020B7FC_ngxs(CPUState* ctx) {"
    txt = _before_sig(txt, sig, _read_inc("loops.inc"), "8020B7FC")
    i = txt.index(sig)

    def leave(pc: str) -> str:
        m = re.search(r"ctx->pc = 0x" + pc + r"u;\n\s*(\{[^\n]*return; \} \})", txt[i:])
        if not m:
            raise RuntimeError(f"func_8020B7FC.c: leave anchor {pc} not found")
        return m.group(1)

    def hook(t: str, label: str, flush: str, fn: str, regs: list[str], left: str, done: str, lifted: str = "") -> str:
        lbl = f"\nlabel_{label}:\n"
        if t.count(lbl, i) != 1:
            raise RuntimeError(f"func_8020B7FC.c: label_{label} mismatch")
        j = t.index(lbl, i)
        code = (
            "#ifdef TMNT1_PS\n"
            "    {\n"
            f"        {flush} ctx->downcount = r_DC;\n"
            f"        const int k = {fn}(ctx);\n"
            "        if (k != T1P_NONE) {\n"
            f"            r_DC = ctx->downcount; {_reload_regs(regs)}\n"
            f"            if (k == T1P_LEFT) {left}\n"
            f"            if (k == T1P_DONE) goto label_{done};\n"
            f"{lifted}"
            "        }\n"
            "    }\n"
            "#endif\n"
        )
        return t[: j + len(lbl)] + code + t[j + len(lbl) :]

    cr = "ctx->cr = ((r_CR & 0x0FFFFFFFu) | (r_CR0 << 28));"
    txt = hook(
        txt, "8020B8F0",
        cr + " ctx->gpr[1] = r_G1; ctx->gpr[5] = r_G5; ctx->gpr[6] = r_G6; ctx->gpr[7] = r_G7; ctx->gpr[24] = r_G24;",
        "tmnt1_light",
        ["G0", "G3", "G4", "G5", "G6", "G7", "CR", "CR0", "F0", "F1", "F2", "P0", "P1", "P2"],
        leave("8020B8A0"), "8020B8FC",
    )
    txt = hook(
        txt, "8020B970",
        cr + " ctx->gpr[5] = r_G5; ctx->gpr[6] = r_G6; ctx->gpr[8] = r_G8; ctx->gpr[24] = r_G24;",
        "tmnt1_faces",
        ["G0", "G3", "G4", "G5", "G6", "G7", "G8", "CR", "CR0"] + [x + str(n) for n in range(6) for x in "FP"],
        leave("8020B90C"), "8020B97C",
    )
    txt = hook(
        txt, "8020BB64",
        cr + " ctx->gpr[24] = r_G24; ctx->gpr[29] = r_G29; ctx->gpr[30] = r_G30; ctx->gpr[31] = r_G31;",
        "tmnt1_edges",
        ["G0", "G3", "G4", "G6", "G29", "G30", "G31", "CR", "CR0"],
        leave("8020B9A4"), "8020BB70", "            goto label_8020B9D0;\n",
    )
    _write(p, txt)


def _patch_gpr_helpers(src: Path) -> list[str]:
    touched: list[str] = []
    for base, restore in ((0x80176AA8, 0), (0x80176AF4, 1)):
        for reg in range(14, 27):
            addr = f"{base + 4 * (reg - 14):08X}"
            rel = f"funcs/func_{addr}.c"
            p = src / rel
            txt = _read(p)
            if f"TMNT1_GPR_HELPER({addr}," not in txt:
                txt = _inc_tmnt1_ps(txt)
                txt = _replace_once(
                    txt,
                    f"\nvoid func_{addr}(CPUState* ctx) {{",
                    f"\nstatic __attribute__((noinline, cold)) void func_{addr}_lifted(CPUState* ctx) {{",
                    f"{addr} sig",
                )
                txt = txt.rstrip("\n") + f"\n\nTMNT1_GPR_HELPER({addr}, {reg}, {restore}, func_{addr}_lifted)\n"
                _write(p, txt)
            touched.append(rel)
    return touched


def _refresh_checksums(src: Path, touched: list[str]) -> None:
    sums_p = src / "SOURCE-SHA256SUMS"
    if not sums_p.is_file():
        return
    entries: dict[str, str] = {}
    for ln in _read(sums_p).splitlines():
        parts = ln.strip().split(None, 1)
        if len(parts) == 2 and len(parts[0]) == 64:
            entries[parts[1].lstrip("*")] = parts[0]
    for rel in touched:
        f = src / rel
        if f.is_file():
            entries[rel] = hashlib.sha256(f.read_bytes()).hexdigest()
    _write(sums_p, "".join(f"{entries[k]}  {k}\n" for k in sorted(entries)))


def apply(source_dir: Path) -> None:
    if not (source_dir / "direct.c").is_file() or not (source_dir / "funcs").is_dir():
        raise RuntimeError(f"not a lifted source directory: {source_dir}")

    # Copy the 4 GPL-3.0 kernel headers into source/funcs/
    for h in ("tmnt1_loop.h", "tmnt1_os.h", "tmnt1_ps.h", "tmnt1_rest.h"):
        shutil.copyfile(HERE / h, source_dir / "funcs" / h)

    # Round 1
    _patch_nimbus_hand_gx(source_dir)
    _patch_direct_c(source_dir)
    _patch_sagas_dc_h(source_dir)
    _patch_sagas_dc_thunks(source_dir)
    _patch_func_800054F4(source_dir)
    _patch_func_800071BC(source_dir)
    _patch_replace_wrapper_body(
        source_dir, "func_8014EFE0.c",
        "void func_8014EFE0(CPUState* ctx) {",
        "void func_8014EFE0(CPUState* ctx) {\n"
        "    if (__builtin_expect(ctx->pc == 0x8014EFE0u && sagas_fp_fast, 1)) { tmnt1_8014EFE0(ctx); return; }\n"
        "    func_8014EFE0_orig(ctx);\n"
        "}\n",
    )
    _patch_replace_wrapper_body(
        source_dir, "func_8014F008.c",
        "void func_8014F008(CPUState* ctx) {",
        "void func_8014F008(CPUState* ctx) {\n"
        "    if (__builtin_expect(ctx->pc == 0x8014F008u && sagas_fp_fast, 1)) { tmnt1_8014F008(ctx); return; }\n"
        "    func_8014F008_orig(ctx);\n"
        "}\n",
    )
    _patch_append_wrapper(
        source_dir, "func_801504B4.c",
        "void func_801504B4(CPUState* ctx) {",
        "static __attribute__((noinline, cold)) void func_801504B4_lifted(CPUState* ctx) {",
        "func_801504B4.inc",
        extra_decl=(
            "int sagas_dct_80176C2C(CPUState*, u32);\n",
            "int sagas_dct_80176C2C(CPUState*, u32);\nvoid func_8014EFE0(CPUState*);\nvoid func_8014F008(CPUState*);\n",
        ),
        prefix="\n\n",
    )
    _patch_append_wrapper(
        source_dir, "func_80152720.c",
        "void func_80152720(CPUState* ctx) {",
        "static __attribute__((noinline, cold)) void func_80152720_lifted(CPUState* ctx) {",
        "func_80152720.inc",
    )
    _patch_append_wrapper(
        source_dir, "func_80152740.c",
        "void func_80152740(CPUState* ctx) {",
        "static __attribute__((noinline, cold)) void func_80152740_lifted(CPUState* ctx) {",
        "func_80152740.inc",
    )
    _patch_append_wrapper(
        source_dir, "func_80156464.c",
        "void func_80156464(CPUState* ctx) {",
        "static __attribute__((noinline, cold)) void func_80156464_lifted(CPUState* ctx) {",
        "func_80156464.inc",
        extra_decl=(
            "int sagas_dct_8014F008(CPUState*, u32);\n",
            "int sagas_dct_8014F008(CPUState*, u32);\nvoid func_8014EFE0(CPUState*);\nvoid func_8014F008(CPUState*);\n",
        ),
        prefix="\n\n",
    )
    _patch_func_801DA488(source_dir)

    # Round 2
    cond = "    if (__builtin_expect(sagas_fp_fast, 1)"
    _patch_round2_whole(
        source_dir, "801E1644", (),
        cond + " && (ctx->pc == 0x801E1644u || ctx->pc == 0x801E1674u) && tmnt1_points(ctx) == T1P_LEFT) return;\n",
    )
    _patch_round2_whole(
        source_dir, "8020916C", (),
        cond + " && (ctx->pc == 0x8020916Cu || ctx->pc == T1_SKIN_HEAD) && tmnt1_skin(ctx) == T1P_LEFT) return;\n",
    )
    _patch_round2_whole(
        source_dir, "801B2750", ("blocks.inc", "b2750.inc"),
        cond + " && ctx->pc == 0x801B2750u && tmnt1_blocks_add(ctx)) return;\n",
    )
    _patch_round2_whole(
        source_dir, "801B2358", ("blocks.inc", "b2358.inc"),
        cond + " && ctx->pc == 0x801B2358u && tmnt1_blocks_mean(ctx)) return;\n",
    )
    _patch_round2_whole(
        source_dir, "8020B63C", ("edge.inc",),
        cond + " && ctx->pc == 0x8020B63Cu && tmnt1_edge_point(ctx)) return;\n",
        extra_loop_hdr=True,
    )
    _patch_func_801A5CA0(source_dir)
    _patch_func_8020B7FC(source_dir)
    gpr_files = _patch_gpr_helpers(source_dir)

    touched = [
        "direct.c",
        "nimbus_hand_gx.h",
        "funcs/sagas_dc.h",
        "funcs/sagas_dc_thunks.c",
        "funcs/tmnt1_loop.h",
        "funcs/tmnt1_os.h",
        "funcs/tmnt1_ps.h",
        "funcs/tmnt1_rest.h",
        "funcs/func_800054F4.c",
        "funcs/func_800071BC.c",
        "funcs/func_8014EFE0.c",
        "funcs/func_8014F008.c",
        "funcs/func_801504B4.c",
        "funcs/func_80152720.c",
        "funcs/func_80152740.c",
        "funcs/func_80156464.c",
        "funcs/func_801A5CA0.c",
        "funcs/func_801B2358.c",
        "funcs/func_801B2750.c",
        "funcs/func_801DA488.c",
        "funcs/func_801E1644.c",
        "funcs/func_8020916C.c",
        "funcs/func_8020B63C.c",
        "funcs/func_8020B7FC.c",
        *gpr_files,
    ]
    _refresh_checksums(source_dir, touched)


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: apply.py <lifted-source-dir>", file=sys.stderr)
        return 2
    apply(Path(sys.argv[1]).resolve())
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
