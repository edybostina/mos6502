#include "nes/cartridge.h"
#include <stdlib.h>
#include <string.h>

// The header: "NES" $1A, then one byte each for
//    4  PRG ROM size, in 16KB units
//    5  CHR ROM size, in 8KB units; 0 means the board has 8KB of CHR RAM
//    6  mirroring, battery, trainer, four-screen, low 4 bits of the mapper
//    7  format, high 4 bits of the mapper
// and 8 more that plain iNES leaves at 0. NES 2.0 uses them, among others for
//    8  low 4 bits: bits 8-11 of the mapper
//    9  bits 8-11 of both ROM sizes
//   10  PRG RAM: low 4 bits without a battery, high 4 bits with one
//   11  CHR RAM: the same
// where a RAM size n means 64 << n bytes, and 0 means none.

#define HEADER_SIZE  16
#define TRAINER_SIZE 512
#define PRG_UNIT     0x4000
#define CHR_UNIT     0x2000

#define INES_PRG_RAM_SIZE 0x2000 // what to assume when the header cannot say
#define NES2_CHR_RAM_8KB  7

#define FLAG6_VERTICAL    0x01
#define FLAG6_BATTERY     0x02
#define FLAG6_TRAINER     0x04
#define FLAG6_FOUR_SCREEN 0x08

#define FLAG7_FORMAT 0x0C // these two bits are 10 for NES 2.0
#define FORMAT_NES2  0x08

static const byte magic[] = {'N', 'E', 'S', 0x1A};

int cartridge_is_ines(const byte *data, size_t size)
{
    return size >= sizeof(magic) && memcmp(data, magic, sizeof(magic)) == 0;
}

static size_t nes2_ram_size(int n)
{
    return n ? (size_t)64 << n : 0;
}

const char *cartridge_load(Cartridge *cartridge, const byte *data, size_t size)
{
    *cartridge = (Cartridge){0};

    if (!cartridge_is_ines(data, size)) {
        return "not an iNES file";
    }
    if (size < HEADER_SIZE) {
        return "the iNES header is cut short";
    }

    byte flags6 = data[6];
    byte flags7 = data[7];
    int is_nes2 = (flags7 & FLAG7_FORMAT) == FORMAT_NES2;

    size_t prg_ram_size = INES_PRG_RAM_SIZE;

    if (is_nes2) {
        // Other CHR RAM sizes, and CHR RAM next to CHR ROM, only exist on a few boards
        byte chr_ram = data[5] ? 0 : NES2_CHR_RAM_8KB;
        if ((data[8] & 0x0F) || data[9] || data[11] != chr_ram) {
            return "needs NES 2.0 features that are not supported";
        }
        prg_ram_size = nes2_ram_size(data[10] & 0x0F) + nes2_ram_size(data[10] >> 4);
    } else if (data[12] || data[13] || data[14] || data[15]) {
        // Some old tools signed their name over bytes 7 to 15
        flags7 = 0;
    }

    size_t prg_rom_size = (size_t)data[4] * PRG_UNIT;
    size_t chr_rom_size = (size_t)data[5] * CHR_UNIT;
    size_t prg_start = HEADER_SIZE + (flags6 & FLAG6_TRAINER ? TRAINER_SIZE : 0);

    if (prg_rom_size == 0) {
        return "there is no PRG ROM";
    }
    if (size < prg_start + prg_rom_size + chr_rom_size) {
        return "the file is shorter than its header says";
    }

    int chr_is_ram = chr_rom_size == 0;
    size_t chr_size = chr_is_ram ? CHR_UNIT : chr_rom_size;
    byte *prg_rom = malloc(prg_rom_size);
    byte *prg_ram = prg_ram_size ? calloc(1, prg_ram_size) : NULL;
    byte *chr = calloc(1, chr_size);
    if (!prg_rom || (prg_ram_size && !prg_ram) || !chr) {
        free(prg_rom);
        free(prg_ram);
        free(chr);
        return "out of memory";
    }
    memcpy(prg_rom, data + prg_start, prg_rom_size);
    memcpy(chr, data + prg_start + prg_rom_size, chr_rom_size);

    Mirroring mirroring = flags6 & FLAG6_VERTICAL ? MIRROR_VERTICAL : MIRROR_HORIZONTAL;
    if (flags6 & FLAG6_FOUR_SCREEN) {
        mirroring = MIRROR_FOUR_SCREEN;
    }

    *cartridge = (Cartridge){
        .mapper = (flags7 & 0xF0) | (flags6 >> 4),
        .mirroring = mirroring,
        .has_battery = (flags6 & FLAG6_BATTERY) != 0,
        .is_nes2 = is_nes2,
        .prg_rom = prg_rom,
        .prg_rom_size = prg_rom_size,
        .prg_ram = prg_ram,
        .prg_ram_size = prg_ram_size,
        .chr = chr,
        .chr_size = chr_size,
        .chr_is_ram = chr_is_ram,
    };
    return NULL;
}

void cartridge_free(Cartridge *cartridge)
{
    free(cartridge->prg_rom);
    free(cartridge->prg_ram);
    free(cartridge->chr);
    *cartridge = (Cartridge){0};
}

static const char *mapper_name(int mapper)
{
    switch (mapper) {
        case 0:
            return "NROM";
        case 1:
            return "MMC1";
        case 2:
            return "UxROM";
        case 3:
            return "CNROM";
        case 4:
            return "MMC3";
        case 5:
            return "MMC5";
        case 7:
            return "AxROM";
        case 9:
            return "MMC2";
        default:
            return "unknown";
    }
}

void cartridge_print_info(const Cartridge *cartridge, FILE *out)
{
    static const char *const mirroring_names[] = {
        [MIRROR_HORIZONTAL] = "horizontal",
        [MIRROR_VERTICAL] = "vertical",
        [MIRROR_FOUR_SCREEN] = "four-screen",
    };

    fprintf(out, "format:    %s\n", cartridge->is_nes2 ? "NES 2.0" : "iNES");
    fprintf(out, "mapper:    %d (%s)\n", cartridge->mapper, mapper_name(cartridge->mapper));
    fprintf(out, "PRG ROM:   %zu KB\n", cartridge->prg_rom_size / 1024);
    if (cartridge->is_nes2) {
        fprintf(out, "PRG RAM:   %zu bytes\n", cartridge->prg_ram_size);
    } else {
        fprintf(out, "PRG RAM:   %zu KB, assumed\n", cartridge->prg_ram_size / 1024);
    }
    fprintf(out, "CHR %s:   %zu KB\n", cartridge->chr_is_ram ? "RAM" : "ROM",
            cartridge->chr_size / 1024);
    fprintf(out, "mirroring: %s\n", mirroring_names[cartridge->mirroring]);
    fprintf(out, "battery:   %s\n", cartridge->has_battery ? "yes" : "no");
}
