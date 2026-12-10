Examples
========

Programs for the basic platform. Run one with: just run examples/reel.bin

  reel         all the effects below in a row, about a minute and a half
  mandelbrot   a zoom into the Mandelbrot set
  plasma       colours on sine waves
  solid        a spinning, shaded icosahedron
  stars        a starfield with a wavy text scroller
  life         Conway's Game of Life, kept symmetric
  fire         the number 6502 on fire
  pi           1000 digits, printed as they are found
  hello        the smallest one; start reading here

All but hello and pi need a 256-colour UTF-8 terminal of at least 64x26. If you
stop one with Ctrl-C, `tput cnorm; tput sgr0` brings the cursor and colours back.

The sources are in src/. `just examples` reassembles them with ca65 and ld65
(apt or brew install cc65). The .bin files are in git, so running them needs no
assembler. src/show.s draws the screen and runs the effects; every effect is a
module with an init and a frame routine. src/tables.py writes src/tables.s.

The machine: RAM from $0000 to $7FFF, the program at the end of memory, up to
$FFFF, and three ports.

  $FF00  write  print a byte
  $FF01  write  stop, with the byte as the exit code
  $FF02  read   a counter that goes up 60 times a second
