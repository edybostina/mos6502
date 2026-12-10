#include "../include/mos6502.h"
#include "../include/bus.h"
#include "../include/trace.h"
#include "../platforms/platform_basic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EXIT_USAGE 2 // bad arguments, or a file that cannot be loaded

static void print_usage(FILE *out)
{
    fprintf(out, "usage: mos6502 [--platform basic|nes] [--trace] <file>\n"
                 "\n"
                 "Without --platform, a file with an iNES header runs on the NES and\n"
                 "anything else on the basic platform.\n"
                 "\n"
                 "--trace prints every instruction to stderr before it runs, in the\n"
                 "format of nestest.log.\n");
}

// Returns a malloc'd buffer, or NULL after printing why
static byte *read_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    if (!file) {
        perror(path);
        return NULL;
    }

    byte *data = NULL;
    size_t capacity = 0;
    *size = 0;

    do {
        capacity = capacity ? capacity * 2 : MEM_SIZE * 2;
        byte *grown = realloc(data, capacity);
        if (!grown) {
            fprintf(stderr, "%s: out of memory\n", path);
            free(data);
            fclose(file);
            return NULL;
        }
        data = grown;
        *size += fread(data + *size, 1, capacity - *size, file);
    } while (*size == capacity);

    if (ferror(file)) {
        perror(path);
        free(data);
        data = NULL;
    }

    fclose(file);
    return data;
}

static const char *detect_platform(const byte *data, size_t size)
{
    static const byte ines_magic[] = {'N', 'E', 'S', 0x1A};

    if (size >= sizeof(ines_magic) && memcmp(data, ines_magic, sizeof(ines_magic)) == 0) {
        return "nes";
    }
    return "basic";
}

static int run(Platform *platform, const byte *data, size_t size, int trace)
{
    MOS6502 cpu;
    Bus bus;
    int exit_code = EXIT_USAGE;

    bus_init(&bus, platform);

    if (platform->load(&bus, data, size)) {
        cpu_connect_bus(&cpu, &bus);
        cpu_reset(&cpu);

        while (!platform->stopped) {
            if (trace) {
                trace_line(&cpu, stderr);
            }
            int cycles = cpu_step(&cpu);
            bus_tick(&bus, cycles);
        }
        exit_code = platform->exit_code;
    }

    bus_destroy(&bus);
    return exit_code;
}

int main(int argc, char **argv)
{
    const char *platform_name = NULL;
    const char *path = NULL;
    int trace = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            print_usage(stdout);
            return 0;
        } else if (strcmp(argv[i], "--platform") == 0 && i + 1 < argc) {
            platform_name = argv[++i];
        } else if (strcmp(argv[i], "--trace") == 0) {
            trace = 1;
        } else if (argv[i][0] != '-' && !path) {
            path = argv[i];
        } else {
            print_usage(stderr);
            return EXIT_USAGE;
        }
    }

    if (!path) {
        print_usage(stderr);
        return EXIT_USAGE;
    }

    size_t size;
    byte *data = read_file(path, &size);
    if (!data) {
        return EXIT_USAGE;
    }

    if (!platform_name) {
        platform_name = detect_platform(data, size);
    }

    int exit_code = EXIT_USAGE;

    if (strcmp(platform_name, "basic") == 0) {
        Platform *platform = platform_basic_create();
        exit_code = run(platform, data, size, trace);
        platform_basic_free(platform);
    } else if (strcmp(platform_name, "nes") == 0) {
        fprintf(stderr, "%s: the NES platform does not exist yet\n", path);
    } else {
        fprintf(stderr, "unknown platform: %s\n", platform_name);
    }

    free(data);
    return exit_code;
}
