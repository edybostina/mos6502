#include "../include/bus.h"
#include "../include/mos6502.h"
#include <stdio.h>

// A fake device with one register that behaves like the NES's PPUSTATUS:
// reading it returns the status and clears it. Peeking must not.

#define STATUS_ADDR 0x2002

static byte device_status;
static int device_reads;

static int device_read_hook(Bus *bus, word addr, byte *data)
{
    (void)bus;

    if (addr == STATUS_ADDR) {
        *data = device_status;
        device_status = 0x00;
        device_reads++;
        return 1;
    }

    return 0;
}

static int device_peek_hook(const Bus *bus, word addr, byte *data)
{
    (void)bus;

    if (addr == STATUS_ADDR) {
        *data = device_status;
        return 1;
    }

    return 0;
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

static void test_peek_has_no_side_effects(void)
{
    Platform device = {.read_hook = device_read_hook, .peek_hook = device_peek_hook};
    Bus bus;
    bus_init(&bus, &device);
    device_status = 0x80;
    device_reads = 0;

    check("first peek sees the status", bus_peek(&bus, STATUS_ADDR), 0x80);
    check("second peek still sees it", bus_peek(&bus, STATUS_ADDR), 0x80);
    check("peeking never calls read_hook", device_reads, 0);
    check("a real read sees the status", bus_read(&bus, STATUS_ADDR), 0x80);
    check("a peek sees that the read cleared it", bus_peek(&bus, STATUS_ADDR), 0x00);

    bus_destroy(&bus);
}

static void test_unclaimed_address_peeks_ram(void)
{
    Platform device = {.read_hook = device_read_hook, .peek_hook = device_peek_hook};
    Bus bus;
    bus_init(&bus, &device);

    bus_write(&bus, 0x1234, 0x42);
    check("peek falls through to RAM", bus_peek(&bus, 0x1234), 0x42);

    bus_destroy(&bus);
}

static void test_no_peek_hook(void)
{
    Platform device = {.read_hook = device_read_hook};
    Bus bus;
    bus_init(&bus, &device);
    device_status = 0x80;
    device_reads = 0;

    check("without a peek_hook, peek reads RAM", bus_peek(&bus, STATUS_ADDR), 0x00);
    check("without a peek_hook, read_hook is not called", device_reads, 0);

    bus_destroy(&bus);
}

static void test_no_platform(void)
{
    Bus bus;
    bus_init(&bus, NULL);

    bus_write(&bus, 0x1234, 0x42);
    check("peek without a platform", bus_peek(&bus, 0x1234), 0x42);

    bus_destroy(&bus);
}

int main(void)
{
    test_peek_has_no_side_effects();
    test_unclaimed_address_peeks_ram();
    test_no_peek_hook();
    test_no_platform();

    if (failures != 0) {
        printf("FAIL  bus peek: %d of %d checks failed\n", failures, total_checks);
        return 1;
    }

    printf("PASS  bus peek: all %d checks passed\n", total_checks);
    return 0;
}
