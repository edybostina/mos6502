#!/usr/bin/env python3
"""Writes tables.s: the sines, palettes and font the demos look things up in."""

import colorsys
import math
from pathlib import Path

out = ["; Written by tables.py; change that, not this", ""]


def table(name, values, segment="RODATA"):
    values = [value & 0xFF for value in values]
    out.extend([f'        .segment "{segment}"', f"        .export {name}", f"{name}:"])
    for i in range(0, len(values), 16):
        out.append("        .byte " + ", ".join(f"{value:3}" for value in values[i : i + 16]))
    out.append("")


def xterm(r, g, b):
    """The nearest colour in xterm's 6x6x6 cube, for r, g and b from 0 to 1"""
    levels = [0, 95, 135, 175, 215, 255]
    r, g, b = (min(range(6), key=lambda i: abs(levels[i] - 255 * c)) for c in (r, g, b))
    return 16 + 36 * r + 6 * g + b


# A colour's number as three digits
table("decimal1", [ord("0") + i // 100 for i in range(256)])
table("decimal2", [ord("0") + i // 10 % 10 for i in range(256)])
table("decimal3", [ord("0") + i % 10 for i in range(256)])

turn = [2 * math.pi * i / 256 for i in range(256)]
table("sine", [round(127 * math.sin(a)) for a in turn], "TABLES")
table("wave", [round(17 + 8 * math.sin(a)) for a in turn], "TABLES")
table("rainbow", [xterm(*colorsys.hsv_to_rgb(i / 256, 0.85, 1)) for i in range(256)], "TABLES")

# 128 * 32 / z, for the stars
table("nearness", [min(255, 4096 // max(z, 1)) for z in range(128)])

# Mandelbrot: 512 * 2^(-i / 24), and a colour for every escape time
zoom = [round(512 * 2 ** (-i / 24)) for i in range(24)]
table("zoom_lo", zoom)
table("zoom_hi", [z >> 8 for z in zoom])
escape = [
    xterm(*colorsys.hsv_to_rgb((0.62 + i * 0.022) % 1, 0.85, min(1, 0.2 + i * 0.07)))
    for i in range(96)
]
table("escape_colours", escape + [16])

# The icosahedron: corners 100 from the centre, then the faces' normals, 120 long
PHI = (1 + math.sqrt(5)) / 2
corners = [p for a in (-1, 1) for b in (-PHI, PHI) for p in ((0, a, b), (a, b, 0), (b, 0, a))]


def length(v):
    return math.sqrt(sum(c * c for c in v))


def near(i, j):
    return i != j and length([a - b for a, b in zip(corners[i], corners[j])]) < 2.1


faces = [
    (i, j, k)
    for i in range(12)
    for j in range(i)
    for k in range(j)
    if near(i, j) and near(j, k) and near(i, k)
]
middles = [[sum(corners[i][axis] for i in face) for axis in range(3)] for face in faces]
points = [[100 * c / length(p) for c in p] for p in corners]
points += [[120 * c / length(p) for c in p] for p in middles]
for axis, name in enumerate(("solid_x", "solid_y", "solid_z")):
    table(name, [round(p[axis]) for p in points])
table("solid_faces", [corner for face in faces for corner in face])
# 128 * the size of a unit on the screen at depth z, seen from 350 away
table("perspective", [round(128 * 0.2 * 350 / (350 - (i * 4 - 126))) for i in range(64)])


def shade(hue, i):
    light = i / 14
    return xterm(*colorsys.hsv_to_rgb(hue, 1 - max(0, light - 0.55) * 1.6, min(1, 0.3 + light)))


table("shades", [shade(hue, min(i, 14)) for hue in (0.53, 0.83) for i in range(16)])

# 5x7 letters, from space to Z. A byte is a column, its lowest bit at the top.
GLYPHS = """
    0000000000 00005F0000 0007000700 147F147F14 242A7F2A12 2313086462 3649552250 0005030000
    001C224100 0041221C00 14083E0814 08083E0808 0050300000 0808080808 0060600000 2010080402
    3E5149453E 00427F4000 4261514946 2141454B31 1814127F10 2745454539 3C4A494930 0171090503
    3649494936 064949291E 0036360000 0056360000 0814224100 1414141414 0041221408 0201510906
    324979413E 7E1111117E 7F49494936 3E41414122 7F4141221C 7F49494941 7F09090901 3E4149497A
    7F0808087F 00417F4100 2040413F01 7F08142241 7F40404040 7F020C027F 7F0408107F 3E4141413E
    7F09090906 3E4151215E 7F09192946 4649494931 01017F0101 3F4040403F 1F2040201F 3F4038403F
    6314081463 0708700807 6151494543
""".split()
table("font", [byte for glyph in GLYPHS for byte in bytes.fromhex(glyph)])
out.extend(["        .export glyph_lo, glyph_hi", "glyph_lo:"])
out.extend([f"        .repeat {len(GLYPHS)}, I", "        .byte <(font + I * 5)", "        .endrepeat"])
out.append("glyph_hi:")
out.extend([f"        .repeat {len(GLYPHS)}, I", "        .byte >(font + I * 5)", "        .endrepeat"])

(Path(__file__).parent / "tables.s").write_text("\n".join(out) + "\n")
