#ifndef __PLATFORM_H
#define __PLATFORM_H

#include <stddef.h>
#include <stdint.h>

typedef uint8_t byte;
typedef uint16_t word;

typedef struct Bus Bus;
typedef struct Platform Platform;

struct Platform {
    const char *name;

    void (*init)(Bus *bus);
    void (*destroy)(Bus *bus);
    // put a program file into the machine; returns 0 and prints why if it cannot
    int (*load)(Bus *bus, const byte *data, size_t size);
    int (*read_hook)(Bus *bus, word addr, byte *data);
    // must claim the same addresses as read_hook, but change no state
    int (*peek_hook)(const Bus *bus, word addr, byte *data);
    int (*write_hook)(Bus *bus, word addr, byte data);
    void (*tick)(Bus *bus, int cycles);

    int stopped; // set by the platform when the machine should stop running
    int exit_code;

    void *platform_data;
};

#endif // __PLATFORM_H
