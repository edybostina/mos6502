#include "trace.h"
#include "instructions.h"

static word peek_word(const MOS6502 *cpu, word addr)
{
    return (bus_peek(cpu->bus, (word)(addr + 1)) << 8) | bus_peek(cpu->bus, addr);
}

// A pointer whose high byte comes from the same page, as the chip reads it for
// (zp,X), (zp),Y and JMP ($xxFF)
static word peek_pointer(const MOS6502 *cpu, word addr)
{
    word next = (addr & 0xFF00) | ((addr + 1) & 0x00FF);
    return (bus_peek(cpu->bus, next) << 8) | bus_peek(cpu->bus, addr);
}

int disassemble(const MOS6502 *cpu, word addr, char *text, size_t size)
{
    const Bus *bus = cpu->bus;
    const struct Instruction *ins = &lookup[bus_peek(bus, addr)];
    const char *name = ins->name;

    byte lo = bus_peek(bus, (word)(addr + 1));
    word abs = peek_word(cpu, (word)(addr + 1));

    if (ins->mode == addr_acc) {
        snprintf(text, size, "%s A", name);
        return 1;
    }
    if (ins->mode == addr_imm) {
        snprintf(text, size, "%s #$%02X", name, lo);
        return 2;
    }
    if (ins->mode == addr_rel) {
        word target = addr + 2 + (int8_t)lo;
        snprintf(text, size, "%s $%04X", name, target);
        return 2;
    }
    if (ins->mode == addr_zp0) {
        snprintf(text, size, "%s $%02X = %02X", name, lo, bus_peek(bus, lo));
        return 2;
    }
    if (ins->mode == addr_zp0x || ins->mode == addr_zp0y) {
        int by_x = ins->mode == addr_zp0x;
        byte target = lo + (by_x ? cpu->x : cpu->y);
        snprintf(text, size, "%s $%02X,%c @ %02X = %02X", name, lo, by_x ? 'X' : 'Y', target,
                 bus_peek(bus, target));
        return 2;
    }
    if (ins->mode == addr_indx) {
        byte pointer = lo + cpu->x;
        word target = peek_pointer(cpu, pointer);
        snprintf(text, size, "%s ($%02X,X) @ %02X = %04X = %02X", name, lo, pointer, target,
                 bus_peek(bus, target));
        return 2;
    }
    if (ins->mode == addr_indy || ins->mode == addr_indyw) {
        word base = peek_pointer(cpu, lo);
        word target = base + cpu->y;
        snprintf(text, size, "%s ($%02X),Y = %04X @ %04X = %02X", name, lo, base, target,
                 bus_peek(bus, target));
        return 2;
    }
    if (ins->mode == addr_abs || ins->mode == addr_jsr) {
        if (ins->operate == op_jmp || ins->operate == op_jsr) {
            snprintf(text, size, "%s $%04X", name, abs);
        } else {
            snprintf(text, size, "%s $%04X = %02X", name, abs, bus_peek(bus, abs));
        }
        return 3;
    }
    if (ins->mode == addr_absx || ins->mode == addr_absxw || ins->mode == addr_absy
        || ins->mode == addr_absyw) {
        int by_x = ins->mode == addr_absx || ins->mode == addr_absxw;
        word target = abs + (by_x ? cpu->x : cpu->y);
        snprintf(text, size, "%s $%04X,%c @ %04X = %02X", name, abs, by_x ? 'X' : 'Y', target,
                 bus_peek(bus, target));
        return 3;
    }
    if (ins->mode == addr_ind) {
        snprintf(text, size, "%s ($%04X) = %04X", name, abs, peek_pointer(cpu, abs));
        return 3;
    }

    snprintf(text, size, "%s", name); // implied
    return 1;
}

void trace_text(const MOS6502 *cpu, char *line, size_t size)
{
    Interrupt interrupt = cpu_next_interrupt(cpu);
    if (interrupt != INTERRUPT_NONE) {
        snprintf(line, size, "[%s]", interrupt == INTERRUPT_NMI ? "NMI" : "IRQ");
        return;
    }

    char text[DISASM_SIZE];
    int length = disassemble(cpu, cpu->pc, text, sizeof(text));

    char bytes[3 * 3 + 1] = "";
    for (int i = 0; i < length; i++) {
        snprintf(bytes + i * 3, sizeof(bytes) - i * 3, "%02X ",
                 bus_peek(cpu->bus, (word)(cpu->pc + i)));
    }

    // nestest.log marks unofficial opcodes with a star
    int official = lookup[bus_peek(cpu->bus, cpu->pc)].operate != op_xxx;

    snprintf(line, size, "%04X  %-9s%c%-32sA:%02X X:%02X Y:%02X P:%02X SP:%02X CYC:%llu", cpu->pc,
             bytes, official ? ' ' : '*', text, cpu->a, cpu->x, cpu->y, cpu->status, cpu->sp,
             (unsigned long long)cpu->total_cycles);
}

void trace_line(const MOS6502 *cpu, FILE *out)
{
    char line[TRACE_SIZE];
    trace_text(cpu, line, sizeof(line));
    fprintf(out, "%s\n", line);
}
