# MOS6502 Emulator Build System

# Compiler and flags (clang if installed, else the system cc; override with CC=...)
CC := env_var_or_default("CC", `command -v clang >/dev/null 2>&1 && echo clang || echo cc`)
CFLAGS := "-Wall -Wextra -Werror -std=c11 -Iinclude -Iplatforms"
DEBUG_FLAGS := "-g -O0 -DDEBUG"
RELEASE_FLAGS := "-O3"
ASAN_FLAGS := "-g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all"

# Debugger (lldb if installed, else gdb), with the flag that passes arguments on
DEBUGGER := `command -v lldb >/dev/null 2>&1 && echo "lldb --" || echo "gdb --args"`

# Directories
SRC_DIR := "src"
PLATFORM_DIR := "platforms"
BUILD_DIR := "build"
ASAN_DIR := BUILD_DIR + "/asan"
BIN_DIR := "bin"
TEST_DIR := "tests"
TEST_ROM_DIR := TEST_DIR + "/roms"

# Source files
CORE_SOURCES := SRC_DIR + "/mos6502.c " + SRC_DIR + "/instructions.c " + SRC_DIR + "/trace.c"
NES_SOURCES := PLATFORM_DIR + "/nes/cartridge.c " + PLATFORM_DIR + "/nes/mapper.c " + PLATFORM_DIR + "/nes/nrom.c " + PLATFORM_DIR + "/nes/nes.c"
SOURCES := SRC_DIR + "/main.c " + CORE_SOURCES + " " + PLATFORM_DIR + "/platform_basic.c " + NES_SOURCES

# Output binary
TARGET := BIN_DIR + "/mos6502"

# Program that run, run-debug, gdb and valgrind load by default
EXAMPLE := "examples/hello.bin"

# Default recipe - shows available commands
default:
    @just --list

# Build release version
build: clean
    @echo "Building release version..."
    @mkdir -p {{BIN_DIR}}
    {{CC}} {{CFLAGS}} {{RELEASE_FLAGS}} {{SOURCES}} -o {{TARGET}}
    @echo "Build complete: {{TARGET}}"

# Build debug version
debug: clean
    @echo "Building debug version..."
    @mkdir -p {{BIN_DIR}}
    {{CC}} {{CFLAGS}} {{DEBUG_FLAGS}} {{SOURCES}} -o {{TARGET}}
    @echo "Debug build complete: {{TARGET}}"

# Run a program: just run [file]
run file=EXAMPLE: build
    @echo "Running emulator..."
    @./{{TARGET}} "{{file}}"

# Reassemble the examples (requires cc65)
examples:
    @sh examples/src/build.sh {{BUILD_DIR}}/examples

# Run with debug build
run-debug file=EXAMPLE: debug
    @echo "Running debug build..."
    @./{{TARGET}} "{{file}}"

# Run the test suite
test: (_test RELEASE_FLAGS BUILD_DIR)

# Run the test suite under ASan and UBSan
test-asan: (_test ASAN_FLAGS ASAN_DIR)

# Run every per-opcode case, 2.56 million of them (downloads 220MB the first time)
test-opcodes:
    python3 {{TEST_DIR}}/opcodes/fetch.py
    @mkdir -p {{BUILD_DIR}}
    {{CC}} {{CFLAGS}} {{RELEASE_FLAGS}} {{TEST_DIR}}/opcodes.c {{CORE_SOURCES}} -o {{BUILD_DIR}}/opcodes
    @./{{BUILD_DIR}}/opcodes {{TEST_DIR}}/opcodes/full/*.txt

# New tests go here, so that both recipes above run them
_test flags dir:
    @echo "Running tests..."
    @mkdir -p {{dir}}
    {{CC}} {{CFLAGS}} {{flags}} {{TEST_DIR}}/cpu_cycles.c {{CORE_SOURCES}} -o {{dir}}/cpu_cycles
    @./{{dir}}/cpu_cycles
    {{CC}} {{CFLAGS}} {{flags}} {{TEST_DIR}}/bus_peek.c {{CORE_SOURCES}} -o {{dir}}/bus_peek
    @./{{dir}}/bus_peek
    {{CC}} {{CFLAGS}} {{flags}} {{TEST_DIR}}/platform_basic.c {{PLATFORM_DIR}}/platform_basic.c -o {{dir}}/platform_basic
    @./{{dir}}/platform_basic
    {{CC}} {{CFLAGS}} {{flags}} {{TEST_DIR}}/cartridge.c {{NES_SOURCES}} -o {{dir}}/cartridge
    @./{{dir}}/cartridge
    {{CC}} {{CFLAGS}} {{flags}} {{TEST_DIR}}/mapper.c {{NES_SOURCES}} -o {{dir}}/mapper
    @./{{dir}}/mapper
    {{CC}} {{CFLAGS}} {{flags}} {{TEST_DIR}}/nes.c {{CORE_SOURCES}} {{NES_SOURCES}} -o {{dir}}/nes
    @./{{dir}}/nes
    {{CC}} {{CFLAGS}} {{flags}} {{TEST_DIR}}/interrupts.c {{CORE_SOURCES}} -o {{dir}}/interrupts
    @./{{dir}}/interrupts
    {{CC}} {{CFLAGS}} {{flags}} {{TEST_DIR}}/trace.c {{CORE_SOURCES}} -o {{dir}}/trace
    @./{{dir}}/trace
    {{CC}} {{CFLAGS}} {{flags}} {{TEST_DIR}}/opcodes.c {{CORE_SOURCES}} -o {{dir}}/opcodes
    @./{{dir}}/opcodes {{TEST_DIR}}/opcodes/sample.txt
    {{CC}} {{CFLAGS}} {{flags}} {{TEST_DIR}}/klaus.c {{CORE_SOURCES}} -o {{dir}}/klaus
    @./{{dir}}/klaus {{TEST_ROM_DIR}}/6502_functional_test.bin
    {{CC}} {{CFLAGS}} {{flags}} {{TEST_DIR}}/nestest.c {{CORE_SOURCES}} {{NES_SOURCES}} -o {{dir}}/nestest
    @./{{dir}}/nestest {{TEST_ROM_DIR}}/nestest.nes {{TEST_ROM_DIR}}/nestest.log
    {{CC}} {{CFLAGS}} {{flags}} {{TEST_DIR}}/blargg.c {{CORE_SOURCES}} {{NES_SOURCES}} -o {{dir}}/blargg
    @./{{dir}}/blargg {{TEST_ROM_DIR}}/blargg/*/*.nes
    {{CC}} {{CFLAGS}} {{flags}} {{SOURCES}} -o {{dir}}/mos6502
    @sh {{TEST_DIR}}/front_door.sh ./{{dir}}/mos6502 {{dir}}
    @echo "All tests passed"

# Clean build artifacts
clean:
    @echo "Cleaning build artifacts..."
    @rm -rf {{BIN_DIR}} {{BUILD_DIR}} *.dSYM
    @echo "Clean complete"

# Format code (requires clang-format)
format:
    @echo "Formatting code..."
    @find src include platforms tests -name "*.c" -o -name "*.h" | xargs clang-format -i
    @echo "Code formatted"

# Run with debugger (lldb or gdb, whichever is installed)
gdb file=EXAMPLE: debug
    {{DEBUGGER}} {{TARGET}} "{{file}}"

# Check for memory leaks with valgrind (if installed)
valgrind file=EXAMPLE: debug
    valgrind --leak-check=full --show-leak-kinds=all ./{{TARGET}} "{{file}}"

# Display compiler and project info
info:
    @echo "Compiler: {{CC}}"
    @echo "CFLAGS: {{CFLAGS}}"
    @echo "Sources: {{SOURCES}}"
    @echo "Target: {{TARGET}}"
