#include "mos6502.h"
#include "instructions.h"
#include "opcodes.h"

// An unofficial opcode: does nothing, takes one byte and 2 cycles
#define UNOFFICIAL {"XXX", op_xxx, addr_imp}

const struct Instruction lookup[256] = {
    [OP_NOP] = {"NOP", op_nop, addr_imp},

    // access
    [OP_LDA_IMM] = {"LDA", op_lda, addr_imm},
    [OP_LDA_ZP0] = {"LDA", op_lda, addr_zp0},
    [OP_LDA_ZP0_X] = {"LDA", op_lda, addr_zp0x},
    [OP_LDA_ABS] = {"LDA", op_lda, addr_abs},
    [OP_LDA_ABS_X] = {"LDA", op_lda, addr_absx},
    [OP_LDA_ABS_Y] = {"LDA", op_lda, addr_absy},
    [OP_LDA_IND_X] = {"LDA", op_lda, addr_indx},
    [OP_LDA_IND_Y] = {"LDA", op_lda, addr_indy},

    [OP_STA_ZP0] = {"STA", op_sta, addr_zp0},
    [OP_STA_ZP0_X] = {"STA", op_sta, addr_zp0x},
    [OP_STA_ABS] = {"STA", op_sta, addr_abs},
    [OP_STA_ABS_X] = {"STA", op_sta, addr_absxw},
    [OP_STA_ABS_Y] = {"STA", op_sta, addr_absyw},
    [OP_STA_IND_X] = {"STA", op_sta, addr_indx},
    [OP_STA_IND_Y] = {"STA", op_sta, addr_indyw},

    [OP_LDX_IMM] = {"LDX", op_ldx, addr_imm},
    [OP_LDX_ZP0] = {"LDX", op_ldx, addr_zp0},
    [OP_LDX_ZP0_Y] = {"LDX", op_ldx, addr_zp0y},
    [OP_LDX_ABS] = {"LDX", op_ldx, addr_abs},
    [OP_LDX_ABS_Y] = {"LDX", op_ldx, addr_absy},

    [OP_STX_ZP0] = {"STX", op_stx, addr_zp0},
    [OP_STX_ZP0_Y] = {"STX", op_stx, addr_zp0y},
    [OP_STX_ABS] = {"STX", op_stx, addr_abs},

    [OP_LDY_IMM] = {"LDY", op_ldy, addr_imm},
    [OP_LDY_ZP0] = {"LDY", op_ldy, addr_zp0},
    [OP_LDY_ZP0_X] = {"LDY", op_ldy, addr_zp0x},
    [OP_LDY_ABS] = {"LDY", op_ldy, addr_abs},
    [OP_LDY_ABS_X] = {"LDY", op_ldy, addr_absx},

    [OP_STY_ZP0] = {"STY", op_sty, addr_zp0},
    [OP_STY_ZP0_X] = {"STY", op_sty, addr_zp0x},
    [OP_STY_ABS] = {"STY", op_sty, addr_abs},

    // transfer
    [OP_TAX] = {"TAX", op_tax, addr_imp},
    [OP_TXA] = {"TXA", op_txa, addr_imp},

    [OP_TAY] = {"TAY", op_tay, addr_imp},
    [OP_TYA] = {"TYA", op_tya, addr_imp},

    // arithmetic
    [OP_ADC_IMM] = {"ADC", op_adc, addr_imm},
    [OP_ADC_ZP0] = {"ADC", op_adc, addr_zp0},
    [OP_ADC_ZP0_X] = {"ADC", op_adc, addr_zp0x},
    [OP_ADC_ABS] = {"ADC", op_adc, addr_abs},
    [OP_ADC_ABS_X] = {"ADC", op_adc, addr_absx},
    [OP_ADC_ABS_Y] = {"ADC", op_adc, addr_absy},
    [OP_ADC_IND_X] = {"ADC", op_adc, addr_indx},
    [OP_ADC_IND_Y] = {"ADC", op_adc, addr_indy},

    [OP_SBC_IMM] = {"SBC", op_sbc, addr_imm},
    [OP_SBC_ZP0] = {"SBC", op_sbc, addr_zp0},
    [OP_SBC_ZP0_X] = {"SBC", op_sbc, addr_zp0x},
    [OP_SBC_ABS] = {"SBC", op_sbc, addr_abs},
    [OP_SBC_ABS_X] = {"SBC", op_sbc, addr_absx},
    [OP_SBC_ABS_Y] = {"SBC", op_sbc, addr_absy},
    [OP_SBC_IND_X] = {"SBC", op_sbc, addr_indx},
    [OP_SBC_IND_Y] = {"SBC", op_sbc, addr_indy},

    [OP_INC_ZP0] = {"INC", op_inc, addr_zp0},
    [OP_INC_ZP0_X] = {"INC", op_inc, addr_zp0x},
    [OP_INC_ABS] = {"INC", op_inc, addr_abs},
    [OP_INC_ABS_X] = {"INC", op_inc, addr_absxw},

    [OP_DEC_ZP0] = {"DEC", op_dec, addr_zp0},
    [OP_DEC_ZP0_X] = {"DEC", op_dec, addr_zp0x},
    [OP_DEC_ABS] = {"DEC", op_dec, addr_abs},
    [OP_DEC_ABS_X] = {"DEC", op_dec, addr_absxw},

    [OP_INX] = {"INX", op_inx, addr_imp},
    [OP_DEX] = {"DEX", op_dex, addr_imp},
    [OP_INY] = {"INY", op_iny, addr_imp},
    [OP_DEY] = {"DEY", op_dey, addr_imp},

    // shift
    [OP_ASL_ACC] = {"ASL", op_asl, addr_acc},
    [OP_ASL_ZP0] = {"ASL", op_asl, addr_zp0},
    [OP_ASL_ZP0_X] = {"ASL", op_asl, addr_zp0x},
    [OP_ASL_ABS] = {"ASL", op_asl, addr_abs},
    [OP_ASL_ABS_X] = {"ASL", op_asl, addr_absxw},

    [OP_LSR_ACC] = {"LSR", op_lsr, addr_acc},
    [OP_LSR_ZP0] = {"LSR", op_lsr, addr_zp0},
    [OP_LSR_ZP0_X] = {"LSR", op_lsr, addr_zp0x},
    [OP_LSR_ABS] = {"LSR", op_lsr, addr_abs},
    [OP_LSR_ABS_X] = {"LSR", op_lsr, addr_absxw},

    [OP_ROL_ACC] = {"ROL", op_rol, addr_acc},
    [OP_ROL_ZP0] = {"ROL", op_rol, addr_zp0},
    [OP_ROL_ZP0_X] = {"ROL", op_rol, addr_zp0x},
    [OP_ROL_ABS] = {"ROL", op_rol, addr_abs},
    [OP_ROL_ABS_X] = {"ROL", op_rol, addr_absxw},

    [OP_ROR_ACC] = {"ROR", op_ror, addr_acc},
    [OP_ROR_ZP0] = {"ROR", op_ror, addr_zp0},
    [OP_ROR_ZP0_X] = {"ROR", op_ror, addr_zp0x},
    [OP_ROR_ABS] = {"ROR", op_ror, addr_abs},
    [OP_ROR_ABS_X] = {"ROR", op_ror, addr_absxw},

    // bitwise
    [OP_AND_IMM] = {"AND", op_and, addr_imm},
    [OP_AND_ZP0] = {"AND", op_and, addr_zp0},
    [OP_AND_ZP0_X] = {"AND", op_and, addr_zp0x},
    [OP_AND_ABS] = {"AND", op_and, addr_abs},
    [OP_AND_ABS_X] = {"AND", op_and, addr_absx},
    [OP_AND_ABS_Y] = {"AND", op_and, addr_absy},
    [OP_AND_IND_X] = {"AND", op_and, addr_indx},
    [OP_AND_IND_Y] = {"AND", op_and, addr_indy},

    [OP_ORA_IMM] = {"ORA", op_ora, addr_imm},
    [OP_ORA_ZP0] = {"ORA", op_ora, addr_zp0},
    [OP_ORA_ZP0_X] = {"ORA", op_ora, addr_zp0x},
    [OP_ORA_ABS] = {"ORA", op_ora, addr_abs},
    [OP_ORA_ABS_X] = {"ORA", op_ora, addr_absx},
    [OP_ORA_ABS_Y] = {"ORA", op_ora, addr_absy},
    [OP_ORA_IND_X] = {"ORA", op_ora, addr_indx},
    [OP_ORA_IND_Y] = {"ORA", op_ora, addr_indy},

    [OP_EOR_IMM] = {"EOR", op_eor, addr_imm},
    [OP_EOR_ZP0] = {"EOR", op_eor, addr_zp0},
    [OP_EOR_ZP0_X] = {"EOR", op_eor, addr_zp0x},
    [OP_EOR_ABS] = {"EOR", op_eor, addr_abs},
    [OP_EOR_ABS_X] = {"EOR", op_eor, addr_absx},
    [OP_EOR_ABS_Y] = {"EOR", op_eor, addr_absy},
    [OP_EOR_IND_X] = {"EOR", op_eor, addr_indx},
    [OP_EOR_IND_Y] = {"EOR", op_eor, addr_indy},

    [OP_BIT_ZP0] = {"BIT", op_bit, addr_zp0},
    [OP_BIT_ABS] = {"BIT", op_bit, addr_abs},

    // compare
    [OP_CMP_IMM] = {"CMP", op_cmp, addr_imm},
    [OP_CMP_ZP0] = {"CMP", op_cmp, addr_zp0},
    [OP_CMP_ZP0_X] = {"CMP", op_cmp, addr_zp0x},
    [OP_CMP_ABS] = {"CMP", op_cmp, addr_abs},
    [OP_CMP_ABS_X] = {"CMP", op_cmp, addr_absx},
    [OP_CMP_ABS_Y] = {"CMP", op_cmp, addr_absy},
    [OP_CMP_IND_X] = {"CMP", op_cmp, addr_indx},
    [OP_CMP_IND_Y] = {"CMP", op_cmp, addr_indy},

    [OP_CPX_IMM] = {"CPX", op_cpx, addr_imm},
    [OP_CPX_ZP0] = {"CPX", op_cpx, addr_zp0},
    [OP_CPX_ABS] = {"CPX", op_cpx, addr_abs},

    [OP_CPY_IMM] = {"CPY", op_cpy, addr_imm},
    [OP_CPY_ZP0] = {"CPY", op_cpy, addr_zp0},
    [OP_CPY_ABS] = {"CPY", op_cpy, addr_abs},

    // branch
    [OP_BPL] = {"BPL", op_bpl, addr_rel},
    [OP_BMI] = {"BMI", op_bmi, addr_rel},
    [OP_BVC] = {"BVC", op_bvc, addr_rel},
    [OP_BVS] = {"BVS", op_bvs, addr_rel},
    [OP_BCC] = {"BCC", op_bcc, addr_rel},
    [OP_BCS] = {"BCS", op_bcs, addr_rel},
    [OP_BNE] = {"BNE", op_bne, addr_rel},
    [OP_BEQ] = {"BEQ", op_beq, addr_rel},

    // jump
    [OP_JMP_ABS] = {"JMP", op_jmp, addr_abs},
    [OP_JMP_IND] = {"JMP", op_jmp, addr_ind},

    [OP_JSR] = {"JSR", op_jsr, addr_jsr},
    [OP_RTS] = {"RTS", op_rts, addr_imp},

    [OP_BRK] = {"BRK", op_brk, addr_imp},
    [OP_RTI] = {"RTI", op_rti, addr_imp},

    // stack
    [OP_PHP] = {"PHP", op_php, addr_imp},
    [OP_PLP] = {"PLP", op_plp, addr_imp},
    [OP_PHA] = {"PHA", op_pha, addr_imp},
    [OP_PLA] = {"PLA", op_pla, addr_imp},

    [OP_TSX] = {"TSX", op_tsx, addr_imp},
    [OP_TXS] = {"TXS", op_txs, addr_imp},

    // flags
    [OP_CLC] = {"CLC", op_clc, addr_imp},
    [OP_SEC] = {"SEC", op_sec, addr_imp},
    [OP_CLI] = {"CLI", op_cli, addr_imp},
    [OP_SEI] = {"SEI", op_sei, addr_imp},
    [OP_CLV] = {"CLV", op_clv, addr_imp},
    [OP_CLD] = {"CLD", op_cld, addr_imp},
    [OP_SED] = {"SED", op_sed, addr_imp},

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

// The chip goes through the motions of an interrupt, with its writes turned into
// reads; that is why SP ends up at $FD
void cpu_reset(MOS6502 *cpu)
{
    cpu->pc = 0x0000;
    cpu->a = 0x00;
    cpu->x = 0x00;
    cpu->y = 0x00;
    cpu->sp = 0x00;
    cpu->status = FLAG_U | FLAG_I;

    cpu->branch_offset = 0x0000;
    cpu->address = 0x0000;
    cpu->fetched_data = 0x00;
    cpu->opcode = 0x00;
    cpu->cycles = 0;
    cpu->total_cycles = 0;

    cpu->nmi_line = cpu->bus->nmi != 0;
    cpu->nmi_pending = 0;
    cpu->interrupt_seen = 0;

    cpu_read(cpu, cpu->pc);
    cpu_read(cpu, cpu->pc);
    for (int i = 0; i < 3; i++) {
        cpu_read(cpu, STACK_BASE_ADDR + cpu->sp--);
    }
    cpu->pc = cpu_read_word(cpu, ADDR_RESET_VECTOR);

    cpu->interrupt_polled = 0;
}

void cpu_connect_bus(MOS6502 *cpu, Bus *bus)
{
    cpu->bus = bus;
    cpu->no_decimal = 0;
}

Interrupt cpu_next_interrupt(const MOS6502 *cpu)
{
    if (!cpu->interrupt_polled) {
        return INTERRUPT_NONE;
    }
    return cpu->nmi_pending ? INTERRUPT_NMI : INTERRUPT_IRQ;
}

void cpu_enter_handler(MOS6502 *cpu, byte b_flag)
{
    cpu_push_word(cpu, cpu->pc);

    // Only now does the chip pick a vector. An NMI that came in by this time takes
    // over, even from a BRK that is under way.
    word vector = cpu->nmi_pending ? ADDR_NMI_VECTOR : ADDR_IRQ_VECTOR;
    cpu->nmi_pending = 0;

    // B is how a handler tells BRK from an interrupt
    cpu_push(cpu, (cpu->status & ~FLAG_B) | FLAG_U | b_flag);
    CPU_SET_FLAG(cpu, FLAG_I);
    cpu->pc = cpu_read_word(cpu, vector);

    // A handler always gets to run one instruction before the next interrupt
    cpu->interrupt_polled = 0;
}

int cpu_step(MOS6502 *cpu)
{
    cpu->cycles = 0;

    if (cpu->interrupt_polled) {
        cpu_read(cpu, cpu->pc);
        cpu_read(cpu, cpu->pc);
        cpu_enter_handler(cpu, 0);
        return cpu->cycles;
    }

    cpu->opcode = cpu_read(cpu, cpu->pc++);
    lookup[cpu->opcode].mode(cpu);
    lookup[cpu->opcode].operate(cpu);

    return cpu->cycles;
}
