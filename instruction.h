#ifndef INSTRUCTION_H
#define INSTRUCTION_H

#include "cpu_common.h"

typedef void (*StageFunc)(CPU *cpu);

typedef struct {
    int has_reg;
    int has_imm;
    int max_ifun;
    int rnone_a;
    int rnone_b;

    StageFunc decode;
    StageFunc execute;
    StageFunc memory;
    StageFunc write_back;
    StageFunc update_pc;
} Instruction;

/*                 type_behaviour                 cpu->valA = cpu->reg[srcA]        cpu->valB = cpu->reg[srcB]     */
static inline void dec_clear_operands(CPU *cpu) { cpu->valA = 0;                    cpu->valB = 0; }
static inline void dec_read_reg_a(CPU *cpu)     { cpu->valA = cpu->reg[cpu->rA];    cpu->valB = 0; }
static inline void dec_read_reg_b(CPU *cpu)     { cpu->valA = 0;                    cpu->valB = cpu->reg[cpu->rB]; }
static inline void dec_read_regs(CPU *cpu)      { cpu->valA = cpu->reg[cpu->rA];    cpu->valB = cpu->reg[cpu->rB]; }
static inline void dec_push(CPU *cpu)           { cpu->valA = cpu->reg[cpu->rA];    cpu->valB = cpu->reg[RSP]; }
static inline void dec_call(CPU *cpu)           { cpu->valA = 0;                    cpu->valB = cpu->reg[RSP]; }
static inline void dec_read_stack(CPU *cpu)     { cpu->valA = cpu->reg[RSP];        cpu->valB = cpu->reg[RSP]; }

/*                 type_behaviour                 valE      = aluB      + aluA          */
static inline void exec_imm(CPU *cpu)           { cpu->valE = 0         + cpu->valC; }
static inline void exec_get_addr(CPU *cpu)      { cpu->valE = cpu->valB + cpu->valC; }
static inline void exec_decrease_rsp(CPU *cpu)  { cpu->valE = cpu->valB + (-8); }
static inline void exec_increase_rsp(CPU *cpu)  { cpu->valE = cpu->valB + 8; }
static inline void exec_mov(CPU *cpu)           { cpu->valE = 0         + cpu->valA; }
static inline void exec_run_alu(CPU *cpu)
{
    const uint64_t a = cpu->valA, b = cpu->valB;
    switch (cpu->ifun) {
        case 0: cpu->valE = b + a; break;
        case 1: cpu->valE = b - a; break;
        case 2: cpu->valE = b & a; break;
        case 3: cpu->valE = b ^ a; break;
        default: cpu->stat = INS; return;
    }
    const uint64_t e = cpu->valE;

    const int sA = a >> 63, sB = b >> 63, sE = e >> 63;
    cpu->zf = (e == 0);
    cpu->sf = sE;
    cpu->of = (cpu->ifun == 0 && sA == sB && sE != sA) || (cpu->ifun == 1 && sA != sB && sE == sA);
}

/*                 type_behaviour                                                   mem_addr       mem_data    */
static inline void mem_store_value(CPU *cpu)        {               write_mem(cpu,  cpu->valE, 8,  cpu->valA); }
static inline void mem_store_return_addr(CPU *cpu)  {               write_mem(cpu,  cpu->valE, 8,  cpu->valP); }
static inline void mem_load_value(CPU *cpu)         { cpu->valM =   read_mem(cpu,   cpu->valE, 8); }
static inline void mem_load_top(CPU *cpu)           { cpu->valM =   read_mem(cpu,   cpu->valA, 8); }

/*                 type_behaviour                               cpu->reg[dstE]    = cpu->valE;  cpu->reg[dstM]    = cpu->valM */
static inline void wb_commit_move(CPU *cpu)     { if (cpu->cnd) cpu->reg[cpu->rB] = cpu->valE;                                 }
static inline void wb_write_result(CPU *cpu)    {               cpu->reg[cpu->rB] = cpu->valE;                                 }
static inline void wb_write_rsp(CPU *cpu)       {               cpu->reg[RSP]     = cpu->valE;                                 }
static inline void wb_commit_pop(CPU *cpu)      {               cpu->reg[RSP]     = cpu->valE;  cpu->reg[cpu->rA] = cpu->valM; }
static inline void wb_write_load(CPU *cpu)      {                                               cpu->reg[cpu->rA] = cpu->valM; }

/*                 type_behaviour                     cpu->pc = new_pc    */
static inline void pc_go_through(CPU *cpu)          { cpu->pc = cpu->valP; }
static inline void pc_jmp(CPU *cpu)                 { cpu->pc = cpu->valC; }
static inline void pc_jmp_on_condition(CPU *cpu)    { cpu->pc = cpu->cnd ? cpu->valC : cpu->valP; }
static inline void pc_return(CPU *cpu)              { cpu->pc = cpu->valM; }

static const Instruction instructions[16] = {
    /* icode       reg imm max rna rnb  decode              execute            memory                 write_back       update_pc */
    [I_HALT]   = { 0,  0,  0,  0,  0,   NULL,               NULL,              NULL,                  NULL,            NULL                },
    [I_NOP]    = { 0,  0,  0,  0,  0,   dec_clear_operands, NULL,              NULL,                  NULL,            pc_go_through       },
    [I_RRMOVQ] = { 1,  0,  6,  0,  0,   dec_read_reg_a,     exec_mov,          NULL,                  wb_commit_move,  pc_go_through       },
    [I_IRMOVQ] = { 1,  1,  0,  1,  0,   dec_clear_operands, exec_imm,          NULL,                  wb_write_result, pc_go_through       },
    [I_RMMOVQ] = { 1,  1,  0,  0,  0,   dec_read_regs,      exec_get_addr,     mem_store_value,       NULL,            pc_go_through       },
    [I_MRMOVQ] = { 1,  1,  0,  0,  0,   dec_read_reg_b,     exec_get_addr,     mem_load_value,        wb_write_load,   pc_go_through       },
    [I_ALU]    = { 1,  0,  3,  0,  0,   dec_read_regs,      exec_run_alu,      NULL,                  wb_write_result, pc_go_through       },
    [I_JMP]    = { 0,  1,  6,  0,  0,   dec_clear_operands, NULL,              NULL,                  NULL,            pc_jmp_on_condition },
    [I_CALL]   = { 0,  1,  0,  0,  0,   dec_call,           exec_decrease_rsp, mem_store_return_addr, wb_write_rsp,    pc_jmp              },
    [I_RET]    = { 0,  0,  0,  0,  0,   dec_read_stack,     exec_increase_rsp, mem_load_top,          wb_write_rsp,    pc_return           },
    [I_PUSHQ]  = { 1,  0,  0,  0,  1,   dec_push,           exec_decrease_rsp, mem_store_value,       wb_write_rsp,    pc_go_through       },
    [I_POPQ]   = { 1,  0,  0,  0,  1,   dec_read_stack,     exec_increase_rsp, mem_load_top,          wb_commit_pop,   pc_go_through       },
};

#endif
