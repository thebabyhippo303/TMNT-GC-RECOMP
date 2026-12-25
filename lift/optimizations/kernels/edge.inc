/* SPDX-License-Identifier: GPL-3.0-only */
/* ---- GTFEA4: one shadow edge point (8020B63C) in one piece ----
 * Entry to blr with its calls inside: _savegpr_24, 801E1644 with one point twice, 801E14CC (the inverse length out of the
 * renderer's table) and _restgpr_24. The scalar steps are the lifted ones. Anything unusual before the first store: the
 * lifted code, from the entry. */
#ifdef TMNT1_PS
#define T1E_COST 300   /* above the whole function's cycles */
#define T1E_F(d, a, b, op) do { if (__builtin_expect(cgfv_##op(ctx, (a), (b), &(d)), 1)) break; goto odd; } while (0)
T1P f64 t1e_lfs(CPUState* ctx, u32 ea) { return cgs_f32_from_bits(mem_read32(ctx, ea)); }
T1P void t1e_stfs(CPUState* ctx, u32 ea, f64 v) { mem_write32_nogp(ctx, ea, cgs_f32_to_bits(v)); }
static __attribute__((noinline)) int tmnt1_edge_point(CPUState* ctx) {
    static sagas_dc_site_t s_save, s_point, s_inv, s_rest;
    if (__builtin_expect(!(tmnt1_ps_ready(ctx) && tmnt1_ps_float(ctx) && !sagas_dc_hook && sagas_dc_depth + 1u < SAGAS_DC_MAX_DEPTH &&
                           ctx->downcount - T1E_COST > -(s64)SAGAS_DC_BUDGET && ctx->downcount - T1E_COST > -(s64)CG_LOOP_BUDGET &&
                           tmnt1_loop_gen(&s_save, 0x80176AD0u) && tmnt1_loop_gen(&s_point, 0x801E1644u) &&
                           tmnt1_loop_gen(&s_inv, 0x801E14CCu) && tmnt1_loop_gen(&s_rest, 0x80176B1Cu)), 0)) return 0;
    const u32 S = ctx->gpr[1], T = S - 112u, r2 = ctx->gpr[2], r13 = ctx->gpr[13], LR = ctx->lr;
    const u32 out = ctx->gpr[3], mid = ctx->gpr[4], index = ctx->gpr[5], p = ctx->gpr[6], q = ctx->gpr[7], g = ctx->gpr[8], mtx = ctx->gpr[9], mat = ctx->gpr[10];
    /* what is written: the frame, out and mid; what is read must not be under them */
    if (__builtin_expect(((S | out | mid | p | q | mtx) & 3u) || !t1_ram(T - 16u, 136u) || !t1_ram(out, 12u) || !t1_ram(mid, 12u) || !t1_ram(p, 28u) || !t1_ram(q, 12u) ||
                         !t1_ram(mat, 68u) || !t1_ram(g, 52u) || !t1_ram(r2 - 6516u, 8u) || !t1_ram(r13 - 27760u, 24u) || !t1_ram(mtx, 64u), 0)) return 0;
    if (__builtin_expect(!(t1_apart(out, 12u, mid, 12u) && t1_apart(out, 12u, p, 28u) && t1_apart(out, 12u, q, 12u) && t1_apart(mid, 12u, p, 28u) && t1_apart(mid, 12u, q, 12u) &&
                           t1_apart(out, 12u, mtx, 64u) && t1_apart(mid, 12u, mtx, 64u) && t1_apart(out, 12u, mat, 68u) && t1_apart(mid, 12u, mat, 68u) &&
                           t1_apart(out, 12u, g, 52u) && t1_apart(mid, 12u, g, 52u) && t1_apart(out, 12u, r2 - 6516u, 8u) && t1_apart(mid, 12u, r2 - 6516u, 8u) &&
                           t1_apart(out, 12u, r13 - 27760u, 24u) && t1_apart(mid, 12u, r13 - 27760u, 24u)), 0)) return 0;
    {
        const u32 fr = T - 16u, fn = 136u;
        /* out and mid sit in the caller's frame, above this one */
        if (__builtin_expect(!(t1_apart(fr, fn, out, 12u) && t1_apart(fr, fn, mid, 12u) && t1_apart(fr, fn, p, 28u) && t1_apart(fr, fn, q, 12u) && t1_apart(fr, fn, mtx, 64u) &&
                               t1_apart(fr, fn, mat, 68u) && t1_apart(fr, fn, g, 52u) && t1_apart(fr, fn, r2 - 6516u, 8u) && t1_apart(fr, fn, r13 - 27760u, 24u)), 0)) return 0;
    }
    /* ---- all values first ---- */
    t1_matrix m;
    __m128 a, b;
    if (__builtin_expect(!t1_matrix_load(mtx, &m), 0)) return 0;
    const __m128 vp = t1_xyz1(t1_bits(t1_ptr(p)));
    const __m128 vq = t1_xyz1(t1_swap(_mm_unpacklo_epi64(_mm_loadl_epi64((const __m128i*)t1_ptr(q)), _mm_cvtsi32_si128((int)__builtin_bswap32(mem_read32(ctx, q + 8u))))));
    const f32 K = t1_f32(mem_read32(ctx, r2 - 6516u));
    if (__builtin_expect(t1_any(_mm_or_si128(t1_odd(vp), t1_odd(vq))) || t1_odd1(K), 0)) return 0;
    __m128i tiny = _mm_setzero_si128();
    a = t1_chk(_mm_fmadd_ps(m.r[2], T1_DUP(vp, 2), t1_chk(_mm_fmadd_ps(m.r[1], T1_DUP(vp, 1), t1_chk(_mm_fmadd_ps(m.r[0], T1_DUP(vp, 0), m.r[3]), &tiny)), &tiny)), &tiny);
    const __m128 sum = t1_chk(_mm_add_ps(vp, vq), &tiny);
    b = t1_chk(_mm_fmadd_ps(m.r[2], T1_DUP(sum, 2), t1_chk(_mm_fmadd_ps(m.r[1], T1_DUP(sum, 1), t1_chk(_mm_fmadd_ps(m.r[0], T1_DUP(sum, 0), m.r[3]), &tiny)), &tiny)), &tiny);
    if (__builtin_expect(t1_any(tiny), 0)) return 0;
    const f64 az = t1_lane(a, 2), bz = t1_lane(b, 2);
    if (__builtin_expect(az == 0.0 || bz == 0.0, 0)) return 0;                                       /* the divide's rules */
    f64 inv, f24, f28, n16, n20, dx, dy, t0, t1, len;
    const u32 fpscr0 = ctx->fpscr;
    const f64 keep0 = ctx->fpr[0], keep2 = ctx->fpr[2], keep6 = ctx->fpr[6], keep6p = ctx->ps1[6];
    t1_fprf(ctx, (f32)az);
#define T1E_DIV(dst, x, y) do { ctx->fpr[2] = (x); ctx->fpr[0] = (y); const f64 v_ = ctx->fpr[2] / ctx->fpr[0]; \
        if (__builtin_expect((ppc_f64_bits_(v_) & 0x7FF0000000000000ull) == 0x7FF0000000000000ull, 0)) goto odd; \
        ppc_single_result_(ctx, 6, v_); (dst) = ctx->fpr[6]; } while (0)
    T1E_DIV(inv, (f64)K, az);
    T1E_F(f24, (f64)t1_lane(a, 0), inv, fmuls);
    T1E_F(f28, (f64)t1_lane(a, 1), inv, fmuls);
    t1_fprf(ctx, (f32)bz);
    T1E_DIV(inv, (f64)K, bz);
    T1E_F(n16, (f64)t1_lane(b, 0), inv, fmuls);
    T1E_F(n20, (f64)t1_lane(b, 1), inv, fmuls);
    T1E_F(dx, n16, f24, fsubs);
    T1E_F(dy, n20, f28, fsubs);
    /* 801E14CC */
    T1E_F(t0, dx, dx, fmuls);
    T1E_F(t1, dy, dy, fmuls);
    T1E_F(len, t0, t1, fadds);
    u32 bits = cgs_f32_to_bits(len), r3 = T + 8u, r4 = T + 52u, r0 = bits;
    const u32 zero = bits == 0u;
    const f64 lenv = len, sqx = t0;
    (void)sqx; (void)lenv;
    if (!zero) {
        const u32 table = mem_read32(ctx, mem_read32(ctx, r13 - 27740u) + mem_read32(ctx, r13 - 27760u));
        r4 = bits + 2048u;
        const u32 at = nimbus_rotl32(r4, 22u) & 0x00003FFCu;
        r4 = nimbus_rotl32(r4, 31u) & 0x3FC00000u;
        r0 = r4 + mem_read32(ctx, table + at);
        r3 = table;
        bits = r0;
    }
    const f64 il = cgs_f32_from_bits(bits), lim = t1e_lfs(ctx, r2 - 6512u);
    if (__builtin_expect(!(il == il && lim == lim), 0)) goto odd;
    const u32 k = il < lim ? 8u : il > lim ? 4u : 2u;
    const u32 fpscr1 = ctx->fpscr;
    ctx->fpscr = (ctx->fpscr & ~(0xFu << 12)) | (k << 12);
    f64 w = t1e_lfs(ctx, mat + 64u);
    s64 cost = 9 + 9 + 12 + 25 + 42 + 25 + 34 + 13 + (zero ? 0 : 13) + 3 + 39 + 9 + 5;
    if (k == 4u) {
        ctx->fpr[2] = w; ctx->fpr[0] = il;
        const f64 v_ = w / il;
        if (__builtin_expect((ppc_f64_bits_(v_) & 0x7FF0000000000000ull) == 0x7FF0000000000000ull, 0)) goto odd;
        ppc_single_result_(ctx, 6, v_);
        w = ctx->fpr[6];
        cost += 17;
    }
    (void)fpscr1;
    {
        f64 z, f3, f4, f2, f1, x, y;
        const f64 c60 = t1e_lfs(ctx, mat + 60u), c56 = t1e_lfs(ctx, mat + 56u), c52 = t1e_lfs(ctx, mat + 52u);
        const u32 weights = mem_read32(ctx, g + 48u), off = nimbus_rotl32(index, 2u) & 0x0003FFFCu;
        if (__builtin_expect(!t1_ram(weights + off, 4u) || !t1_apart(weights + off, 4u, T - 16u, 136u) || !t1_apart(weights + off, 4u, out, 12u) || !t1_apart(weights + off, 4u, mid, 12u), 0)) goto odd;
        f4 = t1e_lfs(ctx, weights + off);
        T1E_F(z, bz, c60, fsubs);
        if (__builtin_expect(!__builtin_isfinite(c56) || !__builtin_isfinite(c52) || !cgfv_fma(ctx, c56, z, c52, true, false, false, &f3) || !__builtin_isfinite(f3), 0)) goto odd;
        T1E_F(f3, f4, f3, fmuls);
        T1E_F(w, w, f3, fmuls);
        T1E_F(f2, dx, w, fmuls);
        T1E_F(f1, dy, w, fmuls);
        T1E_F(x, f24, f2, fadds);
        T1E_F(y, f28, f1, fadds);
        /* ---- nothing can refuse any more: memory, then registers ---- */
        f64 x2, y2;
        const f64 zout = cgs_f32_from_bits(cgs_f32_to_bits(az));
        const f64 xs = cgs_f32_from_bits(cgs_f32_to_bits(x)), ys = cgs_f32_from_bits(cgs_f32_to_bits(y));
        T1E_F(x2, xs, zout, fmuls);
        T1E_F(y2, ys, zout, fmuls);
        const __m128i after = _mm_set_epi32(0, (int)mem_read32(ctx, T + 52u), (int)mem_read32(ctx, T + 48u), (int)mem_read32(ctx, T + 44u));
        mem_write32_nogp(ctx, T, S);
        mem_write32_nogp(ctx, S + 4u, LR);
        for (u32 r = 31; r >= 30u; r--) {
            const u32 at = r == 31u ? T + 96u : T + 80u;
            mem_write64(ctx, at, ppc_f64_bits_(ctx->fpr[r]));
            cgps_storef2(ctx, at + 8u, ctx->fpr[r], ctx->ps1[r]);
        }
        for (u32 r = 24; r < 32u; r++) mem_write32_nogp(ctx, T + 48u + 4u * (r - 24u), ctx->gpr[r]);
        t1_store3(t1_ptr(out), a);
        t1e_stfs(ctx, T + 24u, f24); t1e_stfs(ctx, T + 28u, f28);
        t1_store3(t1_ptr(T + 32u), sum);
        const __m128i vec = _mm_set_epi32(0, (int)mem_read32(ctx, T + 52u), (int)mem_read32(ctx, T + 48u), (int)mem_read32(ctx, T + 44u));
        (void)after;
        mem_write32_nogp(ctx, mid + 8u, cgs_f32_to_bits(az));
        mem_write32_nogp(ctx, mid, cgs_f32_to_bits(x2));
        mem_write32_nogp(ctx, mid + 4u, cgs_f32_to_bits(y2));
        t1e_stfs(ctx, T + 16u, n16); t1e_stfs(ctx, T + 20u, n20);
        t1e_stfs(ctx, T + 8u, f2); t1e_stfs(ctx, T + 12u, f1);
        mem_write32_nogp(ctx, T - 16u, T);
        mem_write32_nogp(ctx, T - 8u, bits);
        t1_set1(ctx, 0, (f32)y2, (f32)y2); t1_set1(ctx, 1, (f32)ys, (f32)ys); t1_set1(ctx, 2, (f32)f2, (f32)f2); t1_set1(ctx, 3, (f32)f3, (f32)f3); t1_set1(ctx, 4, (f32)f4, (f32)f4);
        ctx->fpr[4] = ctx->ps1[4] = f4;
        ctx->fpr[5] = t1_lane(m.r[2], 2); ctx->ps1[5] = 1.0;
        t1_set2(ctx, 6, 7, m.r[3]);
        t1_vector_regs(ctx, vec);
        t1_set2(ctx, 10, 11, b);
        ctx->ps1[31] = nimbus_psq_f32(mem_read32(ctx, T + 108u)); ctx->ps1[30] = nimbus_psq_f32(mem_read32(ctx, T + 92u));
        ctx->gpr[0] = LR; ctx->gpr[3] = weights; ctx->gpr[4] = r4; ctx->gpr[5] = mid + 8u; ctx->gpr[6] = mtx; ctx->gpr[11] = T + 80u;
        ctx->ctr = 0u;
        ctx->cr = (ctx->cr & 0x0FFFFFFFu) | k << 28;
        ctx->pc = LR & ~3u;
        ctx->downcount -= cost;
        (void)r0; (void)r3;
        return 1;
    }
odd:
    ctx->fpscr = fpscr0; ctx->fpr[0] = keep0; ctx->fpr[2] = keep2; ctx->fpr[6] = keep6; ctx->ps1[6] = keep6p;
    return 0;
}
#endif
