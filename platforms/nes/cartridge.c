#include "nes/cartridge.h"
#include <stdlib.h>
#include <string.h>

// The header: "NES" $1A, then one byte each for
//    4  PRG ROM size, in 16KB units
//    5  CHR ROM size, in 8KB units; 0 means the board has 8KB of CHR RAM
//    6  mirroring, battery, trainer, four-screen, low 4 bits of the mapper
//    7  format, high 4 bits of the mapper
// and 8 more that plain iNES leaves at 0.

#define HEADER_SIZE  16
#define TRAINER_SIZE 512
#define PRG_UNIT     0x4000
#define CHR_UNIT     0x2000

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

    if (is_nes2) {
        // Byte 8 extends the mapper number and byte 9 the sizes
        if ((data[8] & 0x0F) || data[9]) {
            return "needs NES 2.0 features that are not supported";
        }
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
    byte *chr = calloc(1, chr_size);
    if (!prg_rom || !chr) {
        free(prg_rom);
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
        .chr = chr,
        .chr_size = chr_size,
        .chr_is_ram = chr_is_ram,
    };
    return NULL;
}

void cartridge_free(Cartridge *cartridge)
{
    free(cartridge->prg_rom);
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
    fprintf(out, "CHR %s:   %zu KB\n", cartridge->chr_is_ram ? "RAM" : "ROM",
            cartridge->chr_size / 1024);
    fprintf(out, "mirroring: %s\n", mirroring_names[cartridge->mirroring]);
    fprintf(out, "battery:   %s\n", cartridge->has_battery ? "yes" : "no");
}
