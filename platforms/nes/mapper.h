#ifndef NES_MAPPER_H
#define NES_MAPPER_H

#include "nes/cartridge.h"
#include "types.h"

typedef struct Mapper Mapper;

// The circuit board in the cartridge: it decides which part of the ROM and RAM
// the CPU and the PPU see at an address. Boards are numbered; mapper_init picks
// the functions for the cartridge's number.
struct Mapper {
    Cartridge *cartridge; // must outlive the mapper

    // $4020-$FFFF. Where the board has nothing, a read returns open_bus: the value
    // that was on the bus already. A read changes nothing, so peeks use it too.
    byte (*cpu_read)(const Mapper *mapper, word addr, byte open_bus);
    void (*cpu_write)(Mapper *mapper, word addr, byte data);

    // $0000-$1FFF, the pattern tables
    byte (*ppu_read)(const Mapper *mapper, word addr);
    void (*ppu_write)(Mapper *mapper, word addr, byte data);

    // Two things a board can watch, NULL if it does not. MMC3 counts scanlines by
    // the rises of PPU address line A12 (bit 12), but only those that come after
    // it was low for 3 CPU cycles, so it needs both.
    void (*ppu_address)(Mapper *mapper, word addr); // every address the PPU puts out
    void (*cpu_cycle)(Mapper *mapper);              // every CPU cycle

    Mirroring mirroring; // now; some boards switch it
    byte irq;            // nonzero while the board asserts the CPU's IRQ line
};

// Returns NULL, or why this cartridge cannot be used
const char *mapper_init(Mapper *mapper, Cartridge *cartridge);

// One for each board, called by mapper_init
const char *nrom_init(Mapper *mapper);

#endif // NES_MAPPER_H
