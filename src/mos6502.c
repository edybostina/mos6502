#include "mos6502.h"
#include "instructions.h"
#include "opcodes.h"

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

    // unofficial: read, change and write back, then use the result
    [OP_SLO_ZP0] = {"*SLO", op_slo, addr_zp0},
    [OP_SLO_ZP0_X] = {"*SLO", op_slo, addr_zp0x},
    [OP_SLO_ABS] = {"*SLO", op_slo, addr_abs},
    [OP_SLO_ABS_X] = {"*SLO", op_slo, addr_absxw},
    [OP_SLO_ABS_Y] = {"*SLO", op_slo, addr_absyw},
    [OP_SLO_IND_X] = {"*SLO", op_slo, addr_indx},
    [OP_SLO_IND_Y] = {"*SLO", op_slo, addr_indyw},

    [OP_RLA_ZP0] = {"*RLA", op_rla, addr_zp0},
    [OP_RLA_ZP0_X] = {"*RLA", op_rla, addr_zp0x},
    [OP_RLA_ABS] = {"*RLA", op_rla, addr_abs},
    [OP_RLA_ABS_X] = {"*RLA", op_rla, addr_absxw},
    [OP_RLA_ABS_Y] = {"*RLA", op_rla, addr_absyw},
    [OP_RLA_IND_X] = {"*RLA", op_rla, addr_indx},
    [OP_RLA_IND_Y] = {"*RLA", op_rla, addr_indyw},

    [OP_SRE_ZP0] = {"*SRE", op_sre, addr_zp0},
    [OP_SRE_ZP0_X] = {"*SRE", op_sre, addr_zp0x},
    [OP_SRE_ABS] = {"*SRE", op_sre, addr_abs},
    [OP_SRE_ABS_X] = {"*SRE", op_sre, addr_absxw},
    [OP_SRE_ABS_Y] = {"*SRE", op_sre, addr_absyw},
    [OP_SRE_IND_X] = {"*SRE", op_sre, addr_indx},
    [OP_SRE_IND_Y] = {"*SRE", op_sre, addr_indyw},

    [OP_RRA_ZP0] = {"*RRA", op_rra, addr_zp0},
    [OP_RRA_ZP0_X] = {"*RRA", op_rra, addr_zp0x},
    [OP_RRA_ABS] = {"*RRA", op_rra, addr_abs},
    [OP_RRA_ABS_X] = {"*RRA", op_rra, addr_absxw},
    [OP_RRA_ABS_Y] = {"*RRA", op_rra, addr_absyw},
    [OP_RRA_IND_X] = {"*RRA", op_rra, addr_indx},
    [OP_RRA_IND_Y] = {"*RRA", op_rra, addr_indyw},

    [OP_DCP_ZP0] = {"*DCP", op_dcp, addr_zp0},
    [OP_DCP_ZP0_X] = {"*DCP", op_dcp, addr_zp0x},
    [OP_DCP_ABS] = {"*DCP", op_dcp, addr_abs},
    [OP_DCP_ABS_X] = {"*DCP", op_dcp, addr_absxw},
    [OP_DCP_ABS_Y] = {"*DCP", op_dcp, addr_absyw},
    [OP_DCP_IND_X] = {"*DCP", op_dcp, addr_indx},
    [OP_DCP_IND_Y] = {"*DCP", op_dcp, addr_indyw},

    [OP_ISB_ZP0] = {"*ISB", op_isb, addr_zp0},
    [OP_ISB_ZP0_X] = {"*ISB", op_isb, addr_zp0x},
    [OP_ISB_ABS] = {"*ISB", op_isb, addr_abs},
    [OP_ISB_ABS_X] = {"*ISB", op_isb, addr_absxw},
    [OP_ISB_ABS_Y] = {"*ISB", op_isb, addr_absyw},
    [OP_ISB_IND_X] = {"*ISB", op_isb, addr_indx},
    [OP_ISB_IND_Y] = {"*ISB", op_isb, addr_indyw},

    // unofficial: two registers at once
    [OP_SAX_ZP0] = {"*SAX", op_sax, addr_zp0},
    [OP_SAX_ZP0_Y] = {"*SAX", op_sax, addr_zp0y},
    [OP_SAX_ABS] = {"*SAX", op_sax, addr_abs},
    [OP_SAX_IND_X] = {"*SAX", op_sax, addr_indx},

    [OP_LAX_ZP0] = {"*LAX", op_lax, addr_zp0},
    [OP_LAX_ZP0_Y] = {"*LAX", op_lax, addr_zp0y},
    [OP_LAX_ABS] = {"*LAX", op_lax, addr_abs},
    [OP_LAX_ABS_Y] = {"*LAX", op_lax, addr_absy},
    [OP_LAX_IND_X] = {"*LAX", op_lax, addr_indx},
    [OP_LAX_IND_Y] = {"*LAX", op_lax, addr_indy},

    [OP_LAS_ABS_Y] = {"*LAS", op_las, addr_absy},

    // unofficial: immediate
    [OP_ANC_IMM] = {"*ANC", op_anc, addr_imm},
    [OP_ANC2_IMM] = {"*ANC", op_anc, addr_imm},
    [OP_ALR_IMM] = {"*ALR", op_alr, addr_imm},
    [OP_ARR_IMM] = {"*ARR", op_arr, addr_imm},
    [OP_SBX_IMM] = {"*SBX", op_sbx, addr_imm},

    [OP_USBC_IMM] = {"*SBC", op_sbc, addr_imm},

    // unofficial: unstable
    [OP_ANE_IMM] = {"*ANE", op_ane, addr_imm},
    [OP_LXA_IMM] = {"*LXA", op_lxa, addr_imm},
    [OP_SHA_ABS_Y] = {"*SHA", op_sha, addr_absyw},
    [OP_SHA_IND_Y] = {"*SHA", op_sha, addr_indyw},

    [OP_TAS_ABS_Y] = {"*TAS", op_tas, addr_absyw},
    [OP_SHY_ABS_X] = {"*SHY", op_shy, addr_absxw},
    [OP_SHX_ABS_Y] = {"*SHX", op_shx, addr_absyw},

    // unofficial: do nothing, some after a read
    [OP_NOP_1A] = {"*NOP", op_nop, addr_imp},
    [OP_NOP_3A] = {"*NOP", op_nop, addr_imp},
    [OP_NOP_5A] = {"*NOP", op_nop, addr_imp},
    [OP_NOP_7A] = {"*NOP", op_nop, addr_imp},
    [OP_NOP_DA] = {"*NOP", op_nop, addr_imp},
    [OP_NOP_FA] = {"*NOP", op_nop, addr_imp},

    [OP_NOP_80] = {"*NOP", op_nop_read, addr_imm},
    [OP_NOP_82] = {"*NOP", op_nop_read, addr_imm},
    [OP_NOP_89] = {"*NOP", op_nop_read, addr_imm},
    [OP_NOP_C2] = {"*NOP", op_nop_read, addr_imm},
    [OP_NOP_E2] = {"*NOP", op_nop_read, addr_imm},
    [OP_NOP_04] = {"*NOP", op_nop_read, addr_zp0},
    [OP_NOP_44] = {"*NOP", op_nop_read, addr_zp0},
    [OP_NOP_64] = {"*NOP", op_nop_read, addr_zp0},
    [OP_NOP_14] = {"*NOP", op_nop_read, addr_zp0x},
    [OP_NOP_34] = {"*NOP", op_nop_read, addr_zp0x},
    [OP_NOP_54] = {"*NOP", op_nop_read, addr_zp0x},
    [OP_NOP_74] = {"*NOP", op_nop_read, addr_zp0x},
    [OP_NOP_D4] = {"*NOP", op_nop_read, addr_zp0x},
    [OP_NOP_F4] = {"*NOP", op_nop_read, addr_zp0x},
    [OP_NOP_0C] = {"*NOP", op_nop_read, addr_abs},
    [OP_NOP_1C] = {"*NOP", op_nop_read, addr_absx},
    [OP_NOP_3C] = {"*NOP", op_nop_read, addr_absx},
    [OP_NOP_5C] = {"*NOP", op_nop_read, addr_absx},
    [OP_NOP_7C] = {"*NOP", op_nop_read, addr_absx},
    [OP_NOP_DC] = {"*NOP", op_nop_read, addr_absx},
    [OP_NOP_FC] = {"*NOP", op_nop_read, addr_absx},

    // unofficial: stop the CPU until a reset
    [OP_JAM_02] = {"*JAM", op_jam, addr_imp},
    [OP_JAM_12] = {"*JAM", op_jam, addr_imp},
    [OP_JAM_22] = {"*JAM", op_jam, addr_imp},
    [OP_JAM_32] = {"*JAM", op_jam, addr_imp},
    [OP_JAM_42] = {"*JAM", op_jam, addr_imp},
    [OP_JAM_52] = {"*JAM", op_jam, addr_imp},
    [OP_JAM_62] = {"*JAM", op_jam, addr_imp},
    [OP_JAM_72] = {"*JAM", op_jam, addr_imp},
    [OP_JAM_92] = {"*JAM", op_jam, addr_imp},
    [OP_JAM_B2] = {"*JAM", op_jam, addr_imp},
    [OP_JAM_D2] = {"*JAM", op_jam, addr_imp},
    [OP_JAM_F2] = {"*JAM", op_jam, addr_imp},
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
    cpu->jammed = 0;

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

    if (cpu->jammed) {
        cpu_read(cpu, 0xFFFF);
        return cpu->cycles;
    }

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
