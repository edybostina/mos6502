#!/bin/sh
# Runs the real binary: file loading, platform choice, the output and exit ports.
# usage: front_door.sh <mos6502 binary> <scratch dir>

bin=$1
tmp=$2/front_door
failures=0
checks=0

mkdir -p "$tmp"

# expect <name> <exit code> <text the output must contain> <arguments...>
expect() {
    name=$1 want_code=$2 want_text=$3
    shift 3
    checks=$((checks + 1))
    "$bin" "$@" >"$tmp/out" 2>&1
    code=$?
    if [ "$code" -ne "$want_code" ] || ! grep -qF -- "$want_text" "$tmp/out"; then
        echo "FAIL  $name: exit code $code (expected $want_code), output:"
        cat "$tmp/out"
        failures=$((failures + 1))
    fi
}

# 15 bytes at $FFF1. The reset vector points at a BRK ($FFF9), whose handler
# ($FFF1) prints '*' and exits with its code, 42: LDA #$2A, STA $FF00, STA $FF01
printf '\251\052\215\000\377\215\001\377\000\000\000\371\377\361\377' >"$tmp/brk.bin"
# 19 bytes at $FFED. Waits for the 60 Hz counter at $FF02 to change, then exits
# with code 7: LDA $FF02, CMP $FF02, BEQ back to the CMP, LDA #7, STA $FF01
printf '\255\002\377\315\002\377\360\373\251\007\215\001\377\000\000\355\377\000\000' >"$tmp/frame.bin"
# 7 bytes at $FFF9: a JAM and the vectors
printf '\002\000\000\371\377\000\000' >"$tmp/jam.bin"
printf 'NES\032\001\001\000\000' >"$tmp/game.nes"
{
    printf 'NES\032\001\001\101\000\000\000\000\000\000\000\000\000'
    dd if=/dev/zero bs=8192 count=3 2>/dev/null
} >"$tmp/mmc3.nes"
printf 'abc' >"$tmp/short.bin"
dd if=/dev/zero of="$tmp/long.bin" bs=65537 count=1 2>/dev/null

expect "hello" 0 "Hello World!" examples/hello.bin
expect "hello, platform given" 0 "Hello World!" --platform basic examples/hello.bin
expect "BRK runs, exit code comes back" 42 "*" "$tmp/brk.bin"
checks=$((checks + 1))
"$bin" "$tmp/frame.bin"
code=$?
if [ "$code" -ne 7 ]; then
    echo "FAIL  the frame counter counts: exit code $code (expected 7)"
    failures=$((failures + 1))
fi
expect "a jammed CPU" 3 "the CPU jammed: opcode \$02 at \$FFF9" "$tmp/jam.bin"
expect "iNES header picks the NES" 2 "NES: the iNES header is cut short" "$tmp/game.nes"
expect "a mapper that is not there yet" 2 "NES: mapper 4: this mapper is not supported" "$tmp/mmc3.nes"
expect "--platform beats the header" 2 "NES: not an iNES file" --platform nes examples/hello.bin
expect "unknown platform" 2 "unknown platform: c64" --platform c64 examples/hello.bin
expect "file too short" 2 "got 3" "$tmp/short.bin"
expect "file too long" 2 "got 65537" "$tmp/long.bin"
expect "missing file" 2 "nope.bin" "$tmp/nope.bin"
expect "a directory" 2 "$tmp" "$tmp"
expect "no arguments" 2 "usage:"
expect "--platform without a name" 2 "usage:" --platform
expect "--trace" 0 "FF10  A2 00     LDX #\$00                        A:00 X:00 Y:00 P:24 SP:FD CYC:7" --trace examples/hello.bin
expect "--info prints the mapper" 0 "mapper:    4 (MMC3)" --info "$tmp/mmc3.nes"
expect "--info prints the mirroring" 0 "mirroring: vertical" --info "$tmp/mmc3.nes"
expect "--info on a broken file" 2 "game.nes: the iNES header is cut short" --info "$tmp/game.nes"
expect "--info on something else" 2 "hello.bin: not an iNES file" --info examples/hello.bin
expect "--info without a file" 2 "usage:" --info
expect "--help" 0 "usage:" --help

if [ "$failures" -ne 0 ]; then
    echo "FAIL  front door: $failures of $checks checks failed"
    exit 1
fi

echo "PASS  front door: all $checks checks passed"
