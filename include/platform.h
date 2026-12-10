#ifndef PLATFORM_H
#define PLATFORM_H

#include "bus.h"
#include <stddef.h>

typedef struct Platform Platform;

// A machine to put the CPU in. Every platform has a create function that returns
// one with its bus connected; destroy frees all of it. A platform keeps its state
// in a struct that starts with its Platform, so a pointer to one is a pointer to
// the other.
struct Platform {
    const char *name;
    Bus bus;        // works once a program is loaded
    int is_2a03; // the machine's CPU is a 2A03 (see mos6502.h)

    // put a program file into the machine; returns 0 and prints why if it cannot
    int (*load)(Platform *platform, const byte *data, size_t size);
    void (*destroy)(Platform *platform);

    int stopped; // set by the platform when the machine should stop running
    int exit_code;
};

#endif // PLATFORM_H
