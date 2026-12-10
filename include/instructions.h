#ifndef INSTRUCTIONS_H
#define INSTRUCTIONS_H

#include "mos6502.h"

struct Instruction {
    const char *name; // starts with a * if it is unofficial, as in nestest.log
    void (*operate)(MOS6502 *);
    void (*mode)(MOS6502 *);
};

extern const struct Instruction lookup[256]; // by opcode

// access
void op_lda(MOS6502 *cpu);
void op_sta(MOS6502 *cpu);
void op_ldx(MOS6502 *cpu);
void op_stx(MOS6502 *cpu);
void op_ldy(MOS6502 *cpu);
void op_sty(MOS6502 *cpu);

// transfer
void op_tax(MOS6502 *cpu);
void op_txa(MOS6502 *cpu);
void op_tay(MOS6502 *cpu);
void op_tya(MOS6502 *cpu);

// arithmetic
void op_adc(MOS6502 *cpu);
void op_sbc(MOS6502 *cpu);
void op_inc(MOS6502 *cpu);
void op_dec(MOS6502 *cpu);
void op_inx(MOS6502 *cpu);
void op_dex(MOS6502 *cpu);
void op_iny(MOS6502 *cpu);
void op_dey(MOS6502 *cpu);

// shift
void op_asl(MOS6502 *cpu);
void op_lsr(MOS6502 *cpu);
void op_rol(MOS6502 *cpu);
void op_ror(MOS6502 *cpu);

// bitwise
void op_and(MOS6502 *cpu);
void op_ora(MOS6502 *cpu);
void op_eor(MOS6502 *cpu);
void op_bit(MOS6502 *cpu);

// compare
void op_cmp(MOS6502 *cpu);
void op_cpx(MOS6502 *cpu);
void op_cpy(MOS6502 *cpu);

// branch
void op_bpl(MOS6502 *cpu);
void op_bmi(MOS6502 *cpu);
void op_bvc(MOS6502 *cpu);
void op_bvs(MOS6502 *cpu);
void op_bcc(MOS6502 *cpu);
void op_bcs(MOS6502 *cpu);
void op_bne(MOS6502 *cpu);
void op_beq(MOS6502 *cpu);

// jump
void op_jmp(MOS6502 *cpu);
void op_jsr(MOS6502 *cpu);
void op_rts(MOS6502 *cpu);
void op_brk(MOS6502 *cpu);
void op_rti(MOS6502 *cpu);

// stack
void op_pha(MOS6502 *cpu);
void op_pla(MOS6502 *cpu);
void op_php(MOS6502 *cpu);
void op_plp(MOS6502 *cpu);
void op_tsx(MOS6502 *cpu);
void op_txs(MOS6502 *cpu);

// flags
void op_clc(MOS6502 *cpu);
void op_sec(MOS6502 *cpu);
void op_cli(MOS6502 *cpu);
void op_sei(MOS6502 *cpu);
void op_clv(MOS6502 *cpu);
void op_cld(MOS6502 *cpu);
void op_sed(MOS6502 *cpu);

void op_nop(MOS6502 *cpu);

// unofficial :)
void op_slo(MOS6502 *cpu);
void op_rla(MOS6502 *cpu);
void op_sre(MOS6502 *cpu);
void op_rra(MOS6502 *cpu);
void op_dcp(MOS6502 *cpu);
void op_isb(MOS6502 *cpu);
void op_sax(MOS6502 *cpu);
void op_lax(MOS6502 *cpu);
void op_las(MOS6502 *cpu);
void op_anc(MOS6502 *cpu);
void op_alr(MOS6502 *cpu);
void op_arr(MOS6502 *cpu);
void op_sbx(MOS6502 *cpu);
void op_ane(MOS6502 *cpu);
void op_lxa(MOS6502 *cpu);
void op_sha(MOS6502 *cpu);
void op_tas(MOS6502 *cpu);
void op_shy(MOS6502 *cpu);
void op_shx(MOS6502 *cpu);
void op_nop_read(MOS6502 *cpu);
void op_jam(MOS6502 *cpu);

// The addressing modes leave the operand's address in cpu->address, and make the
// extra reads that the chip makes on the way. Indexing takes a cycle more when it
// crosses into the next page; instructions that write always take it, so they have
// modes of their own, ending in w.
void addr_imp(MOS6502 *cpu);   // implied
void addr_acc(MOS6502 *cpu);   // accumulator
void addr_imm(MOS6502 *cpu);   // immediate
void addr_zp0(MOS6502 *cpu);   // zero page
void addr_zp0x(MOS6502 *cpu);  // zero page, indexed
void addr_zp0y(MOS6502 *cpu);
void addr_abs(MOS6502 *cpu);   // absolute
void addr_absx(MOS6502 *cpu);  // absolute, indexed
void addr_absxw(MOS6502 *cpu);
void addr_absy(MOS6502 *cpu);
void addr_absyw(MOS6502 *cpu);
void addr_ind(MOS6502 *cpu);   // indirect
void addr_indx(MOS6502 *cpu);  // indexed, then indirect: (zp,X)
void addr_indy(MOS6502 *cpu);  // indirect, then indexed: (zp),Y
void addr_indyw(MOS6502 *cpu);
void addr_rel(MOS6502 *cpu);   // relative
void addr_jsr(MOS6502 *cpu);   // absolute, but op_jsr reads the high byte

#endif // INSTRUCTIONS_H
