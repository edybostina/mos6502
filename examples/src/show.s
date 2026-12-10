; The demo runner: plays a list of effects, with a dissolve in and out of each.
;
; The picture is 64x48 pixels, two to a character: a half block whose foreground
; is one pixel and whose background is the other. It needs a 256-colour UTF-8
; terminal of at least 64 columns by 26 rows.

        .include "demo.inc"
        .import playlist, decimal1, decimal2, decimal3
        .export fb_lo, fb_hi, random, clear
        .exportzp t, seed

        .zeropage
t:        .res 2                ; number of the frame being made
seed:     .res 2
effect:   .res 7                ; the running effect's description
item:     .res 1                ; offset in the playlist
last:     .res 1                ; FRAME when the last frame was due
dissolve: .res 1                ; 0 = picture fully visible, 16 = all black
top:      .res 2
bot:      .res 2
fg:       .res 1                ; colours the terminal is set to
bg:       .res 1
upper:    .res 1                ; the two pixels being printed
lower:    .res 1
rows:     .res 1
column:   .res 1
steps:    .res 1

        .code
reset:
        cld
        ldx #$FF
        txs
        stx seed
        stx seed+1
        inx
        stx item
        ldx #s_init - strings
        jsr puts

next_effect:
        ldx item
        lda playlist,x
        sta top
        lda playlist+1,x
        sta top+1
        beq finished
        inx
        inx
        stx item
        ldy #6
@copy:
        lda (top),y
        sta effect,y
        dey
        bpl @copy
        iny
        sty t
        sty t+1
        jsr clear
        jsr call_init
        lda FRAME
        sta last

next_frame:
        jsr call_frame
        jsr set_dissolve
        jsr present
        jsr wait
        inc t
        bne @compare
        inc t+1
@compare:
        lda t
        cmp effect+4
        bne next_frame
        lda t+1
        cmp effect+5
        bne next_frame
        jmp next_effect

finished:
        ldx #s_bye - strings
        jsr puts
        lda #0
        sta EXIT

call_init:
        jmp (effect)
call_frame:
        jmp (effect+2)

; Black out the first and last 16 frames bit by bit
set_dissolve:
        lda t+1
        bne @end
        lda #16
        sec
        sbc t
        bcs @set                ; 16 - t, while t <= 16
@end:
        lda effect+4            ; frames left, this one included
        sec
        sbc t
        tax
        lda effect+5
        sbc t+1
        bne @visible
        cpx #17
        bcs @visible
        stx dissolve
        lda #17
        sbc dissolve            ; carry is clear: 16 - left
        clc
        adc #1
        bne @set
@visible:
        lda #0
@set:
        sta dissolve
        rts

; Sleep until the frame's time is up; after a slow frame, do not try to catch up
wait:
        lda FRAME
        sec
        sbc last
        cmp effect+6
        bcc wait
        cmp #12
        bcs @late
        lda last
        clc
        adc effect+6
        sta last
        rts
@late:
        lda FRAME
        sta last
        rts

; Fill FB with black
clear:
        lda #BLACK
        ldx #0
@loop:
        .repeat 12, I
        sta FB + I * 256,x
        .endrepeat
        inx
        bne @loop
        rts

; A = a random byte, from 8 steps of a 16-bit LFSR. Keeps X and Y.
random:
        lda #8
        sta steps
@step:
        lsr seed+1
        ror seed
        bcc @no_carry
        lda seed+1
        eor #$B4
        sta seed+1
@no_carry:
        dec steps
        bne @step
        lda seed
        rts

; Print FB
present:
        ldx #s_home - strings
        jsr puts
        lda #0
        sta rows
@row:
        ldx rows
        lda fb_lo,x
        sta top
        lda fb_hi,x
        sta top+1
        lda fb_lo+1,x
        sta bot
        lda fb_hi+1,x
        sta bot+1
        ldx #s_line - strings   ; start every line from known colours
        jsr puts
        lda #BLACK
        sta fg
        sta bg
        ldy #0
@char:
        lda (top),y
        sta upper
        lda (bot),y
        sta lower
        lda dissolve
        beq @colours
        jsr hide
@colours:
        lda upper
        cmp lower
        beq @solid
        cmp bg
        beq @lower_block
        lda lower
        cmp fg
        beq @lower_block
        jsr set_bg              ; upper half block: foreground on top
        lda upper
        jsr set_fg
        lda #$80
        bne @block
@lower_block:
        lda upper
        jsr set_bg
        lda lower
        jsr set_fg
        lda #$84
@block:
        ldx #$E2                ; U+2580 or U+2584 in UTF-8
        stx OUT
        ldx #$96
        stx OUT
        sta OUT
        jmp @next
@solid:
        jsr set_bg
        lda #' '
        sta OUT
@next:
        iny
        cpy #64
        bne @char
        ldx #s_eol - strings
        jsr puts
        inc rows
        inc rows
        lda rows
        cmp #48
        beq @done
        jmp @row
@done:
        rts

; Blacken the two pixels if the dissolve has reached them
hide:
        tya
        and #3
        sta column
        lda rows
        and #2
        asl a
        asl a
        ora column
        tax                     ; X = row (0 or 2) * 4 + column
        lda bayer,x
        cmp dissolve
        bcs @other
        lda #BLACK
        sta upper
@other:
        lda bayer+4,x
        cmp dissolve
        bcs @done
        lda #BLACK
        sta lower
@done:
        rts

; Set a colour to A, unless it is set already. Keep Y.
set_fg:
        cmp fg
        beq colour_done
        sta fg
        ldx #s_fg - strings
        bne print_colour
set_bg:
        cmp bg
        beq colour_done
        sta bg
        ldx #s_bg - strings
print_colour:
        pha
        jsr puts
        pla
        tax
        lda decimal1,x
        sta OUT
        lda decimal2,x
        sta OUT
        lda decimal3,x
        sta OUT
        lda #'m'
        sta OUT
colour_done:
        rts

; Print the 0-terminated string at strings+X
puts:
        lda strings,x
        beq @done
        sta OUT
        inx
        bne puts
@done:
        rts

        .rodata
fb_lo:
        .repeat 49, I
        .byte <(FB + I * 64)
        .endrepeat
fb_hi:
        .repeat 49, I
        .byte >(FB + I * 64)
        .endrepeat

; The order in which the pixels of every 4x4 square dissolve
bayer:
        .byte  0,  8,  2, 10
        .byte 12,  4, 14,  6
        .byte  3, 11,  1,  9
        .byte 15,  7, 13,  5

strings:
s_init: .byte $1B, "[2J", $1B, "[?25l", 0
s_home: .byte $1B, "[H", 0
s_line: .byte $1B, "[38;5;16;48;5;16m", 0
s_fg:   .byte $1B, "[38;5;", 0
s_bg:   .byte $1B, "[48;5;", 0
s_eol:  .byte $1B, "[0m", 10, 0
s_bye:  .byte $1B, "[?25h", "Not bad for a chip from 1975.", 10, 0

        .segment "VECTORS"
        .word 0, reset, 0
