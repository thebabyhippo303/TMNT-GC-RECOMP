/* SPDX-License-Identifier: GPL-3.0-only */
/* ---- GTFEA4: the three loops of the shadow outline (8020B7FC) ----
 * 1  8020B8F0: the light-to-point vector of every point        2  8020B970: which faces the light sees
 * 3  8020BB64: the edges, up to one between a lit and an unlit face (that one is the lifted code's)
 * They start and end with the registers in ctx. */
#ifdef TMNT1_PS
T1P u32 t1_cmp(s32 a, s32 b, u32 xer) { return (a < b ? 8u : a > b ? 4u : 2u) | (xer >> 31); }
static __attribute__((noinline)) int tmnt1_light(CPUState* ctx) {
    const u32 r1 = ctx->gpr[1], r13 = ctx->gpr[13], g = ctx->gpr[24];
    u32 i = ctx->gpr[5], src = ctx->gpr[6], off = ctx->gpr[7];
    const s32 n = (s32)mem_read32(ctx, g);
    s64 dc = ctx->downcount;
    if ((s32)i < 0 || (s32)i >= n || n > 0x10000 || off != 12u * i || !tmnt1_ps_ready(ctx)) return T1P_NONE;
    const u32 dst = mem_read32(ctx, r13 - 27480u), left = (u32)n - i;
    if (((src | dst | r1) & 3u) || !t1_ram(src, 12u * left + 4u) || !t1_ram(dst, 12u * (u32)n) || !t1_ram(r1 + 20u, 16u) || !t1_ram(r13 - 27480u, 4u) || !t1_ram(g, 4u) ||
        !t1_apart(dst, 12u * (u32)n, r1 + 20u, 12u) || !t1_apart(dst, 12u * (u32)n, r13 - 27480u, 4u) || !t1_apart(dst, 12u * (u32)n, g, 4u)) return T1P_NONE;
    const __m128 light = t1_xyz1(t1_bits(t1_ptr(r1 + 20u)));
    if (t1_any(t1_odd(light))) return T1P_NONE;
    __m128 v = light, d = light;
    int end;
    const u32 first = i;
    for (;;) {
        dc -= 3;
        if ((s32)i >= n) { end = T1P_DONE; break; }
        if (dc <= -(s64)CG_LOOP_BUDGET) { end = T1P_LEFT; break; }
        const __m128 p = t1_xyz1(t1_bits(t1_ptr(src)));
        if (__builtin_expect(t1_any(t1_odd(p)), 0)) { dc += 3; end = T1P_LIFTED; break; }
        const __m128 d0 = _mm_sub_ps(light, p);
        if (__builtin_expect(t1_any(t1_tiny(d0)), 0)) { dc += 3; end = T1P_LIFTED; break; }
        v = p; d = d0;
        t1_store3(t1_ptr(dst + 12u * i), d);
        src += 12u; i++; dc -= 20;
    }
    if (i == first && end == T1P_LIFTED) return T1P_NONE;
    if (i != first) {
        ctx->gpr[3] = dst; ctx->gpr[4] = dst; ctx->gpr[5] = i; ctx->gpr[6] = src; ctx->gpr[7] = 12u * i;
        t1_set1(ctx, 0, t1_lane(d, 2), t1_lane(d, 2)); t1_set1(ctx, 1, t1_lane(light, 2), t1_lane(light, 2)); t1_set1(ctx, 2, t1_lane(light, 1), t1_lane(light, 1));
    }
    (void)v;
    if (end != T1P_LIFTED) { ctx->gpr[0] = (u32)n; ctx->cr = (ctx->cr & 0x0FFFFFFFu) | t1_cmp((s32)i, n, ctx->xer) << 28; }
    else ctx->gpr[0] = 12u * (i - 1u) + 8u;
    if (end == T1P_LEFT) ctx->pc = 0x8020B8A0u;
    ctx->downcount = dc;
    return end;
}
static __attribute__((noinline)) int tmnt1_faces(CPUState* ctx) {
    const u32 r13 = ctx->gpr[13], r2 = ctx->gpr[2], g = ctx->gpr[24];
    u32 i = ctx->gpr[8], idx = ctx->gpr[5], nor = ctx->gpr[6];
    if (!t1_ram(g, 112u) || !tmnt1_ps_ready(ctx)) return T1P_NONE;
    const s32 n = (s32)mem_read32(ctx, g + 4u);
    s64 dc = ctx->downcount;
    if ((s32)i < 0 || (s32)i >= n || n > 0x10000 || idx != 6u * i || nor != 12u * i) return T1P_NONE;
    const u32 faces = mem_read32(ctx, g + 8u), normals = mem_read32(ctx, g + 108u), vec = mem_read32(ctx, r13 - 27480u), lit = mem_read32(ctx, r13 - 27476u), un = (u32)n;
    const f32 lim = t1_f32(mem_read32(ctx, r2 - 6520u));
    if (((normals | vec) & 3u) || !t1_ram(faces, 6u * un) || !t1_ram(normals, 12u * un + 4u) || !t1_ram(lit, un) || !t1_ram(vec, 16u) || !t1_ram(r13 - 27480u, 8u) || !t1_ram(r2 - 6520u, 4u) || t1_odd1(lim) ||
        !t1_apart(lit, un, g, 112u) || !t1_apart(lit, un, faces, 6u * un) || !t1_apart(lit, un, normals, 12u * un) || !t1_apart(lit, un, r13 - 27480u, 8u) || !t1_apart(lit, un, r2 - 6520u, 4u)) return T1P_NONE;
    const u8 *const fp = t1_ptr(faces), *const np = t1_ptr(normals);
    u8* const out = t1_ptr(lit);
    const u32 voff = nimbus_ppc_ram_offset(vec), loff = nimbus_ppc_ram_offset(lit);
    const u32 first = i;
    u32 cls = 0u, vi = 0u;
    __m128 a = _mm_setzero_ps(), b = a;
    f32 dot = 0;
    int end;
    for (;;) {
        dc -= 3;
        if ((s32)i >= n) { end = T1P_DONE; break; }
        if (dc <= -(s64)CG_LOOP_BUDGET) { end = T1P_LEFT; break; }
        const u32 w = (u32)fp[6u * i] << 8 | fp[6u * i + 1u], at = voff + 12u * w;
        /* the vectors stay clear of the flags being written */
        if (__builtin_expect(at > NIMBUS_FIXED_RAM_SIZE - 16u || (at + 12u > loff && at < loff + un), 0)) { dc += 3; end = T1P_LIFTED; break; }
        const __m128 x = t1_xyz1(t1_bits(np + 12u * i)), y = t1_xyz1(t1_bits(NIMBUS_FIXED_RAM + at));
        if (__builtin_expect(t1_any(_mm_or_si128(t1_odd(x), t1_odd(y))), 0)) { dc += 3; end = T1P_LIFTED; break; }
        const __m128 m = _mm_mul_ps(x, y);
        /* the two fused steps in double: one that lands halfway between two singles is the lifted code's (it notes that in FPSCR) */
        const f64 s1 = __builtin_fma((f64)t1_lane(x, 0), (f64)t1_lane(y, 0), (f64)t1_lane(m, 1));
        const f64 s2 = __builtin_fma((f64)t1_lane(x, 2), (f64)t1_lane(y, 2), (f64)(f32)s1);
        if (__builtin_expect((ppc_f64_bits_(s1) & 0x1FFFFFFFu) == 0x10000000u || (ppc_f64_bits_(s2) & 0x1FFFFFFFu) == 0x10000000u ||
                             t1_any(t1_tiny(_mm_set_ps(0.0f, (f32)s2, (f32)s1, t1_lane(m, 1)))), 0)) { dc += 3; end = T1P_LIFTED; break; }
        a = x; b = y; vi = w;
        dot = (f32)s2;
        const u32 k = dot < lim ? 8u : dot > lim ? 4u : 2u;
        cls = k;
        out[i] = (u8)(k >> 2 & 1u);
        i++; dc -= 27;
    }
    if (i == first) return T1P_NONE;
    ctx->gpr[3] = lit; ctx->gpr[4] = vec; ctx->gpr[5] = 6u * i; ctx->gpr[6] = 12u * i; ctx->gpr[7] = normals + 12u * (i - 1u); ctx->gpr[8] = i;
    (void)vi;
    t1_set1(ctx, 0, lim, lim); t1_set1(ctx, 1, dot, dot); t1_set1(ctx, 2, t1_lane(b, 2), t1_lane(b, 2)); t1_set1(ctx, 3, t1_lane(b, 0), t1_lane(b, 0));
    t1_set1(ctx, 4, t1_lane(a, 0), t1_lane(a, 0)); t1_set1(ctx, 5, t1_lane(a, 2), t1_lane(a, 2));
    ctx->fpscr = (ctx->fpscr & ~(0xFu << 12)) | cls << 12;
    if (end != T1P_LIFTED) { ctx->gpr[0] = un; ctx->cr = (ctx->cr & 0x0FFFFFFFu) | t1_cmp((s32)i, n, ctx->xer) << 28; }
    else { ctx->gpr[0] = cls >> 2 & 1u; ctx->cr = (ctx->cr & 0x0FFFFFFFu) | cls << 28; }
    if (end == T1P_LEFT) ctx->pc = 0x8020B90Cu;
    ctx->downcount = dc;
    return end;
}
/* T1P_DONE: no edge left, go on at 8020BB70; T1P_LIFTED: an outline edge, go on at 8020B9D0  */
static __attribute__((noinline)) int tmnt1_edges(CPUState* ctx) {
    const u32 r13 = ctx->gpr[13], g = ctx->gpr[24], xer = ctx->xer;
    u32 i = ctx->gpr[29], b = ctx->gpr[30], o = ctx->gpr[31], r0, r3 = ctx->gpr[3], r4 = ctx->gpr[4], r6 = ctx->gpr[6];
    if (!t1_ram(g, 48u) || !t1_ram(r13 - 27476u, 4u)) return T1P_NONE;
    const u32 n = mem_read32(ctx, g + 36u), edges = mem_read32(ctx, g + 44u), lit = mem_read32(ctx, r13 - 27476u);
    if ((s32)i < 0 || (s32)n < 0 || n > 0x10000u || i > n || o != 16u * i || !t1_ram(edges, 16u * n + 1u) || !t1_ram(lit, 0x10000u)) return T1P_NONE;
    const u8 *const e = t1_ptr(edges), *const f = t1_ptr(lit);
    s64 dc = ctx->downcount;
    u32 cr0;
    int end;
    for (;;) {
        dc -= 3;
        r0 = n; cr0 = t1_cmp((s32)i, (s32)n, xer);
        if (i >= n) { end = T1P_DONE; break; }
        if (dc <= -(s64)CG_LOOP_BUDGET) { end = T1P_LEFT; ctx->pc = 0x8020B9A4u; break; }
        dc -= 5;
        const u8* const x = e + 16u * i;
        const u32 h1 = (u32)x[6] << 8 | x[7];
        r6 = edges + o;
        if (h1 == 0xFFFFu) { r0 = h1; cr0 = 2u | xer >> 31; }
        else {
            dc -= 6;
            r4 = lit; r0 = f[h1]; r3 = f[(u32)x[4] << 8 | x[5]];
            cr0 = (r3 < r0 ? 8u : r3 > r0 ? 4u : 2u) | xer >> 31;
            if (r3 != r0) { end = T1P_LIFTED; break; }
        }
        o += 16u; b += 2u; i++; dc -= 3;
    }
    ctx->gpr[0] = r0; ctx->gpr[3] = r3; ctx->gpr[4] = r4; ctx->gpr[6] = r6; ctx->gpr[29] = i; ctx->gpr[30] = b; ctx->gpr[31] = o;
    ctx->cr = (ctx->cr & 0x0FFFFFFFu) | cr0 << 28;
    ctx->downcount = dc;
    return end;
}
#endif
