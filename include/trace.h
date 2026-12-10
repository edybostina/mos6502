#ifndef __TRACE_H
#define __TRACE_H

#include "mos6502.h"
#include <stddef.h>
#include <stdio.h>

#define DISASM_SIZE 32 // enough for any text disassemble writes

// Writes the instruction at addr as text, in nestest.log's style, and returns
// its length in bytes. The style shows what the operand refers to right now
// (LDA $33,X @ 33 = AA), so it depends on the registers and memory. Only
// peeks: the machine does not change.
int disassemble(const MOS6502 *cpu, word addr, char *text, size_t size);

// Prints one line for what the next cpu_step will do: the instruction at PC, or
// [NMI] or [IRQ]
void trace_line(const MOS6502 *cpu, FILE *out);

#endif // __TRACE_H
