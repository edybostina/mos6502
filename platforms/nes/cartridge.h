#ifndef NES_CARTRIDGE_H
#define NES_CARTRIDGE_H

#include "types.h"
#include <stddef.h>
#include <stdio.h>

// How the PPU's four nametables share its 2KB of memory
typedef enum {
    MIRROR_HORIZONTAL, // top two are the same, bottom two are the same
    MIRROR_VERTICAL,   // left two are the same, right two are the same
    MIRROR_FOUR_SCREEN // all different, with extra memory on the cartridge
} Mirroring;

// What an iNES (.nes) file holds
typedef struct {
    int mapper;
    Mirroring mirroring;
    int has_battery; // PRG RAM keeps its contents when the power is off
    int is_nes2;     // NES 2.0 header; plain iNES cannot say how much PRG RAM there is

    byte *prg_rom; // what the CPU sees
    size_t prg_rom_size;
    byte *prg_ram; // NULL if there is none
    size_t prg_ram_size;
    byte *chr; // what the PPU sees: ROM, or RAM if the file has no CHR ROM
    size_t chr_size;
    int chr_is_ram;
} Cartridge;

// Whether the file starts like an iNES file
int cartridge_is_ines(const byte *data, size_t size);

// Fills in the cartridge with a copy of what is in the file. Returns NULL, or
// what is wrong with the file, and then there is nothing to free.
const char *cartridge_load(Cartridge *cartridge, const byte *data, size_t size);
void cartridge_free(Cartridge *cartridge);

void cartridge_print_info(const Cartridge *cartridge, FILE *out);

#endif // NES_CARTRIDGE_H
