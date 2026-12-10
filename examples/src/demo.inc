; What the demo modules share. show.s runs the effects and owns the screen.

OUT     = $FF00                 ; write: print a byte
EXIT    = $FF01                 ; write: stop, with this exit code
FRAME   = $FF02                 ; read: a counter that goes up 60 times a second

FB      = $0400                 ; the screen, 48 rows of 64 xterm colour numbers
WORK    = $1000                 ; $1000-$7FFF belongs to the effect that is running
BLACK   = 16

; An effect is described by .word init, frame, length and .byte ticks: init runs
; once, then frame runs `length` times and fills FB, once every `ticks` / 60 s.
; PLAY makes a module a program of its own; in the reel, reel.s has the playlist.
.macro PLAY effect
    .ifndef REEL
        .export playlist
        .rodata
playlist:
        .word effect, 0
    .endif
.endmacro
