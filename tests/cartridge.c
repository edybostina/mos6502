#include "nes/cartridge.h"
#include <stdio.h>
#include <string.h>

// Loads iNES files made up in memory

#define HEADER  16
#define TRAINER 512
#define PRG     0x4000
#define CHR     0x2000

static int failures = 0;
static int total_checks = 0;

static byte file[HEADER + TRAINER + 2 * PRG + 2 * CHR];
static Cartridge cartridge;

static void check(const char *name, long got, long expected)
{
    total_checks++;
    if (got != expected) {
        printf("FAIL  %s: got %ld, expected %ld\n", name, got, expected);
        failures++;
    }
}

static void check_error(const char *name, size_t size, const char *expected)
{
    const char *error = cartridge_load(&cartridge, file, size);
    total_checks++;
    if (!error || strcmp(error, expected) != 0) {
        printf("FAIL  %s: got \"%s\", expected \"%s\"\n", name,
               error ? error : "no error", expected);
        failures++;
    }
    cartridge_free(&cartridge); // must be harmless after an error
}

// Starts a file with this header; what follows it is zeros
static void make_file(byte prg_units, byte chr_units, byte flags6, byte flags7)
{
    const byte header[] = {'N', 'E', 'S', 0x1A, prg_units, chr_units, flags6, flags7};
    memset(file, 0, sizeof(file));
    memcpy(file, header, sizeof(header));
}

static void load(const char *name, size_t size)
{
    const char *error = cartridge_load(&cartridge, file, size);
    total_checks++;
    if (error) {
        printf("FAIL  %s: %s\n", name, error);
        failures++;
    }
}

static void test_contents(void)
{
    make_file(2, 1, 0x00, 0x00);
    size_t size = HEADER + 2 * PRG + CHR;
    file[HEADER] = 0x11;
    file[HEADER + 2 * PRG - 1] = 0x22;
    file[HEADER + 2 * PRG] = 0x33;
    file[size - 1] = 0x44;

    load("32KB of PRG and 8KB of CHR", size);
    memset(file, 0xFF, sizeof(file)); // the cartridge has its own copy
    if (cartridge.prg_rom && cartridge.chr) {
        check("PRG ROM size", cartridge.prg_rom_size, 2 * PRG);
        check("first byte of PRG ROM", cartridge.prg_rom[0], 0x11);
        check("last byte of PRG ROM", cartridge.prg_rom[2 * PRG - 1], 0x22);
        check("PRG RAM is assumed to be 8KB", cartridge.prg_ram_size, 0x2000);
        check("CHR size", cartridge.chr_size, CHR);
        check("CHR is ROM", cartridge.chr_is_ram, 0);
        check("first byte of CHR ROM", cartridge.chr[0], 0x33);
        check("last byte of CHR ROM", cartridge.chr[CHR - 1], 0x44);
    }
    cartridge_free(&cartridge);
}

static void test_trainer_is_skipped(void)
{
    make_file(1, 1, 0x04, 0x00);
    memset(file + HEADER, 0xEE, TRAINER);
    file[HEADER + TRAINER] = 0x11;
    file[HEADER + TRAINER + PRG] = 0x33;

    load("trainer", HEADER + TRAINER + PRG + CHR);
    if (cartridge.prg_rom && cartridge.chr) {
        check("PRG ROM starts after the trainer", cartridge.prg_rom[0], 0x11);
        check("and CHR ROM after that", cartridge.chr[0], 0x33);
    }
    cartridge_free(&cartridge);
    check_error("the trainer counts towards the size", HEADER + PRG + CHR,
                "the file is shorter than its header says");
}

static void test_chr_ram(void)
{
    make_file(1, 0, 0x00, 0x00);
    load("no CHR ROM", HEADER + PRG);
    check("CHR is RAM", cartridge.chr_is_ram, 1);
    check("8KB of it", cartridge.chr_size, CHR);
    if (cartridge.chr) {
        check("and it is clear", cartridge.chr[CHR - 1], 0x00);
    }
    cartridge_free(&cartridge);
}

static void test_flags(void)
{
    size_t size = HEADER + PRG + CHR;

    make_file(1, 1, 0x00, 0x00);
    load("no flags", size);
    check("mapper 0", cartridge.mapper, 0);
    check("horizontal mirroring", cartridge.mirroring, MIRROR_HORIZONTAL);
    check("no battery", cartridge.has_battery, 0);
    check("plain iNES", cartridge.is_nes2, 0);
    cartridge_free(&cartridge);

    make_file(1, 1, 0x43, 0xA0);
    load("some flags", size);
    check("mapper $A4, from both bytes", cartridge.mapper, 0xA4);
    check("vertical mirroring", cartridge.mirroring, MIRROR_VERTICAL);
    check("a battery", cartridge.has_battery, 1);
    cartridge_free(&cartridge);

    make_file(1, 1, 0x09, 0x00);
    load("four screens", size);
    check("four-screen wins over vertical", cartridge.mirroring, MIRROR_FOUR_SCREEN);
    cartridge_free(&cartridge);
}

static void test_signed_header(void)
{
    make_file(1, 1, 0x10, 0x00);
    memcpy(file + 7, "DiskDude!", 9);
    load("a tool's name in the header", HEADER + PRG + CHR);
    check("does not change the mapper", cartridge.mapper, 1);
    cartridge_free(&cartridge);
}

static void test_nes2(void)
{
    size_t size = HEADER + PRG + CHR;

    make_file(1, 1, 0x10, 0x48);
    file[12] = 0x01; // PAL; not a tool's name in NES 2.0
    load("NES 2.0", size);
    check("is seen", cartridge.is_nes2, 1);
    check("with its mapper", cartridge.mapper, 0x41);
    check("and no PRG RAM unless the header says so", cartridge.prg_ram_size, 0);
    cartridge_free(&cartridge);

    file[10] = 0x07;
    load("NES 2.0 with PRG RAM", size);
    check("8KB of PRG RAM", cartridge.prg_ram_size, 0x2000);
    cartridge_free(&cartridge);
    file[10] = 0x50;
    load("NES 2.0 with battery-backed PRG RAM", size);
    check("2KB of PRG RAM", cartridge.prg_ram_size, 0x0800);
    cartridge_free(&cartridge);

    file[11] = 0x07;
    check_error("CHR RAM next to CHR ROM", size, "needs NES 2.0 features that are not supported");
    file[5] = 0;
    load("NES 2.0 with CHR RAM", HEADER + PRG);
    check("CHR is RAM in NES 2.0", cartridge.chr_is_ram, 1);
    cartridge_free(&cartridge);
    file[11] = 0x00;
    check_error("no CHR at all", size, "needs NES 2.0 features that are not supported");
    file[5] = 1;

    file[8] = 0x01;
    check_error("a mapper above 255", size, "needs NES 2.0 features that are not supported");
    file[8] = 0x00;
    file[9] = 0x10;
    check_error("a size above 255 units", size, "needs NES 2.0 features that are not supported");
}

static void test_bad_files(void)
{
    size_t size = HEADER + PRG + CHR;

    make_file(1, 1, 0x00, 0x00);
    check_error("an empty file", 0, "not an iNES file");
    check_error("a cut-off header", HEADER - 1, "the iNES header is cut short");
    check_error("nothing but a header", HEADER, "the file is shorter than its header says");
    check_error("one byte missing", size - 1, "the file is shorter than its header says");
    load("one byte too many is fine", size + 1);
    cartridge_free(&cartridge);

    make_file(0, 1, 0x00, 0x00);
    check_error("no PRG ROM", size, "there is no PRG ROM");

    make_file(1, 1, 0x00, 0x00);
    file[3] = 0x00;
    check_error("wrong first bytes", size, "not an iNES file");
}

int main(void)
{
    test_contents();
    test_trainer_is_skipped();
    test_chr_ram();
    test_flags();
    test_signed_header();
    test_nes2();
    test_bad_files();

    if (failures != 0) {
        printf("FAIL  cartridge: %d of %d checks failed\n", failures, total_checks);
        return 1;
    }

    printf("PASS  cartridge: all %d checks passed\n", total_checks);
    return 0;
}
