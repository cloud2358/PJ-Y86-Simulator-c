/* Keep the original driver, loader and dump_state. Redirect only the six
 * call sites, logging observations on stderr, never mutating CPU state. */
#include "../instruction.h"
#include <inttypes.h>

static void observe_fetch(CPU *c) {
    static int first = 1;
    if (first) {
        fprintf(stderr, "{\"PC\":%" PRIu64 ",\"CC\":[%d,%d,%d],\"STAT\":%d,\"REG\":[",
                c->pc,c->zf,c->sf,c->of,c->stat);
        for (int j=0; j<15; ++j) fprintf(stderr, "%s%" PRIu64, j?",":"", c->reg[j]);
        fputs("]}\n", stderr);
        first = 0;
    }
    fetch(c);
    const Instruction *d = &instructions[c->icode];
    fprintf(stderr, "{\"i\":%d,\"f\":%d", c->icode, c->ifun);
    if (c->stat != AOK) { fputs("}\n",stderr); return; }
    fprintf(stderr, ",\"P\":%" PRIu64, c->valP);
    if (d->has_reg) fprintf(stderr, ",\"a\":%d,\"b\":%d", c->rA, c->rB);
    if (d->has_imm) fprintf(stderr, ",\"C\":%" PRIu64, c->valC);
}
static void observe_decode(CPU *c) {
    decode(c);
    StageFunc fn = instructions[c->icode].decode;
    if (fn==dec_read_reg_a || fn==dec_read_regs || fn==dec_push || fn==dec_read_stack)
        fprintf(stderr, ",\"A\":%" PRIu64, c->valA);
    if (fn==dec_read_reg_b || fn==dec_read_regs || fn==dec_push || fn==dec_call || fn==dec_read_stack)
        fprintf(stderr, ",\"B\":%" PRIu64, c->valB);
}
static void observe_execute(CPU *c) {
    execute(c);
    if (instructions[c->icode].execute)
        fprintf(stderr, ",\"E\":%" PRIu64, c->valE);
    if (c->icode==I_JMP || c->icode==I_RRMOVQ)
        fprintf(stderr, ",\"cnd\":%d", c->cnd);
    if (c->icode==I_ALU)
        fprintf(stderr, ",\"cc\":[%d,%d,%d]", c->zf, c->sf, c->of);
}
static void observe_memory(CPU *c) {
    memory_stage(c);
    StageFunc fn = instructions[c->icode].memory;
    if(fn==mem_load_value || fn==mem_load_top)
        fprintf(stderr, ",\"M\":%" PRIu64, c->valM);
}
static void observe_write(CPU *c) {
    write_back(c);
    if(c->stat!=AOK) fputs("}\n",stderr);
}
static void observe_pc(CPU *c) {
    update_pc(c);
    fprintf(stderr,",\"next\":%" PRIu64 "}\n",c->pc);
}
#define fetch observe_fetch
#define decode observe_decode
#define execute observe_execute
#define memory_stage observe_memory
#define write_back observe_write
#define update_pc observe_pc
#include "../cpu_common.c"
