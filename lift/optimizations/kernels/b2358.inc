/* SPDX-License-Identifier: GPL-3.0-only */
static __attribute__((noinline)) int tmnt1_blocks_mean(CPUState* ctx) {
    const u32 s = ctx->gpr[3], list = ctx->gpr[4] + 4u;
    u32 bits = ctx->gpr[5];
    s64 dc = ctx->downcount;
    /* GQR4 loads u8; GQR5 loads s16 doubled and writes u8 halved */
    if (__builtin_expect(!tmnt1_ps_ready(ctx) || !cgps_float_load(ctx, 0, false) || (ctx->gqr[4] & 0x3F070000u) != 0x00040000u || (ctx->gqr[5] & 0x3F073F07u) != 0x3F073F04u ||
                         dc - 1900 <= -(s64)CG_LOOP_BUDGET || !t1_ram(s, 16u), 0)) return 0;
    u32 res = mem_read32(ctx, s + 4u), pa = mem_read32(ctx, s + 8u), pb = mem_read32(ctx, s + 12u);
    if (__builtin_expect(!t1_ram(res, 768u) || !t1_ram(pa, 384u) || !t1_ram(pb, 384u), 0)) return 0;
    {
        const u32 reads[3][2] = {{res, 768u}, {pa, 384u}, {pb, 384u}};
        if (__builtin_expect(!t1_blocks_ok(ctx, list, reads, 3), 0)) return 0;
    }
    dc -= 9;
    const __m128i zero = _mm_setzero_si128();
    __m128i a = zero, b2 = zero, r = zero;
    u32 r4 = 0, r6 = 0;
    int coded = 0;
    for (u32 b = 0; b < 6u; b++) {
        const u32 d = mem_read32(ctx, list + 8u * b), st = mem_read32(ctx, list + 8u * b + 4u);
        const u8 *const x = t1_ptr(pa), *const y = t1_ptr(pb), *const q = t1_ptr(res);
        const int clear = (d & 31u) == 0u;
        coded = (bits & 0x80000000u) != 0u;
        for (u32 k = 0; k < 8u; k++) {
            if (clear) t1_clear_line(d + k * st);
            a = _mm_loadl_epi64((const __m128i*)(x + 8u * k)); b2 = _mm_loadl_epi64((const __m128i*)(y + 8u * k));
            __m128i v = _mm_avg_epu8(a, b2);
            if (coded) { r = t1_be16(_mm_loadu_si128((const __m128i*)(q + 16u * k))); v = _mm_packus_epi16(_mm_adds_epi16(_mm_cvtepu8_epi16(v), r), zero); }
            _mm_storel_epi64((__m128i*)t1_ptr(d + k * st), v);
        }
        dc -= 5 + (coded ? 2 + 3 + (clear ? 4 * 72 + 1 : 4 * 62) : 2 + 4 + (clear ? 4 * 55 + 1 : 4 * 45 + 1));
        r4 = d + 8u * st; r6 = st;
        res += 128u; pa += 64u; pb += 64u; bits <<= 1;
    }
    {
        u8 u[16], w[16];
        s16 e[8];
        _mm_storeu_si128((__m128i*)u, a); _mm_storeu_si128((__m128i*)w, b2); _mm_storeu_si128((__m128i*)e, r);
        for (unsigned k = 0; k < 4u; k++) {
            const s32 r0 = coded ? 2 * (s32)e[2 * k] : 0, r1 = coded ? 2 * (s32)e[2 * k + 1] : 0;
            t1_ipair(ctx, k, (s32)u[2 * k] + w[2 * k] + 1 + r0, (s32)u[2 * k + 1] + w[2 * k + 1] + 1 + r1);
            t1_ipair(ctx, 4u + k, coded ? r0 : w[2 * k], coded ? r1 : w[2 * k + 1]);
        }
        t1_fprf(ctx, (f32)ctx->fpr[3]);
        t1_ipair(ctx, 8, 1, 1);
    }
    ctx->gpr[0] = 4u; ctx->gpr[3] = pb; ctx->gpr[4] = r4; ctx->gpr[5] = bits; ctx->gpr[6] = r6; ctx->gpr[7] = pa; ctx->gpr[8] = res; ctx->gpr[9] = list + 48u; ctx->gpr[10] = 6u;
    ctx->ctr = 0u;
    ctx->cr = (ctx->cr & 0x0FFFFFFFu) | (2u | ctx->xer >> 31) << 28;
    ctx->downcount = dc - 6 * 4 - 1;
    ctx->pc = ctx->lr & ~3u;
    return 1;
}
#endif
