#ifndef __BUS_H
#define __BUS_H

#include <stdint.h>

typedef uint8_t byte;
typedef uint16_t word;

#define MEM_SIZE 0x10000

// What the CPU is wired to. The bus has no memory of its own: the machine behind
// it fills in all three functions and decides what is at every address, including
// the ones where it has nothing.
typedef struct Bus {
    byte (*read)(void *context, word addr);
    byte (*peek)(const void *context, word addr); // same value, but changes nothing
    void (*write)(void *context, word addr, byte data);
    void *context; // the machine

    // Interrupt lines into the CPU, nonzero while a device asserts them. Devices
    // that share the IRQ line take one bit each, so that one letting go does not
    // release it for the others.
    byte nmi;
    byte irq;
} Bus;

static inline byte bus_read(Bus *bus, word addr)
{
    return bus->read(bus->context, addr);
}

// What a read would return, without the side effects of doing one. For
// anything that looks at the machine from outside: tracer, debugger, tests.
static inline byte bus_peek(const Bus *bus, word addr)
{
    return bus->peek(bus->context, addr);
}

static inline void bus_write(Bus *bus, word addr, byte data)
{
    bus->write(bus->context, addr, data);
}

#endif // __BUS_H
