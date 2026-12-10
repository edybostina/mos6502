#include "../include/bus.h"
#include "flat_memory.h"
#include <stdio.h>

// A device with one register that behaves like the NES's PPUSTATUS: reading it
// returns the status and clears it. Peeking must not.

#define STATUS_ADDR 0x2002

static byte device_status;
static int device_reads;

static byte device_read(void *context, word addr)
{
    if (addr == STATUS_ADDR) {
        byte status = device_status;
        device_status = 0x00;
        device_reads++;
        return status;
    }

    return flat_read(context, addr);
}

static byte device_peek(const void *context, word addr)
{
    return addr == STATUS_ADDR ? device_status : flat_peek(context, addr);
}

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
    static FlatMemory memory;
    flat_init(&memory);
    memory.bus.read = device_read;
    memory.bus.peek = device_peek;
    device_status = 0x80;

    check("first peek sees the status", bus_peek(&memory.bus, STATUS_ADDR), 0x80);
    check("second peek still sees it", bus_peek(&memory.bus, STATUS_ADDR), 0x80);
    check("peeking does no real read", device_reads, 0);
    check("a real read sees the status", bus_read(&memory.bus, STATUS_ADDR), 0x80);
    check("a peek sees that the read cleared it", bus_peek(&memory.bus, STATUS_ADDR), 0x00);

    bus_write(&memory.bus, 0x1234, 0x42);
    check("peek sees RAM", bus_peek(&memory.bus, 0x1234), 0x42);

    if (failures != 0) {
        printf("FAIL  bus peek: %d of %d checks failed\n", failures, total_checks);
        return 1;
    }

    printf("PASS  bus peek: all %d checks passed\n", total_checks);
    return 0;
}
