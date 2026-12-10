#ifndef __PLATFORM_H
#define __PLATFORM_H

#include "bus.h"
#include <stddef.h>

typedef struct Platform Platform;

// A machine to put the CPU in. Every platform has a create function that returns
// one with its bus connected; destroy frees all of it. A platform keeps its state
// in a struct that starts with its Platform, so a pointer to one is a pointer to
// the other.
struct Platform {
    const char *name;
    Bus bus;

    // put a program file into the machine; returns 0 and prints why if it cannot
    int (*load)(Platform *platform, const byte *data, size_t size);
    // let the rest of the machine catch up with the CPU
    void (*tick)(Platform *platform, int cycles);
    void (*destroy)(Platform *platform);

    int stopped; // set by the platform when the machine should stop running
    int exit_code;
};

#endif // __PLATFORM_H
