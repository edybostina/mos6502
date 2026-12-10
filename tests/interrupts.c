#include "mos6502.h"
#include "opcodes.h"
#include "trace.h"
#include "flat_memory.h"
#include <stdio.h>
#include <string.h>

// The chip decides at the end of an instruction, by what it saw on the interrupt
// lines at the end of the second to last cycle. So a line that goes up between two
// instructions is served after the second one. The timing is from the NESdev
// wiki's "CPU interrupts" page.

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

static void steps(MOS6502 *cpu, int count)
{
    for (int i = 0; i < count; i++) {
        cpu_step(cpu);
    }
}

// Memory is full of NOPs, both handlers are NOP, RTI, and the program starts at
// MAIN_ADDR. I is set, as it is after a reset.
static void setup(MOS6502 *cpu, FlatMemory *memory, const byte *prog, int size)
{
    static const byte handler[] = {OP_NOP, OP_RTI};
    static const byte vectors[] = {NMI_ADDR & 0xFF, NMI_ADDR >> 8,   MAIN_ADDR & 0xFF,
                                   MAIN_ADDR >> 8,  IRQ_ADDR & 0xFF, IRQ_ADDR >> 8};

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

static void test_reset(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    setup(&cpu, &memory, NULL, 0);
    check("reset takes 7 cycles", (int)cpu.total_cycles, 7);
    check("leaves SP at $FD", cpu.sp, 0xFD);
    check("and writes nothing", memory.bytes[0x0100], OP_NOP);
    check("it goes through $FFFC", cpu.pc, MAIN_ADDR);

    cpu.a = 0x12;
    cpu.x = 0x34;
    cpu.y = 0x56;
    cpu.status = FLAG_U | FLAG_N | FLAG_V | FLAG_D | FLAG_Z | FLAG_C;
    cpu_step(&cpu);
    cpu_reset(&cpu);
    check("a second reset lowers SP by 3", cpu.sp, 0xFA);
    check("keeps A", cpu.a, 0x12);
    check("keeps X", cpu.x, 0x34);
    check("keeps Y", cpu.y, 0x56);
    check("sets I and keeps the other flags", cpu.status, 0xFF & ~FLAG_B);
    check("and goes through $FFFC again", cpu.pc, MAIN_ADDR);
}

static void test_irq_and_rti(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_CLI, OP_SED, OP_SEC};
    setup(&cpu, &memory, prog, sizeof(prog));
    steps(&cpu, 2); // CLI, SED
    memory.bus.irq = 1;
    cpu_step(&cpu); // SEC

    byte status = cpu.status;
    byte sp = cpu.sp;
    uint64_t before = cpu.total_cycles;

    check("IRQ takes 7 cycles", cpu_step(&cpu), 7);
    check("IRQ adds 7 to total_cycles", (int)(cpu.total_cycles - before), 7);
    check("IRQ goes through $FFFE", cpu.pc, IRQ_ADDR);
    check("IRQ pushes PC high", memory.bytes[0x0100 + sp], MAIN_ADDR >> 8);
    check("IRQ pushes PC low", memory.bytes[0x0100 + sp - 1], (MAIN_ADDR + 3) & 0xFF);
    check("IRQ pushes status, B clear and U set", memory.bytes[0x0100 + sp - 2],
          (status & ~FLAG_B) | FLAG_U);
    check("IRQ sets I and nothing else", cpu.status, status | FLAG_I);

    memory.bus.irq = 0;
    steps(&cpu, 2); // NOP, RTI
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
    steps(&cpu, 4);
    check("IRQ waits while I is set", cpu.pc, MAIN_ADDR + 4);
}

static void test_irq_is_level_triggered(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_CLI};
    setup(&cpu, &memory, prog, sizeof(prog));
    cpu_step(&cpu); // CLI

    memory.bus.irq = 1 | 2; // two devices
    steps(&cpu, 4);         // NOP, IRQ, NOP, RTI
    check("back in the program", cpu.pc, MAIN_ADDR + 2);
    memory.bus.irq &= ~1; // one lets go
    cpu_step(&cpu);
    check("a held IRQ is taken again right after RTI", cpu.pc, IRQ_ADDR);

    memory.bus.irq &= ~2;
    steps(&cpu, 4); // NOP, RTI, NOP, NOP
    check("a released IRQ is not", cpu.pc, MAIN_ADDR + 4);
}

static void test_nmi_is_edge_triggered(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    setup(&cpu, &memory, NULL, 0);
    byte sp = cpu.sp;
    byte status = cpu.status;

    memory.bus.nmi = 1;
    cpu_step(&cpu); // NOP
    check("NMI takes 7 cycles", cpu_step(&cpu), 7);
    check("NMI ignores I and goes through $FFFA", cpu.pc, NMI_ADDR);
    check("NMI pushes status, B clear and U set", memory.bytes[0x0100 + sp - 2],
          status & ~(FLAG_Z | FLAG_N));

    steps(&cpu, 4); // NOP, RTI, NOP, NOP
    check("a held NMI is taken once", cpu.pc, MAIN_ADDR + 3);

    memory.bus.nmi = 0;
    steps(&cpu, 2);
    check("releasing NMI does nothing", cpu.pc, MAIN_ADDR + 5);

    memory.bus.nmi = 1;
    cpu_step(&cpu);
    memory.bus.nmi = 0; // the edge was seen, so it still counts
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

    memory.bus.nmi = 1;
    memory.bus.irq = 1;
    steps(&cpu, 2);
    check("NMI goes first", cpu.pc, NMI_ADDR);
    steps(&cpu, 3); // NOP, RTI, IRQ
    check("the IRQ follows", cpu.pc, IRQ_ADDR);
}

static void test_cli_and_sei_are_late(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_CLI, OP_NOP, OP_SEI, OP_NOP};
    setup(&cpu, &memory, prog, sizeof(prog));

    memory.bus.irq = 1;
    steps(&cpu, 2); // CLI, NOP
    check("one instruction runs after CLI", cpu.pc, MAIN_ADDR + 2);
    cpu_step(&cpu);
    check("then the IRQ is taken", cpu.pc, IRQ_ADDR);

    memory.bus.irq = 0;
    steps(&cpu, 2); // NOP, RTI
    memory.bus.irq = 1;
    byte sp = cpu.sp;
    steps(&cpu, 2); // SEI, IRQ
    check("an IRQ still gets in right after SEI", cpu.pc, IRQ_ADDR);
    check("and pushes I set", memory.bytes[0x0100 + sp - 2] & FLAG_I, FLAG_I);

    steps(&cpu, 3); // NOP, RTI, which restores I set at once, NOP
    check("after RTI it is masked", cpu.pc, MAIN_ADDR + 4);
}

static void test_plp_is_late(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_LDA_IMM, 0x00, OP_PHA, OP_PLP, OP_NOP};
    setup(&cpu, &memory, prog, sizeof(prog));

    memory.bus.irq = 1;
    steps(&cpu, 4); // LDA, PHA, PLP, which clears I, NOP
    check("one instruction runs after PLP", cpu.pc, MAIN_ADDR + 5);
    cpu_step(&cpu);
    check("then the IRQ is taken after PLP", cpu.pc, IRQ_ADDR);
}

static void test_brk(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_BRK};
    setup(&cpu, &memory, prog, sizeof(prog));
    byte sp = cpu.sp;

    check("BRK takes 7 cycles", cpu_step(&cpu), 7);
    check("BRK shares the IRQ vector", cpu.pc, IRQ_ADDR);
    check("BRK pushes B set", memory.bytes[0x0100 + sp - 2] & FLAG_B, FLAG_B);
}

// A device that raises a line in an exact cycle, counted from 1

static int cycle;
static int raise_nmi_at;
static int raise_irq_at;

static void count_cycle(FlatMemory *memory)
{
    cycle++;
    if (cycle == raise_nmi_at) {
        memory->bus.nmi = 1;
    }
    if (cycle == raise_irq_at) {
        memory->bus.irq = 1;
    }
}

static byte counting_read(void *context, word addr)
{
    count_cycle(context);
    return flat_read(context, addr);
}

static void counting_write(void *context, word addr, byte data)
{
    count_cycle(context);
    flat_write(context, addr, data);
}

// Runs one instruction, at MAIN_ADDR + 1, with a line going up in one of its
// cycles. Returns how many more instructions run before the interrupt.
static int delay(const byte *instruction, int size, word addr, int nmi, int at)
{
    MOS6502 cpu;
    FlatMemory memory;
    const byte prog[] = {OP_CLI};
    setup(&cpu, &memory, prog, sizeof(prog));
    steps(&cpu, 2); // CLI, NOP: I is clear for the next check too
    flat_load(&memory, addr, instruction, size);
    cpu.pc = addr;

    cycle = 0;
    raise_nmi_at = nmi ? at : 0;
    raise_irq_at = nmi ? 0 : at;
    memory.bus.read = counting_read;
    memory.bus.write = counting_write;

    cpu_step(&cpu);
    int count = 0;
    while (cpu_next_interrupt(&cpu) == INTERRUPT_NONE && count < 5) {
        cpu_step(&cpu);
        count++;
    }
    return count;
}

// delays has a digit for every cycle of the instruction
static void check_delays(const char *name, const byte *instruction, int size, word addr,
                         const char *delays)
{
    for (int nmi = 0; nmi < 2; nmi++) {
        char got[16] = "";
        for (size_t i = 0; i < strlen(delays); i++) {
            got[i] = '0' + delay(instruction, size, addr, nmi, i + 1);
            got[i + 1] = '\0';
        }
        total_checks++;
        if (strcmp(got, delays) != 0) {
            printf("FAIL  %s in each cycle of %s: got %s, expected %s\n", nmi ? "NMI" : "IRQ", name,
                   got, delays);
            failures++;
        }
    }
}

static void test_when_the_lines_are_checked(void)
{
    static const byte nop[] = {OP_NOP};
    static const byte lda[] = {OP_LDA_ABS, 0x00, 0x20};
    static const byte inc[] = {OP_INC_ABS, 0x00, 0x20};
    static const byte not_taken[] = {OP_BMI, 0x10};
    static const byte taken[] = {OP_BPL, 0x10};

    check_delays("NOP", nop, sizeof(nop), 0x8100, "01");
    check_delays("LDA abs", lda, sizeof(lda), 0x8100, "0001");
    check_delays("INC abs", inc, sizeof(inc), 0x8100, "000001");
    check_delays("a branch not taken", not_taken, sizeof(not_taken), 0x8100, "01");
    check_delays("a taken branch", taken, sizeof(taken), 0x8100, "011");
    check_delays("a branch to another page", taken, sizeof(taken), 0x81F0, "0001");
}

// An NMI that comes in during the first 4 cycles of a BRK or an IRQ takes it over
static void test_hijacking(void)
{
    for (int at = 1; at <= 7; at++) {
        for (int irq = 0; irq < 2; irq++) {
            MOS6502 cpu;
            FlatMemory memory;
            const byte prog[] = {OP_CLI};
            setup(&cpu, &memory, prog, sizeof(prog));
            cpu_step(&cpu);
            if (irq) {
                memory.bus.irq = 1;
            } else {
                memory.bytes[MAIN_ADDR + 2] = OP_BRK;
            }
            cpu_step(&cpu); // NOP

            byte sp = cpu.sp;
            cycle = 0;
            raise_nmi_at = at;
            raise_irq_at = 0;
            memory.bus.read = counting_read;
            memory.bus.write = counting_write;
            cpu_step(&cpu); // BRK or IRQ

            char name[64];
            snprintf(name, sizeof(name), "NMI in cycle %d of %s", at, irq ? "an IRQ" : "a BRK");
            check(name, cpu.pc, at <= 4 ? NMI_ADDR : IRQ_ADDR);
            check("B still tells which it was", memory.bytes[0x0100 + sp - 2] & FLAG_B,
                  irq ? 0 : FLAG_B);

            cpu_step(&cpu);
            check("the handler runs an instruction first", cpu.pc,
                  (at <= 4 ? NMI_ADDR : IRQ_ADDR) + 1);
            cpu_step(&cpu);
            if (at > 4) {
                check("then a late NMI is taken", cpu.pc, NMI_ADDR);
            } else {
                check("an NMI that took over is not taken twice", cpu.pc,
                      MAIN_ADDR + (irq ? 2 : 4));
            }
        }
    }
}

// A timer that raises IRQ every 100 cycles until the handler writes to $4000,
// the way a real device would drive the line

#define TIMER_ACK    0x4000
#define TIMER_PERIOD 100

static int timer_cycles;

static void timer_cycle(FlatMemory *memory)
{
    if (++timer_cycles % TIMER_PERIOD == 0) {
        memory->bus.irq |= 1;
    }
}

static byte timer_read(void *context, word addr)
{
    timer_cycle(context);
    return flat_read(context, addr);
}

static void timer_write(void *context, word addr, byte data)
{
    FlatMemory *memory = context;
    timer_cycle(memory);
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
    flat_load(&memory, IRQ_ADDR, handler, sizeof(handler));
    memory.bytes[0x10] = 0;
    memory.bus.read = timer_read;
    memory.bus.write = timer_write;
    timer_cycles = 0;
    byte sp = cpu.sp;

    while (timer_cycles < 10 * TIMER_PERIOD + TIMER_PERIOD / 2) {
        cpu_step(&cpu);
    }

    check("ten timer periods, ten interrupts", memory.bytes[0x10], 10);
    check("the stack is balanced", cpu.sp, sp);
}

static void test_trace_shows_interrupts(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    char line[TRACE_SIZE];
    setup(&cpu, &memory, NULL, 0);
    memory.bus.nmi = 1;
    cpu_step(&cpu);

    trace_text(&cpu, line, sizeof(line));
    check("the trace prints [NMI]", strcmp(line, "[NMI]"), 0);
    cpu_step(&cpu);
    check("and leaves the NMI to be taken", cpu.pc, NMI_ADDR);
}

int main(void)
{
    test_reset();
    test_irq_and_rti();
    test_irq_is_masked_by_i();
    test_irq_is_level_triggered();
    test_nmi_is_edge_triggered();
    test_nmi_beats_irq();
    test_cli_and_sei_are_late();
    test_plp_is_late();
    test_brk();
    test_when_the_lines_are_checked();
    test_hijacking();
    test_timer_device();
    test_trace_shows_interrupts();

    if (failures != 0) {
        printf("FAIL  interrupts: %d of %d checks failed\n", failures, total_checks);
        return 1;
    }

    printf("PASS  interrupts: all %d checks passed\n", total_checks);
    return 0;
}
