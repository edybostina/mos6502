#include "../include/instructions.h"
#include "../include/mos6502.h"
#include "flat_memory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Runs the SingleStepTests cases (tests/opcodes/README.txt has the format): set
// up the registers and memory, run one instruction, and compare the registers,
// the memory and the number of cycles.

#define MAX_LINE         2048
#define MAX_CELLS        32
#define SHOWN_PER_OPCODE 3
#define OFFICIAL_OPCODES 151

typedef struct {
    word pc;
    byte a, x, y, sp, p;
} Registers;

typedef struct {
    word addr;
    byte data;
} Cell;

typedef struct {
    byte opcode;
    Registers start, end;
    Cell memory[MAX_CELLS];
    Cell changes[MAX_CELLS];
    int memory_count, change_count;
    int cycles;
} Case;

static Cell writes[MAX_CELLS]; // what the instruction wrote
static int write_count;

static void log_write(void *context, word addr, byte data)
{
    if (write_count < MAX_CELLS) {
        writes[write_count++] = (Cell){addr, data};
    }
    flat_write(context, addr, data);
}

// The parse functions move *text past what they read and return 0 on bad input

static int parse_hex(const char **text, unsigned long max, unsigned long *value)
{
    char *end;
    *value = strtoul(*text, &end, 16);
    if (end == *text || *value > max) {
        return 0;
    }
    *text = end;
    return 1;
}

static int parse_bar(const char **text)
{
    *text += strspn(*text, " ");
    if (**text != '|') {
        return 0;
    }
    (*text)++;
    *text += strspn(*text, " ");
    return 1;
}

static int parse_registers(const char **text, Registers *r)
{
    unsigned long pc, a, x, y, sp, p;
    if (!parse_hex(text, 0xFFFF, &pc) || !parse_hex(text, 0xFF, &a) || !parse_hex(text, 0xFF, &x) ||
        !parse_hex(text, 0xFF, &y) || !parse_hex(text, 0xFF, &sp) || !parse_hex(text, 0xFF, &p)) {
        return 0;
    }
    *r = (Registers){pc, a, x, y, sp, p};
    return 1;
}

static int parse_cells(const char **text, Cell *cells, int *count)
{
    *count = 0;
    while (**text != '|') {
        unsigned long addr, data;
        if (*count == MAX_CELLS || !parse_hex(text, 0xFFFF, &addr) || *(*text)++ != ':' ||
            !parse_hex(text, 0xFF, &data)) {
            return 0;
        }
        cells[(*count)++] = (Cell){addr, data};
        *text += strspn(*text, " ");
    }
    return 1;
}

static int parse_case(const char *text, Case *c)
{
    unsigned long opcode;
    if (!parse_hex(&text, 0xFF, &opcode) || !parse_bar(&text) ||
        !parse_registers(&text, &c->start) || !parse_bar(&text) ||
        !parse_cells(&text, c->memory, &c->memory_count) || !parse_bar(&text) ||
        !parse_registers(&text, &c->end) || !parse_bar(&text) ||
        !parse_cells(&text, c->changes, &c->change_count) || !parse_bar(&text)) {
        return 0;
    }
    c->opcode = opcode;

    c->cycles = 0;
    for (; *text; text++) {
        c->cycles += *text == ':';
    }
    return c->cycles > 0;
}

static const Cell *find_cell(const Cell *cells, int count, word addr)
{
    for (int i = 0; i < count; i++) {
        if (cells[i].addr == addr) {
            return &cells[i];
        }
    }
    return NULL;
}

static void print_registers(const char *label, Registers r, int cycles)
{
    printf("      %-8s PC=%04X A=%02X X=%02X Y=%02X SP=%02X P=%02X", label, r.pc, r.a, r.x, r.y,
           r.sp, r.p);
    if (cycles) {
        printf("  %d cycles", cycles);
    }
    printf("\n");
}

// Memory is all zeros before and after. Prints what went wrong if show is set.
static int run_case(MOS6502 *cpu, byte *memory, const Case *c, int show, const char *file, int line)
{
    for (int i = 0; i < c->memory_count; i++) {
        memory[c->memory[i].addr] = c->memory[i].data;
    }
    cpu->pc = c->start.pc;
    cpu->a = c->start.a;
    cpu->x = c->start.x;
    cpu->y = c->start.y;
    cpu->sp = c->start.sp;
    cpu->status = c->start.p;

    write_count = 0;
    int cycles = cpu_step(cpu);

    Registers got = {cpu->pc, cpu->a, cpu->x, cpu->y, cpu->sp, cpu->status};
    int registers_ok = got.pc == c->end.pc && got.a == c->end.a && got.x == c->end.x &&
                       got.y == c->end.y && got.sp == c->end.sp && got.p == c->end.p;
    int ok = registers_ok && cycles == c->cycles;

    if (!ok && show) {
        printf("FAIL  %s:%d: %02X %s\n", file, line, c->opcode, lookup[c->opcode].name);
        print_registers("start", c->start, 0);
        print_registers("got", got, cycles);
        print_registers("expected", c->end, c->cycles);
    }

    // Every byte the case changes must have changed, and every byte the
    // instruction wrote must hold what the case says
    for (int i = 0; i < c->change_count + write_count; i++) {
        word addr = i < c->change_count ? c->changes[i].addr : writes[i - c->change_count].addr;
        const Cell *want = find_cell(c->changes, c->change_count, addr);
        if (!want) {
            want = find_cell(c->memory, c->memory_count, addr);
        }
        if (!want || memory[addr] != want->data) {
            if (show) {
                printf("FAIL  %s:%d: %02X %s: $%04X holds %02X, ", file, line, c->opcode,
                       lookup[c->opcode].name, addr, memory[addr]);
                if (want) {
                    printf("expected %02X\n", want->data);
                } else {
                    printf("and should not have been written\n");
                }
            }
            ok = 0;
            break;
        }
    }

    for (int i = 0; i < c->memory_count; i++) {
        memory[c->memory[i].addr] = 0;
    }
    for (int i = 0; i < write_count; i++) {
        memory[writes[i].addr] = 0;
    }
    return ok;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s cases.txt...\n", argv[0]);
        return 2;
    }

    static int cases[256], failures[256];
    MOS6502 cpu;
    static FlatMemory memory;

    flat_init(&memory);
    memory.bus.write = log_write;
    cpu_connect_bus(&cpu, &memory.bus);
    cpu_reset(&cpu);

    for (int i = 1; i < argc; i++) {
        FILE *file = fopen(argv[i], "r");
        if (!file) {
            perror(argv[i]);
            return 2;
        }

        char text[MAX_LINE];
        for (int line = 1; fgets(text, sizeof(text), file); line++) {
            Case c;
            if (!parse_case(text, &c)) {
                fprintf(stderr, "%s:%d: not a test case\n", argv[i], line);
                return 2;
            }
            cases[c.opcode]++;
            int show = failures[c.opcode] < SHOWN_PER_OPCODE;
            if (!run_case(&cpu, memory.bytes, &c, show, argv[i], line)) {
                failures[c.opcode]++;
            }
        }
        fclose(file);
    }

    int total = 0, failed = 0, opcodes = 0;
    for (int i = 0; i < 256; i++) {
        total += cases[i];
        failed += failures[i];
        opcodes += cases[i] > 0;
        if (failures[i]) {
            printf("FAIL  %02X %s: %d of %d cases\n", i, lookup[i].name, failures[i], cases[i]);
        }
    }


    if (opcodes < OFFICIAL_OPCODES) {
        printf("FAIL  opcodes: cases for %d opcodes, expected at least %d\n", opcodes,
               OFFICIAL_OPCODES);
        return 1;
    }
    if (failed) {
        printf("FAIL  opcodes: %d of %d cases failed\n", failed, total);
        return 1;
    }
    printf("PASS  opcodes: all %d cases passed, %d opcodes\n", total, opcodes);
    return 0;
}
