#include "platform_basic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// The memory map: RAM up to $7FFF, the program from there on, and three ports
// on top of it.

#define ROM_START 0x8000 // writes from here on do nothing

#define OUTPUT_PORT 0xFF00 // a write prints the byte
#define EXIT_PORT   0xFF01 // a write stops the machine; the byte is the exit code
#define FRAME_PORT  0xFF02 // reads a counter that goes up 60 times a second

#define FLUSH_CYCLES 10000 // how long printed bytes may wait to go out together

#define VECTORS_SIZE 6 // NMI, reset and IRQ, at $FFFA-$FFFF

typedef struct {
    Platform platform; // must come first

    byte memory[MEM_SIZE];
    int output_waiting; // bytes were printed and not flushed yet
    int waited_cycles;
} Basic;

static byte basic_peek(const void *context, word addr)
{
    const Basic *basic = context;

    if (addr == FRAME_PORT) {
        struct timespec now;
        timespec_get(&now, TIME_UTC);
        return (now.tv_sec * 60LL + now.tv_nsec * 60LL / 1000000000LL) & 0xFF;
    }

    return basic->memory[addr];
}

static byte basic_read(void *context, word addr)
{
    return basic_peek(context, addr); // nothing here changes when it is read
}

static void basic_write(void *context, word addr, byte data)
{
    Basic *basic = context;

    if (addr < ROM_START) {
        basic->memory[addr] = data;
    } else if (addr == OUTPUT_PORT) {
        putchar(data);
        basic->output_waiting = 1;
    } else if (addr == EXIT_PORT) {
        basic->platform.stopped = 1;
        basic->platform.exit_code = data;
    }
}

// A program is a raw image that ends at $FFFF, so it always brings its own
// vectors. One larger than the ROM fills RAM from the top down too.
static int basic_load(Platform *platform, const byte *data, size_t size)
{
    Basic *basic = (Basic *)platform;

    if (size < VECTORS_SIZE || size > MEM_SIZE) {
        fprintf(stderr, "basic platform: a program is %d to %d bytes, got %zu\n", VECTORS_SIZE,
                MEM_SIZE, size);
        return 0;
    }

    memcpy(basic->memory + MEM_SIZE - size, data, size);
    return 1;
}

static void flush_output(Basic *basic)
{
    fflush(stdout);
    basic->output_waiting = 0;
    basic->waited_cycles = 0;
}

static void basic_tick(Platform *platform, int cycles)
{
    Basic *basic = (Basic *)platform;

    if (basic->output_waiting) {
        basic->waited_cycles += cycles;
        if (basic->waited_cycles >= FLUSH_CYCLES) {
            flush_output(basic);
        }
    }
}

static void basic_destroy(Platform *platform)
{
    flush_output((Basic *)platform);
    free(platform);
}

Platform *platform_basic_create(void)
{
    Basic *basic = calloc(1, sizeof(*basic));
    if (!basic) {
        return NULL;
    }

    basic->platform = (Platform){
        .name = "basic",
        .bus = {.read = basic_read, .peek = basic_peek, .write = basic_write, .context = basic},
        .load = basic_load,
        .tick = basic_tick,
        .destroy = basic_destroy,
    };
    return &basic->platform;
}
