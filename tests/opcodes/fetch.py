#!/usr/bin/env python3
"""Downloads the SingleStepTests 6502 suite and converts it for tests/opcodes.c.

usage: fetch.py [--sample]

Writes full/XX.txt, 10,000 cases for every opcode in include/opcodes.h, and
skips the ones already there. --sample also rewrites sample.txt, the few cases
per opcode that `just test` runs. The format is described in README.txt.
"""

import json
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

COMMIT = "2f6980a2d95757486c7bee24355c360e40e2a224"
URL = f"https://raw.githubusercontent.com/SingleStepTests/65x02/{COMMIT}/6502/v1"
SAMPLE_SIZE = 20

# Lines of full/XX.txt that the sample needs because random cases rarely hit them
SAMPLE_EXTRA = {
    "20": [4045],  # JSR on the stack, overwriting its own operand
    "6c": [751],  # JMP ($xxFF) wraps inside the page
    "a1": [340],  # (zp,X) pointer at $FF wraps inside page zero
    "b1": [31],  # (zp),Y pointer at $FF wraps inside page zero
}

HERE = Path(__file__).resolve().parent
FULL = HERE / "full"
OPCODES_H = HERE.parent.parent / "include" / "opcodes.h"


def official_opcodes():
    found = re.findall(r"^#define OP_\w+\s+0x([0-9A-Fa-f]{2})", OPCODES_H.read_text(), re.M)
    return sorted(opcode.lower() for opcode in found)


def registers(state):
    return "{pc:04X} {a:02X} {x:02X} {y:02X} {s:02X} {p:02X}".format(**state)


def cells(ram):
    return " ".join(f"{addr:04X}:{data:02X}" for addr, data in ram)


def convert(opcode, case):
    start, end = case["initial"], case["final"]
    before = dict(start["ram"])
    changed = [(addr, data) for addr, data in end["ram"] if before.get(addr) != data]
    accesses = " ".join(
        f"{'W' if kind == 'write' else 'R'}{addr:04X}:{data:02X}"
        for addr, data, kind in case["cycles"]
    )
    parts = [opcode.upper(), registers(start), cells(start["ram"]), registers(end), cells(changed)]
    return " | ".join(parts + [accesses]) + "\n"


def fetch(opcode):
    target = FULL / f"{opcode}.txt"
    if target.exists():
        return
    curl = ["curl", "-sSfL", "--compressed", "--retry", "3", f"{URL}/{opcode}.json"]
    cases = json.loads(subprocess.run(curl, check=True, stdout=subprocess.PIPE).stdout)
    partial = target.with_suffix(".partial")
    partial.write_text("".join(convert(opcode, case) for case in cases))
    partial.rename(target)  # so that an interrupted run leaves no half file behind
    print(f"fetched {opcode}", flush=True)


def write_sample(opcodes):
    with open(HERE / "sample.txt", "w") as sample:
        for opcode in opcodes:
            lines = (FULL / f"{opcode}.txt").read_text().splitlines(keepends=True)
            sample.writelines(lines[:: len(lines) // SAMPLE_SIZE][:SAMPLE_SIZE])
            sample.writelines(lines[number - 1] for number in SAMPLE_EXTRA.get(opcode, []))


def main():
    if sys.argv[1:] not in ([], ["--sample"]):
        sys.exit(__doc__)
    FULL.mkdir(exist_ok=True)
    opcodes = official_opcodes()
    with ThreadPoolExecutor(8) as pool:
        list(pool.map(fetch, opcodes))
    if "--sample" in sys.argv:
        write_sample(opcodes)


if __name__ == "__main__":
    main()
