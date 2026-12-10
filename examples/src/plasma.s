; Plasma: every pixel adds up a few sine waves, one that depends on its column,
; one on its row and one on its diagonal, and the sum picks a colour. The waves
; drift at different speeds, so the pattern never quite repeats.

        .include "demo.inc"
        .import sine, rainbow, fb_lo, fb_hi
        .importzp t
        .export plasma

COLUMN   = WORK                 ; 64 bytes, the wave across
DIAGONAL = WORK + $100          ; 112 bytes, the wave along x + y

        .zeropage
phase1: .res 1
phase2: .res 1
dst:    .res 2
diag:   .res 2
row:    .res 1
level:  .res 1

        .rodata
plasma: .word plasma_init, plasma_frame, 300
        .byte 2
        PLAY plasma

        .code
plasma_init:
        rts

plasma_frame:
; the wave across: sine(4x + 3t) + sine(7x - 2t) / 2
        lda t
        asl a
        sta phase2
        lda #0
        sec
        sbc phase2
        sta phase2
        lda t
        asl a
        adc t
        sta phase1
        ldy #0
@column:
        ldx phase2
        lda sine,x
        cmp #$80                ; halve it, keeping the sign
        ror a
        ldx phase1
        clc
        adc sine,x
        sta COLUMN,y
        lda phase1
        clc
        adc #4
        sta phase1
        lda phase2
        clc
        adc #7
        sta phase2
        iny
        cpy #64
        bne @column

; the wave along the diagonal: sine(5(x + y) - 4t) / 2
        lda t
        asl a
        asl a
        eor #$FF
        sta phase1
        ldy #0
@diagonal:
        ldx phase1
        lda sine,x
        cmp #$80
        ror a
        sta DIAGONAL,y
        txa
        clc
        adc #5
        sta phase1
        iny
        cpy #112
        bne @diagonal

; add them up, with a wave down: sine(6y + 2t), and the palette turning
        lda t
        asl a
        sta phase1
        lda #>DIAGONAL
        sta diag+1
        lda #0
        sta row
@row:
        ldx row
        stx diag
        lda fb_lo,x
        sta dst
        lda fb_hi,x
        sta dst+1
        ldx phase1
        lda sine,x
        clc
        adc t
        sta level
        txa
        clc
        adc #6
        sta phase1
        ldy #63
@pixel:
        lda COLUMN,y
        clc
        adc level
        clc
        adc (diag),y
        tax
        lda rainbow,x
        sta (dst),y
        dey
        bpl @pixel
        inc row
        lda row
        cmp #48
        bne @row
        rts
