#include "mos6502.h"
#include "platform.h"
#include "trace.h"
#include "nes/cartridge.h"
#include "nes/nes.h"
#include "platform_basic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EXIT_USAGE  2 // bad arguments, or a file that cannot be loaded
#define EXIT_JAMMED 3 // the program ran into an opcode that stops the CPU

static void print_usage(FILE *out)
{
    fprintf(out, "usage: mos6502 [--platform basic|nes] [--trace] <file>\n"
                 "       mos6502 --info <file.nes>\n"
                 "\n"
                 "Without --platform, a file with an iNES header runs on the NES and\n"
                 "anything else on the basic platform. The NES has no picture, sound or\n"
                 "controllers yet, so its programs run in the dark until Ctrl-C.\n"
                 "\n"
                 "--trace prints every instruction to stderr before it runs, in the\n"
                 "format of nestest.log.\n"
                 "\n"
                 "--info prints what is in a NES cartridge file, without running it.\n");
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
    return cartridge_is_ines(data, size) ? "nes" : "basic";
}

static int print_info(const char *path, const byte *data, size_t size)
{
    Cartridge cartridge;
    const char *error = cartridge_load(&cartridge, data, size);
    if (error) {
        fprintf(stderr, "%s: %s\n", path, error);
        return EXIT_USAGE;
    }

    cartridge_print_info(&cartridge, stdout);
    cartridge_free(&cartridge);
    return 0;
}

static int run(Platform *platform, const byte *data, size_t size, int trace)
{
    MOS6502 cpu;

    if (!platform->load(platform, data, size)) {
        return EXIT_USAGE;
    }

    cpu_connect_bus(&cpu, &platform->bus);
    cpu.no_decimal = platform->no_decimal;
    cpu_reset(&cpu);

    while (!platform->stopped && !cpu.jammed) {
        if (trace) {
            trace_line(&cpu, stderr);
        }
        cpu_step(&cpu);
    }

    if (cpu.jammed) {
        fprintf(stderr, "the CPU jammed: opcode $%02X at $%04X\n", cpu.opcode, (word)(cpu.pc - 1));
        return EXIT_JAMMED;
    }
    return platform->exit_code;
}

int main(int argc, char **argv)
{
    const char *platform_name = NULL;
    const char *path = NULL;
    int trace = 0;
    int info = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            print_usage(stdout);
            return 0;
        } else if (strcmp(argv[i], "--platform") == 0 && i + 1 < argc) {
            platform_name = argv[++i];
        } else if (strcmp(argv[i], "--trace") == 0) {
            trace = 1;
        } else if (strcmp(argv[i], "--info") == 0) {
            info = 1;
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

    if (info) {
        int info_code = print_info(path, data, size);
        free(data);
        return info_code;
    }

    if (!platform_name) {
        platform_name = detect_platform(data, size);
    }

    int exit_code = EXIT_USAGE;
    Platform *(*create)(void) = NULL;

    if (strcmp(platform_name, "basic") == 0) {
        create = platform_basic_create;
    } else if (strcmp(platform_name, "nes") == 0) {
        create = platform_nes_create;
    }

    Platform *platform = create ? create() : NULL;
    if (platform) {
        exit_code = run(platform, data, size, trace);
        platform->destroy(platform);
    } else if (create) {
        fprintf(stderr, "out of memory\n");
    } else {
        fprintf(stderr, "unknown platform: %s\n", platform_name);
    }

    free(data);
    return exit_code;
}
