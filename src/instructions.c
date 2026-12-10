#include "instructions.h"

static byte fetch(MOS6502 *cpu)
{
    if (lookup[cpu->opcode].mode != addr_acc) {
        cpu->fetched_data = cpu_read(cpu, cpu->address);
    }
    return cpu->fetched_data;
}

// The last three cycles of an instruction that reads, changes and writes: the chip
// writes the old value back while it works out the new one
static void write_back(MOS6502 *cpu, byte result)
{
    if (lookup[cpu->opcode].mode == addr_acc) {
        cpu->a = result;
    } else {
        cpu_write(cpu, cpu->address, cpu->fetched_data);
        cpu_write(cpu, cpu->address, result);
    }
}

// A taken branch looks at the interrupt lines at other times than the rest: before
// its second cycle and, if it crosses into another page, before its fourth, but
// not before its third
static void branch(MOS6502 *cpu)
{
    byte polled = cpu->interrupt_polled;
    word target = cpu->pc + cpu->branch_offset;

    cpu_read(cpu, cpu->pc);
    if ((target ^ cpu->pc) & 0xFF00) {
        cpu_read(cpu, (cpu->pc & 0xFF00) | (target & 0x00FF)); // the high byte is not fixed yet
        cpu->interrupt_polled |= polled;
    } else {
        cpu->interrupt_polled = polled;
    }

    cpu->pc = target;
}

void addr_imp(MOS6502 *cpu)
{
    cpu_read(cpu, cpu->pc);
}

void addr_acc(MOS6502 *cpu)
{
    cpu_read(cpu, cpu->pc);
    cpu->fetched_data = cpu->a;
}

void addr_imm(MOS6502 *cpu)
{
    cpu->address = cpu->pc++;
}

void addr_zp0(MOS6502 *cpu)
{
    cpu->address = cpu_read(cpu, cpu->pc++);
}

static void zero_page_indexed(MOS6502 *cpu, byte index)
{
    byte base = cpu_read(cpu, cpu->pc++);
    cpu_read(cpu, base); // while it adds the index
    cpu->address = (byte)(base + index);
}

void addr_zp0x(MOS6502 *cpu)
{
    zero_page_indexed(cpu, cpu->x);
}

void addr_zp0y(MOS6502 *cpu)
{
    zero_page_indexed(cpu, cpu->y);
}

void addr_rel(MOS6502 *cpu)
{
    cpu->branch_offset = (word)(int8_t)cpu_read(cpu, cpu->pc++);
}

static word read_operand_word(MOS6502 *cpu)
{
    word lo = cpu_read(cpu, cpu->pc++);
    word hi = cpu_read(cpu, cpu->pc++);
    return (hi << 8) | lo;
}

void addr_abs(MOS6502 *cpu)
{
    cpu->address = read_operand_word(cpu);
}

void addr_jsr(MOS6502 *cpu)
{
    cpu->address = cpu_read(cpu, cpu->pc++);
}

void addr_ind(MOS6502 *cpu)
{
    word ptr = read_operand_word(cpu);
    // NMOS bug: the pointer never carries into its high byte, so JMP ($xxFF) reads $xx00
    word ptr_next = (ptr & 0xFF00) | ((ptr + 1) & 0x00FF);

    word lo = cpu_read(cpu, ptr);
    word hi = cpu_read(cpu, ptr_next);
    cpu->address = (hi << 8) | lo;
}

// Adds an index to a base address. The chip adds the low bytes first and reads from
// there at once, with the base's high byte. Without a carry that is the operand; with
// one, or if the instruction writes, it was a wasted read.
static void add_index(MOS6502 *cpu, word base, byte index, int writes)
{
    cpu->address = base + index;

    word first_try = (base & 0xFF00) | (cpu->address & 0x00FF);
    if (writes || first_try != cpu->address) {
        cpu_read(cpu, first_try);
    }
}

void addr_absx(MOS6502 *cpu)
{
    add_index(cpu, read_operand_word(cpu), cpu->x, 0);
}

void addr_absxw(MOS6502 *cpu)
{
    add_index(cpu, read_operand_word(cpu), cpu->x, 1);
}

void addr_absy(MOS6502 *cpu)
{
    add_index(cpu, read_operand_word(cpu), cpu->y, 0);
}

void addr_absyw(MOS6502 *cpu)
{
    add_index(cpu, read_operand_word(cpu), cpu->y, 1);
}

// A pointer in page zero, which wraps around inside it
static word read_zero_page_word(MOS6502 *cpu, byte ptr)
{
    word lo = cpu_read(cpu, ptr);
    word hi = cpu_read(cpu, (byte)(ptr + 1));
    return (hi << 8) | lo;
}

void addr_indx(MOS6502 *cpu)
{
    zero_page_indexed(cpu, cpu->x);
    cpu->address = read_zero_page_word(cpu, cpu->address);
}

void addr_indy(MOS6502 *cpu)
{
    byte ptr = cpu_read(cpu, cpu->pc++);
    add_index(cpu, read_zero_page_word(cpu, ptr), cpu->y, 0);
}

void addr_indyw(MOS6502 *cpu)
{
    byte ptr = cpu_read(cpu, cpu->pc++);
    add_index(cpu, read_zero_page_word(cpu, ptr), cpu->y, 1);
}

// ----------------------------------------------------------------
// ----------------------------------------------------------------

void op_lda(MOS6502 *cpu)
{
    fetch(cpu);
    cpu->a = cpu->fetched_data;
    cpu_set_zn_flags(cpu, cpu->a);
}

void op_ldx(MOS6502 *cpu)
{
    fetch(cpu);
    cpu->x = cpu->fetched_data;
    cpu_set_zn_flags(cpu, cpu->x);
}

void op_ldy(MOS6502 *cpu)
{
    fetch(cpu);
    cpu->y = cpu->fetched_data;
    cpu_set_zn_flags(cpu, cpu->y);
}

void op_pha(MOS6502 *cpu)
{
    cpu_push(cpu, cpu->a);
}

void op_pla(MOS6502 *cpu)
{
    cpu_read(cpu, STACK_BASE_ADDR + cpu->sp); // while it moves the stack pointer
    cpu->a = cpu_pop(cpu);
    cpu_set_zn_flags(cpu, cpu->a);
}

void op_php(MOS6502 *cpu)
{
    cpu_push(cpu, cpu->status | FLAG_B | FLAG_U);
}

void op_plp(MOS6502 *cpu)
{
    cpu_read(cpu, STACK_BASE_ADDR + cpu->sp); // while it moves the stack pointer
    cpu->status = (cpu_pop(cpu) & ~FLAG_B) | FLAG_U;
}

void op_sta(MOS6502 *cpu)
{
    cpu_write(cpu, cpu->address, cpu->a);
}

void op_stx(MOS6502 *cpu)
{
    cpu_write(cpu, cpu->address, cpu->x);
}

void op_sty(MOS6502 *cpu)
{
    cpu_write(cpu, cpu->address, cpu->y);
}

void op_jmp(MOS6502 *cpu)
{
    cpu->pc = cpu->address;
}

void op_bpl(MOS6502 *cpu)
{
    if (!CPU_GET_FLAG(cpu, FLAG_N)) {
        branch(cpu);
    }
}

void op_bmi(MOS6502 *cpu)
{
    if (CPU_GET_FLAG(cpu, FLAG_N)) {
        branch(cpu);
    }
}

void op_bvc(MOS6502 *cpu)
{
    if (!CPU_GET_FLAG(cpu, FLAG_V)) {
        branch(cpu);
    }
}

void op_bvs(MOS6502 *cpu)
{
    if (CPU_GET_FLAG(cpu, FLAG_V)) {
        branch(cpu);
    }
}

void op_bcc(MOS6502 *cpu)
{
    if (!CPU_GET_FLAG(cpu, FLAG_C)) {
        branch(cpu);
    }
}

void op_bcs(MOS6502 *cpu)
{
    if (CPU_GET_FLAG(cpu, FLAG_C)) {
        branch(cpu);
    }
}

void op_bne(MOS6502 *cpu)
{
    if (!CPU_GET_FLAG(cpu, FLAG_Z)) {
        branch(cpu);
    }
}

void op_beq(MOS6502 *cpu)
{
    if (CPU_GET_FLAG(cpu, FLAG_Z)) {
        branch(cpu);
    }
}

// NMOS decimal mode: Z comes from the binary sum, N and V from the result
// before the high nibble is corrected, C from the corrected result
static byte adc_decimal(MOS6502 *cpu, byte m, word binary)
{
    byte a = cpu->a;

    word lo = (a & 0x0F) + (m & 0x0F) + CPU_GET_FLAG(cpu, FLAG_C);
    if (lo > 0x09) {
        lo += 0x06;
    }

    word hi = (a >> 4) + (m >> 4) + (lo > 0x0F);
    word result = (hi << 4) | (lo & 0x0F);

    CPU_SET_FLAG_IF(cpu, FLAG_Z, (binary & 0xFF) == 0);
    CPU_SET_FLAG_IF(cpu, FLAG_N, result & 0x80);
    CPU_SET_FLAG_IF(cpu, FLAG_V, (~(a ^ m) & (a ^ result)) & 0x80);

    if (hi > 0x09) {
        hi += 0x06;
    }
    CPU_SET_FLAG_IF(cpu, FLAG_C, hi > 0x0F);

    return ((hi << 4) | (lo & 0x0F)) & 0xFF;
}

// NMOS decimal mode: only A changes, every flag comes from the binary result
static byte sbc_decimal(byte a, byte m, byte carry)
{
    int lo = (a & 0x0F) - (m & 0x0F) - (1 - carry);
    int hi = (a >> 4) - (m >> 4);

    if (lo < 0) {
        lo -= 0x06;
        hi--;
    }
    if (hi < 0) {
        hi -= 0x06;
    }

    return ((hi & 0x0F) << 4) | (lo & 0x0F);
}

static void add(MOS6502 *cpu, byte m)
{
    word temp = (word)cpu->a + (word)m + (word)CPU_GET_FLAG(cpu, FLAG_C);

    if (CPU_GET_FLAG(cpu, FLAG_D) && !cpu->is_2a03) {
        cpu->a = adc_decimal(cpu, m, temp);
        return;
    }

    CPU_SET_FLAG_IF(cpu, FLAG_C, temp > 0xFF);
    CPU_SET_FLAG_IF(cpu, FLAG_V, (~((word)cpu->a ^ (word)m) & ((word)cpu->a ^ temp)) & 0x0080);

    cpu->a = temp & 0xFF;
    cpu_set_zn_flags(cpu, cpu->a);
}

static void subtract(MOS6502 *cpu, byte m)
{
    byte carry = CPU_GET_FLAG(cpu, FLAG_C);
    word val = (word)m ^ 0xFF;
    word temp = (word)cpu->a + val + (word)carry;

    CPU_SET_FLAG_IF(cpu, FLAG_C, temp > 0xFF);
    CPU_SET_FLAG_IF(cpu, FLAG_V, (~((word)cpu->a ^ val) & ((word)cpu->a ^ temp)) & 0x0080);
    cpu_set_zn_flags(cpu, temp & 0xFF);

    if (CPU_GET_FLAG(cpu, FLAG_D) && !cpu->is_2a03) {
        cpu->a = sbc_decimal(cpu->a, m, carry);
    } else {
        cpu->a = temp & 0xFF;
    }
}

void op_adc(MOS6502 *cpu)
{
    add(cpu, fetch(cpu));
}

void op_sbc(MOS6502 *cpu)
{
    subtract(cpu, fetch(cpu));
}

void op_clc(MOS6502 *cpu)
{
    CPU_CLR_FLAG(cpu, FLAG_C);
}
void op_sec(MOS6502 *cpu)
{
    CPU_SET_FLAG(cpu, FLAG_C);
}
void op_cli(MOS6502 *cpu)
{
    CPU_CLR_FLAG(cpu, FLAG_I);
}
void op_sei(MOS6502 *cpu)
{
    CPU_SET_FLAG(cpu, FLAG_I);
}
void op_clv(MOS6502 *cpu)
{
    CPU_CLR_FLAG(cpu, FLAG_V);
}
void op_cld(MOS6502 *cpu)
{
    CPU_CLR_FLAG(cpu, FLAG_D);
}
void op_sed(MOS6502 *cpu)
{
    CPU_SET_FLAG(cpu, FLAG_D);
}

void op_and(MOS6502 *cpu)
{
    fetch(cpu);

    cpu->a &= cpu->fetched_data;

    cpu_set_zn_flags(cpu, cpu->a);
}

void op_ora(MOS6502 *cpu)
{
    fetch(cpu);

    cpu->a |= cpu->fetched_data;

    cpu_set_zn_flags(cpu, cpu->a);
}

void op_eor(MOS6502 *cpu)
{
    fetch(cpu);

    cpu->a ^= cpu->fetched_data;

    cpu_set_zn_flags(cpu, cpu->a);
}

// The shifts return the result and leave the bit that fell out in C

static byte shift_left(MOS6502 *cpu, byte value)
{
    CPU_SET_FLAG_IF(cpu, FLAG_C, value & 0x80);
    return value << 1;
}

static byte shift_right(MOS6502 *cpu, byte value)
{
    CPU_SET_FLAG_IF(cpu, FLAG_C, value & 0x01);
    return value >> 1;
}

static byte rotate_left(MOS6502 *cpu, byte value)
{
    byte carry = CPU_GET_FLAG(cpu, FLAG_C) ? 0x01 : 0;
    return shift_left(cpu, value) | carry;
}

static byte rotate_right(MOS6502 *cpu, byte value)
{
    byte carry = CPU_GET_FLAG(cpu, FLAG_C) ? 0x80 : 0;
    return shift_right(cpu, value) | carry;
}

void op_asl(MOS6502 *cpu)
{
    byte result = shift_left(cpu, fetch(cpu));
    write_back(cpu, result);
    cpu_set_zn_flags(cpu, result);
}

void op_lsr(MOS6502 *cpu)
{
    byte result = shift_right(cpu, fetch(cpu));
    write_back(cpu, result);
    cpu_set_zn_flags(cpu, result);
}

void op_rol(MOS6502 *cpu)
{
    byte result = rotate_left(cpu, fetch(cpu));
    write_back(cpu, result);
    cpu_set_zn_flags(cpu, result);
}

void op_ror(MOS6502 *cpu)
{
    byte result = rotate_right(cpu, fetch(cpu));
    write_back(cpu, result);
    cpu_set_zn_flags(cpu, result);
}

static void compare(MOS6502 *cpu, byte reg, byte m)
{
    CPU_SET_FLAG_IF(cpu, FLAG_C, reg >= m);
    cpu_set_zn_flags(cpu, reg - m);
}

void op_cmp(MOS6502 *cpu)
{
    compare(cpu, cpu->a, fetch(cpu));
}

void op_cpx(MOS6502 *cpu)
{
    compare(cpu, cpu->x, fetch(cpu));
}

void op_cpy(MOS6502 *cpu)
{
    compare(cpu, cpu->y, fetch(cpu));
}

void op_inc(MOS6502 *cpu)
{
    fetch(cpu);
    word temp = cpu->fetched_data + 1;
    write_back(cpu, temp & 0x00FF);
    cpu_set_zn_flags(cpu, temp & 0x00FF);
}

void op_dec(MOS6502 *cpu)
{
    fetch(cpu);
    word temp = cpu->fetched_data - 1;
    write_back(cpu, temp & 0x00FF);
    cpu_set_zn_flags(cpu, temp & 0x00FF);
}

void op_inx(MOS6502 *cpu)
{
    cpu->x++;
    cpu_set_zn_flags(cpu, cpu->x);
}

void op_dex(MOS6502 *cpu)
{
    cpu->x--;
    cpu_set_zn_flags(cpu, cpu->x);
}

void op_iny(MOS6502 *cpu)
{
    cpu->y++;
    cpu_set_zn_flags(cpu, cpu->y);
}

void op_dey(MOS6502 *cpu)
{
    cpu->y--;
    cpu_set_zn_flags(cpu, cpu->y);
}

void op_jsr(MOS6502 *cpu)
{
    // The chip pushes before it reads the target's high byte, which matters when
    // the JSR itself sits on the stack. PC is at that byte, the last of the JSR,
    // and that is the address RTS expects.
    cpu_read(cpu, STACK_BASE_ADDR + cpu->sp);
    cpu_push_word(cpu, cpu->pc);
    cpu->pc = (cpu_read(cpu, cpu->pc) << 8) | cpu->address;
}

void op_rts(MOS6502 *cpu)
{
    cpu_read(cpu, STACK_BASE_ADDR + cpu->sp); // while it moves the stack pointer
    cpu->pc = cpu_pop_word(cpu);
    cpu_read(cpu, cpu->pc++);
}

void op_rti(MOS6502 *cpu)
{
    cpu_read(cpu, STACK_BASE_ADDR + cpu->sp); // while it moves the stack pointer
    cpu->status = (cpu_pop(cpu) & ~FLAG_B) | FLAG_U;
    cpu->pc = cpu_pop_word(cpu);
}
void op_bit(MOS6502 *cpu)
{
    fetch(cpu);
    word temp = cpu->a & cpu->fetched_data;

    CPU_SET_FLAG_IF(cpu, FLAG_Z, (temp & 0xFF) == 0);
    CPU_SET_FLAG_IF(cpu, FLAG_N, cpu->fetched_data & 0x80);
    CPU_SET_FLAG_IF(cpu, FLAG_V, cpu->fetched_data & 0x40);
}

void op_tax(MOS6502 *cpu)
{
    cpu->x = cpu->a;
    cpu_set_zn_flags(cpu, cpu->x);
}

void op_txa(MOS6502 *cpu)
{
    cpu->a = cpu->x;
    cpu_set_zn_flags(cpu, cpu->a);
}

void op_tsx(MOS6502 *cpu)
{
    cpu->x = cpu->sp;
    cpu_set_zn_flags(cpu, cpu->x);
}

void op_txs(MOS6502 *cpu)
{
    cpu->sp = cpu->x;
}

void op_tay(MOS6502 *cpu)
{
    cpu->y = cpu->a;
    cpu_set_zn_flags(cpu, cpu->y);
}

void op_tya(MOS6502 *cpu)
{
    cpu->a = cpu->y;
    cpu_set_zn_flags(cpu, cpu->a);
}

void op_nop(MOS6502 *cpu)
{
    (void)cpu;
}

void op_brk(MOS6502 *cpu)
{
    cpu->pc++; // BRK skips a padding byte
    cpu_enter_handler(cpu, FLAG_B);
}

// ----------------------------------------------------------------
// Unofficial opcodes
// ----------------------------------------------------------------

void op_slo(MOS6502 *cpu) // ASL, then ORA
{
    byte result = shift_left(cpu, fetch(cpu));
    write_back(cpu, result);
    cpu->a |= result;
    cpu_set_zn_flags(cpu, cpu->a);
}

void op_rla(MOS6502 *cpu) // ROL, then AND
{
    byte result = rotate_left(cpu, fetch(cpu));
    write_back(cpu, result);
    cpu->a &= result;
    cpu_set_zn_flags(cpu, cpu->a);
}

void op_sre(MOS6502 *cpu) // LSR, then EOR
{
    byte result = shift_right(cpu, fetch(cpu));
    write_back(cpu, result);
    cpu->a ^= result;
    cpu_set_zn_flags(cpu, cpu->a);
}

void op_rra(MOS6502 *cpu) // ROR, then ADC
{
    byte result = rotate_right(cpu, fetch(cpu));
    write_back(cpu, result);
    add(cpu, result);
}

void op_dcp(MOS6502 *cpu) // DEC, then CMP
{
    byte result = fetch(cpu) - 1;
    write_back(cpu, result);
    compare(cpu, cpu->a, result);
}

void op_isb(MOS6502 *cpu) // INC, then SBC
{
    byte result = fetch(cpu) + 1;
    write_back(cpu, result);
    subtract(cpu, result);
}

void op_sax(MOS6502 *cpu)
{
    cpu_write(cpu, cpu->address, cpu->a & cpu->x);
}

void op_lax(MOS6502 *cpu)
{
    cpu->a = cpu->x = fetch(cpu);
    cpu_set_zn_flags(cpu, cpu->a);
}

void op_las(MOS6502 *cpu)
{
    cpu->a = cpu->x = cpu->sp = fetch(cpu) & cpu->sp;
    cpu_set_zn_flags(cpu, cpu->a);
}

void op_anc(MOS6502 *cpu) // AND, with N copied to C
{
    cpu->a &= fetch(cpu);
    cpu_set_zn_flags(cpu, cpu->a);
    CPU_SET_FLAG_IF(cpu, FLAG_C, cpu->a & 0x80);
}

void op_alr(MOS6502 *cpu) // AND, then LSR A
{
    cpu->a = shift_right(cpu, cpu->a & fetch(cpu));
    cpu_set_zn_flags(cpu, cpu->a);
}

// AND, then ROR A, but the adder is at work as well: it sets C and V, and in
// decimal mode it corrects the result
void op_arr(MOS6502 *cpu)
{
    byte anded = cpu->a & fetch(cpu);
    byte result = (anded >> 1) | (CPU_GET_FLAG(cpu, FLAG_C) ? 0x80 : 0);

    cpu_set_zn_flags(cpu, result);
    CPU_SET_FLAG_IF(cpu, FLAG_V, (anded ^ result) & 0x40);

    if (CPU_GET_FLAG(cpu, FLAG_D) && !cpu->is_2a03) {
        if ((anded & 0x0F) + (anded & 0x01) > 0x05) {
            result = (result & 0xF0) | ((result + 0x06) & 0x0F);
        }
        int carry = (anded & 0xF0) + (anded & 0x10) > 0x50;
        if (carry) {
            result += 0x60;
        }
        CPU_SET_FLAG_IF(cpu, FLAG_C, carry);
    } else {
        CPU_SET_FLAG_IF(cpu, FLAG_C, result & 0x40);
        CPU_SET_FLAG_IF(cpu, FLAG_V, (result ^ (result << 1)) & 0x40);
    }

    cpu->a = result;
}

void op_sbx(MOS6502 *cpu) // X = (A & X) - operand, with the flags of CMP
{
    byte m = fetch(cpu);
    byte both = cpu->a & cpu->x;
    compare(cpu, both, m);
    cpu->x = both - m;
}

// In these two, A fights with the rest of the chip over the bus, and which of its
// bits win depends on the chip and its temperature. The per-opcode suite expects
// $EE for both; blargg's instr_test expects $FF for LXA on the NES.
#define UNSTABLE_BITS      0xEE
#define UNSTABLE_BITS_2A03 0xFF

void op_ane(MOS6502 *cpu)
{
    cpu->a = (cpu->a | UNSTABLE_BITS) & cpu->x & fetch(cpu);
    cpu_set_zn_flags(cpu, cpu->a);
}

void op_lxa(MOS6502 *cpu)
{
    byte bits = cpu->is_2a03 ? UNSTABLE_BITS_2A03 : UNSTABLE_BITS;
    cpu->a = cpu->x = (cpu->a | bits) & fetch(cpu);
    cpu_set_zn_flags(cpu, cpu->a);
}

// Stores a value ANDed with the high byte of the base address plus 1, which is on
// the chip's way at that moment. When the index crosses into the next page, the
// same result also ends up as the high byte of the address.
static void store_unstable(MOS6502 *cpu, byte value, byte index)
{
    word base = cpu->address - index;
    byte result = value & ((base >> 8) + 1);

    if ((base ^ cpu->address) & 0xFF00) {
        cpu->address = (result << 8) | (cpu->address & 0x00FF);
    }
    cpu_write(cpu, cpu->address, result);
}

void op_sha(MOS6502 *cpu)
{
    store_unstable(cpu, cpu->a & cpu->x, cpu->y);
}

void op_tas(MOS6502 *cpu)
{
    cpu->sp = cpu->a & cpu->x;
    store_unstable(cpu, cpu->sp, cpu->y);
}

void op_shy(MOS6502 *cpu)
{
    store_unstable(cpu, cpu->y, cpu->x);
}

void op_shx(MOS6502 *cpu)
{
    store_unstable(cpu, cpu->x, cpu->y);
}

void op_nop_read(MOS6502 *cpu)
{
    fetch(cpu);
}

void op_jam(MOS6502 *cpu)
{
    cpu_read(cpu, 0xFFFF);
    cpu_read(cpu, 0xFFFE);
    cpu_read(cpu, 0xFFFE);
    for (int i = 0; i < 6; i++) {
        cpu_read(cpu, 0xFFFF);
    }
    cpu->jammed = 1;
}
