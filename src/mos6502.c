#include "mos6502.h"
#include "instructions.h"
#include "opcodes.h"

// An unofficial opcode: does nothing, takes one byte and 2 cycles
#define UNOFFICIAL {"XXX", op_xxx, addr_imp, 2}

const struct Instruction lookup[256] = {
    [OP_NOP] = {"NOP", op_nop, addr_imp, 2},

    // access
    [OP_LDA_IMM] = {"LDA", op_lda, addr_imm, 2},
    [OP_LDA_ZP0] = {"LDA", op_lda, addr_zp0, 3},
    [OP_LDA_ZP0_X] = {"LDA", op_lda, addr_zp0x, 4},
    [OP_LDA_ABS] = {"LDA", op_lda, addr_abs, 4},
    [OP_LDA_ABS_X] = {"LDA", op_lda, addr_absx, 4},
    [OP_LDA_ABS_Y] = {"LDA", op_lda, addr_absy, 4},
    [OP_LDA_IND_X] = {"LDA", op_lda, addr_indx, 6},
    [OP_LDA_IND_Y] = {"LDA", op_lda, addr_indy, 5},

    [OP_STA_ZP0] = {"STA", op_sta, addr_zp0, 3},
    [OP_STA_ZP0_X] = {"STA", op_sta, addr_zp0x, 4},
    [OP_STA_ABS] = {"STA", op_sta, addr_abs, 4},
    [OP_STA_ABS_X] = {"STA", op_sta, addr_absx, 5},
    [OP_STA_ABS_Y] = {"STA", op_sta, addr_absy, 5},
    [OP_STA_IND_X] = {"STA", op_sta, addr_indx, 6},
    [OP_STA_IND_Y] = {"STA", op_sta, addr_indy, 6},

    [OP_LDX_IMM] = {"LDX", op_ldx, addr_imm, 2},
    [OP_LDX_ZP0] = {"LDX", op_ldx, addr_zp0, 3},
    [OP_LDX_ZP0_Y] = {"LDX", op_ldx, addr_zp0y, 4},
    [OP_LDX_ABS] = {"LDX", op_ldx, addr_abs, 4},
    [OP_LDX_ABS_Y] = {"LDX", op_ldx, addr_absy, 4},

    [OP_STX_ZP0] = {"STX", op_stx, addr_zp0, 3},
    [OP_STX_ZP0_Y] = {"STX", op_stx, addr_zp0y, 4},
    [OP_STX_ABS] = {"STX", op_stx, addr_abs, 4},

    [OP_LDY_IMM] = {"LDY", op_ldy, addr_imm, 2},
    [OP_LDY_ZP0] = {"LDY", op_ldy, addr_zp0, 3},
    [OP_LDY_ZP0_X] = {"LDY", op_ldy, addr_zp0x, 4},
    [OP_LDY_ABS] = {"LDY", op_ldy, addr_abs, 4},
    [OP_LDY_ABS_X] = {"LDY", op_ldy, addr_absx, 4},

    [OP_STY_ZP0] = {"STY", op_sty, addr_zp0, 3},
    [OP_STY_ZP0_X] = {"STY", op_sty, addr_zp0x, 4},
    [OP_STY_ABS] = {"STY", op_sty, addr_abs, 4},

    // transfer
    [OP_TAX] = {"TAX", op_tax, addr_imp, 2},
    [OP_TXA] = {"TXA", op_txa, addr_imp, 2},

    [OP_TAY] = {"TAY", op_tay, addr_imp, 2},
    [OP_TYA] = {"TYA", op_tya, addr_imp, 2},

    // arithmetic
    [OP_ADC_IMM] = {"ADC", op_adc, addr_imm, 2},
    [OP_ADC_ZP0] = {"ADC", op_adc, addr_zp0, 3},
    [OP_ADC_ZP0_X] = {"ADC", op_adc, addr_zp0x, 4},
    [OP_ADC_ABS] = {"ADC", op_adc, addr_abs, 4},
    [OP_ADC_ABS_X] = {"ADC", op_adc, addr_absx, 4},
    [OP_ADC_ABS_Y] = {"ADC", op_adc, addr_absy, 4},
    [OP_ADC_IND_X] = {"ADC", op_adc, addr_indx, 6},
    [OP_ADC_IND_Y] = {"ADC", op_adc, addr_indy, 5},

    [OP_SBC_IMM] = {"SBC", op_sbc, addr_imm, 2},
    [OP_SBC_ZP0] = {"SBC", op_sbc, addr_zp0, 3},
    [OP_SBC_ZP0_X] = {"SBC", op_sbc, addr_zp0x, 4},
    [OP_SBC_ABS] = {"SBC", op_sbc, addr_abs, 4},
    [OP_SBC_ABS_X] = {"SBC", op_sbc, addr_absx, 4},
    [OP_SBC_ABS_Y] = {"SBC", op_sbc, addr_absy, 4},
    [OP_SBC_IND_X] = {"SBC", op_sbc, addr_indx, 6},
    [OP_SBC_IND_Y] = {"SBC", op_sbc, addr_indy, 5},

    [OP_INC_ZP0] = {"INC", op_inc, addr_zp0, 5},
    [OP_INC_ZP0_X] = {"INC", op_inc, addr_zp0x, 6},
    [OP_INC_ABS] = {"INC", op_inc, addr_abs, 6},
    [OP_INC_ABS_X] = {"INC", op_inc, addr_absx, 7},

    [OP_DEC_ZP0] = {"DEC", op_dec, addr_zp0, 5},
    [OP_DEC_ZP0_X] = {"DEC", op_dec, addr_zp0x, 6},
    [OP_DEC_ABS] = {"DEC", op_dec, addr_abs, 6},
    [OP_DEC_ABS_X] = {"DEC", op_dec, addr_absx, 7},

    [OP_INX] = {"INX", op_inx, addr_imp, 2},
    [OP_DEX] = {"DEX", op_dex, addr_imp, 2},
    [OP_INY] = {"INY", op_iny, addr_imp, 2},
    [OP_DEY] = {"DEY", op_dey, addr_imp, 2},

    // shift
    [OP_ASL_ACC] = {"ASL", op_asl, addr_acc, 2},
    [OP_ASL_ZP0] = {"ASL", op_asl, addr_zp0, 5},
    [OP_ASL_ZP0_X] = {"ASL", op_asl, addr_zp0x, 6},
    [OP_ASL_ABS] = {"ASL", op_asl, addr_abs, 6},
    [OP_ASL_ABS_X] = {"ASL", op_asl, addr_absx, 7},

    [OP_LSR_ACC] = {"LSR", op_lsr, addr_acc, 2},
    [OP_LSR_ZP0] = {"LSR", op_lsr, addr_zp0, 5},
    [OP_LSR_ZP0_X] = {"LSR", op_lsr, addr_zp0x, 6},
    [OP_LSR_ABS] = {"LSR", op_lsr, addr_abs, 6},
    [OP_LSR_ABS_X] = {"LSR", op_lsr, addr_absx, 7},

    [OP_ROL_ACC] = {"ROL", op_rol, addr_acc, 2},
    [OP_ROL_ZP0] = {"ROL", op_rol, addr_zp0, 5},
    [OP_ROL_ZP0_X] = {"ROL", op_rol, addr_zp0x, 6},
    [OP_ROL_ABS] = {"ROL", op_rol, addr_abs, 6},
    [OP_ROL_ABS_X] = {"ROL", op_rol, addr_absx, 7},

    [OP_ROR_ACC] = {"ROR", op_ror, addr_acc, 2},
    [OP_ROR_ZP0] = {"ROR", op_ror, addr_zp0, 5},
    [OP_ROR_ZP0_X] = {"ROR", op_ror, addr_zp0x, 6},
    [OP_ROR_ABS] = {"ROR", op_ror, addr_abs, 6},
    [OP_ROR_ABS_X] = {"ROR", op_ror, addr_absx, 7},

    // bitwise
    [OP_AND_IMM] = {"AND", op_and, addr_imm, 2},
    [OP_AND_ZP0] = {"AND", op_and, addr_zp0, 3},
    [OP_AND_ZP0_X] = {"AND", op_and, addr_zp0x, 4},
    [OP_AND_ABS] = {"AND", op_and, addr_abs, 4},
    [OP_AND_ABS_X] = {"AND", op_and, addr_absx, 4},
    [OP_AND_ABS_Y] = {"AND", op_and, addr_absy, 4},
    [OP_AND_IND_X] = {"AND", op_and, addr_indx, 6},
    [OP_AND_IND_Y] = {"AND", op_and, addr_indy, 5},

    [OP_ORA_IMM] = {"ORA", op_ora, addr_imm, 2},
    [OP_ORA_ZP0] = {"ORA", op_ora, addr_zp0, 3},
    [OP_ORA_ZP0_X] = {"ORA", op_ora, addr_zp0x, 4},
    [OP_ORA_ABS] = {"ORA", op_ora, addr_abs, 4},
    [OP_ORA_ABS_X] = {"ORA", op_ora, addr_absx, 4},
    [OP_ORA_ABS_Y] = {"ORA", op_ora, addr_absy, 4},
    [OP_ORA_IND_X] = {"ORA", op_ora, addr_indx, 6},
    [OP_ORA_IND_Y] = {"ORA", op_ora, addr_indy, 5},

    [OP_EOR_IMM] = {"EOR", op_eor, addr_imm, 2},
    [OP_EOR_ZP0] = {"EOR", op_eor, addr_zp0, 3},
    [OP_EOR_ZP0_X] = {"EOR", op_eor, addr_zp0x, 4},
    [OP_EOR_ABS] = {"EOR", op_eor, addr_abs, 4},
    [OP_EOR_ABS_X] = {"EOR", op_eor, addr_absx, 4},
    [OP_EOR_ABS_Y] = {"EOR", op_eor, addr_absy, 4},
    [OP_EOR_IND_X] = {"EOR", op_eor, addr_indx, 6},
    [OP_EOR_IND_Y] = {"EOR", op_eor, addr_indy, 5},

    [OP_BIT_ZP0] = {"BIT", op_bit, addr_zp0, 3},
    [OP_BIT_ABS] = {"BIT", op_bit, addr_abs, 4},

    // compare
    [OP_CMP_IMM] = {"CMP", op_cmp, addr_imm, 2},
    [OP_CMP_ZP0] = {"CMP", op_cmp, addr_zp0, 3},
    [OP_CMP_ZP0_X] = {"CMP", op_cmp, addr_zp0x, 4},
    [OP_CMP_ABS] = {"CMP", op_cmp, addr_abs, 4},
    [OP_CMP_ABS_X] = {"CMP", op_cmp, addr_absx, 4},
    [OP_CMP_ABS_Y] = {"CMP", op_cmp, addr_absy, 4},
    [OP_CMP_IND_X] = {"CMP", op_cmp, addr_indx, 6},
    [OP_CMP_IND_Y] = {"CMP", op_cmp, addr_indy, 5},

    [OP_CPX_IMM] = {"CPX", op_cpx, addr_imm, 2},
    [OP_CPX_ZP0] = {"CPX", op_cpx, addr_zp0, 3},
    [OP_CPX_ABS] = {"CPX", op_cpx, addr_abs, 4},

    [OP_CPY_IMM] = {"CPY", op_cpy, addr_imm, 2},
    [OP_CPY_ZP0] = {"CPY", op_cpy, addr_zp0, 3},
    [OP_CPY_ABS] = {"CPY", op_cpy, addr_abs, 4},

    // branch
    [OP_BPL] = {"BPL", op_bpl, addr_rel, 2},
    [OP_BMI] = {"BMI", op_bmi, addr_rel, 2},
    [OP_BVC] = {"BVC", op_bvc, addr_rel, 2},
    [OP_BVS] = {"BVS", op_bvs, addr_rel, 2},
    [OP_BCC] = {"BCC", op_bcc, addr_rel, 2},
    [OP_BCS] = {"BCS", op_bcs, addr_rel, 2},
    [OP_BNE] = {"BNE", op_bne, addr_rel, 2},
    [OP_BEQ] = {"BEQ", op_beq, addr_rel, 2},

    // jump
    [OP_JMP_ABS] = {"JMP", op_jmp, addr_abs, 3},
    [OP_JMP_IND] = {"JMP", op_jmp, addr_ind, 5},

    [OP_JSR] = {"JSR", op_jsr, addr_jsr, 6},
    [OP_RTS] = {"RTS", op_rts, addr_imp, 6},

    [OP_BRK] = {"BRK", op_brk, addr_imp, 7},
    [OP_RTI] = {"RTI", op_rti, addr_imp, 6},

    // stack
    [OP_PHP] = {"PHP", op_php, addr_imp, 3},
    [OP_PLP] = {"PLP", op_plp, addr_imp, 4},
    [OP_PHA] = {"PHA", op_pha, addr_imp, 3},
    [OP_PLA] = {"PLA", op_pla, addr_imp, 4},

    [OP_TSX] = {"TSX", op_tsx, addr_imp, 2},
    [OP_TXS] = {"TXS", op_txs, addr_imp, 2},

    // flags
    [OP_CLC] = {"CLC", op_clc, addr_imp, 2},
    [OP_SEC] = {"SEC", op_sec, addr_imp, 2},
    [OP_CLI] = {"CLI", op_cli, addr_imp, 2},
    [OP_SEI] = {"SEI", op_sei, addr_imp, 2},
    [OP_CLV] = {"CLV", op_clv, addr_imp, 2},
    [OP_CLD] = {"CLD", op_cld, addr_imp, 2},
    [OP_SED] = {"SED", op_sed, addr_imp, 2},

    // unofficial
    [0x02] = UNOFFICIAL,
    [0x03] = UNOFFICIAL,
    [0x04] = UNOFFICIAL,
    [0x07] = UNOFFICIAL,
    [0x0B] = UNOFFICIAL,
    [0x0C] = UNOFFICIAL,
    [0x0F] = UNOFFICIAL,
    [0x12] = UNOFFICIAL,
    [0x13] = UNOFFICIAL,
    [0x14] = UNOFFICIAL,
    [0x17] = UNOFFICIAL,
    [0x1A] = UNOFFICIAL,
    [0x1B] = UNOFFICIAL,
    [0x1C] = UNOFFICIAL,
    [0x1F] = UNOFFICIAL,
    [0x22] = UNOFFICIAL,
    [0x23] = UNOFFICIAL,
    [0x27] = UNOFFICIAL,
    [0x2B] = UNOFFICIAL,
    [0x2F] = UNOFFICIAL,
    [0x32] = UNOFFICIAL,
    [0x33] = UNOFFICIAL,
    [0x34] = UNOFFICIAL,
    [0x37] = UNOFFICIAL,
    [0x3A] = UNOFFICIAL,
    [0x3B] = UNOFFICIAL,
    [0x3C] = UNOFFICIAL,
    [0x3F] = UNOFFICIAL,
    [0x42] = UNOFFICIAL,
    [0x43] = UNOFFICIAL,
    [0x44] = UNOFFICIAL,
    [0x47] = UNOFFICIAL,
    [0x4B] = UNOFFICIAL,
    [0x4F] = UNOFFICIAL,
    [0x52] = UNOFFICIAL,
    [0x53] = UNOFFICIAL,
    [0x54] = UNOFFICIAL,
    [0x57] = UNOFFICIAL,
    [0x5A] = UNOFFICIAL,
    [0x5B] = UNOFFICIAL,
    [0x5C] = UNOFFICIAL,
    [0x5F] = UNOFFICIAL,
    [0x62] = UNOFFICIAL,
    [0x63] = UNOFFICIAL,
    [0x64] = UNOFFICIAL,
    [0x67] = UNOFFICIAL,
    [0x6B] = UNOFFICIAL,
    [0x6F] = UNOFFICIAL,
    [0x72] = UNOFFICIAL,
    [0x73] = UNOFFICIAL,
    [0x74] = UNOFFICIAL,
    [0x77] = UNOFFICIAL,
    [0x7A] = UNOFFICIAL,
    [0x7B] = UNOFFICIAL,
    [0x7C] = UNOFFICIAL,
    [0x7F] = UNOFFICIAL,
    [0x80] = UNOFFICIAL,
    [0x82] = UNOFFICIAL,
    [0x83] = UNOFFICIAL,
    [0x87] = UNOFFICIAL,
    [0x89] = UNOFFICIAL,
    [0x8B] = UNOFFICIAL,
    [0x8F] = UNOFFICIAL,
    [0x92] = UNOFFICIAL,
    [0x93] = UNOFFICIAL,
    [0x97] = UNOFFICIAL,
    [0x9B] = UNOFFICIAL,
    [0x9C] = UNOFFICIAL,
    [0x9E] = UNOFFICIAL,
    [0x9F] = UNOFFICIAL,
    [0xA3] = UNOFFICIAL,
    [0xA7] = UNOFFICIAL,
    [0xAB] = UNOFFICIAL,
    [0xAF] = UNOFFICIAL,
    [0xB2] = UNOFFICIAL,
    [0xB3] = UNOFFICIAL,
    [0xB7] = UNOFFICIAL,
    [0xBB] = UNOFFICIAL,
    [0xBF] = UNOFFICIAL,
    [0xC2] = UNOFFICIAL,
    [0xC3] = UNOFFICIAL,
    [0xC7] = UNOFFICIAL,
    [0xCB] = UNOFFICIAL,
    [0xCF] = UNOFFICIAL,
    [0xD2] = UNOFFICIAL,
    [0xD3] = UNOFFICIAL,
    [0xD4] = UNOFFICIAL,
    [0xD7] = UNOFFICIAL,
    [0xDA] = UNOFFICIAL,
    [0xDB] = UNOFFICIAL,
    [0xDC] = UNOFFICIAL,
    [0xDF] = UNOFFICIAL,
    [0xE2] = UNOFFICIAL,
    [0xE3] = UNOFFICIAL,
    [0xE7] = UNOFFICIAL,
    [0xEB] = UNOFFICIAL,
    [0xEF] = UNOFFICIAL,
    [0xF2] = UNOFFICIAL,
    [0xF3] = UNOFFICIAL,
    [0xF4] = UNOFFICIAL,
    [0xF7] = UNOFFICIAL,
    [0xFA] = UNOFFICIAL,
    [0xFB] = UNOFFICIAL,
    [0xFC] = UNOFFICIAL,
    [0xFF] = UNOFFICIAL,
};

void cpu_reset(MOS6502 *cpu)
{
    cpu->a = 0x00;
    cpu->x = 0x00;
    cpu->y = 0x00;
    cpu->sp = 0xFD;
    cpu->status = FLAG_U | FLAG_I;

    cpu->pc = cpu_read_word(cpu, ADDR_RESET_VECTOR);

    cpu->branch_offset = 0x0000;
    cpu->address = 0x0000;
    cpu->fetched_data = 0x00;
    cpu->opcode = 0x00;
    cpu->cycles = 0;
    cpu->nmi_line = cpu->bus->nmi != 0;
    cpu->nmi_pending = 0;
    cpu->irq_masked = 1;
    cpu->in_sequence = 0;
    cpu->total_cycles = 7; // reset sequence cost (an interrupt sequence with writes turned off)
}

void cpu_connect_bus(MOS6502 *cpu, Bus *bus)
{
    cpu->bus = bus;
    cpu->no_decimal = 0;
}

Interrupt cpu_next_interrupt(const MOS6502 *cpu)
{
    if (cpu->in_sequence) {
        return INTERRUPT_NONE;
    }
    if (cpu->nmi_pending || (cpu->bus->nmi && !cpu->nmi_line)) {
        return INTERRUPT_NMI;
    }
    if (cpu->bus->irq && !cpu->irq_masked) {
        return INTERRUPT_IRQ;
    }
    return INTERRUPT_NONE;
}

static void take_interrupt(MOS6502 *cpu, word vector)
{
    cpu_push_word(cpu, cpu->pc);
    cpu_push(cpu, (cpu->status & ~FLAG_B) | FLAG_U); // B clear is how a handler tells it from BRK
    CPU_SET_FLAG(cpu, FLAG_I);
    cpu->pc = cpu_read_word(cpu, vector);

    cpu->irq_masked = 1;
    cpu->in_sequence = 1;
    cpu->cycles = 7;
    cpu->total_cycles += cpu->cycles;
}

int cpu_step(MOS6502 *cpu)
{
    Interrupt interrupt = cpu_next_interrupt(cpu);

    // NMI triggers on the edge, so remember one that cannot be taken right now
    if (cpu->bus->nmi && !cpu->nmi_line) {
        cpu->nmi_pending = 1;
    }
    cpu->nmi_line = cpu->bus->nmi != 0;

    if (interrupt == INTERRUPT_NMI) {
        cpu->nmi_pending = 0;
        take_interrupt(cpu, ADDR_NMI_VECTOR);
        return cpu->cycles;
    }
    if (interrupt == INTERRUPT_IRQ) {
        take_interrupt(cpu, ADDR_IRQ_VECTOR);
        return cpu->cycles;
    }

    byte masked_before = CPU_GET_FLAG(cpu, FLAG_I);

    cpu->opcode = cpu_read(cpu, cpu->pc++);

    cpu->cycles = lookup[cpu->opcode].cycles;

    byte addr_cycles = lookup[cpu->opcode].mode(cpu);
    byte op_cycles = lookup[cpu->opcode].operate(cpu);

    cpu->cycles += (addr_cycles & op_cycles);
    cpu->total_cycles += cpu->cycles;

    // CLI, SEI and PLP change I after the chip has checked for an IRQ, so the
    // check that follows them still goes by the old value
    int late = cpu->opcode == OP_CLI || cpu->opcode == OP_SEI || cpu->opcode == OP_PLP;
    cpu->irq_masked = late ? masked_before : CPU_GET_FLAG(cpu, FLAG_I);
    cpu->in_sequence = cpu->opcode == OP_BRK;

    return cpu->cycles;
}
