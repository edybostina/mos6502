#include "instructions.h"
#include "mos6502.h"
#include "opcodes.h"
#include "trace.h"
#include "flat_memory.h"
#include <stdio.h>
#include <string.h>

static int failures = 0;
static int total_checks = 0;
static int real_reads = 0;

static byte counting_read(void *context, word addr)
{
    real_reads++;
    return flat_read(context, addr);
}

typedef struct {
    const char *expected;
    word pc;
    byte code[3];
    byte x, y;
    struct {
        word addr;
        byte data;
    } memory[3]; // what the operand refers to
} Case;

// Where a line has an equivalent in nestest.log, it is taken from there
static const Case cases[] = {
    {"NOP", 0x8000, {OP_NOP}, 0, 0, {{0}}},
    {"LSR A", 0xCEFC, {OP_LSR_ACC}, 0, 0, {{0}}},
    {"LDX #$00", 0xC5F5, {OP_LDX_IMM, 0x00}, 0, 0, {{0}}},
    {"BCS $C735", 0xC72F, {OP_BCS, 0x04}, 0, 0, {{0}}},
    {"BNE $7FF2", 0x8000, {OP_BNE, 0xF0}, 0, 0, {{0}}},
    {"STA $01 = 5C", 0xC780, {OP_STA_ZP0, 0x01}, 0, 0, {{0x01, 0x5C}}},
    {"LDA $33,X @ 33 = AA", 0xDD69, {OP_LDA_ZP0_X, 0x33}, 0, 0, {{0x33, 0xAA}}},
    {"LDA $F0,X @ 10 = AA", 0x8000, {OP_LDA_ZP0_X, 0xF0}, 0x20, 0, {{0x10, 0xAA}}},
    {"LDX $00,Y @ 78 = 33", 0xDEB2, {OP_LDX_ZP0_Y, 0x00}, 0, 0x78, {{0x78, 0x33}}},
    {"LDA $0180 = 33", 0xCE1E, {OP_LDA_ABS, 0x80, 0x01}, 0, 0, {{0x0180, 0x33}}},
    {"LDA $0633,X @ 0634 = AA", 0xE364, {OP_LDA_ABS_X, 0x33, 0x06}, 1, 0, {{0x0634, 0xAA}}},
    {"LDA $0300,Y @ 0301 = 89", 0xDF60, {OP_LDA_ABS_Y, 0x00, 0x03}, 0, 1, {{0x0301, 0x89}}},
    {"LDA $FFFF,X @ 0001 = 12", 0x8000, {OP_LDA_ABS_X, 0xFF, 0xFF}, 2, 0, {{0x0001, 0x12}}},
    {"LDA ($80,X) @ 80 = 0200 = 5A",
     0xCFDB,
     {OP_LDA_IND_X, 0x80},
     0,
     0,
     {{0x80, 0x00}, {0x81, 0x02}, {0x0200, 0x5A}}},
    {"LDA ($FE,X) @ FF = 0400 = 5D", // the pointer wraps inside page zero
     0x8000,
     {OP_LDA_IND_X, 0xFE},
     1,
     0,
     {{0xFF, 0x00}, {0x00, 0x04}, {0x0400, 0x5D}}},
    {"LDA ($89),Y = 0300 @ 0305 = 89",
     0xD922,
     {OP_LDA_IND_Y, 0x89},
     0,
     5,
     {{0x89, 0x00}, {0x8A, 0x03}, {0x0305, 0x89}}},
    {"JMP $C5F5", 0xC000, {OP_JMP_ABS, 0xF5, 0xC5}, 0, 0, {{0}}},
    {"JSR $C72D", 0xC5FD, {OP_JSR, 0x2D, 0xC7}, 0, 0, {{0}}},
    {"JMP ($02FF) = A900", // the NMOS bug: the high byte comes from $0200
     0x8000,
     {OP_JMP_IND, 0xFF, 0x02},
     0,
     0,
     {{0x02FF, 0x00}, {0x0200, 0xA9}, {0x0300, 0x77}}},
};

static void check_text(const char *got, const char *expected)
{
    total_checks++;
    if (strcmp(got, expected) != 0) {
        printf("FAIL  trace:\n  got      \"%s\"\n  expected \"%s\"\n", got, expected);
        failures++;
    }
}

static void check_int(const char *name, int got, int expected)
{
    total_checks++;
    if (got != expected) {
        printf("FAIL  %s: got %d, expected %d\n", name, got, expected);
        failures++;
    }
}

static void test_disassemble(void)
{
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        const Case *c = &cases[i];
        MOS6502 cpu;
        FlatMemory memory;
        flat_init(&memory);
        memory.bus.read = counting_read;
        cpu_connect_bus(&cpu, &memory.bus);
        cpu_reset(&cpu);

        for (int j = 0; j < 3; j++) {
            bus_write(&memory.bus, c->memory[j].addr, c->memory[j].data);
        }
        flat_load(&memory, c->pc, c->code, sizeof(c->code));
        cpu.pc = c->pc;
        cpu.x = c->x;
        cpu.y = c->y;

        char text[DISASM_SIZE];
        real_reads = 0;
        int length = disassemble(&cpu, cpu.pc, text, sizeof(text));
        check_text(text, c->expected);
        check_int("disassemble does no real reads", real_reads, 0);

        // the length must be what the CPU itself consumes; jumps and taken
        // branches move PC elsewhere
        if (c->code[0] != OP_JMP_ABS && c->code[0] != OP_JMP_IND && c->code[0] != OP_JSR &&
            c->code[0] != OP_BNE) {
            cpu_step(&cpu);
            check_int(c->expected, length, (word)(cpu.pc - c->pc));
        }

        }
}

static void test_every_opcode_has_an_entry(void)
{
    int missing = 0;
    for (int i = 0; i < 256; i++) {
        missing += !lookup[i].name || !lookup[i].operate || !lookup[i].mode || !lookup[i].cycles;
    }
    check_int("opcodes without an entry in the table", missing, 0);
}

static void trace_to_text(const MOS6502 *cpu, char *line, int size)
{
    line[0] = '\0';
    FILE *file = tmpfile();
    if (!file) {
        perror("tmpfile");
        return;
    }
    trace_line(cpu, file);
    rewind(file);
    if (!fgets(line, size, file)) {
        line[0] = '\0';
    }
    fclose(file);
}

static void test_trace_line(void)
{
    MOS6502 cpu;
    FlatMemory memory;
    flat_init(&memory);
    memory.bus.read = counting_read;
    cpu_connect_bus(&cpu, &memory.bus);
    cpu_reset(&cpu);

    const byte code[] = {OP_JMP_ABS, 0xF5, 0xC5};
    flat_load(&memory, 0xC000, code, sizeof(code));
    const byte code2[] = {OP_LDX_IMM, 0x00, 0x02}; // $02 is unofficial
    flat_load(&memory, 0xC5F5, code2, sizeof(code2));
    cpu.pc = 0xC000;

    char line[128];
    real_reads = 0;
    trace_to_text(&cpu, line, sizeof(line));
    check_text(line, "C000  4C F5 C5  JMP $C5F5                       "
                     "A:00 X:00 Y:00 P:24 SP:FD CYC:7\n");
    check_int("trace_line does no real reads", real_reads, 0);

    cpu_step(&cpu);
    trace_to_text(&cpu, line, sizeof(line));
    check_text(line, "C5F5  A2 00     LDX #$00                        "
                     "A:00 X:00 Y:00 P:24 SP:FD CYC:10\n");

    cpu_step(&cpu);
    trace_to_text(&cpu, line, sizeof(line));
    check_text(line, "C5F7  02       *XXX                             "
                     "A:00 X:00 Y:00 P:26 SP:FD CYC:12\n");
}

int main(void)
{
    test_every_opcode_has_an_entry();
    test_disassemble();
    test_trace_line();

    if (failures != 0) {
        printf("FAIL  trace: %d of %d checks failed\n", failures, total_checks);
        return 1;
    }

    printf("PASS  trace: all %d checks passed\n", total_checks);
    return 0;
}
