/* SPDX-License-Identifier: GPL-3.0-only */
/* tmnt1_loop.h - GTFEA4: the reset-button / drive-status poll loop of the thread at 800071BC, many passes at once.
 *
 * One pass, from the loop head 800071D4: r30 = 0; 800DBE30 -> 801504B4 (reset button: disable, __OSGetSystemTime, one
 * read of 0xCC003000, restore); 80156464 (drive status); then either
 *   the watched thread is suspended (word r13-30724 is 0 and thread+716 > 0): back to the head, or
 *   the switch on status + 1 through the table at 80290310. Its bctr LEAVES the function: the host starts a new slice
 *   at the target. 80007248 / 8000732C / 80007340 compare the status with the last one (r13-30728) and, when equal,
 *   go to 800073E0 like the targets of 3, 7..10; from there (r30 = 0) back to the head.
 * The host gives a slice min(cycles to the next event, 4096) and takes the event at the first slice end past it. The
 * kernel goes on through the bctr while the slice has cycles left (downcount > 0) and leaves at the first bctr where it
 * has none: the pass at which the host would have acted. What changes against one slice a pass: the time base inside a
 * slice moves only with device reads (as in every other loop of the core), and the host's 200-equal-slices skip counts
 * these longer slices.
 *
 * Two steady states of the reset button:
 *   not pressed: device bit 0x10000 set, latch byte r13-29632 clear, Down (r13-28972) and HoldUp (-28960/-28956) 0
 *   held:        bit clear, Down set, HoldUp 0, now - HoldDown (-28952/-28948) > 100 us
 * with the low six bits of 800030E3 clear in both. Anything else after the device read continues in the lifted code
 * from that exact point, so the read is never repeated.
 * Guest cycles (not pressed / held): head 2 + 800DBE30 18 + 801504B4 56/85 + 80152740 44 + 800071DC 1 + 80156464 S
 *   + 800071E0 4 [+ 9 when r13-30724 is 0] + switch 10, then compare 3 (three of the targets) + 800073E0 2. */
#include "sagas_dc.h"
#include "tmnt1_os.h"
#ifndef TMNT1_LOOP_H
#define TMNT1_LOOP_H

void func_800DBE30(CPUState* ctx);
void func_801504B4(CPUState* ctx);

#if defined(NIMBUS_NO_FASTMEM) || defined(SAGAS_NO_FASTMEM)
#define TMNT1_LOOP_DEVREAD(ctx, a) tmnt1_mem_read32((ctx), (a))
#else
#define TMNT1_LOOP_DEVREAD(ctx, a) mem_read32((ctx), (a))
#endif

enum { TMNT1_LOOP_LIFTED = 0, TMNT1_LOOP_LEAVE = 1 };   /* go on in the lifted body at ctx->pc / return */
enum { TMNT1_END_SWITCH, TMNT1_END_HEAD, TMNT1_END_SUSPENDED };
#define TMNT1_LOOP_HEAD 0x800071D4u
#define TMNT1_LOOP_TABLE 0x80290310u
#define TMNT1_LOOP_OBJ 0x8034FD70u       /* r31 inside 800DBE30 */
#define TMNT1_LOOP_FIRST 121             /* cycles of a not-pressed pass up to the call of 80156464 */
#define TMNT1_LOOP_HELD_MORE 29
#define TMNT1_LOOP_PASS_MAX 320          /* above any whole pass: no budget check inside a started pass can fail */

typedef struct { u32 result, r6, r7, r8, ca; } tmnt1_loop_pass_t;
typedef struct { tmnt1_loop_pass_t p; u32 r31_in, status, lr, word; int end; } tmnt1_loop_last_t;

static inline __attribute__((always_inline)) int tmnt1_loop_gen(sagas_dc_site_t* s, u32 target) {
    u32 h = s->h;
    if (__builtin_expect(s->ver != sagas_dc_ver, 0)) h = sagas_dc_site_resolve(target, s);
    return h == (SDC_GEN << 16);
}
/* [addr, addr + n) is main RAM and apart from the stack words [stack, stack + 80) */
static inline __attribute__((always_inline)) int tmnt1_loop_apart(u32 addr, u32 n, u32 stack) {
    const u32 a = nimbus_ppc_ram_offset(addr);
    return a <= NIMBUS_FIXED_RAM_SIZE - n && (a + n <= stack || stack + 80u <= a);
}
/* OSGetResetButtonState's threshold, OSMicrosecondsToTicks(100), from the bus clock at 800000F8 */
static inline __attribute__((always_inline)) u32 tmnt1_loop_hold_ticks(u32 bus) {
    return (((u32)(((u64)(bus >> 2) * 0x431BDE83u) >> 32) >> 15) * 100u) >> 3;
}
/* the stack words of 800DBE30, 801504B4 and 80152740 (r30 is 0 there) */
static inline __attribute__((always_inline)) void tmnt1_loop_frames(CPUState* ctx, u32 sp, u32 r29, u32 r31) {
    mem_write32_nogp(ctx, sp - 16u, sp);
    mem_write32_nogp(ctx, sp + 4u, 0x800071DCu);
    mem_write32_nogp(ctx, sp - 4u, r31);
    mem_write32_nogp(ctx, sp - 12u, 0x800DBE4Cu);
    mem_write32_nogp(ctx, sp - 40u, sp - 16u);
    mem_write32_nogp(ctx, sp - 20u, TMNT1_LOOP_OBJ);
    mem_write32_nogp(ctx, sp - 24u, 0u);
    mem_write32_nogp(ctx, sp - 28u, r29);
    mem_write32_nogp(ctx, sp - 36u, 0x801504D8u);
    mem_write32_nogp(ctx, sp - 72u, sp - 40u);
    mem_write32_nogp(ctx, sp - 44u, TMNT1_LOOP_OBJ);
    mem_write32_nogp(ctx, sp - 48u, 1u);              /* r30 = OSDisableInterrupts' result, EE was on */
    mem_write32_nogp(ctx, sp - 52u, r29);
}
/* state at 800071DC (800DBE30 just returned) */
static inline __attribute__((always_inline)) void tmnt1_loop_half(CPUState* ctx, u32 msr0, const tmnt1_loop_pass_t* p) {
    ctx->gpr[0] = 0x800071DCu;
    ctx->gpr[3] = p->result;
    ctx->gpr[4] = msr0 & 0xFFFF7FFFu;
    ctx->gpr[5] = msr0;
    ctx->gpr[6] = p->r6;
    ctx->gpr[7] = p->r7;
    ctx->gpr[8] = p->r8;
    ctx->gpr[30] = 0u;
    ctx->lr = 0x800071DCu;
    ctx->cr = (ctx->cr & 0x0FFFFFFFu) | (((p->result ? 4u : 2u) | ((ctx->xer >> 31) & 1u)) << 28);
    ctx->xer = (ctx->xer & ~0x20000000u) | (p->ca << 29);
    ctx->msr = msr0;
    ctx->pc = 0x800071DCu;
}
/* everything the last whole pass leaves (ctr is written pass by pass) */
static __attribute__((noinline, unused)) void tmnt1_loop_full(CPUState* ctx, u32 sp, u32 msr0, const tmnt1_loop_last_t* l) {
    tmnt1_loop_frames(ctx, sp, ctx->gpr[29], l->r31_in);
    mem_write32_nogp(ctx, sp + 4u, 0x800071E0u);      /* 80156464's frame */
    mem_write32_nogp(ctx, sp - 24u, sp);
    mem_write32_nogp(ctx, sp - 8u, 0u);
    tmnt1_loop_half(ctx, msr0, &l->p);
    const u32 index = l->status + 1u;
    u32 cr0 = 2u;
    ctx->gpr[31] = l->status;
    ctx->lr = l->lr;
    ctx->gpr[3] = TMNT1_LOOP_TABLE;
    ctx->gpr[0] = 0u;
    ctx->pc = TMNT1_LOOP_HEAD;
    if (l->end == TMNT1_END_SUSPENDED) {
        ctx->gpr[3] = 1u;
        ctx->gpr[0] = l->word;
    } else if (l->end == TMNT1_END_SWITCH) {
        ctx->gpr[0] = l->word;
        ctx->pc = l->word & ~3u;
        cr0 = index < 12u ? 8u : 2u;
    }
    ctx->cr = (ctx->cr & 0x0FFFFFFFu) | ((cr0 | ((ctx->xer >> 31) & 1u)) << 28);
}

/* The device value or what follows it was not the ordinary case: ctx is made the lifted state right after the load at
   801504DC (depth 2, inside 801504B4), and the lifted code runs on, with sagas_dct_gen's steps on the way out. */
static __attribute__((noinline, cold, unused)) int tmnt1_loop_from_read(CPUState* ctx, u32 sp, u32 value, u64 sum, u32 ca,
                                                                        s64 dc) {
    tmnt1_loop_frames(ctx, sp, ctx->gpr[29], ctx->gpr[31]);
    ctx->gpr[0] = value;
    ctx->gpr[1] = sp - 40u;
    ctx->gpr[3] = (u32)(sum >> 32);
    ctx->gpr[4] = (u32)sum;
    ctx->gpr[5] = 0xCC000000u;
    ctx->gpr[6] = 0x80000000u;
    ctx->gpr[30] = 1u;
    ctx->gpr[31] = TMNT1_LOOP_OBJ;
    ctx->lr = 0x801504D8u;
    ctx->cr = (ctx->cr & 0x0FFFFFFFu) | ((2u | ((ctx->xer >> 31) & 1u)) << 28);
    ctx->xer = (ctx->xer & ~0x20000000u) | (ca << 29);
    /* msr is left as the read left it (the pass turned EE off before it) */
    ctx->pc = 0x801504E0u;
    ctx->downcount = -(7 + 5 + 2 + 44 + 4);
    sagas_dc_depth = 2u;
    func_801504B4(ctx);
    sagas_dc_depth = 1u;
    ctx->downcount += -7;                             /* 800DBE30's cycles at its call */
    if (ctx->pc == 0x800DBE4Cu && !ctx->exception && ctx->downcount > -(s64)SAGAS_DC_BUDGET) func_800DBE30(ctx);
    sagas_dc_depth = 0u;
    ctx->downcount += dc - 2;
    return ctx->pc == 0x800071DCu && !ctx->exception && ctx->downcount > -(s64)SAGAS_DC_BUDGET ? TMNT1_LOOP_LIFTED
                                                                                             : TMNT1_LOOP_LEAVE;
}

/* At the loop head, ctx complete with pc = 800071D4, call depth 0. Caller: sagas_fp_fast. */
static inline int tmnt1_loop_run(CPUState* ctx) {
    static sagas_dc_site_t s_poll, s_drive, s_reset, s_time, s_off, s_get, s_on;
    s64 dc = ctx->downcount;
    const u32 msr0 = ctx->msr;
    if (__builtin_expect(!(dc - TMNT1_LOOP_PASS_MAX > -(s64)SAGAS_DC_BUDGET && (s64)SAGAS_DC_BUDGET > 1024 &&
                           (msr0 & 0x8000u) && !nimbus_irq_pending && !ctx->exception && !sagas_dc_hook &&
                           SAGAS_DC_MAX_DEPTH > 4 && sagas_cg_inline &&
                           sagas_dc_allow[(0x80151554u - DOLRECOMP_LOOKUP_BASE) >> 2]), 0))
        return TMNT1_LOOP_LIFTED;
    const u32 sp = ctx->gpr[1], r13 = ctx->gpr[13];
    const u32 stack = nimbus_ppc_ram_offset(sp) - 72u;                /* [sp-72, sp+8) */
    if (__builtin_expect(!(stack <= NIMBUS_FIXED_RAM_SIZE - 80u && tmnt1_loop_apart(r13 - 28972u, 192u, stack) &&
                           tmnt1_loop_apart(r13 - 29632u, 1u, stack) && tmnt1_loop_apart(r13 - 30728u, 28u, stack) &&
                           tmnt1_loop_apart(0x800030D8u, 12u, stack) && tmnt1_loop_apart(0x800000F8u, 4u, stack) &&
                           tmnt1_loop_apart(TMNT1_LOOP_TABLE, 52u, stack) &&
                           tmnt1_loop_gen(&s_poll, 0x800DBE30u) && tmnt1_loop_gen(&s_drive, 0x80156464u) &&
                           tmnt1_loop_gen(&s_reset, 0x801504B4u) && tmnt1_loop_gen(&s_time, 0x80152740u) &&
                           tmnt1_loop_gen(&s_off, 0x8014EFE0u) && tmnt1_loop_gen(&s_get, 0x80152720u) &&
                           tmnt1_loop_gen(&s_on, 0x8014F008u)), 0))
        return TMNT1_LOOP_LIFTED;
    const u32 ver = sagas_dc_ver;
    u32 done = 0u, r31 = ctx->gpr[31];
    tmnt1_loop_last_t last = {{0u, 0u, 0u, 0u, 0u}, 0u, 0u, 0u, 0u, TMNT1_END_HEAD};
    while (dc - TMNT1_LOOP_PASS_MAX > -(s64)SAGAS_DC_BUDGET) {
        const u64 tb = ctx->timebase;                  /* OSGetTime, before the device read moves it */
        const u64 boot = ((u64)mem_read32(ctx, 0x800030D8u) << 32) | mem_read32(ctx, 0x800030DCu);
        ctx->pc = 0x801504D8u;                         /* what the host's read hook sees in the lifted code */
        ctx->downcount = -(7 + 5 + 2 + 44);
        ctx->msr = msr0 & 0xFFFF7FFFu;
        const u32 value = TMNT1_LOOP_DEVREAD(ctx, 0xCC003000u);
        const u64 sum = boot + tb;
        const u32 ca = sum < boot;
        /* which steady state, if any: everything here is read anew each pass */
        tmnt1_loop_pass_t p = {0u, 0u, 0u, 0u, ca};
        int steady = !nimbus_irq_pending && !ctx->exception && !sagas_dc_hook && sagas_dc_ver == ver &&
                     ctx->msr == (msr0 & 0xFFFF7FFFu) &&
                     (mem_read32(ctx, r13 - 28960u) | mem_read32(ctx, r13 - 28956u)) == 0u &&
                     (mem_read8(ctx, 0x800030E3u) & 0x3Fu) == 0u;
        if (value & 0x10000u) {
            steady = steady && mem_read8(ctx, r13 - 29632u) == 0u && mem_read32(ctx, r13 - 28972u) == 0u;
        } else {
            const u64 hold = ((u64)mem_read32(ctx, r13 - 28952u) << 32) | mem_read32(ctx, r13 - 28948u);
            const u32 ticks = tmnt1_loop_hold_ticks(mem_read32(ctx, 0x800000F8u));
            steady = steady && mem_read32(ctx, r13 - 28972u) != 0u && (s64)(sum - hold) > (s64)ticks;
            p.result = 1u;
            p.r6 = 0x80000000u;
            p.r7 = (u32)sum - (u32)hold;
            p.r8 = ticks;
            p.ca = 0u;                                 /* the last subfe: now - HoldDown is above the threshold */
        }
        if (__builtin_expect(!steady, 0)) {
            const u32 msr_now = ctx->msr;
            if (done) tmnt1_loop_full(ctx, sp, msr0, &last);
            ctx->msr = msr_now;
            return tmnt1_loop_from_read(ctx, sp, value, sum, ca, dc);
        }
        mem_write32_nogp(ctx, r13 - 28968u, p.result);
        u32 cost = TMNT1_LOOP_FIRST;
        if (p.result) {
            ctx->gpr[9] = 0u;                          /* a later not-pressed pass leaves these two alone */
            ctx->gpr[10] = 1u;
            mem_write8_nogp(ctx, r13 - 29632u, 1u);
            cost += TMNT1_LOOP_HELD_MORE;
        }
        const u32 first = cost;
        /* 80156464 */
        u32 status;
        if (__builtin_expect(mem_read32(ctx, r13 - 28784u) != 0u, 0)) { status = 0xFFFFFFFFu; cost += 35u; }
        else if (__builtin_expect(mem_read32(ctx, r13 - 28792u) != 0u, 0)) { status = 8u; cost += 38u; }
        else {
            const u32 block = mem_read32(ctx, r13 - 28808u);
            if (block == 0u) { status = 0u; cost += 41u; }
            else if (block == 0x8035B9E0u) { status = 0u; cost += 45u; }
            else {
                if (__builtin_expect(!tmnt1_loop_apart(block + 12u, 4u, stack), 0)) goto half;
                status = mem_read32(ctx, block + 12u);
                cost += 60u;
                if (status == 3u) { status = 1u; cost += 1u; }
            }
        }
        if (__builtin_expect(nimbus_irq_pending != 0, 0)) goto half;   /* 80156464's restore leaves at 8014F024 */
        /* 800071E0 */
        u32 lr = 0x800071E0u;
        cost += 4u;
        if (mem_read32(ctx, r13 - 30724u) == 0u) {
            const u32 thread = mem_read32(ctx, r13 - 30704u);
            if (__builtin_expect(!tmnt1_loop_apart(thread + 716u, 4u, stack), 0)) goto half;
            const u32 count = mem_read32(ctx, thread + 716u);
            lr = 0x800071F8u;
            cost += 9u;
            if ((s32)count > 0) {
                last = (tmnt1_loop_last_t){p, r31, status, lr, count, TMNT1_END_SUSPENDED};
                r31 = status;
                done = 1u;
                dc -= cost;
                if (dc <= -(s64)CG_LOOP_BUDGET) break;
                continue;
            }
        }
        if (__builtin_expect(status + 1u > 12u, 0)) goto half;
        {
            const u32 word = mem_read32(ctx, TMNT1_LOOP_TABLE + 4u * (status + 1u)), target = word & ~3u;
            last = (tmnt1_loop_last_t){p, r31, status, lr, word, TMNT1_END_SWITCH};
            r31 = status;
            done = 1u;
            dc -= cost + 10u;
            ctx->ctr = word;
            if (dc <= 0) break;                        /* the slice is used up: the host's turn, at the bctr */
            if (target == 0x80007248u || target == 0x8000732Cu || target == 0x80007340u) {
                if (__builtin_expect(mem_read32(ctx, r13 - 30728u) != status, 0)) break;
                dc -= 3;
            } else if (target != 0x800073E0u) break;
            dc -= 2;
            last.end = TMNT1_END_HEAD;
            continue;
        }
    half:
        /* this pass's first half is done; 80156464 is for the lifted code (it rewrites sp-8 before anything can leave) */
        ctx->gpr[31] = r31;
        tmnt1_loop_frames(ctx, sp, ctx->gpr[29], r31);
        tmnt1_loop_half(ctx, msr0, &p);
        ctx->downcount = dc - (s64)(first - 1u);      /* 800071DC's cycle is not yet charged */
        return TMNT1_LOOP_LIFTED;
    }
    if (!done) return TMNT1_LOOP_LIFTED;
    tmnt1_loop_full(ctx, sp, msr0, &last);
    ctx->downcount = dc;
    return last.end == TMNT1_END_SWITCH || dc <= -(s64)CG_LOOP_BUDGET ? TMNT1_LOOP_LEAVE : TMNT1_LOOP_LIFTED;
}
#endif
