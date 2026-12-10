#include "../include/mos6502.h"
#include "../include/opcodes.h"
#include "../include/trace.h"
#include "flat_memory.h"
#include <stdio.h>
#include <string.h>

#define MAIN_ADDR 0x8000
#define NMI_ADDR  0x9000
#define IRQ_ADDR  0xA000

static int failures = 0;
static int total_checks = 0;

static void check(const char *name, int got, int expected)
{
    total_checks++;
    if (got != expected) {
        printf("FAIL  %s: got $%04X, expected $%04X\n", name, got, expected);
        failures++;
    }
}

// Memory is full of NOPs, both handlers are NOP, RTI, and the program starts at
// MAIN_ADDR. I is set, as it is after a reset.
static void setup(MOS6502 *cpu, FlatMemory *memory, const byte *prog, int size)
{
    static const byte handler[] = {OP_NOP, OP_RTI};
    static const byte vectors[] = {NMI_ADDR & 0xFF,  NMI_ADDR >> 8,  MAIN_ADDR & 0xFF,
                                   MAIN_ADDR >> 8, IRQ_ADDR & 0xFF, IRQ_ADDR >> 8};

    flat_init(memory);
    memset(memory->bytes, OP_NOP, MEM_SIZE);
    flat_load(memory, NMI_ADDR, handler, sizeof(handler));
    flat_load(memory, IRQ_ADDR, handler, sizeof(handler));
    flat_load(memory, ADDR_NMI_VECTOR, vectors, sizeof(vectors));
    if (prog) {
        flat_load(memory, MAIN_ADDR, prog, size);
    }
    cpu_connect_bus(cpu, &memory->bus);
    cpu_reset(cpu);
}

static void test_irq_and_rti(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_CLI, OP_SED, OP_SEC};
    setup(&cpu, &memory, prog, sizeof(prog));
    cpu_step(&cpu);
    cpu_step(&cpu);
    cpu_step(&cpu);

    byte status = cpu.status;
    byte sp = cpu.sp;
    uint64_t before = cpu.total_cycles;
    memory.bus.irq = 1;

    check("IRQ takes 7 cycles", cpu_step(&cpu), 7);
    check("IRQ adds 7 to total_cycles", (int)(cpu.total_cycles - before), 7);
    check("IRQ goes through $FFFE", cpu.pc, IRQ_ADDR);
    check("IRQ pushes PC high", bus_peek(&memory.bus, 0x0100 + sp), MAIN_ADDR >> 8);
    check("IRQ pushes PC low", bus_peek(&memory.bus, 0x0100 + sp - 1), (MAIN_ADDR + 3) & 0xFF);
    check("IRQ pushes status, B clear and U set", bus_peek(&memory.bus, 0x0100 + sp - 2),
          (status & ~FLAG_B) | FLAG_U);
    check("IRQ sets I and nothing else", cpu.status, status | FLAG_I);

    memory.bus.irq = 0;
    cpu_step(&cpu); // NOP
    cpu_step(&cpu); // RTI
    check("RTI returns to the program", cpu.pc, MAIN_ADDR + 3);
    check("RTI restores the flags", cpu.status, status);
    check("RTI restores SP", cpu.sp, sp);
}

static void test_irq_is_masked_by_i(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    setup(&cpu, &memory, NULL, 0);
    memory.bus.irq = 1;
    cpu_step(&cpu);
    cpu_step(&cpu);
    check("IRQ waits while I is set", cpu.pc, MAIN_ADDR + 2);
}

static void test_irq_is_level_triggered(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_CLI};
    setup(&cpu, &memory, prog, sizeof(prog));
    cpu_step(&cpu); // CLI
    cpu_step(&cpu); // NOP

    memory.bus.irq = 1 | 2; // two devices
    cpu_step(&cpu);
    cpu_step(&cpu); // NOP
    cpu_step(&cpu); // RTI
    check("back in the program", cpu.pc, MAIN_ADDR + 2);

    memory.bus.irq &= ~1; // one lets go
    cpu_step(&cpu);
    check("a held IRQ is taken again right after RTI", cpu.pc, IRQ_ADDR);

    memory.bus.irq &= ~2;
    cpu_step(&cpu); // NOP
    cpu_step(&cpu); // RTI
    cpu_step(&cpu);
    check("a released IRQ is not", cpu.pc, MAIN_ADDR + 3);
}

static void test_nmi_is_edge_triggered(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    setup(&cpu, &memory, NULL, 0);
    byte sp = cpu.sp;
    byte status = cpu.status;

    memory.bus.nmi = 1;
    check("NMI takes 7 cycles", cpu_step(&cpu), 7);
    check("NMI ignores I and goes through $FFFA", cpu.pc, NMI_ADDR);
    check("NMI pushes status, B clear and U set", bus_peek(&memory.bus, 0x0100 + sp - 2), status);

    cpu_step(&cpu); // NOP
    cpu_step(&cpu); // RTI
    cpu_step(&cpu);
    check("a held NMI is taken once", cpu.pc, MAIN_ADDR + 1);

    memory.bus.nmi = 0;
    cpu_step(&cpu);
    check("releasing NMI does nothing", cpu.pc, MAIN_ADDR + 2);

    memory.bus.nmi = 1;
    cpu_step(&cpu);
    check("a new edge is taken", cpu.pc, NMI_ADDR);
}

static void test_nmi_beats_irq(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_CLI};
    setup(&cpu, &memory, prog, sizeof(prog));
    cpu_step(&cpu); // CLI
    cpu_step(&cpu); // NOP

    memory.bus.nmi = 1;
    memory.bus.irq = 1;
    cpu_step(&cpu);
    check("NMI goes first", cpu.pc, NMI_ADDR);
    cpu_step(&cpu); // NOP
    cpu_step(&cpu); // RTI
    cpu_step(&cpu);
    check("the IRQ follows", cpu.pc, IRQ_ADDR);
}

static void test_handler_runs_one_instruction_first(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_CLI};
    setup(&cpu, &memory, prog, sizeof(prog));
    cpu_step(&cpu); // CLI
    cpu_step(&cpu); // NOP

    memory.bus.irq = 1;
    cpu_step(&cpu);
    memory.bus.nmi = 1;
    cpu_step(&cpu);
    check("the IRQ handler runs an instruction before an NMI", cpu.pc, IRQ_ADDR + 1);
    memory.bus.nmi = 0; // the edge was seen, so it still counts
    cpu_step(&cpu);
    check("then the NMI is taken", cpu.pc, NMI_ADDR);
}

static void test_cli_and_sei_are_late(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_CLI, OP_NOP, OP_SEI, OP_NOP};
    setup(&cpu, &memory, prog, sizeof(prog));

    memory.bus.irq = 1;
    cpu_step(&cpu); // CLI
    cpu_step(&cpu);
    check("one instruction runs after CLI", cpu.pc, MAIN_ADDR + 2);
    cpu_step(&cpu);
    check("then the IRQ is taken", cpu.pc, IRQ_ADDR);

    memory.bus.irq = 0;
    cpu_step(&cpu); // NOP
    cpu_step(&cpu); // RTI
    cpu_step(&cpu); // SEI
    byte sp = cpu.sp;
    memory.bus.irq = 1;
    cpu_step(&cpu);
    check("an IRQ still gets in right after SEI", cpu.pc, IRQ_ADDR);
    check("and pushes I set", bus_peek(&memory.bus, 0x0100 + sp - 2) & FLAG_I, FLAG_I);

    cpu_step(&cpu); // NOP
    cpu_step(&cpu); // RTI, which restores I set at once
    cpu_step(&cpu);
    check("after RTI it is masked", cpu.pc, MAIN_ADDR + 4);
}

static void test_plp_is_late(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_LDA_IMM, 0x00, OP_PHA, OP_PLP, OP_NOP};
    setup(&cpu, &memory, prog, sizeof(prog));

    memory.bus.irq = 1;
    cpu_step(&cpu); // LDA
    cpu_step(&cpu); // PHA
    cpu_step(&cpu); // PLP, clears I
    cpu_step(&cpu);
    check("one instruction runs after PLP", cpu.pc, MAIN_ADDR + 5);
    cpu_step(&cpu);
    check("then the IRQ is taken after PLP", cpu.pc, IRQ_ADDR);
}

static void test_brk_pushes_b(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_BRK};
    setup(&cpu, &memory, prog, sizeof(prog));
    byte sp = cpu.sp;

    cpu_step(&cpu);
    check("BRK shares the IRQ vector", cpu.pc, IRQ_ADDR);
    check("BRK pushes B set", bus_peek(&memory.bus, 0x0100 + sp - 2) & FLAG_B, FLAG_B);

    memory.bus.nmi = 1;
    cpu_step(&cpu);
    check("the BRK handler runs an instruction before an NMI", cpu.pc, IRQ_ADDR + 1);
    cpu_step(&cpu);
    check("then the NMI is taken in the BRK handler", cpu.pc, NMI_ADDR);
}

// A timer that raises IRQ every 100 cycles until the handler writes to $4000,
// the way a real device and its platform would drive the line

#define TIMER_ACK    0x4000
#define TIMER_PERIOD 100

static int timer_cycles;

static void timer_tick(Bus *bus, int cycles)
{
    timer_cycles += cycles;
    if (timer_cycles >= TIMER_PERIOD) {
        timer_cycles -= TIMER_PERIOD;
        bus->irq |= 1;
    }
}

static void timer_write(void *context, word addr, byte data)
{
    FlatMemory *memory = context;
    if (addr == TIMER_ACK) {
        memory->bus.irq &= ~1;
    } else {
        flat_write(context, addr, data);
    }
}

static void test_timer_device(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_CLI, OP_JMP_ABS, 0x01, 0x80};                      // wait forever
    const byte handler[] = {OP_INC_ZP0, 0x10, OP_STA_ABS, 0x00, 0x40, OP_RTI}; // count, acknowledge
    setup(&cpu, &memory, prog, sizeof(prog));
    memory.bus.write = timer_write;
    flat_load(&memory, IRQ_ADDR, handler, sizeof(handler));
    bus_write(&memory.bus, 0x10, 0);
    timer_cycles = 0;
    byte sp = cpu.sp;

    int cycles = 0;
    while (cycles < 10 * TIMER_PERIOD + TIMER_PERIOD / 2) {
        int step = cpu_step(&cpu);
        timer_tick(&memory.bus, step);
        cycles += step;
    }

    check("ten timer periods, ten interrupts", bus_peek(&memory.bus, 0x10), 10);
    check("the stack is balanced", cpu.sp, sp);
}

static void test_trace_shows_interrupts(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    setup(&cpu, &memory, NULL, 0);
    memory.bus.nmi = 1;

    char line[128] = "";
    FILE *file = tmpfile();
    if (file) {
        trace_line(&cpu, file);
        rewind(file);
        if (!fgets(line, sizeof(line), file)) {
            line[0] = '\0';
        }
        fclose(file);
    }
    check("the trace prints [NMI]", strcmp(line, "[NMI]\n"), 0);
    cpu_step(&cpu);
    check("and leaves the NMI to be taken", cpu.pc, NMI_ADDR);
}

int main(void)
{
    test_irq_and_rti();
    test_irq_is_masked_by_i();
    test_irq_is_level_triggered();
    test_nmi_is_edge_triggered();
    test_nmi_beats_irq();
    test_handler_runs_one_instruction_first();
    test_cli_and_sei_are_late();
    test_plp_is_late();
    test_brk_pushes_b();
    test_timer_device();
    test_trace_shows_interrupts();

    if (failures != 0) {
        printf("FAIL  interrupts: %d of %d checks failed\n", failures, total_checks);
        return 1;
    }

    printf("PASS  interrupts: all %d checks passed\n", total_checks);
    return 0;
}
