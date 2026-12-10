#include "platform_basic.h"
#include "../include/bus.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define OUTPUT_PORT 0xFF00 // a write prints the byte
#define EXIT_PORT   0xFF01 // a write stops the machine; the byte is the exit code
#define FRAME_PORT  0xFF02 // reads a counter that goes up 60 times a second

#define FLUSH_CYCLES 10000 // how long printed bytes may wait to go out together

#define VECTORS_SIZE 6 // NMI, reset and IRQ, at $FFFA-$FFFF

typedef struct {
    int output_waiting; // bytes were printed and not flushed yet
    int waited_cycles;
} BasicState;

static int basic_peek_hook(const Bus *bus, word addr, byte *data)
{
    (void)bus;

    if (addr == FRAME_PORT) {
        struct timespec now;
        timespec_get(&now, TIME_UTC);
        *data = (now.tv_sec * 60LL + now.tv_nsec * 60LL / 1000000000LL) & 0xFF;
        return 1;
    }

    return 0;
}

static int basic_read_hook(Bus *bus, word addr, byte *data)
{
    return basic_peek_hook(bus, addr, data); // no port changes when it is read
}

static void flush_output(BasicState *state)
{
    fflush(stdout);
    state->output_waiting = 0;
    state->waited_cycles = 0;
}

static int basic_write_hook(Bus *bus, word addr, byte data)
{
    BasicState *state = bus->platform->platform_data;

    if (addr == OUTPUT_PORT) {
        putchar(data);
        state->output_waiting = 1;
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
    *(BasicState *)bus->platform->platform_data = (BasicState){0};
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
    flush_output(bus->platform->platform_data);
}

static void basic_tick(Bus *bus, int cycles)
{
    BasicState *state = bus->platform->platform_data;

    if (state->output_waiting) {
        state->waited_cycles += cycles;
        if (state->waited_cycles >= FLUSH_CYCLES) {
            flush_output(state);
        }
    }
}

static BasicState basic_state;

static Platform basic_platform = {.name = "basic platform",
                                  .init = basic_init,
                                  .destroy = basic_destroy,
                                  .load = basic_load,
                                  .read_hook = basic_read_hook,
                                  .peek_hook = basic_peek_hook,
                                  .write_hook = basic_write_hook,
                                  .tick = basic_tick,
                                  .platform_data = &basic_state};

Platform *platform_basic_create(void)
{
    return &basic_platform;
}

void platform_basic_free(Platform *platform)
{
    (void)platform;
}
