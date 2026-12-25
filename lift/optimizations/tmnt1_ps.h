/* SPDX-License-Identifier: GPL-3.0-only */
/* tmnt1_ps.h - GTFEA4: the vector loops of the shadow, skinning and movie code, and the register save helpers.
 *
 * The lifted code computes a paired single as two doubles, rounds each to single, and writes registers and FPSCR after
 * every instruction. Here every value is a single from the start: four lanes at a time give the same bits, because
 *   - add, sub and mul of singles in double, then rounded to single, is the single operation;
 *   - ps_madd rounds the exact a * c + b once to single, which is the host's fused single operation;
 *   - a denormal result of a fused step may round twice: it goes to the lifted code. Paired stores write denormals as zero.
 * tmnt1_ps_ready() checks the modes. Inputs that are denormal, not finite or huge go to the lifted code, from the top of
 * the pass they appear in, so no NaN or overflow rule is needed here. Every way out leaves the lifted code's registers,
 * cycle count and pc. */
#include "sagas_dc.h"
#include "nimbus_fp_inline.h"
#include "cg_ps.h"
#ifndef TMNT1_PS_H
#define TMNT1_PS_H

/* ---- _savegpr_N / _restgpr_N / _savefpr_N / _restfpr_N ----
 * The lift has one function for each register, each running into the next: no call of one ever returned to its caller's
 * thunk, so every call went back to the host and came forward again one register at a time. Here one call does it all. */
static inline __attribute__((always_inline)) void tmnt1_gprs(CPUState* ctx, u32 first, int restore) {
    const u32 base = ctx->gpr[11] - 4u * (32u - first);
    for (u32 r = first; r < 32u; r++) {
        if (restore) ctx->gpr[r] = mem_read32(ctx, base + 4u * (r - first));
        else mem_write32_nogp(ctx, base + 4u * (r - first), ctx->gpr[r]);
    }
    ctx->downcount -= (s64)(32u - first) + 1;
    ctx->pc = ctx->lr & ~3u;
}
#define TMNT1_GPR_HELPER(addr, first, restore, lifted)                                                                  \
    void func_##addr(CPUState* ctx) {                                                                                   \
        if (__builtin_expect(ctx->pc == 0x##addr##u, 1)) tmnt1_gprs(ctx, (first), (restore));                           \
        else lifted(ctx);                                                                                               \
    }

#if defined(NIMBUS_FP_PAIRS) && defined(NIMBUS_NO_FASTMEM)
#define TMNT1_PS 1

#define T1P static inline __attribute__((always_inline))
enum { T1P_NONE = -1, T1P_LIFTED = 0, T1P_LEFT = 1, T1P_DONE = 2 };   /* nothing done / go on in the lifted code / return / loop finished */

T1P int tmnt1_ps_ready(const CPUState* ctx) {
    /* FP on, round to nearest. The host either flushes denormals both ways or not at all: not at all is the game (the lifted
       code sets FPSCR[NI] and leaves the host's own mode alone). A kernel must give the lifted result in both. */
    const u32 csr = _mm_getcsr();
    return (ctx->msr & 0x2000u) && (ctx->fpscr & 3u) == 0u && (csr & 0x6000u) == 0u && ((csr & 0x8040u) == 0u || (csr & 0x8040u) == 0x8040u);
}
T1P int tmnt1_ps_float(CPUState* ctx) { return cgps_float_load(ctx, 0, false) && cgps_float_store(ctx, 0, false); }
T1P int t1_ram(u32 ea, u32 n) { return nimbus_ppc_ram_offset(ea) <= NIMBUS_FIXED_RAM_SIZE - n; }
T1P u8* t1_ptr(u32 ea) { return NIMBUS_FIXED_RAM + nimbus_ppc_ram_offset(ea); }
/* two RAM ranges share no byte */
T1P int t1_apart(u32 a, u32 n, u32 b, u32 m) {
    const u32 x = nimbus_ppc_ram_offset(a), y = nimbus_ppc_ram_offset(b);
    return x + n <= y || y + m <= x;
}
T1P __m128i t1_swap(__m128i v) {
    return _mm_shuffle_epi8(v, _mm_set_epi8(12, 13, 14, 15, 8, 9, 10, 11, 4, 5, 6, 7, 0, 1, 2, 3));
}
T1P __m128i t1_bits(const u8* p) { return t1_swap(_mm_loadu_si128((const __m128i*)p)); }
/* three floats and 1.0: the pair (x, y) and the single load (z, 1.0) next to each other */
T1P __m128 t1_xyz1(__m128i bits) { return _mm_blend_ps(_mm_castsi128_ps(bits), _mm_set1_ps(1.0f), 8); }
/* lanes that need the lifted code: denormal, not finite, or 2^40 and more */
T1P __m128i t1_odd(__m128 v) {
    const __m128i mag = _mm_and_si128(_mm_castps_si128(v), _mm_set1_epi32(0x7FFFFFFF));
    return _mm_or_si128(_mm_cmpgt_epi32(mag, _mm_set1_epi32(0x537FFFFF)),
                        _mm_and_si128(_mm_cmpgt_epi32(_mm_set1_epi32(0x00800000), mag), _mm_cmpgt_epi32(mag, _mm_setzero_si128())));
}
/* denormal lanes only */
T1P __m128i t1_tiny(__m128 v) {
    const __m128i mag = _mm_and_si128(_mm_castps_si128(v), _mm_set1_epi32(0x7FFFFFFF));
    return _mm_and_si128(_mm_cmpgt_epi32(_mm_set1_epi32(0x00800000), mag), _mm_cmpgt_epi32(mag, _mm_setzero_si128()));
}
T1P __m128 t1_chk(__m128 v, __m128i* tiny) { *tiny = _mm_or_si128(*tiny, t1_tiny(v)); return v; }
T1P int t1_any(__m128i v) { return !_mm_testz_si128(v, v); }
T1P int t1_odd1(f32 v) { return t1_any(t1_odd(_mm_set_ss(v))); }
T1P void t1_store3(u8* p, __m128 v) {
    const __m128i b = t1_swap(_mm_castps_si128(v));
    const u32 z = (u32)_mm_extract_epi32(b, 2);
    _mm_storel_epi64((__m128i*)p, b);
    memcpy(p + 8, &z, 4u);
}
/* registers fa, fb = the low and the high pair of v */
T1P void t1_set2(CPUState* ctx, unsigned a, unsigned b, __m128 v) {
    const __m128d lo = _mm_cvtps_pd(v), hi = _mm_cvtps_pd(_mm_movehl_ps(v, v));
    _mm_storel_pd(&ctx->fpr[a], lo); _mm_storeh_pd(&ctx->ps1[a], lo);
    _mm_storel_pd(&ctx->fpr[b], hi); _mm_storeh_pd(&ctx->ps1[b], hi);
}
T1P void t1_set1(CPUState* ctx, unsigned a, f32 v0, f32 v1) { ctx->fpr[a] = v0; ctx->ps1[a] = v1; }
T1P f32 t1_lane(__m128 v, int i) { return i == 0 ? _mm_cvtss_f32(v) : i == 1 ? _mm_cvtss_f32(_mm_movehdup_ps(v)) : _mm_cvtss_f32(_mm_movehl_ps(v, v)); }
T1P void t1_fprf(CPUState* ctx, f32 v) { ctx->fpscr = nimbus_fp_set_fprf(ctx->fpscr, nimbus_ppc_classify_f32_(v)); }
T1P f32 t1_f32(u32 bits) { f32 f; memcpy(&f, &bits, 4u); return f; }
#define T1_DUP(v, i) _mm_shuffle_ps((v), (v), _MM_SHUFFLE(i, i, i, i))

/* ---- 801E1644: points through a matrix ---- */
/* registers f8, f9 = a vector as the loads leave it, whatever its bits are */
T1P void t1_vector_regs(CPUState* ctx, __m128i raw) {
    ctx->fpr[8] = nimbus_psq_f32((u32)_mm_cvtsi128_si32(raw)); ctx->ps1[8] = nimbus_psq_f32((u32)_mm_extract_epi32(raw, 1));
    ctx->fpr[9] = nimbus_psq_f32((u32)_mm_extract_epi32(raw, 2)); ctx->ps1[9] = 1.0;
}
static __attribute__((noinline, unused)) int tmnt1_points(CPUState* ctx) {
    const int head = ctx->pc == 0x801E1674u;
    if (__builtin_expect(!(tmnt1_ps_ready(ctx) && tmnt1_ps_float(ctx)), 0)) return T1P_LIFTED;
    s64 dc = ctx->downcount;
    u32 n, src, dst;
    __m128 r0, r1, r2, r3;
    __m128i raw;
    if (!head) {
        const u32 m = ctx->gpr[6];
        n = ctx->gpr[5]; src = ctx->gpr[4]; dst = ctx->gpr[3];
        if (__builtin_expect(n - 1u >= 0x10000u || ((m | src | dst) & 3u) || !t1_ram(m, 64u), 0)) return T1P_LIFTED;
        const u8* const p = t1_ptr(m);
        r0 = t1_xyz1(t1_bits(p)); r1 = t1_xyz1(t1_bits(p + 16)); r2 = t1_xyz1(t1_bits(p + 32)); r3 = t1_xyz1(t1_bits(p + 48));
        dc -= 13;
    } else {   /* back after a slice: the matrix and the vector are in the registers */
        n = ctx->ctr; src = ctx->gpr[4] - 8u; dst = ctx->gpr[5] + 4u;
        if (__builtin_expect(n - 1u >= 0x10000u || ((src | dst) & 3u), 0)) return T1P_LIFTED;
#define T1_BACK(a, b) _mm_set_ps((f32)ctx->ps1[b], (f32)ctx->fpr[b], (f32)ctx->ps1[a], (f32)ctx->fpr[a])
#define T1_SAME(v, a, b) (t1_lane(v, 0) == ctx->fpr[a] && t1_lane(v, 1) == ctx->ps1[a] && t1_lane(v, 2) == ctx->fpr[b] && ctx->ps1[b] == 1.0)
        r0 = T1_BACK(0, 1); r1 = T1_BACK(2, 3); r2 = T1_BACK(4, 5); r3 = T1_BACK(6, 7);
        const __m128 v = T1_BACK(8, 9);
        if (!(T1_SAME(r0, 0, 1) && T1_SAME(r1, 2, 3) && T1_SAME(r2, 4, 5) && T1_SAME(r3, 6, 7) && T1_SAME(v, 8, 9))) return T1P_LIFTED;
        raw = _mm_castps_si128(v);
    }
    if (__builtin_expect(!t1_ram(src, 12u * n + 16u) || !t1_ram(dst, 12u * n), 0)) return T1P_LIFTED;
    if (__builtin_expect(t1_any(_mm_or_si128(_mm_or_si128(t1_odd(r0), t1_odd(r1)), _mm_or_si128(t1_odd(r2), t1_odd(r3)))), 0)) return T1P_LIFTED;
    const u8* s = t1_ptr(src);
    u8* d = t1_ptr(dst);
    if (!head) raw = t1_bits(s);
    __m128 out = _mm_setzero_ps();
    u32 i = 0;
    int end;
    for (;;) {
        const __m128 v = t1_xyz1(raw);
        if (__builtin_expect(t1_any(t1_odd(v)), 0)) {
            if (i == 0) return T1P_LIFTED;                                                       /* nothing done yet */
            end = T1P_LIFTED; break;
        }
        const __m128 s0 = _mm_fmadd_ps(r0, T1_DUP(v, 0), r3), s1 = _mm_fmadd_ps(r1, T1_DUP(v, 1), s0), s2 = _mm_fmadd_ps(r2, T1_DUP(v, 2), s1);
        if (__builtin_expect(t1_any(_mm_or_si128(_mm_or_si128(t1_tiny(s0), t1_tiny(s1)), t1_tiny(s2))), 0)) {
            if (i == 0) return T1P_LIFTED;
            end = T1P_LIFTED; break;
        }
        out = s2;
        s += 12;
        raw = t1_bits(s);                                                  /* the next vector is read before this one is written */
        t1_store3(d, out);
        d += 12;
        dc -= 11;
        if (++i == n) { end = T1P_DONE; break; }
        if (dc <= -(s64)CG_LOOP_BUDGET) { end = T1P_LEFT; break; }
    }
    if (!head) { t1_set2(ctx, 0, 1, r0); t1_set2(ctx, 2, 3, r1); t1_set2(ctx, 4, 5, r2); t1_set2(ctx, 6, 7, r3); }
    t1_vector_regs(ctx, raw);
    t1_set2(ctx, 10, 11, out);
    t1_fprf(ctx, t1_lane(out, 2));
    ctx->gpr[4] = src + 8u + 12u * i;
    ctx->gpr[5] = dst - 4u + 12u * i;
    ctx->ctr = n - i;
    if (end == T1P_DONE) { dc -= 1; ctx->pc = ctx->lr & ~3u; end = T1P_LEFT; } else ctx->pc = 0x801E1674u;
    ctx->downcount = dc;
    return end;
}
/* one point, for a caller that keeps the registers itself; 0: nothing done, the call has to be made */
typedef struct { __m128 r[4]; } t1_matrix;
T1P int t1_matrix_load(u32 m, t1_matrix* x) {
    if (!t1_ram(m, 64u) || (m & 3u)) return 0;
    const u8* const p = t1_ptr(m);
    for (int i = 0; i < 4; i++) x->r[i] = t1_xyz1(t1_bits(p + 16 * i));
    return !t1_any(_mm_or_si128(_mm_or_si128(t1_odd(x->r[0]), t1_odd(x->r[1])), _mm_or_si128(t1_odd(x->r[2]), t1_odd(x->r[3]))));
}
T1P int t1_point(const t1_matrix* m, u32 src, u32 dst, __m128i* next, __m128* out) {
    if (((src | dst) & 3u) || !t1_ram(src, 28u) || !t1_ram(dst, 12u)) return 0;
    const u8* const s = t1_ptr(src);
    const __m128 v = t1_xyz1(t1_bits(s));
    if (t1_any(t1_odd(v))) return 0;
    const __m128 s0 = _mm_fmadd_ps(m->r[0], T1_DUP(v, 0), m->r[3]), s1 = _mm_fmadd_ps(m->r[1], T1_DUP(v, 1), s0);
    *out = _mm_fmadd_ps(m->r[2], T1_DUP(v, 2), s1);
    if (t1_any(_mm_or_si128(_mm_or_si128(t1_tiny(s0), t1_tiny(s1)), t1_tiny(*out)))) return 0;
    *next = t1_bits(s + 12);
    t1_store3(t1_ptr(dst), *out);
    return 1;
}

/* ---- 8020916C: skinning with up to three matrices a vertex ---- */
T1P f32 t1_elem(u32 ea, u32 type, f32 scale) {
    const u8* const p = t1_ptr(ea);
    switch (type) {
    case 0: return t1_f32((u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]);
    case 4: return (f32)p[0] * scale;
    case 5: return (f32)(u16)(p[0] << 8 | p[1]) * scale;
    case 6: return (f32)(s8)p[0] * scale;
    default: return (f32)(s16)(u16)(p[0] << 8 | p[1]) * scale;
    }
}
T1P int t1_type_ok(u32 t) { return t == 0u || t >= 4u; }
#define T1_SKIN_HEAD 0x80209204u
static __attribute__((noinline, unused)) int tmnt1_skin(CPUState* ctx) {
    if (__builtin_expect(!(tmnt1_ps_ready(ctx) && tmnt1_ps_float(ctx)), 0)) return T1P_LIFTED;
    const u32 q5 = ctx->gqr[5], q6 = ctx->gqr[6], q7 = ctx->gqr[7];
    const u32 lp = NIMBUS_PSQ_LOAD_TYPE(q6), ln = NIMBUS_PSQ_LOAD_TYPE(q7), sp6 = NIMBUS_PSQ_STORE_TYPE(q6), sn = NIMBUS_PSQ_STORE_TYPE(q7);
    if (__builtin_expect(NIMBUS_PSQ_LOAD_TYPE(q5) != 4u || !t1_type_ok(lp) || !t1_type_ok(ln) || !t1_type_ok(sp6) || !t1_type_ok(sn), 0)) return T1P_LIFTED;
    s64 dc = ctx->downcount;
    u32 n, wp, ip, pp, np, op, on, sp = ctx->gpr[1];
    const u32 mats = ctx->gpr[4], ps = ctx->gpr[8], ns = ctx->gpr[9], gap = ctx->gpr[10];
    int same;   /* cr0 EQ: no separate normals to write */
    if (ctx->pc == 0x8020916Cu) {
        const u32 g = ctx->gpr[3], frame = sp - 172u;
        n = ctx->gpr[7];
        if (__builtin_expect((s32)n <= 0 || (sp & 3u) || !t1_ram(frame, 176u) || !t1_ram(g, 44u) || !t1_apart(frame, 172u, g + 28u, 16u), 0)) return T1P_LIFTED;
        ip = mem_read32(ctx, g + 40u) - 1u; wp = mem_read32(ctx, g + 36u) - 1u; pp = mem_read32(ctx, g + 28u); np = mem_read32(ctx, g + 32u);
        same = pp == np;
        const u32 cr0 = ((s32)pp < (s32)np ? 8u : same ? 2u : 4u) | ((ctx->xer >> 31) & 1u);
        op = ctx->gpr[5]; on = ctx->gpr[6];
        /* refuse before anything is written */
        if (__builtin_expect(n > 0x10000u || ps > 64u || ns > 64u || gap > 256u || (((lp ? 0u : pp | ps) | (ln ? 0u : np | ns | gap) | (sp6 ? 0u : op | ps) | (sn ? 0u : on | ns | gap) | mats) & 3u) ||
                             !t1_ram(mats, 0x4000u) || !t1_ram(wp, 3u * n + 1u) || !t1_ram(ip, 3u * n + 1u) || !t1_ram(pp, 3u * n * ps + 4u) ||
                             !t1_ram(np, n * (3u * ns + gap) + 4u) || !t1_ram(op, 3u * n * ps + 4u) || !t1_ram(on, n * (3u * ns + gap) + 4u) ||
                             !__builtin_isfinite(ctx->fpr[0]) || !__builtin_isfinite(ctx->ps1[0]), 0)) return T1P_LIFTED;
        mem_write32_nogp(ctx, frame, sp);
        for (u32 r = 14; r <= 30u; r++) mem_write64(ctx, frame + 8u + 8u * (r - 14u), ppc_f64_bits_(ctx->fpr[r]));
        static const u8 saved[6] = {14, 15, 16, 18, 19, 20};
        for (u32 k = 0; k < 6u; k++) mem_write32_nogp(ctx, frame + 144u + 4u * k, ctx->gpr[saved[k]]);
        sp = frame;
        ctx->gpr[1] = sp;
        ctx->cr = (ctx->cr & 0x0FFFFFFFu) | cr0 << 28;
        dc -= 39;
    } else {   /* 80209204, after a slice */
        n = ctx->ctr; ip = ctx->gpr[18]; wp = ctx->gpr[19]; pp = ctx->gpr[20] + ps; np = ctx->gpr[3] + ns; op = ctx->gpr[5] + ps; on = ctx->gpr[6] + ns;
        same = (ctx->cr >> 29) & 1u;
        if (__builtin_expect(n - 1u >= 0x10000u || ps > 64u || ns > 64u || gap > 256u || (((lp ? 0u : pp | ps) | (ln ? 0u : np | ns | gap) | (sp6 ? 0u : op | ps) | (sn ? 0u : on | ns | gap) | mats) & 3u) ||
                             !t1_ram(mats, 0x4000u) || !t1_ram(wp, 3u * n + 1u) || !t1_ram(ip, 3u * n + 1u) || !t1_ram(pp, 3u * n * ps + 4u) ||
                             !t1_ram(np, n * (3u * ns + gap) + 4u) || !t1_ram(op, 3u * n * ps + 4u) || !t1_ram(on, n * (3u * ns + gap) + 4u) ||
                             !__builtin_isfinite(ctx->fpr[0]) || !__builtin_isfinite(ctx->ps1[0]), 0)) return T1P_LIFTED;
    }
    const f32 wscale = (f32)nimbus_pow2(-NIMBUS_PSQ_LOAD_SCALE(q5)), pscale = (f32)nimbus_pow2(-NIMBUS_PSQ_LOAD_SCALE(q6)), nscale = (f32)nimbus_pow2(-NIMBUS_PSQ_LOAD_SCALE(q7));
    const s32 pout = NIMBUS_PSQ_STORE_SCALE(q6), nout = NIMBUS_PSQ_STORE_SCALE(q7);
    const u8* const mat = t1_ptr(mats);
    const int plain = lp == 0u && sp6 == 0u && ps == 4u, nplain = ln == 0u && sn == 0u && ns == 4u;
    const __m128 zero = _mm_setzero_ps();
    __m128 A0 = zero, A1 = zero, A2 = zero, P = zero, B0 = zero, B1 = zero, B2 = zero, Q = zero, N = zero, PS = zero, NS = zero, pos = zero, nrm = zero;
    f32 w0 = 0, w1 = 0, w2 = 0;
    u32 a14 = 0, a15 = 0, a16 = 0, cr5 = 0, cr6 = 0, i = 0;
    int end;
    for (;;) {
        /* ---- everything is read and looked at first ---- */
        const u8 *const w = t1_ptr(wp + 1u), *const x = t1_ptr(ip + 1u);
        const f32 v0 = (f32)w[0] * wscale, v1 = (f32)w[1] * wscale, v2 = (f32)w[2] * wscale;
        const u32 m0 = (u32)x[0] << 6, two = v1 > 0.0f, three = two && v2 > 0.0f;
        const u32 m1 = two ? (u32)x[1] << 6 : m0, m2 = three ? (u32)x[2] << 6 : two ? (u32)x[2] << 6 : m0;
        /* 80209240..: without a second weight both others are the first matrix; without a third only the last one is */
        const u32 mc = two && !(v2 > 0.0f) ? m0 : m2;
        __m128 p, q;
        if (plain) p = t1_xyz1(t1_bits(t1_ptr(pp)));
        else p = _mm_set_ps(1.0f, t1_elem(pp + 2u * ps, lp, pscale), t1_elem(pp + ps, lp, pscale), t1_elem(pp, lp, pscale));
        if (nplain) q = t1_xyz1(t1_bits(t1_ptr(np)));
        else q = _mm_set_ps(1.0f, t1_elem(np + 2u * ns, ln, nscale), t1_elem(np + ns, ln, nscale), t1_elem(np, ln, nscale));
        const __m128 a0 = t1_xyz1(t1_bits(mat + m0)), a1 = t1_xyz1(t1_bits(mat + m0 + 16)), a2 = t1_xyz1(t1_bits(mat + m0 + 32)), a3 = t1_xyz1(t1_bits(mat + m0 + 48));
        const __m128 b0 = t1_xyz1(t1_bits(mat + m1)), b1 = t1_xyz1(t1_bits(mat + m1 + 16)), b2 = t1_xyz1(t1_bits(mat + m1 + 32)), b3 = t1_xyz1(t1_bits(mat + m1 + 48));
        __m128i odd = _mm_or_si128(_mm_or_si128(t1_odd(p), t1_odd(q)), _mm_or_si128(_mm_or_si128(t1_odd(a0), t1_odd(a1)), _mm_or_si128(t1_odd(a2), t1_odd(a3))));
        odd = _mm_or_si128(odd, _mm_or_si128(_mm_or_si128(t1_odd(b0), t1_odd(b1)), _mm_or_si128(t1_odd(b2), t1_odd(b3))));
        __m128 c0 = zero, c1 = zero, c2 = zero, c3 = zero;
        if (two) {
            c0 = t1_xyz1(t1_bits(mat + mc)); c1 = t1_xyz1(t1_bits(mat + mc + 16)); c2 = t1_xyz1(t1_bits(mat + mc + 32)); c3 = t1_xyz1(t1_bits(mat + mc + 48));
            odd = _mm_or_si128(odd, _mm_or_si128(_mm_or_si128(t1_odd(c0), t1_odd(c1)), _mm_or_si128(t1_odd(c2), t1_odd(c3))));
        }
        if (__builtin_expect(t1_any(odd), 0)) { end = T1P_LIFTED; break; }
        /* ---- this vertex is done here (bail before committing if any step underflows to denormal) ---- */
        const __m128 px = T1_DUP(p, 0), py = T1_DUP(p, 1), pz = T1_DUP(p, 2), nx = T1_DUP(q, 0), ny = T1_DUP(q, 1), nz = T1_DUP(q, 2);
        __m128i tiny = _mm_setzero_si128();
#define T1_POS(r, s) t1_chk(_mm_fmadd_ps(r##2, pz, t1_chk(_mm_fmadd_ps(r##1, py, t1_chk(_mm_fmadd_ps(r##0, px, (s)), &tiny)), &tiny)), &tiny)
#define T1_NRM(r) t1_chk(_mm_fmadd_ps(r##2, nz, t1_chk(_mm_fmadd_ps(r##1, ny, t1_chk(_mm_mul_ps(r##0, nx), &tiny)), &tiny)), &tiny)
        __m128 A0_ = a0, A1_ = a1, A2_ = a2, Q_ = b3;
        __m128 P_ = T1_POS(a, a3), N_ = T1_NRM(a);
        __m128 PS_ = t1_chk(_mm_mul_ps(P_, _mm_set1_ps(v0)), &tiny), NS_ = t1_chk(_mm_mul_ps(N_, _mm_set1_ps(v0)), &tiny);
        s32 cost = 16 + 2 + 40 + 5 + 1 + (same ? 0 : 5);
        if (two) {
            Q_ = T1_POS(b, b3); N_ = T1_NRM(b);
            PS_ = t1_chk(_mm_fmadd_ps(Q_, _mm_set1_ps(v1), PS_), &tiny); NS_ = t1_chk(_mm_fmadd_ps(N_, _mm_set1_ps(v1), NS_), &tiny);
            A0_ = c0; A1_ = c1; A2_ = c2; P_ = c3;
            cost += 25;
            if (three) {
                P_ = T1_POS(c, c3); N_ = T1_NRM(c);
                PS_ = t1_chk(_mm_fmadd_ps(P_, _mm_set1_ps(v2), PS_), &tiny); NS_ = t1_chk(_mm_fmadd_ps(N_, _mm_set1_ps(v2), NS_), &tiny);
                cost += 16;
            }
        }
        if (__builtin_expect(t1_any(tiny), 0)) { end = T1P_LIFTED; break; }
        w0 = v0; w1 = v1; w2 = v2; pos = p; nrm = q;
        cr5 = two ? 4u : 2u; cr6 = v2 > 0.0f ? 4u : 2u;
        a14 = mats + m0; a15 = mats + m1; a16 = mats + (two ? mc : m0);
        A0 = A0_; A1 = A1_; A2 = A2_; B0 = b0; B1 = b1; B2 = b2; P = P_; Q = Q_; N = N_; PS = PS_; NS = NS_;
        if (plain) t1_store3(t1_ptr(op), PS);
        else for (int k = 0; k < 3; k++) nimbus_psq_store_value(ctx, op + ps * (u32)k, sp6, pout, (f64)t1_lane(PS, k));
        if (!same) {
            if (nplain) t1_store3(t1_ptr(on), NS);
            else for (int k = 0; k < 3; k++) nimbus_psq_store_value(ctx, on + ns * (u32)k, sn, nout, (f64)t1_lane(NS, k));
            N = _mm_shuffle_ps(NS, N, _MM_SHUFFLE(3, 2, 1, 1));   /* f24 = the second number twice */
            on += 3u * ns + gap;
        }
        wp += 3u; ip += 3u; pp += 3u * ps; np += 3u * ns + gap; op += 3u * ps;
        dc -= cost;
        i++;
        if (i == n) { end = T1P_DONE; break; }
        if (dc <= -(s64)CG_LOOP_BUDGET) { end = T1P_LEFT; break; }
    }
    ctx->gpr[18] = ip; ctx->gpr[19] = wp; ctx->gpr[20] = pp - ps; ctx->gpr[3] = np - ns; ctx->gpr[5] = op - ps; ctx->gpr[6] = on - ns;
    ctx->ctr = n - i;
    if (i) {
        ctx->gpr[14] = a14; ctx->gpr[15] = a15; ctx->gpr[16] = a16;
        ctx->cr = (ctx->cr & ~(0xFFu << 4)) | cr5 << 8 | cr6 << 4;
        t1_set2(ctx, 0, 1, A0); t1_set2(ctx, 2, 3, A1); t1_set2(ctx, 4, 5, A2); t1_set2(ctx, 6, 7, P);
        t1_set2(ctx, 8, 9, B0); t1_set2(ctx, 10, 11, B1); t1_set2(ctx, 12, 13, B2); t1_set2(ctx, 14, 15, Q);
        t1_set1(ctx, 14, t1_lane(PS, 1), t1_lane(PS, 1));
        for (u32 k = 0; k < 3u; k++) { t1_set1(ctx, 16u + k, t1_lane(pos, (int)k), 1.0f); t1_set1(ctx, 21u + k, t1_lane(nrm, (int)k), 1.0f); }
        t1_set2(ctx, 19, 20, PS); t1_set2(ctx, 24, 25, N); t1_set2(ctx, 26, 27, NS);
        t1_set1(ctx, 28, w0, 1.0f); t1_set1(ctx, 29, w1, 1.0f); t1_set1(ctx, 30, w2, 1.0f);
        t1_fprf(ctx, t1_lane(NS, 2));
    }
    ctx->pc = T1_SKIN_HEAD;
    if (end == T1P_DONE) {   /* 802093C4..: registers back, return */
        for (u32 r = 14; r <= 30u; r++) ctx->fpr[r] = nimbus_f64_from_bits(mem_read64(ctx, sp + 8u + 8u * (r - 14u)));
        static const u8 saved[6] = {14, 15, 16, 18, 19, 20};
        for (u32 k = 0; k < 6u; k++) ctx->gpr[saved[k]] = mem_read32(ctx, sp + 144u + 4u * k);
        ctx->gpr[1] = sp + 172u;
        ctx->pc = ctx->lr & ~3u;
        dc -= 26;
        end = T1P_LEFT;
    }
    ctx->downcount = dc;
    return end;
}
#elif defined(__x86_64__) && defined(__FMA__) && defined(NIMBUS_NO_FASTMEM)
#error "tmnt1_ps.h: the kernels would be left out of this build"
#endif /* pairs */
#endif
