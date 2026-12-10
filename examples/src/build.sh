#!/bin/sh
# Assembles every example with ca65 and ld65 (cc65) into examples/*.bin.
# usage: build.sh <scratch dir>

set -e
tmp=$(mkdir -p "$1" && cd "$1" && pwd)
cd "$(dirname "$0")"

# program <name> <start address> <ca65 flags> <sources...>
program() {
    name=$1 start=$2 flags=$3
    shift 3
    objects=
    for source in "$@"; do
        # shellcheck disable=SC2086 # flags may be empty
        ca65 $flags -o "$tmp/$name-$source.o" "$source.s"
        objects="$objects $tmp/$name-$source.o"
    done
    # shellcheck disable=SC2086
    ld65 -C basic.cfg -S "$start" -m "$tmp/$name.map" -o "../$name.bin" $objects
    echo "$name.bin: $(($(wc -c <"../$name.bin"))) bytes"
}

shared="show tables math"
effects="mandelbrot plasma solid stars life fire"
for effect in $effects; do
    program "$effect" 0xC800 "" "$effect" $shared
done
program reel 0xC000 "-D REEL" reel $effects $shared
program pi 0xFC00 "" pi
program hello 0xFF00 "" hello
