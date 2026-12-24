/* SPDX-License-Identifier: GPL-3.0-only */
/* Entered by the host at the loop head or at a target of the loop's switch (a new slice): the steady rest of the pass, then
   the kernel. Every other entry pc and state is the lifted body's. */
void func_800071BC(CPUState* ctx) {
    if (__builtin_expect(sagas_fp_fast && sagas_dc_depth == 0u, 1)) {
        const u32 pc = ctx->pc, last = ctx->gpr[13] - 30728u;
        s64 cost = 0;
        int steady = 1;
        if (pc == 0x80007248u || pc == 0x8000732Cu || pc == 0x80007340u) {
            steady = nimbus_ppc_ram_offset(last) <= NIMBUS_FIXED_RAM_SIZE - 4u && mem_read32(ctx, last) == ctx->gpr[31];
            cost = 5;
        } else if (pc == 0x800073E0u) {
            cost = 2;
        } else if (pc != TMNT1_LOOP_HEAD) {
            steady = 0;
        }
        if (cost) steady = steady && (ctx->gpr[30] & 0xFFFFu) == 0u && ctx->downcount - cost > -(s64)CG_LOOP_BUDGET;
        if (__builtin_expect(steady, 1)) {
            if (cost) {
                ctx->downcount -= cost;
                ctx->gpr[0] = 0u;
                ctx->cr = (ctx->cr & 0x0FFFFFFFu) | ((2u | ((ctx->xer >> 31) & 1u)) << 28);
                ctx->pc = TMNT1_LOOP_HEAD;
            }
            if (tmnt1_loop_run(ctx) == TMNT1_LOOP_LEAVE) return;
        }
    }
    func_800071BC_lifted(ctx);
}
