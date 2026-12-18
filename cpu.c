#include "cpu_common.h"

/* 每个阶段通过 CPU 结构体中的暂存值传递数据。请补全以下六个阶段。 */
void fetch(CPU *cpu)
{
    uint64_t byte0 = read_mem(cpu, cpu->pc, 1);
    if (cpu->stat != AOK) return;
    cpu->icode = (int)(byte0 >> 4);
    cpu->ifun = (int)(byte0 & 15);

    /* TODO: 校验指令和寄存器编码，处理 halt，读取寄存器字节和立即数，计算 valP。
       完成实现后删除下面的占位状态。 */
    uint64_t byte1;
    uint64_t imm;
    #define check_ifun(ifun, valid) if (ifun > valid) { cpu->stat = INS; return; } 
    #define check_rnone(r, rnone) if (rnone != (r == 15)) { cpu->stat = INS; return; }
    switch (cpu->icode) {
        /*----- len == 1 -----*/
        case 0:
            check_ifun(cpu->ifun, 0);
            cpu->stat = HLT;
            break;
        case 1:
            check_ifun(cpu->ifun, 0);
            cpu->valP = cpu->pc + 1;
            break;
        case 9:
            check_ifun(cpu->ifun, 0);
            cpu->valP = cpu->pc + 1;
            break;
        /*----- len == 2 -----*/
        case 2:
            check_ifun(cpu->ifun, 6);
            byte1 = read_mem(cpu, cpu->pc + 1, 1);
            if (cpu->stat != AOK) return;
            cpu->rA = (int)(byte1 >> 4);
            check_rnone(cpu->rA, 0);
            cpu->rB = (int)(byte1 & 15);
            check_rnone(cpu->rB, 0);
            cpu->valP = cpu->pc + 2;
            break;
        case 6:
            check_ifun(cpu->ifun, 3);
            byte1 = read_mem(cpu, cpu->pc + 1, 1);
            if (cpu->stat != AOK) return;
            cpu->rA = (int)(byte1 >> 4);
            check_rnone(cpu->rA, 0);
            cpu->rB = (int)(byte1 & 15);
            check_rnone(cpu->rB, 0);
            cpu->valP = cpu->pc + 2;
            break;
        case 10:
            check_ifun(cpu->ifun, 0);
            byte1 = read_mem(cpu, cpu->pc + 1, 1);
            if (cpu->stat != AOK) return;
            cpu->rA = (int)(byte1 >> 4);
            check_rnone(cpu->rA, 0);
            cpu->rB = (int)(byte1 & 15);
            check_rnone(cpu->rB, 1);
            cpu->valP = cpu->pc + 2;
            break;
        case 11:
            check_ifun(cpu->ifun, 0);
            byte1 = read_mem(cpu, cpu->pc + 1, 1);
            if (cpu->stat != AOK) return;
            cpu->rA = (int)(byte1 >> 4);
            check_rnone(cpu->rA, 0);
            cpu->rB = (int)(byte1 & 15);
            check_rnone(cpu->rB, 1);
            cpu->valP = cpu->pc + 2;
            break;
        /*----- len == 9 -----*/
        case 7:
            check_ifun(cpu->ifun, 6);
            imm = read_mem(cpu, cpu->pc + 1, 8);
            if (cpu->stat != AOK) return;
            cpu->valC = imm;
            cpu->valP = cpu->pc + 9;
            break;
        case 8:
            check_ifun(cpu->ifun, 0);
            imm = read_mem(cpu, cpu->pc + 1, 8);
            if (cpu->stat != AOK) return;
            cpu->valC = imm;
            cpu->valP = cpu->pc + 9;
            break;
        /*----- len == 10 -----*/
        case 3:
            check_ifun(cpu->ifun, 0);
            byte1 = read_mem(cpu, cpu->pc + 1, 1);
            if (cpu->stat != AOK) return;
            cpu->rA = (int)(byte1 >> 4);
            check_rnone(cpu->rA, 1);
            cpu->rB = (int)(byte1 & 15);
            check_rnone(cpu->rB, 0);
            imm = read_mem(cpu, cpu->pc + 2, 8);
            if (cpu->stat != AOK) return;
            cpu->valC = imm;
            cpu->valP = cpu->pc + 10;
            break;
        case 4:
            check_ifun(cpu->ifun, 0);
            byte1 = read_mem(cpu, cpu->pc + 1, 1);
            if (cpu->stat != AOK) return;
            cpu->rA = (int)(byte1 >> 4);
            check_rnone(cpu->rA, 0);
            cpu->rB = (int)(byte1 & 15);
            check_rnone(cpu->rB, 0);
            imm = read_mem(cpu, cpu->pc + 2, 8);
            if (cpu->stat != AOK) return;
            cpu->valC = imm;
            cpu->valP = cpu->pc + 10;
            break;
        case 5:
            check_ifun(cpu->ifun, 0);
            byte1 = read_mem(cpu, cpu->pc + 1, 1);
            if (cpu->stat != AOK) return;
            cpu->rA = (int)(byte1 >> 4);
            check_rnone(cpu->rA, 0);
            cpu->rB = (int)(byte1 & 15);
            check_rnone(cpu->rB, 0);
            imm = read_mem(cpu, cpu->pc + 2, 8);
            if (cpu->stat != AOK) return;
            cpu->valC = imm;
            cpu->valP = cpu->pc + 10;
            break;
        default:
            cpu->stat = INS;
            return;
    }
}

void decode(CPU *cpu)
{
    /* TODO: 根据指令选择源寄存器，将读取的值写入 valA 和 valB。
       栈操作隐式使用 RSP，RNONE 对应的值为 0。 */
    switch (cpu->icode) {
        case 0:
        case 1:
        case 9:
            break;
        case 2:
        case 6:
            cpu->valA = cpu->reg[cpu->rA];
            cpu->valB = cpu->reg[cpu->rB];
            break;
        case 10:
            cpu->valA = cpu->reg[cpu->rA];
            cpu->valB = cpu->reg[4];
            break;
        case 11:
            cpu->valA = cpu->reg[4];
            cpu->valB = cpu->reg[4];
            break;
        case 7:
        case 8:
            break;
        case 3:
            cpu->valA = 0;
            cpu->valB = cpu->reg[cpu->rB];
            break;
        case 4:
        case 5:
            cpu->valA = cpu->reg[cpu->rA];
            cpu->valB = cpu->reg[cpu->rB];
            break;
    }
}

void execute(CPU *cpu)
{
    /* TODO: 选择 ALU 操作数并计算 valE。OPq 更新 ZF、SF、OF。
       条件传送和跳转使用 check_cond 计算 cnd。使用无符号运算实现 64 位回绕。 */
    switch (cpu->icode) {
        /*----- len == 1 -----*/
        case 0:
        case 1:
        case 9:
            break;
        /*----- len == 2 -----*/
        case 2:
            if (check_cond(cpu, cpu->ifun)) cpu->reg[cpu->rB] = cpu->valA;
            break;
        case 6: {
            int sA, sB, sE;
            switch (cpu->ifun) {
                case 0:
                    cpu->valE = cpu->valA + cpu->valB;
                    cpu->reg[cpu->rB] = cpu->valE;
                    sA = cpu->valA >> 63;
                    sB = cpu->valB >> 63;
                    sE = cpu->valE >> 63;
                    cpu->zf = cpu->valE ? 0 : 1;
                    cpu->sf = sE ? 1 : 0;
                    cpu->of = (sA == sB && sE != sA);
                    break;
                case 1:
                    cpu->valE = cpu->valB - cpu->valA;
                    cpu->reg[cpu->rB] = cpu->valE;
                    sA = cpu->valA >> 63;
                    sB = cpu->valB >> 63;
                    sE = cpu->valE >> 63;
                    cpu->zf = cpu->valE ? 0 : 1;
                    cpu->sf = sE ? 1 : 0;
                    cpu->of = (sA != sB && sE == sA);
                    break;
                case 2:
                    cpu->valE = cpu->valA & cpu->valB;
                    cpu->reg[cpu->rB] = cpu->valE;
                    sA = cpu->valA >> 63;
                    sB = cpu->valB >> 63;
                    sE = cpu->valE >> 63;
                    cpu->zf = cpu->valE ? 0 : 1;
                    cpu->sf = sE ? 1 : 0;
                    cpu->of = 0;
                    break;
                case 3:
                    cpu->valE = cpu->valA ^ cpu->valB;
                    cpu->reg[cpu->rB] = cpu->valE;
                    sA = cpu->valA >> 63;
                    sB = cpu->valB >> 63;
                    sE = cpu->valE >> 63;
                    cpu->zf = cpu->valE ? 0 : 1;
                    cpu->sf = sE ? 1 : 0;
                    cpu->of = 0;
                    break;
            }
            break;
        }
        case 10:
        case 11:
            break;
        /*----- len == 9 -----*/
        case 7:
            if (check_cond(cpu, cpu->ifun)) cpu->valP = cpu->valC;
            break;
        case 8:
            break;
        /*----- len == 10 -----*/
        case 3:
            cpu->reg[cpu->rB] = cpu->valC;
            break;
        case 4:
        case 5:
            break;
    }
}

void memory_stage(CPU *cpu)
{
    /* TODO: 根据指令访问内存。pushq 写入 valA，call 写入 valP。
       读取操作将结果写入 valM，使用 read_mem 和 write_mem 检查地址。 */
    switch (cpu->icode) {
        /*----- len == 1 -----*/
        case 0:
        case 1:
            break;
        case 9:
            cpu->valM = read_mem(cpu, cpu->reg[4], 8);
            if (cpu->stat != AOK) return;
            cpu->reg[4] += 8;
            break;
        /*----- len == 2 -----*/
        case 2:
        case 6:
            break;
        case 10:
            cpu->reg[4] -= 8;
            write_mem(cpu, cpu->reg[4], 8, cpu->valA);
            if (cpu->stat != AOK) return;
            break;
        case 11:
            cpu->valM = read_mem(cpu, cpu->reg[4], 8);
            if (cpu->stat != AOK) return;
            cpu->reg[4] += 8;
            break;
        /*----- len == 9 -----*/
        case 7:
            break;
        case 8:
            cpu->reg[4] -= 8;
            write_mem(cpu, cpu->reg[4], 8, cpu->valP);
            if (cpu->stat != AOK) return;
            cpu->valP = cpu->valC;
            break;
        /*----- len == 10 -----*/
        case 3:
            break;
        case 4:
            write_mem(cpu, cpu->valB + cpu->valC, 8, cpu->valA);
            if (cpu->stat != AOK) return;
            break;
        case 5:
            cpu->valM = read_mem(cpu, cpu->valB + cpu->valC, 8);
            if (cpu->stat != AOK) return;
            break;
    }
}

void write_back(CPU *cpu)
{
    /* TODO: 选择 dstE、dstM 并写入寄存器。
       若两者均为 RSP，valM 应覆盖 valE。 */
    switch (cpu->icode) {
        /*----- len == 1 -----*/
        case 0:
        case 1:
            break;
        case 9:
            cpu->valP = cpu->valM;
            break;
        /*----- len == 2 -----*/
        case 2:
        case 6:
        case 10:
            break;
        case 11:
            cpu->reg[cpu->rA] = cpu->valM;
            break;
        /*----- len == 9 -----*/
        case 7:
        case 8:
            break;
        /*----- len == 10 -----*/
        case 3:
        case 4:
            break;
        case 5:
            cpu->reg[cpu->rA] = cpu->valM;
            break;
    }
}

void update_pc(CPU *cpu)
{
    /* TODO: 按 call、条件跳转、ret 或顺序执行选择下一条指令的地址。 */
    cpu->pc = cpu->valP;
}
