#include "nes/mapper.h"
#include <stdio.h>
#include <string.h>

// Boards without a CPU or PPU, on cartridges made up in memory

#define OPEN_BUS 0x5A // what is on the bus before a read

static int failures = 0;
static int total_checks = 0;

static byte prg_rom[0x10000];
static byte prg_ram[0x4000];
static byte chr[0x4000];
static Cartridge cartridge;
static Mapper mapper;

static void check(const char *name, int got, int expected)
{
    total_checks++;
    if (got != expected) {
        printf("FAIL  %s: got $%02X, expected $%02X\n", name, got, expected);
        failures++;
    }
}

static void check_error(const char *name, const char *got, const char *expected)
{
    total_checks++;
    if (!got || strcmp(got, expected) != 0) {
        printf("FAIL  %s: got \"%s\", expected \"%s\"\n", name, got ? got : "no error", expected);
        failures++;
    }
}

// A byte that differs between any two addresses the tests could mix up
static byte pattern(size_t i)
{
    return (i * 7 + (i >> 8) * 13 + (i >> 13) * 101) & 0xFF;
}

static const char *make_nrom(size_t prg_rom_size, size_t prg_ram_size)
{
    for (size_t i = 0; i < sizeof(prg_rom); i++) {
        prg_rom[i] = pattern(i);
    }
    for (size_t i = 0; i < sizeof(chr); i++) {
        chr[i] = pattern(i + 1);
    }
    memset(prg_ram, 0, sizeof(prg_ram));
    cartridge = (Cartridge){
        .mapper = 0,
        .mirroring = MIRROR_VERTICAL,
        .prg_rom = prg_rom,
        .prg_rom_size = prg_rom_size,
        .prg_ram = prg_ram,
        .prg_ram_size = prg_ram_size,
        .chr = chr,
        .chr_size = 0x2000,
    };
    return mapper_init(&mapper, &cartridge);
}

static byte cpu_read(word addr)
{
    return mapper.cpu_read(&mapper, addr, OPEN_BUS);
}

// How many bytes of $8000-$FFFF differ from PRG ROM repeated every `size` bytes
static int wrong_rom_bytes(size_t size)
{
    int wrong = 0;
    for (int addr = 0x8000; addr <= 0xFFFF; addr++) {
        wrong += cpu_read(addr) != pattern((addr - 0x8000) % size);
    }
    return wrong;
}

static void test_nrom_prg_rom(void)
{
    check("NROM-256 is accepted", make_nrom(0x8000, 0x2000) == NULL, 1);
    check("32KB fill $8000-$FFFF", wrong_rom_bytes(0x8000), 0);
    for (int addr = 0x8000; addr <= 0xFFFF; addr++) {
        mapper.cpu_write(&mapper, addr, 0x99);
    }
    check("writes to ROM do not change it", wrong_rom_bytes(0x8000), 0);
    int changed = 0;
    for (int addr = 0x6000; addr < 0x8000; addr++) {
        changed += cpu_read(addr) != 0x00;
    }
    check("nor PRG RAM", changed, 0);

    check("NROM-128 is accepted", make_nrom(0x4000, 0x2000) == NULL, 1);
    check("16KB appear twice", wrong_rom_bytes(0x4000), 0);
}

static void test_nrom_prg_ram(void)
{
    make_nrom(0x8000, 0x2000);
    mapper.cpu_write(&mapper, 0x6000, 0x11);
    mapper.cpu_write(&mapper, 0x7FFF, 0x22);
    check("first byte of PRG RAM", cpu_read(0x6000), 0x11);
    check("last byte of PRG RAM", cpu_read(0x7FFF), 0x22);
    check("8KB do not repeat", cpu_read(0x6800), 0x00);

    make_nrom(0x8000, 0x0800);
    mapper.cpu_write(&mapper, 0x6001, 0x33);
    check("2KB repeat", cpu_read(0x6801), 0x33);
    check("up to $7FFF", cpu_read(0x7801), 0x33);

    make_nrom(0x8000, 0);
    mapper.cpu_write(&mapper, 0x6000, 0x44);
    check("without PRG RAM, $6000 is open bus", cpu_read(0x6000), OPEN_BUS);
    check("and so is $7FFF", cpu_read(0x7FFF), OPEN_BUS);
}

static void test_nrom_open_bus(void)
{
    make_nrom(0x8000, 0x2000);
    mapper.cpu_write(&mapper, 0x4020, 0x11);
    mapper.cpu_write(&mapper, 0x5FFF, 0x11);
    check("$4020 is open bus", cpu_read(0x4020), OPEN_BUS);
    check("$5FFF is open bus", cpu_read(0x5FFF), OPEN_BUS);
    check("writes there do not reach PRG RAM", cpu_read(0x7FFF), 0x00);
}

static void test_nrom_chr(void)
{
    make_nrom(0x8000, 0x2000);
    int wrong = 0;
    for (int addr = 0; addr < 0x2000; addr++) {
        mapper.ppu_write(&mapper, addr, 0x00);
        wrong += mapper.ppu_read(&mapper, addr) != pattern(addr + 1);
    }
    check("CHR ROM is at $0000-$1FFF and keeps its contents", wrong, 0);

    cartridge.chr_is_ram = 1;
    mapper.ppu_write(&mapper, 0x0000, 0x11);
    mapper.ppu_write(&mapper, 0x1FFF, 0x22);
    check("first byte of CHR RAM", mapper.ppu_read(&mapper, 0x0000), 0x11);
    check("last byte of CHR RAM", mapper.ppu_read(&mapper, 0x1FFF), 0x22);
}

static void test_nrom_wiring(void)
{
    make_nrom(0x8000, 0x2000);
    check("mirroring comes from the cartridge", mapper.mirroring, MIRROR_VERTICAL);
    check("NROM never asserts IRQ", mapper.irq, 0);
    check("and watches nothing", !mapper.ppu_address && !mapper.cpu_cycle, 1);
}

static void test_refused(void)
{
    check_error("64KB of PRG ROM", make_nrom(0x10000, 0x2000),
                "an NROM board holds 16 or 32 KB of PRG ROM");
    check_error("16KB of PRG RAM", make_nrom(0x8000, 0x4000),
                "an NROM board holds up to 8 KB of PRG RAM");
    check_error("6KB of PRG RAM", make_nrom(0x8000, 0x1800),
                "an NROM board holds up to 8 KB of PRG RAM");
    make_nrom(0x8000, 0x2000);
    cartridge.chr_size = 0x4000;
    check_error("16KB of CHR", mapper_init(&mapper, &cartridge),
                "an NROM board holds 8 KB of CHR");
    cartridge.mapper = 255;
    check_error("an unknown mapper", mapper_init(&mapper, &cartridge),
                "this mapper is not supported");
}

int main(void)
{
    test_nrom_prg_rom();
    test_nrom_prg_ram();
    test_nrom_open_bus();
    test_nrom_chr();
    test_nrom_wiring();
    test_refused();

    if (failures != 0) {
        printf("FAIL  mapper: %d of %d checks failed\n", failures, total_checks);
        return 1;
    }

    printf("PASS  mapper: all %d checks passed\n", total_checks);
    return 0;
}
