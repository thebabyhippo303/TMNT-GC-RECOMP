/* SPDX-License-Identifier: GPL-3.0-only */
/* ---- GTFEA4: the movie decoder's block writers ----
 * Six 8x8 blocks of a macroblock. Their paired singles only ever hold 8- and 16-bit numbers and halves of them:
 *   801B2750  coded: clamp(prediction + residual)              not coded: a copy
 *   801B2358  not coded: (a + b + 1) >> 1                      coded: clamp(((a + b + 1) >> 1) + residual)
 * The number formats are checked against the ones those rules need. Everything that could refuse is looked at first. */
#if defined(TMNT1_PS) && !defined(TMNT1_BLOCKS)
#define TMNT1_BLOCKS
T1P __m128i t1_be16(__m128i v) { return _mm_shuffle_epi8(v, _mm_set_epi8(14, 15, 12, 13, 10, 11, 8, 9, 6, 7, 4, 5, 2, 3, 0, 1)); }
/* a pair of small integers as registers */
T1P void t1_ipair(CPUState* ctx, unsigned r, s32 a, s32 b) { ctx->fpr[r] = (f64)a; ctx->ps1[r] = (f64)b; }
/* six (address, stride) entries at list: each block's rows, and the 32 bytes a cleared line reaches, clear of everything read */
T1P int t1_blocks_ok(CPUState* ctx, u32 list, const u32 (*from)[2], int k) {
    if (!t1_ram(list, 48u)) return 0;
    for (int b = 0; b < 6; b++) {
        const u32 d = mem_read32(ctx, list + 8u * (u32)b), st = mem_read32(ctx, list + 8u * (u32)b + 4u);
        if (st > 0x4000u || !t1_ram(d, 7u * st + 32u)) return 0;
        const u32 lo = d & ~31u, len = (d - lo) + 7u * st + 40u;
        if (!t1_ram(lo, len)) return 0;
        if (!t1_apart(lo, len, list, 48u)) return 0;
        for (int i = 0; i < k; i++) if (!t1_apart(lo, len, from[i][0], from[i][1])) return 0;
    }
    return 1;
}
T1P void t1_clear_line(u32 ea) { memset(t1_ptr(ea & ~31u), 0, 32u); }
#endif
#ifdef TMNT1_PS
