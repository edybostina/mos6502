#ifndef FLAT_MEMORY_H
#define FLAT_MEMORY_H

#include "../include/bus.h"
#include <string.h>

// The simplest thing a CPU can be wired to: 64KB of RAM and nothing else. A test
// that needs a device replaces one of the bus functions after flat_init, and
// calls the flat_ one for every other address.
typedef struct {
    Bus bus;
    byte bytes[MEM_SIZE];
} FlatMemory;

static inline byte flat_read(void *context, word addr)
{
    return ((FlatMemory *)context)->bytes[addr];
}

static inline byte flat_peek(const void *context, word addr)
{
    return ((const FlatMemory *)context)->bytes[addr];
}

static inline void flat_write(void *context, word addr, byte data)
{
    ((FlatMemory *)context)->bytes[addr] = data;
}

static inline void flat_init(FlatMemory *memory)
{
    memset(memory, 0, sizeof(*memory));
    memory->bus =
        (Bus){.read = flat_read, .peek = flat_peek, .write = flat_write, .context = memory};
}

// The caller makes sure that it fits
static inline void flat_load(FlatMemory *memory, word addr, const byte *data, size_t size)
{
    memcpy(memory->bytes + addr, data, size);
}

#endif // FLAT_MEMORY_H
