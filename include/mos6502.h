#ifndef MOS6502_H
#define MOS6502_H

#include "bus.h"
#include <stdint.h>

#define STACK_BASE_ADDR 0x0100

#define ADDR_NMI_VECTOR   0xFFFA
#define ADDR_RESET_VECTOR 0xFFFC
#define ADDR_IRQ_VECTOR   0xFFFE

typedef enum {
    FLAG_C = (1 << 0), // carry
    FLAG_Z = (1 << 1), // zero
    FLAG_I = (1 << 2), // interrupt disable
    FLAG_D = (1 << 3), // decimal mode
    FLAG_B = (1 << 4), // break
    FLAG_U = (1 << 5), // unused (always 1)
    FLAG_V = (1 << 6), // overflow
    FLAG_N = (1 << 7), // negative
} StatusFlag;

// macros
#define CPU_SET_FLAG(cpu, flag) ((cpu)->status |= (flag))
#define CPU_CLR_FLAG(cpu, flag) ((cpu)->status &= ~(flag))
#define CPU_GET_FLAG(cpu, flag) ((cpu)->status & (flag))
#define CPU_SET_FLAG_IF(cpu, flag, cond) \
    do {                                 \
        if (cond)                        \
            CPU_SET_FLAG(cpu, flag);     \
        else                             \
            CPU_CLR_FLAG(cpu, flag);     \
    } while (0)

typedef struct MOS6502 {
    word pc;      // program counter
    byte a, x, y; // accumulator and index registers
    byte sp;      // stack pointer
    byte status;  // processor status register

    byte opcode;       // current instruction
    byte cycles;       // cycles the current instruction took so far
    byte fetched_data; // data fetched from memory

    word address;       // what the instruction works on
    word branch_offset; // how far a branch goes, sign-extended

    byte is_2a03; // set it for the NES's chip, which has no decimal mode

    uint64_t total_cycles; // total elapsed cycles since reset

    // Interrupts. The chip looks at the lines in every cycle, but what counts is
    // what it saw by the end of an instruction's second to last one.
    byte nmi_line;         // level of the NMI line in the last cycle, to see its edges
    byte nmi_pending;      // an edge was seen and not served yet
    byte interrupt_seen;   // an interrupt was waiting at the end of the last cycle
    byte interrupt_polled; // and at the end of the one before

    byte jammed; // an opcode stopped the CPU; only a reset helps

    Bus *bus;
} MOS6502;

typedef enum {
    INTERRUPT_NONE,
    INTERRUPT_NMI,
    INTERRUPT_IRQ,
} Interrupt;

// Switches the CPU on: a plain 6502, with its registers clear. It needs a reset
// before it can run, as the real one does.
void cpu_connect_bus(MOS6502 *cpu, Bus *bus);

// Pulls the reset line: goes through the vector at $FFFC with I set and SP lowered
// by 3. Everything else stays as it was.
void cpu_reset(MOS6502 *cpu);

// Runs one instruction, or takes a waiting interrupt; returns the cycles it took
int cpu_step(MOS6502 *cpu);

// What the next cpu_step will take instead of running the instruction at PC
Interrupt cpu_next_interrupt(const MOS6502 *cpu);

// The common end of BRK, IRQ and NMI: push PC and the status, with B as given, and
// go through a vector. Takes 5 cycles.
void cpu_enter_handler(MOS6502 *cpu, byte b_flag);

static inline void cpu_end_cycle(MOS6502 *cpu)
{
    cpu->cycles++;
    cpu->total_cycles++;

    if (cpu->bus->nmi && !cpu->nmi_line) {
        cpu->nmi_pending = 1;
    }
    cpu->nmi_line = cpu->bus->nmi != 0;

    cpu->interrupt_polled = cpu->interrupt_seen;
    cpu->interrupt_seen =
        cpu->nmi_pending || (cpu->bus->irq && !CPU_GET_FLAG(cpu, FLAG_I));
}

// The chip reads or writes in every cycle, so these two are what makes time pass.
// When an instruction has nothing to read, it reads something anyway.
static inline byte cpu_read(MOS6502 *cpu, word addr)
{
    byte data = bus_read(cpu->bus, addr);
    cpu_end_cycle(cpu);
    return data;
}

static inline void cpu_write(MOS6502 *cpu, word addr, byte data)
{
    bus_write(cpu->bus, addr, data);
    cpu_end_cycle(cpu);
}

static inline word cpu_read_word(MOS6502 *cpu, word addr)
{
    byte lo = cpu_read(cpu, addr);
    byte hi = cpu_read(cpu, addr + 1);
    return (hi << 8) | lo;
}

static inline void cpu_set_zn_flags(MOS6502 *cpu, byte result)
{
    CPU_SET_FLAG_IF(cpu, FLAG_Z, result == 0);
    CPU_SET_FLAG_IF(cpu, FLAG_N, result & 0x80);
}

static inline void cpu_push(MOS6502 *cpu, byte data)
{
    cpu_write(cpu, STACK_BASE_ADDR + cpu->sp--, data);
}

static inline byte cpu_pop(MOS6502 *cpu)
{
    return cpu_read(cpu, STACK_BASE_ADDR + ++cpu->sp);
}

static inline void cpu_push_word(MOS6502 *cpu, word data)
{
    cpu_push(cpu, (data >> 8) & 0xFF);
    cpu_push(cpu, data & 0xFF);
}

static inline word cpu_pop_word(MOS6502 *cpu)
{
    byte lo = cpu_pop(cpu);
    byte hi = cpu_pop(cpu);
    return (hi << 8) | lo;
}

#endif // MOS6502_H
