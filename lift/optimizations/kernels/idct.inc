/* SPDX-License-Identifier: GPL-3.0-only */
/* ---- GTFEA4: the movie decoder's inverse transform of one block (801A5CA0, 801A5DD8..801A5FF0) ----
 * The lifted code does two of the eight columns at a time; here four. Columns into the work area, rows into the picture's
 * 16-bit residual, rounded half away from zero. 1: the block is done and the registers are what the lifted code leaves. */
#ifdef TMNT1_PS
typedef struct { __m128 v0, v7, v8, v9, v10, v11, v12, v13; } t1_eight;
T1P __m128 t1_two(const u8* a, const u8* b) { return _mm_castsi128_ps(t1_swap(_mm_unpacklo_epi64(_mm_loadl_epi64((const __m128i*)a), _mm_loadl_epi64((const __m128i*)b)))); }
static __attribute__((noinline)) int tmnt1_idct(CPUState* ctx) {
    const u32 coef = ctx->gpr[6], work = ctx->gpr[8], list = ctx->gpr[7];
    if (__builtin_expect(!(tmnt1_ps_ready(ctx) && tmnt1_ps_float(ctx)) || (ctx->gqr[7] & 0x3F07u) != 7u || ((coef | work) & 3u) ||
                         !t1_ram(coef, 256u) || !t1_ram(work, 256u) || !t1_ram(list, 4u) || !t1_apart(coef, 256u, work, 256u) ||
                         ctx->downcount - 600 <= -(s64)CG_LOOP_BUDGET, 0)) return 0;
    const u32 out = mem_read32(ctx, list);
    if (__builtin_expect(!t1_ram(out, 128u) || !t1_apart(out, 128u, work, 256u), 0)) return 0;
    __m128 k[7];
    for (int i = 1; i < 7; i++) {
        k[i] = _mm_set_ps((f32)ctx->ps1[i], (f32)ctx->fpr[i], (f32)ctx->ps1[i], (f32)ctx->fpr[i]);
        if (__builtin_expect((f64)(f32)ctx->fpr[i] != ctx->fpr[i] || (f64)(f32)ctx->ps1[i] != ctx->ps1[i] || t1_any(t1_odd(k[i])), 0)) return 0;
    }
    const u8* const c = t1_ptr(coef);
    u8* const w = t1_ptr(work);
    __m128i odd = _mm_setzero_si128();
    for (int i = 0; i < 16; i++) odd = _mm_or_si128(odd, t1_odd(_mm_castsi128_ps(t1_bits(c + 16 * i))));
    if (__builtin_expect(t1_any(odd), 0)) return 0;
#define T1_S(a, b) _mm_sub_ps((a), (b))
#define T1_A(a, b) _mm_add_ps((a), (b))
#define T1_M(a, b) _mm_mul_ps((a), (b))
    for (int i = 0; i < 2; i++) {
        const u8* const p = c + 128 * i;
        __m128 f0 = t1_two(p, p + 64), f7 = t1_two(p + 8, p + 72), f8 = t1_two(p + 16, p + 80), f9 = t1_two(p + 24, p + 88), f10 = t1_two(p + 32, p + 96),
               f11 = t1_two(p + 40, p + 104), f12 = t1_two(p + 48, p + 112), f13 = t1_two(p + 56, p + 120), f31;
        f31 = T1_S(f8, f12); f12 = T1_A(f8, f12); f8 = T1_S(f0, f10); f31 = T1_M(f31, k[1]); f10 = T1_A(f0, f10); f31 = T1_S(f31, f12); f0 = T1_S(f10, f12); f12 = T1_A(f10, f12);
        f10 = T1_S(f8, f31); f31 = T1_A(f8, f31); f8 = T1_S(f11, f9); f9 = T1_A(f11, f9); f11 = T1_S(f7, f13); f13 = T1_A(f7, f13); f7 = T1_S(f13, f9); f9 = T1_A(f13, f9);
        f13 = T1_S(f8, f11); f11 = T1_M(f11, k[3]); f8 = T1_M(f8, k[2]); f13 = T1_M(f13, k[4]); f7 = T1_M(f7, k[1]); f11 = T1_S(f11, f13); f8 = T1_S(f8, f13); f13 = T1_S(f12, f9);
        f11 = T1_S(f11, f9); f9 = T1_A(f12, f9); f7 = T1_S(f7, f11); f12 = T1_S(f31, f11); f11 = T1_A(f31, f11); f8 = T1_S(f8, f7); f31 = T1_S(f0, f8); f8 = T1_A(f0, f8);
        f0 = T1_S(f10, f7); f7 = T1_A(f10, f7);
        /* one row of eight for each column: f9 f11 f7 f8 f31 f0 f12 f13 */
        __m128 a = f9, b = f11, d = f7, e = f8;
        _MM_TRANSPOSE4_PS(a, b, d, e);
        __m128 g = f31, h = f0, x = f12, y = f13;
        _MM_TRANSPOSE4_PS(g, h, x, y);
        const __m128 lo[4] = {a, b, d, e}, hi[4] = {g, h, x, y};
        for (int j = 0; j < 4; j++) {
            _mm_storeu_si128((__m128i*)(w + 128 * i + 32 * j), t1_swap(_mm_andnot_si128(t1_tiny(lo[j]), _mm_castps_si128(lo[j]))));
            _mm_storeu_si128((__m128i*)(w + 128 * i + 32 * j + 16), t1_swap(_mm_andnot_si128(t1_tiny(hi[j]), _mm_castps_si128(hi[j]))));
        }
    }
    u8* const o = t1_ptr(out);
    __m128i first[8];
    t1_eight z;
    __m128 s31 = _mm_setzero_ps();
    for (int i = 0; i < 2; i++) {
        const u8* const p = w + 16 * i;
#define T1_W(j) _mm_castsi128_ps(t1_bits(p + 32 * (j)))
        __m128 f0 = T1_W(0), f11 = T1_W(1), f12 = T1_W(2), f9 = T1_W(3), f31 = T1_W(4), f8 = T1_W(5), f13 = T1_W(6), f7 = T1_W(7), f10;
        f10 = T1_S(f12, f13); f13 = T1_A(f12, f13); f12 = T1_S(f0, f31); f10 = T1_M(f10, k[1]); f31 = T1_A(f0, f31); f10 = T1_S(f10, f13); f0 = T1_S(f31, f13); f13 = T1_A(f31, f13);
        f31 = T1_S(f12, f10); f10 = T1_A(f12, f10); f12 = T1_S(f8, f9); f9 = T1_A(f8, f9); f8 = T1_S(f11, f7); f7 = T1_A(f11, f7); f11 = T1_S(f7, f9); f9 = T1_A(f7, f9);
        f7 = T1_S(f12, f8); f8 = T1_M(f8, k[3]); f12 = T1_M(f12, k[2]); f7 = T1_M(f7, k[4]); f11 = T1_M(f11, k[1]); f8 = T1_S(f8, f7); f12 = T1_S(f12, f7); f7 = T1_S(f13, f9);
        f8 = T1_S(f8, f9); f9 = T1_A(f13, f9); f11 = T1_S(f11, f8); f13 = T1_S(f10, f8); f8 = T1_A(f10, f8); f12 = T1_S(f12, f11); f10 = T1_S(f0, f12); f12 = T1_A(f0, f12);
        f0 = T1_S(f31, f11); f11 = T1_A(f31, f11);
        /* ps_sel: -0 counts as not negative */
#define T1_R(v) (s31 = _mm_blendv_ps(k[6], k[5], _mm_cmpge_ps((v), _mm_setzero_ps())), (v) = T1_A((v), s31))
        T1_R(f9); T1_R(f8); T1_R(f11); T1_R(f12); T1_R(f10); T1_R(f0); T1_R(f13); T1_R(f7);
        const __m128 row[8] = {f9, f8, f11, f12, f10, f0, f13, f7};
        for (int j = 0; j < 8; j++) {
            const __m128i n = _mm_cvttps_epi32(_mm_min_ps(row[j], _mm_set1_ps(32767.0f)));
            if (i == 0) first[j] = n;
            else _mm_storeu_si128((__m128i*)(o + 16 * j), _mm_shuffle_epi8(_mm_packs_epi32(first[j], n), _mm_set_epi8(14, 15, 12, 13, 10, 11, 8, 9, 6, 7, 4, 5, 2, 3, 0, 1)));
        }
        z = (t1_eight){f0, f7, f8, f9, f10, f11, f12, f13};
    }
#define T1_HI(r, v) do { const __m128d h_ = _mm_cvtps_pd(_mm_movehl_ps((v), (v))); _mm_storel_pd(&ctx->fpr[r], h_); _mm_storeh_pd(&ctx->ps1[r], h_); } while (0)
    T1_HI(0, z.v0); T1_HI(7, z.v7); T1_HI(8, z.v8); T1_HI(9, z.v9); T1_HI(10, z.v10); T1_HI(11, z.v11); T1_HI(12, z.v12); T1_HI(13, z.v13); T1_HI(31, s31);
    t1_fprf(ctx, (f32)ctx->fpr[7]);
    ctx->gpr[0] = 0u; ctx->gpr[5] = work + 24u + 224u; ctx->gpr[9] = out; ctx->gpr[31] = out + 12u + 112u;
    ctx->xer |= 0x20000000u;                                     /* addic. 1 + -1 carries */
    ctx->cr = (ctx->cr & 0x0FFFFFFFu) | (2u | ctx->xer >> 31) << 28;
    ctx->downcount -= 4 + 4 * 60 + 3 + 4 * 68 + 3 * 3;
    return 1;
}
#endif
