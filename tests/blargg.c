#include "mos6502.h"
#include "nes/nes.h"
#include <stdio.h>
#include <string.h>

// Runs blargg's NES test ROMs, which report through the cartridge's PRG RAM:
//
//    $6000  $80 while running, $81 to ask for a reset, or else the result: 0 for a
//           pass, and the test's own code for a failure
//    $6001  $DE $B0 $61, to tell that $6000 means something
//    $6004  what the ROM prints, up to a 0

#define STATUS_ADDR    0x6000
#define SIGNATURE_ADDR 0x6001
#define TEXT_ADDR      0x6004
#define TEXT_END       0x8000

#define STATUS_RUNNING 0x80
#define STATUS_RESET   0x81

#define CYCLES_PER_SECOND 1789773ULL
#define MAX_SECONDS       60
#define RESET_DELAY       (CYCLES_PER_SECOND / 10) // the ROMs want at least 100 ms

#define MAX_ROM_SIZE 0x100000

static int has_status(const Bus *bus)
{
    return bus_peek(bus, SIGNATURE_ADDR) == 0xDE && bus_peek(bus, SIGNATURE_ADDR + 1) == 0xB0
           && bus_peek(bus, SIGNATURE_ADDR + 2) == 0x61;
}

static void print_text(const Bus *bus)
{
    int at_line_start = 1;
    for (int addr = TEXT_ADDR; addr < TEXT_END; addr++) {
        char c = bus_peek(bus, addr);
        if (c == '\0') {
            break;
        }
        if (at_line_start && c != '\n') {
            printf("      ");
        }
        putchar(c);
        at_line_start = c == '\n';
    }
    if (!at_line_start) {
        putchar('\n');
    }
}

// Returns whether the ROM passed, after printing why if it did not
static int run_rom(const char *path)
{
    static byte data[MAX_ROM_SIZE];
    const char *name = strrchr(path, '/') ? strrchr(path, '/') + 1 : path;

    FILE *file = fopen(path, "rb");
    if (!file) {
        perror(path);
        return 0;
    }
    size_t size = fread(data, 1, sizeof(data), file);
    fclose(file);

    Platform *nes = platform_nes_create();
    if (!nes) {
        printf("FAIL  blargg %s: out of memory\n", name);
        return 0;
    }
    if (!nes->load(nes, data, size)) {
        printf("FAIL  blargg %s: cannot load it\n", name);
        nes->destroy(nes);
        return 0;
    }

    MOS6502 cpu;
    const Bus *bus = &nes->bus;
    cpu_connect_bus(&cpu, &nes->bus);
    cpu.is_2a03 = nes->is_2a03;
    cpu_reset(&cpu);

    unsigned long long cycles = 0;
    unsigned long long reset_at = 0;
    byte status = STATUS_RUNNING;

    while (cycles < MAX_SECONDS * CYCLES_PER_SECOND && !cpu.jammed) {
        cycles += cpu_step(&cpu);
        if (!has_status(bus)) {
            continue;
        }

        status = bus_peek(bus, STATUS_ADDR);
        if (status < STATUS_RUNNING) {
            break;
        }
        if (status == STATUS_RESET && !reset_at) {
            reset_at = cycles + RESET_DELAY;
        }
        if (reset_at && cycles >= reset_at) {
            cpu_reset(&cpu);
            reset_at = 0;
        }
    }

    int passed = status == 0;
    if (cpu.jammed) {
        printf("FAIL  blargg %s: the CPU jammed at $%04X\n", name, (word)(cpu.pc - 1));
    } else if (status >= STATUS_RUNNING) {
        printf("FAIL  blargg %s: no result after %d seconds (PC=$%04X)\n", name, MAX_SECONDS,
               cpu.pc);
    } else if (!passed) {
        printf("FAIL  blargg %s: result %d\n", name, status);
    }
    if (!passed && has_status(bus)) {
        print_text(bus);
    }

    nes->destroy(nes);
    return passed;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s rom.nes...\n", argv[0]);
        return 2;
    }

    int failures = 0;
    for (int i = 1; i < argc; i++) {
        failures += !run_rom(argv[i]);
    }

    if (failures != 0) {
        printf("FAIL  blargg: %d of %d ROMs failed\n", failures, argc - 1);
        return 1;
    }
    printf("PASS  blargg: all %d ROMs passed\n", argc - 1);
    return 0;
}
