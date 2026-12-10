#include "nes/mapper.h"

// Mapper 0, NROM: no registers, everything stays where it is.
//
//    CPU $6000-$7FFF  PRG RAM, if any, repeated to fill the 8KB. Only Family BASIC
//                     has it on a real board, but a plain iNES file cannot say so
//                     and gets 8KB, and test ROMs report their results there
//    CPU $8000-$FFFF  32KB of PRG ROM, or 16KB twice
//    PPU $0000-$1FFF  8KB of CHR ROM, or of CHR RAM on homebrew boards

#define PRG_RAM_START 0x6000
#define PRG_ROM_START 0x8000

#define CHR_SIZE 0x2000

static int is_power_of_two(size_t n)
{
    return n != 0 && (n & (n - 1)) == 0;
}

static byte nrom_cpu_read(const Mapper *mapper, word addr, byte open_bus)
{
    const Cartridge *cartridge = mapper->cartridge;

    if (addr >= PRG_ROM_START) {
        return cartridge->prg_rom[(addr - PRG_ROM_START) & (cartridge->prg_rom_size - 1)];
    }
    if (addr >= PRG_RAM_START && cartridge->prg_ram_size) {
        return cartridge->prg_ram[(addr - PRG_RAM_START) & (cartridge->prg_ram_size - 1)];
    }
    return open_bus;
}

static void nrom_cpu_write(Mapper *mapper, word addr, byte data)
{
    Cartridge *cartridge = mapper->cartridge;

    if (addr >= PRG_RAM_START && addr < PRG_ROM_START && cartridge->prg_ram_size) {
        cartridge->prg_ram[(addr - PRG_RAM_START) & (cartridge->prg_ram_size - 1)] = data;
    }
}

static byte nrom_ppu_read(const Mapper *mapper, word addr)
{
    return mapper->cartridge->chr[addr & (CHR_SIZE - 1)];
}

static void nrom_ppu_write(Mapper *mapper, word addr, byte data)
{
    if (mapper->cartridge->chr_is_ram) {
        mapper->cartridge->chr[addr & (CHR_SIZE - 1)] = data;
    }
}

const char *nrom_init(Mapper *mapper)
{
    const Cartridge *cartridge = mapper->cartridge;

    if (cartridge->prg_rom_size != 0x4000 && cartridge->prg_rom_size != 0x8000) {
        return "an NROM board holds 16 or 32 KB of PRG ROM";
    }
    if (cartridge->chr_size != CHR_SIZE) {
        return "an NROM board holds 8 KB of CHR";
    }
    if (cartridge->prg_ram_size
        && (cartridge->prg_ram_size > 0x2000 || !is_power_of_two(cartridge->prg_ram_size))) {
        return "an NROM board holds up to 8 KB of PRG RAM";
    }

    mapper->cpu_read = nrom_cpu_read;
    mapper->cpu_write = nrom_cpu_write;
    mapper->ppu_read = nrom_ppu_read;
    mapper->ppu_write = nrom_ppu_write;
    return NULL;
}
