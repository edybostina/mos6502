#include "../platforms/platform_basic.h"
#include <stdio.h>
#include <string.h>

// The basic platform's memory map, without a CPU

static int failures = 0;
static int total_checks = 0;

static void check(const char *name, int got, int expected)
{
    total_checks++;
    if (got != expected) {
        printf("FAIL  %s: got $%02X, expected $%02X\n", name, got, expected);
        failures++;
    }
}

int main(void)
{
    static byte image[0x8001]; // a full ROM and the last byte of RAM
    memset(image, 0xEA, sizeof(image));
    image[0] = 0x11;

    Platform *machine = platform_basic_create();
    Platform *other = platform_basic_create();
    if (!machine || !other) {
        fprintf(stderr, "out of memory\n");
        return 2;
    }
    Bus *bus = &machine->bus;

    check("the program loads", machine->load(machine, image, sizeof(image)), 1);
    check("it ends at $FFFF", bus_read(bus, 0xFFFF), 0xEA);
    check("and starts where its size says", bus_read(bus, 0x7FFF), 0x11);
    check("RAM below it is clear", bus_read(bus, 0x7FFE), 0x00);

    bus_write(bus, 0x0000, 0x22);
    bus_write(bus, 0x7FFF, 0x33);
    bus_write(bus, 0x8000, 0x44);
    bus_write(bus, 0xFFFF, 0x55);
    check("the first byte of RAM can be written", bus_read(bus, 0x0000), 0x22);
    check("so can the last", bus_read(bus, 0x7FFF), 0x33);
    check("the first byte of ROM cannot", bus_read(bus, 0x8000), 0xEA);
    check("nor can the last", bus_read(bus, 0xFFFF), 0xEA);
    check("peek sees RAM", bus_peek(bus, 0x7FFF), 0x33);
    check("peek sees ROM", bus_peek(bus, 0x8000), 0xEA);

    check("the machine runs", machine->stopped, 0);
    bus_write(bus, 0xFF01, 0x2A);
    check("until a write to the exit port", machine->stopped, 1);
    check("which sets the exit code", machine->exit_code, 0x2A);

    check("a second machine has its own memory", bus_read(&other->bus, 0x0000), 0x00);
    check("and still runs", other->stopped, 0);

    machine->destroy(machine);
    bus_write(&other->bus, 0x0000, 0x66);
    check("and outlives the first", bus_read(&other->bus, 0x0000), 0x66);
    other->destroy(other);

    if (failures != 0) {
        printf("FAIL  basic platform: %d of %d checks failed\n", failures, total_checks);
        return 1;
    }

    printf("PASS  basic platform: all %d checks passed\n", total_checks);
    return 0;
}
