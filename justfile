# MOS6502 Emulator Build System

# Compiler and flags (clang if installed, else the system cc; override with CC=...)
CC := env_var_or_default("CC", `command -v clang >/dev/null 2>&1 && echo clang || echo cc`)
CFLAGS := "-Wall -Wextra -Werror -std=c11 -Iinclude -Iplatforms"
DEBUG_FLAGS := "-g -O0 -DDEBUG"
RELEASE_FLAGS := "-O3"

# Debugger (lldb if installed, else gdb), with the flag that passes arguments on
DEBUGGER := `command -v lldb >/dev/null 2>&1 && echo "lldb --" || echo "gdb --args"`

# Directories
SRC_DIR := "src"
PLATFORM_DIR := "platforms"
BUILD_DIR := "build"
BIN_DIR := "bin"
TEST_DIR := "tests"
TEST_ROM_DIR := TEST_DIR + "/roms"

# Source files
CORE_SOURCES := SRC_DIR + "/mos6502.c " + SRC_DIR + "/bus.c " + SRC_DIR + "/instructions.c"
SOURCES := SRC_DIR + "/main.c " + CORE_SOURCES + " " + PLATFORM_DIR + "/platform_basic.c"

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

# Run with debug build
run-debug file=EXAMPLE: debug
    @echo "Running debug build..."
    @./{{TARGET}} "{{file}}"

# Run the test suite
test:
    @echo "Running tests..."
    @mkdir -p {{BUILD_DIR}}
    {{CC}} {{CFLAGS}} {{RELEASE_FLAGS}} {{TEST_DIR}}/cpu_cycles.c {{CORE_SOURCES}} -o {{BUILD_DIR}}/cpu_cycles
    @./{{BUILD_DIR}}/cpu_cycles
    {{CC}} {{CFLAGS}} {{RELEASE_FLAGS}} {{TEST_DIR}}/bus_peek.c {{CORE_SOURCES}} -o {{BUILD_DIR}}/bus_peek
    @./{{BUILD_DIR}}/bus_peek
    {{CC}} {{CFLAGS}} {{RELEASE_FLAGS}} {{TEST_DIR}}/klaus.c {{CORE_SOURCES}} -o {{BUILD_DIR}}/klaus
    @./{{BUILD_DIR}}/klaus {{TEST_ROM_DIR}}/6502_functional_test.bin
    {{CC}} {{CFLAGS}} {{RELEASE_FLAGS}} {{SOURCES}} -o {{BUILD_DIR}}/mos6502
    @sh {{TEST_DIR}}/front_door.sh ./{{BUILD_DIR}}/mos6502 {{BUILD_DIR}}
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
