/* SPDX-License-Identifier: GPL-3.0-only */
static __attribute__((noinline)) int tmnt1_blocks_add(CPUState* ctx) {
    const u32 s = ctx->gpr[3], list = ctx->gpr[4] + 4u;
    u32 bits = ctx->gpr[5];
    s64 dc = ctx->downcount;
    /* GQR3 loads s16, GQR4 loads and writes u8, no scale */
    if (__builtin_expect(!tmnt1_ps_ready(ctx) || (ctx->hid2 & (NIMBUS_PPC_HID2_PSE | NIMBUS_PPC_HID2_LSQE)) != (NIMBUS_PPC_HID2_PSE | NIMBUS_PPC_HID2_LSQE) ||
                         (ctx->gqr[3] & 0x3F070000u) != 0x00070000u || (ctx->gqr[4] & 0x3F073F07u) != 0x00040004u ||
                         dc - 1300 <= -(s64)CG_LOOP_BUDGET || !t1_ram(s, 12u), 0)) return 0;
    u32 res = mem_read32(ctx, s + 4u), from = mem_read32(ctx, s + 8u);
    if (__builtin_expect(!t1_ram(res, 768u) || !t1_ram(from, 384u), 0)) return 0;
    {
        const u32 reads[2][2] = {{res, 768u}, {from, 384u}};
        if (__builtin_expect(!t1_blocks_ok(ctx, list, reads, 2), 0)) return 0;
    }
    dc -= 4;
    u32 r0 = 0, r4 = 0, r8 = 0;
    __m128i sum = _mm_setzero_si128(), pred = sum;
    const u8* rows = 0;
    int added = 0;
    for (u32 b = 0; b < 6u; b++) {
        const u32 d = mem_read32(ctx, list + 8u * b), st = mem_read32(ctx, list + 8u * b + 4u);
        const u8* const f = t1_ptr(from);
        dc -= 5;
        if (!(bits & 0x80000000u)) {
            const u32 step = (st >> 3) << 3;
            dc -= 4 + 2;
            if ((d & 31u) == 0u) {
                for (u32 k = 0; k < 8u; k++) { t1_clear_line(d + k * step); memcpy(t1_ptr(d + k * step), f + 8u * k, 8u); }
                r8 = d + 7u * step; dc -= 65;
            } else {
                for (u32 k = 0; k < 8u; k++) memcpy(t1_ptr(d + k * step), f + 8u * k, 8u);
                r8 = d + 6u * step; dc -= 23;
            }
            r0 = step; r4 = d; rows = f; res += 128u;
        } else {
            const int clear = (d & 31u) == 0u;
            const u8* const q = t1_ptr(res);
            for (u32 k = 0; k < 8u; k++) {
                if (clear) t1_clear_line(d + k * st);
                const __m128i r = t1_be16(_mm_loadu_si128((const __m128i*)(q + 16u * k)));
                pred = _mm_cvtepu8_epi16(_mm_loadl_epi64((const __m128i*)(f + 8u * k)));
                sum = r;
                _mm_storel_epi64((__m128i*)t1_ptr(d + k * st), _mm_packus_epi16(_mm_adds_epi16(r, pred), pred));
            }
            dc -= 2 + 3 + (clear ? 4 * 47 + 1 : 4 * 37);
            r0 = 4u; r4 = d + 8u * st; r8 = st; res += 128u; added = 1;
            ctx->ctr = 0u;
        }
        from += 64u; bits <<= 1;
    }
    if (added) {
        s16 r[8], p[8];
        _mm_storeu_si128((__m128i*)r, sum); _mm_storeu_si128((__m128i*)p, pred);
        for (unsigned k = 0; k < 4u; k++) { t1_ipair(ctx, k, (s32)r[2 * k] + p[2 * k], (s32)r[2 * k + 1] + p[2 * k + 1]); t1_ipair(ctx, 4u + k, p[2 * k], p[2 * k + 1]); }
        t1_fprf(ctx, (f32)((s32)r[6] + p[6]));
    }
    if (rows) for (u32 k = 0; k < 4u; k++) { u64 v; memcpy(&v, rows + 32u + 8u * k, 8u); ctx->fpr[8u + k] = nimbus_f64_from_bits(__builtin_bswap64(v)); }
    ctx->gpr[0] = r0; ctx->gpr[3] = from; ctx->gpr[4] = r4; ctx->gpr[5] = bits; ctx->gpr[6] = res; ctx->gpr[7] = list + 48u; ctx->gpr[8] = r8; ctx->gpr[9] = 6u;
    ctx->cr = (ctx->cr & 0x0FFFFFFFu) | (2u | ctx->xer >> 31) << 28;
    ctx->downcount = dc - 6 * 4 - 1;
    ctx->pc = ctx->lr & ~3u;
    return 1;
}
#endif
