#include "mos6502.h"
#include "nes/nes.h"
#include "trace.h"
#include <stdio.h>
#include <string.h>

// Kevin Horton's nestest in automation mode (tests/roms/README.txt): run from
// $C000 and compare the trace with the log of a correct emulator, line by line.
// The first line that differs names the instruction before it as the bug.

#define START_ADDR     0xC000
#define OFFICIAL_LINES 5003 // the rest of the log needs unofficial opcodes
#define RESULT_ADDR    0x0002
#define CONTEXT        5 // lines to show before the one that differs

#define MAX_ROM_SIZE 0x10000
#define MAX_LINE     128

// Cuts the PPU column, which the trace does not have yet, and the line ending
static void normalize(char *line)
{
    line[strcspn(line, "\r\n")] = '\0';

    char *ppu = strstr(line, "PPU:");
    char *cycles = strstr(line, "CYC:");
    if (ppu && cycles && ppu < cycles) {
        memmove(ppu, cycles, strlen(cycles) + 1);
    }
}

static int compare(MOS6502 *cpu, Platform *nes, FILE *log)
{
    static char history[CONTEXT][MAX_LINE];

    for (int line = 1; line <= OFFICIAL_LINES; line++) {
        char expected[MAX_LINE];
        char got[TRACE_SIZE];

        if (!fgets(expected, sizeof(expected), log)) {
            printf("FAIL  nestest: the log ends before line %d\n", line);
            return 0;
        }
        normalize(expected);
        trace_text(cpu, got, sizeof(got));

        if (strcmp(got, expected) != 0) {
            printf("FAIL  nestest: line %d of the log differs\n", line);
            for (int i = line > CONTEXT ? line - CONTEXT : 1; i < line; i++) {
                printf("               %s\n", history[i % CONTEXT]);
            }
            printf("      expected %s\n", expected);
            printf("      got      %s\n", got);
            return 0;
        }

        strcpy(history[line % CONTEXT], expected);
        nes->tick(nes, cpu_step(cpu));
    }
    return 1;
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s nestest.nes nestest.log\n", argv[0]);
        return 2;
    }

    FILE *rom = fopen(argv[1], "rb");
    if (!rom) {
        perror(argv[1]);
        return 2;
    }
    static byte data[MAX_ROM_SIZE];
    size_t size = fread(data, 1, sizeof(data), rom);
    fclose(rom);

    FILE *log = fopen(argv[2], "r");
    if (!log) {
        perror(argv[2]);
        return 2;
    }

    Platform *nes = platform_nes_create();
    if (!nes || !nes->load(nes, data, size)) {
        fprintf(stderr, "%s: cannot load it\n", argv[1]);
        return 2;
    }

    MOS6502 cpu;
    cpu_connect_bus(&cpu, &nes->bus);
    cpu.no_decimal = nes->no_decimal;
    cpu_reset(&cpu);
    cpu.pc = START_ADDR;

    int passed = compare(&cpu, nes, log);

    // The ROM's own opinion: 0, or the number of the last check that failed
    byte result = bus_peek(&nes->bus, RESULT_ADDR);
    if (passed && result != 0) {
        printf("FAIL  nestest: the ROM reports error $%02X (see nestest.txt)\n", result);
        passed = 0;
    }
    if (passed) {
        printf("PASS  nestest: all %d official-opcode lines match, %llu cycles\n", OFFICIAL_LINES,
               (unsigned long long)cpu.total_cycles);
    }

    nes->destroy(nes);
    fclose(log);
    return passed ? 0 : 1;
}
