#include "instructions.h"
#include "mos6502.h"
#include "flat_memory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Runs the SingleStepTests cases (tests/opcodes/README.txt has the format): set
// up the registers and memory, run one instruction, and compare the registers and
// every bus access: one per cycle, in order, with its address and data. If those
// match, so does the memory.

#define MAX_LINE         2048
#define MAX_CELLS        32
#define MAX_ACCESSES     16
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
    char kind; // 'R' or 'W'
    word addr;
    byte data;
} Access;

typedef struct {
    byte opcode;
    Registers start, end;
    Cell memory[MAX_CELLS];
    int memory_count;
    Access accesses[MAX_ACCESSES];
    int access_count;
} Case;

static Access seen[MAX_ACCESSES]; // what the instruction did
static int seen_count;

static void log_access(char kind, word addr, byte data)
{
    if (seen_count < MAX_ACCESSES) {
        seen[seen_count] = (Access){kind, addr, data};
    }
    seen_count++;
}

static byte log_read(void *context, word addr)
{
    byte data = flat_read(context, addr);
    log_access('R', addr, data);
    return data;
}

static void log_write(void *context, word addr, byte data)
{
    log_access('W', addr, data);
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
    if (!parse_hex(text, 0xFFFF, &pc) || !parse_hex(text, 0xFF, &a) || !parse_hex(text, 0xFF, &x)
        || !parse_hex(text, 0xFF, &y) || !parse_hex(text, 0xFF, &sp)
        || !parse_hex(text, 0xFF, &p)) {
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
        if (*count == MAX_CELLS || !parse_hex(text, 0xFFFF, &addr) || *(*text)++ != ':'
            || !parse_hex(text, 0xFF, &data)) {
            return 0;
        }
        cells[(*count)++] = (Cell){addr, data};
        *text += strspn(*text, " ");
    }
    return 1;
}

static int parse_accesses(const char **text, Access *accesses, int *count)
{
    *count = 0;
    while (**text == 'R' || **text == 'W') {
        unsigned long addr, data;
        char kind = *(*text)++;
        if (*count == MAX_ACCESSES || !parse_hex(text, 0xFFFF, &addr) || *(*text)++ != ':'
            || !parse_hex(text, 0xFF, &data)) {
            return 0;
        }
        accesses[(*count)++] = (Access){kind, addr, data};
        *text += strspn(*text, " \n");
    }
    return *count > 0 && **text == '\0';
}

static int parse_case(const char *text, Case *c)
{
    unsigned long opcode;
    Cell changes[MAX_CELLS]; // follow from the accesses
    int change_count;
    if (!parse_hex(&text, 0xFF, &opcode) || !parse_bar(&text) || !parse_registers(&text, &c->start)
        || !parse_bar(&text) || !parse_cells(&text, c->memory, &c->memory_count)
        || !parse_bar(&text) || !parse_registers(&text, &c->end) || !parse_bar(&text)
        || !parse_cells(&text, changes, &change_count) || !parse_bar(&text)
        || !parse_accesses(&text, c->accesses, &c->access_count)) {
        return 0;
    }
    c->opcode = opcode;
    return 1;
}

static void print_state(const char *label, Registers r, const Access *accesses, int count)
{
    printf("      %-8s PC=%04X A=%02X X=%02X Y=%02X SP=%02X P=%02X ", label, r.pc, r.a, r.x, r.y,
           r.sp, r.p);
    for (int i = 0; i < count && i < MAX_ACCESSES; i++) {
        printf(" %c%04X:%02X", accesses[i].kind, accesses[i].addr, accesses[i].data);
    }
    printf("\n");
}

static int same_accesses(const Case *c)
{
    if (seen_count != c->access_count) {
        return 0;
    }
    for (int i = 0; i < seen_count; i++) {
        const Access *want = &c->accesses[i];
        if (seen[i].kind != want->kind || seen[i].addr != want->addr
            || seen[i].data != want->data) {
            return 0;
        }
    }
    return 1;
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

    seen_count = 0;
    int cycles = cpu_step(cpu);

    Registers got = {cpu->pc, cpu->a, cpu->x, cpu->y, cpu->sp, cpu->status};
    int ok = got.pc == c->end.pc && got.a == c->end.a && got.x == c->end.x && got.y == c->end.y
             && got.sp == c->end.sp && got.p == c->end.p && same_accesses(c)
             && cycles == c->access_count;

    if (!ok && show) {
        printf("FAIL  %s:%d: %02X %s\n", file, line, c->opcode, lookup[c->opcode].name);
        print_state("start", c->start, NULL, 0);
        print_state("got", got, seen, seen_count);
        print_state("expected", c->end, c->accesses, c->access_count);
    }

    for (int i = 0; i < c->memory_count; i++) {
        memory[c->memory[i].addr] = 0;
    }
    for (int i = 0; i < seen_count && i < MAX_ACCESSES; i++) {
        memory[seen[i].addr] = 0;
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
    memory.bus.read = log_read;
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
