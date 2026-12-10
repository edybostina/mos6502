#include "nes/mapper.h"

const char *mapper_init(Mapper *mapper, Cartridge *cartridge)
{
    *mapper = (Mapper){.cartridge = cartridge, .mirroring = cartridge->mirroring};

    switch (cartridge->mapper) {
        case 0:
            return nrom_init(mapper);
        default:
            return "this mapper is not supported";
    }
}
