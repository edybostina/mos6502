#include "platform_basic.h"
#include "../include/bus.h"
#include <stdio.h>
#include <stdlib.h>

#define OUTPUT_PORT 0xFF00 // a write prints the byte
#define EXIT_PORT   0xFF01 // a write stops the machine; the byte is the exit code

#define VECTORS_SIZE 6 // NMI, reset and IRQ, at $FFFA-$FFFF

static int basic_read_hook(Bus *bus, word addr, byte *data)
{
    (void)bus;
    (void)addr;
    (void)data;
    return 0;
}

static int basic_peek_hook(const Bus *bus, word addr, byte *data)
{
    (void)bus;
    (void)addr;
    (void)data;
    return 0;
}

static int basic_write_hook(Bus *bus, word addr, byte data)
{
    if (addr == OUTPUT_PORT) {
        putchar(data);
        fflush(stdout);
        return 1;
    }

    if (addr == EXIT_PORT) {
        bus->platform->stopped = 1;
        bus->platform->exit_code = data;
        return 1;
    }

    return 0;
}

static void basic_init(Bus *bus)
{
    bus->platform->stopped = 0;
    bus->platform->exit_code = 0;
}

// A program is a raw image that ends at $FFFF, so it always brings its own
// vectors. $8000 and up is ROM, anything below is RAM.
static int basic_load(Bus *bus, const byte *data, size_t size)
{
    if (size < VECTORS_SIZE || size > MEM_SIZE) {
        fprintf(stderr, "basic platform: a program is %d to %d bytes, got %zu\n", VECTORS_SIZE,
                MEM_SIZE, size);
        return 0;
    }

    bus_load_data(bus, MEM_SIZE - size, data, size);
    bus->rom_locked = 1;
    return 1;
}

static void basic_destroy(Bus *bus)
{
    (void)bus;
}

static void basic_tick(Bus *bus, int cycles)
{
    (void)bus;
    (void)cycles;
}

static Platform basic_platform = {.name = "basic platform",
                                  .init = basic_init,
                                  .destroy = basic_destroy,
                                  .load = basic_load,
                                  .read_hook = basic_read_hook,
                                  .peek_hook = basic_peek_hook,
                                  .write_hook = basic_write_hook,
                                  .tick = basic_tick,
                                  .platform_data = NULL};

Platform *platform_basic_create(void)
{
    return &basic_platform;
}

void platform_basic_free(Platform *platform)
{
    (void)platform;
}
