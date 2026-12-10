#include "nes/nes.h"
#include "nes/cartridge.h"
#include "nes/mapper.h"
#include <stdio.h>
#include <stdlib.h>

// What the CPU sees:
//
//    $0000-$1FFF  2KB of RAM, four times
//    $2000-$3FFF  the PPU's 8 registers, over and over
//    $4000-$4017  APU and controllers
//    $4018-$401F  nothing, outside of the chip's test mode
//    $4020-$FFFF  the cartridge
//
// Where nothing answers, a read gets what was on the data bus last (open bus).

#define RAM_SIZE   0x0800
#define PPU_START  0x2000
#define IO_START   0x4000
#define CART_START 0x4020

#define PPU_REGISTERS 8
#define PPU_STATUS    2 // $2002

#define APU_STATUS  0x4015
#define CONTROLLER1 0x4016
#define CONTROLLER2 0x4017

typedef struct {
    Platform platform; // must come first

    byte ram[RAM_SIZE];
    Cartridge cartridge;
    Mapper mapper;

    byte open_bus; // the last byte on the CPU's data bus
    byte ppu_bus;  // the PPU has its own, between its registers and the CPU
} Nes;

// The registers do nothing yet: no flag is up, and no controller is plugged in
static byte nes_peek(const void *context, word addr)
{
    const Nes *nes = context;

    if (addr < PPU_START) {
        return nes->ram[addr % RAM_SIZE];
    }
    if (addr < IO_START) {
        // The status register drives bits 5-7, and the write-only ones nothing
        return addr % PPU_REGISTERS == PPU_STATUS ? nes->ppu_bus & 0x1F : nes->ppu_bus;
    }
    if (addr >= CART_START) {
        return nes->mapper.cpu_read(&nes->mapper, addr, nes->open_bus);
    }

    switch (addr) {
        case APU_STATUS:
            return nes->open_bus & 0x20; // drives all but bit 5
        case CONTROLLER1:
        case CONTROLLER2:
            return nes->open_bus & 0xE0; // drive bits 0-4
        default:
            return nes->open_bus; // write-only
    }
}

static byte nes_read(void *context, word addr)
{
    Nes *nes = context;
    byte data = nes_peek(nes, addr);

    if (addr >= PPU_START && addr < IO_START) {
        nes->ppu_bus = data;
    }
    if (addr != APU_STATUS) { // this one is inside the CPU chip and stays off the bus
        nes->open_bus = data;
    }
    return data;
}

static void nes_write(void *context, word addr, byte data)
{
    Nes *nes = context;

    nes->open_bus = data;

    if (addr < PPU_START) {
        nes->ram[addr % RAM_SIZE] = data;
    } else if (addr < IO_START) {
        nes->ppu_bus = data;
    } else if (addr >= CART_START) {
        nes->mapper.cpu_write(&nes->mapper, addr, data);
    }
}

static int nes_load(Platform *platform, const byte *data, size_t size)
{
    Nes *nes = (Nes *)platform;

    cartridge_free(&nes->cartridge); // the one that was in, if any

    const char *error = cartridge_load(&nes->cartridge, data, size);
    if (error) {
        fprintf(stderr, "NES: %s\n", error);
        return 0;
    }

    error = mapper_init(&nes->mapper, &nes->cartridge);
    if (error) {
        fprintf(stderr, "NES: mapper %d: %s\n", nes->cartridge.mapper, error);
        return 0;
    }
    return 1;
}

static void nes_tick(Platform *platform, int cycles)
{
    (void)platform; // nothing here runs by itself yet
    (void)cycles;
}

static void nes_destroy(Platform *platform)
{
    cartridge_free(&((Nes *)platform)->cartridge);
    free(platform);
}

Platform *platform_nes_create(void)
{
    Nes *nes = calloc(1, sizeof(*nes));
    if (!nes) {
        return NULL;
    }

    nes->platform = (Platform){
        .name = "nes",
        .bus = {.read = nes_read, .peek = nes_peek, .write = nes_write, .context = nes},
        .no_decimal = 1,
        .load = nes_load,
        .tick = nes_tick,
        .destroy = nes_destroy,
    };
    return &nes->platform;
}
