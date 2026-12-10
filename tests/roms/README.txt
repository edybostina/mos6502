Test ROMs
=========

6502_functional_test.bin and 6502_functional_test.a65 are Klaus Dormann's
6502 functional test (version 05-jan-2020), copied unchanged from
github.com/Klaus2m5/6502_65C02_functional_tests at commit 7954e2d. They are
GPL-3.0 (license.txt) and are test data, not part of the emulator.

The .bin is the stock build of the .a65: load it at $0000, start at $0400.
Every failing check is a jump to itself; the success trap is at $3469. To
see which check sits at a trap address, look it up in
bin_files/6502_functional_test.lst upstream.

  sha256  fa12bfc761e6f9057e4cc01a665a7b800ff01ae91f598af1e39a1201d01953fd
          6502_functional_test.bin

nestest.nes, nestest.log and nestest.txt are Kevin Horton's NES CPU test
(version 1.00, 2004), copied unchanged from
github.com/christopherpow/nes-test-roms, directory other, at commit 95d8f62.
They come without a license; the author published them for testing emulators.

Started at $C000 instead of the reset vector, the ROM runs every test without
needing a screen. The log is the trace of a correct emulator doing that. The
ROM leaves its results at $02 (official opcodes) and $03 (unofficial ones): 0
for a pass, or an error code that nestest.txt explains.

  sha256  f67d55fd6b3cf0bad1cc85f1df0d739c65b53e79cecb7fea8f77ec0eadab0004
          nestest.nes
          442c4dd5539c7e88b3fd73c7b732a7eadbd22b47c2cd9e58397ef147f64f6f8f
          nestest.log

blargg/ holds test ROMs by Shay Green (blargg), copied unchanged from the same
repository and commit: rom_singles of instr_test-v5 and instr_misc (the two that
need neither PPU nor APU), and cpu_reset. They come without a license too. They
report through $6000; tests/blargg.c has the details. Their readmes and sources
are in the repository.
