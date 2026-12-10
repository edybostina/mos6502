#include "nes/nes.h"
#include "mos6502.h"
#include "opcodes.h"
#include <stdio.h>
#include <string.h>

// The NES's CPU memory map, with a cartridge made up in memory: 16KB of PRG ROM,
// 8KB of CHR ROM, mapper 0

#define HEADER   16
#define PRG_SIZE 0x4000
#define CHR_SIZE 0x2000

static int failures = 0;
static int total_checks = 0;

static byte file[HEADER + PRG_SIZE + CHR_SIZE];

static void check(const char *name, int got, int expected)
{
    total_checks++;
    if (got != expected) {
        printf("FAIL  %s: got $%02X, expected $%02X\n", name, got, expected);
        failures++;
    }
}

// A console with this program at $8000, where the reset vector points
static Platform *make_nes(const byte *program, size_t size)
{
    const byte header[] = {'N', 'E', 'S', 0x1A, 1, 1};
    memset(file, 0, sizeof(file));
    memcpy(file, header, sizeof(header));
    if (program) {
        memcpy(file + HEADER, program, size);
    }
    file[HEADER + PRG_SIZE - 3] = 0x80; // $FFFD

    Platform *nes = platform_nes_create();
    if (!nes || !nes->load(nes, file, sizeof(file))) {
        printf("FAIL  cannot make a NES\n");
        return NULL;
    }
    return nes;
}

static void test_ram(Bus *bus)
{
    int wrong = 0;
    for (int addr = 0; addr < 0x0800; addr++) {
        bus_write(bus, addr, (addr * 7 + (addr >> 8)) & 0xFF);
    }
    for (int addr = 0; addr < 0x2000; addr++) {
        int i = addr & 0x07FF;
        wrong += bus_read(bus, addr) != ((i * 7 + (i >> 8)) & 0xFF);
    }
    check("2KB of RAM appear four times", wrong, 0);

    bus_write(bus, 0x1FFF, 0x99);
    check("a write to a mirror lands in RAM", bus_read(bus, 0x07FF), 0x99);
}

static void test_ppu_registers(Bus *bus)
{
    bus_write(bus, 0x0000, 0x77);
    bus_write(bus, 0x2000, 0xFF);
    check("a PPU write does not reach RAM", bus_read(bus, 0x0000), 0x77);
    check("a write-only register reads as the PPU's bus", bus_read(bus, 0x2000), 0xFF);
    check("and so does its last mirror", bus_read(bus, 0x3FF8), 0xFF);
    check("peeking at the status shows its three flags down", bus_peek(bus, 0x2002), 0x1F);
    check("and changes nothing", bus_read(bus, 0x2000), 0xFF);
    check("reading it, at a mirror, gives the same", bus_read(bus, 0x3FFA), 0x1F);
    check("and leaves it on the PPU's bus", bus_read(bus, 0x2000), 0x1F);

    bus_write(bus, 0x2005, 0xAA);
    bus_write(bus, 0x0000, 0x55);
    check("the CPU's bus is a different one", bus_read(bus, 0x2000), 0xAA);
}

static void test_open_bus(Bus *bus)
{
    bus_write(bus, 0x0010, 0xFF);
    bus_write(bus, 0x0011, 0x00);

    bus_read(bus, 0x0010);
    check("a write-only APU register is open bus", bus_read(bus, 0x4000), 0xFF);
    check("so is $4014", bus_read(bus, 0x4014), 0xFF);
    check("$4018", bus_read(bus, 0x4018), 0xFF);
    check("$401F", bus_read(bus, 0x401F), 0xFF);
    check("and the cartridge's $4020", bus_read(bus, 0x4020), 0xFF);
    bus_read(bus, 0x0011);
    check("open bus follows every read", bus_read(bus, 0x5000), 0x00);
    bus_write(bus, 0x0012, 0x5A);
    check("and every write", bus_read(bus, 0x5000), 0x5A);

    bus_read(bus, 0x0010);
    bus_peek(bus, 0x0011);
    check("but no peek", bus_read(bus, 0x5000), 0xFF);

    bus_read(bus, 0x0010);
    check("the APU status drives all but bit 5", bus_read(bus, 0x4015), 0x20);
    check("and stays off the bus", bus_read(bus, 0x5000), 0xFF);
    check("a controller drives bits 0-4", bus_read(bus, 0x4016), 0xE0);
    check("and goes on the bus", bus_read(bus, 0x5000), 0xE0);
    bus_read(bus, 0x0010);
    check("the second controller too", bus_read(bus, 0x4017), 0xE0);
}

static void test_cartridge(Bus *bus)
{
    check("the reset vector comes from the cartridge", bus_read(bus, 0xFFFD), 0x80);
    check("16KB of PRG ROM appear twice", bus_read(bus, 0xBFFD), 0x80);
    bus_write(bus, 0xFFFD, 0x12);
    check("and cannot be written", bus_read(bus, 0xFFFD), 0x80);
    bus_write(bus, 0x6000, 0x34);
    check("PRG RAM can", bus_read(bus, 0x6000), 0x34);
}

// Runs a program for some instructions, wired up as main does it
static void run(MOS6502 *cpu, Platform *nes, int instructions)
{
    cpu_connect_bus(cpu, &nes->bus);
    cpu->is_2a03 = nes->is_2a03;
    cpu_reset(cpu);
    for (int i = 0; i < instructions; i++) {
        cpu_step(cpu);
    }
}

static void test_no_decimal(void)
{
    MOS6502 cpu;
    const byte program[] = {OP_SED, OP_CLC, OP_LDA_IMM, 0x09, OP_ADC_IMM, 0x01,
                            OP_TAX, OP_SEC, OP_SBC_IMM, 0x01, OP_PHP};
    Platform *nes = make_nes(program, sizeof(program));
    if (!nes) {
        failures++;
        return;
    }

    run(&cpu, nes, 9);
    check("ADC ignores the D flag", cpu.x, 0x0A);
    check("and so does SBC", cpu.a, 0x09);
    check("but SED sets it", cpu.status & FLAG_D, FLAG_D);
    check("and PHP pushes it", bus_peek(&nes->bus, 0x0100 + cpu.sp + 1) & FLAG_D, FLAG_D);
    nes->destroy(nes);
}

static void test_lxa(void)
{
    MOS6502 cpu;
    const byte program[] = {OP_LDA_IMM, 0x00, OP_LXA_IMM, 0xFF};
    Platform *nes = make_nes(program, sizeof(program));
    if (!nes) {
        failures++;
        return;
    }

    run(&cpu, nes, 2);
    check("LXA loads all of its operand on this chip", cpu.a, 0xFF);
    nes->destroy(nes);
}

static void test_open_bus_from_code(void)
{
    MOS6502 cpu;
    const byte program[] = {OP_LDA_ABS, 0x34, 0x50, OP_LDX_ABS, 0x00, 0x40};
    Platform *nes = make_nes(program, sizeof(program));
    if (!nes) {
        failures++;
        return;
    }

    run(&cpu, nes, 2);
    check("LDA $5034 gets its own last byte", cpu.a, 0x50);
    check("LDX $4000 too", cpu.x, 0x40);
    nes->destroy(nes);
}

int main(void)
{
    Platform *nes = make_nes(NULL, 0);
    if (!nes) {
        return 1;
    }
    test_ram(&nes->bus);
    test_ppu_registers(&nes->bus);
    test_open_bus(&nes->bus);
    test_cartridge(&nes->bus);

    check("another cartridge can go in", nes->load(nes, file, sizeof(file)), 1);
    check("with PRG RAM of its own", bus_read(&nes->bus, 0x6000), 0x00);
    nes->destroy(nes);

    test_no_decimal();
    test_lxa();
    test_open_bus_from_code();

    if (failures != 0) {
        printf("FAIL  nes: %d of %d checks failed\n", failures, total_checks);
        return 1;
    }

    printf("PASS  nes: all %d checks passed\n", total_checks);
    return 0;
}
