Per-opcode tests
================

Cases from the SingleStepTests 6502 suite (github.com/SingleStepTests/65x02,
directory 6502/v1, commit 2f6980a), converted to text by fetch.py. The data is
under the MIT license (license.txt). tests/opcodes.c runs them.

  sample.txt   20 cases for each official opcode, plus a few rare corner
               cases; `just test` runs these
  full/        all 10,000 per opcode, not in git; `just test-opcodes` downloads
               about 130MB once, converts it to about 190MB, and runs it

One case per line, everything in hex:

  opcode | PC A X Y SP P | memory | PC A X Y SP P | changes | bus accesses

The first registers and memory are the state before the instruction, the second
registers and the changes the state after it. Memory is addr:data; changes lists
only the bytes that differ from before. There is one bus access per cycle,
Raddr:data for a read and Waddr:data for a write. The runner only counts them
until the per-cycle CPU (docs/order.txt, Phase 3 item 7) can match them.
