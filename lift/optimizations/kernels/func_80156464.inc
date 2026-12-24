/* SPDX-License-Identifier: GPL-3.0-only */
static inline __attribute__((always_inline)) void tmnt1_a58_cr0(CPUState* ctx, u32 bits) {
    ctx->cr = (ctx->cr & 0x0FFFFFFFu) | ((bits | ((ctx->xer >> 31) & 1u)) << 28);
}
/* normal entry (DVDGetDriveStatus): the same blocks on ctx, the two OS calls inline */
void func_80156464(CPUState* ctx) {
    static sagas_dc_site_t s_outer, s_inner, s_restore_inner, s_restore_outer;
    /* lr inside this function (the blr would go on in the body) is left to the original as well */
    if (__builtin_expect(!(ctx->pc == 0x80156464u && sagas_fp_fast && ctx->lr - 0x80156464u >= 0xACu), 0)) {
        func_80156464_lifted(ctx);
        return;
    }
    const u32 sp = ctx->gpr[1];
    ctx->downcount -= 6;
    ctx->gpr[0] = ctx->lr;
    mem_write32_nogp(ctx, sp + 4u, ctx->gpr[0]);
    mem_write32_nogp(ctx, sp - 24u, sp);
    ctx->gpr[1] = sp - 24u;
    mem_write32_nogp(ctx, sp - 4u, ctx->gpr[31]);
    mem_write32_nogp(ctx, sp - 8u, ctx->gpr[30]);
    ctx->lr = 0x8015647Cu;
    ctx->pc = 0x8014EFE0u;
    if (!tmnt1_dct_8014EFE0(ctx, 0x8015647Cu, &s_outer, func_8014EFE0)) return;
    ctx->downcount -= 4;
    ctx->gpr[0] = mem_read32(ctx, ctx->gpr[13] - 28784u);
    ctx->gpr[30] = ctx->gpr[3];
    tmnt1_a58_cr0(ctx, (s32)ctx->gpr[0] < 0 ? 8u : ctx->gpr[0] ? 4u : 2u);
    if (ctx->gpr[0] != 0u) {
        ctx->downcount -= 2;
        ctx->gpr[31] = 0xFFFFFFFFu;
        goto out;
    }
    ctx->downcount -= 3;
    ctx->gpr[0] = mem_read32(ctx, ctx->gpr[13] - 28792u);
    tmnt1_a58_cr0(ctx, (s32)ctx->gpr[0] < 0 ? 8u : ctx->gpr[0] ? 4u : 2u);
    if (ctx->gpr[0] != 0u) {
        ctx->downcount -= 2;
        ctx->gpr[31] = 8u;
        goto out;
    }
    ctx->downcount -= 3;
    ctx->gpr[31] = mem_read32(ctx, ctx->gpr[13] - 28808u);
    tmnt1_a58_cr0(ctx, ctx->gpr[31] ? 4u : 2u);
    if (ctx->gpr[31] == 0u) {
        ctx->downcount -= 2;
        ctx->gpr[31] = 0u;
        goto out;
    }
    ctx->downcount -= 4;
    ctx->gpr[3] = 0x80360000u;
    ctx->gpr[0] = 0x8035B9E0u;
    tmnt1_a58_cr0(ctx, ctx->gpr[31] < 0x8035B9E0u ? 8u : ctx->gpr[31] > 0x8035B9E0u ? 4u : 2u);
    if (ctx->gpr[31] == 0x8035B9E0u) {
        ctx->downcount -= 2;
        ctx->gpr[31] = 0u;
        goto out;
    }
    ctx->downcount -= 1;
    ctx->lr = 0x801564D8u;
    ctx->pc = 0x8014EFE0u;
    if (!tmnt1_dct_8014EFE0(ctx, 0x801564D8u, &s_inner, func_8014EFE0)) return;
    ctx->downcount -= 3;
    ctx->gpr[31] = mem_read32(ctx, ctx->gpr[31] + 12u);
    tmnt1_a58_cr0(ctx, (s32)ctx->gpr[31] < 3 ? 8u : (s32)ctx->gpr[31] > 3 ? 4u : 2u);
    if (ctx->gpr[31] == 3u) {
        ctx->downcount -= 1;
        ctx->gpr[31] = 1u;
    }
    ctx->downcount -= 1;
    ctx->lr = 0x801564ECu;
    ctx->pc = 0x8014F008u;
    if (!tmnt1_dct_8014F008(ctx, 0x801564ECu, &s_restore_inner, func_8014F008)) return;
out:
    ctx->downcount -= 2;
    ctx->gpr[3] = ctx->gpr[30];
    ctx->lr = 0x801564F4u;
    ctx->pc = 0x8014F008u;
    if (!tmnt1_dct_8014F008(ctx, 0x801564F4u, &s_restore_outer, func_8014F008)) return;
    ctx->downcount -= 8;
    ctx->gpr[3] = ctx->gpr[31];
    const u32 sp1 = ctx->gpr[1];
    const u32 back = mem_read32(ctx, sp1 + 28u);
    ctx->gpr[0] = back;
    ctx->gpr[31] = mem_read32(ctx, sp1 + 20u);
    ctx->gpr[30] = mem_read32(ctx, sp1 + 16u);
    ctx->gpr[1] = sp1 + 24u;
    ctx->lr = back;
    ctx->pc = back & ~3u;
}
