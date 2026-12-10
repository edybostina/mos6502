; The number 6502 on fire.
;
; Every cell has a heat, 0 (cold) to 15 (white hot). Every frame, each cell
; becomes the average of two cells in the row below, the one straight down and a
; random neighbour of it, and sometimes cools by 1. The digits are then put back
; at 15, until they run out of fuel, and everything else follows.

        .include "demo.inc"
        .import random
        .importzp t, seed
        .export fire

HEAT    = WORK + $10            ; 48 rows of 64, then a row that stays 0; the $10
                                ; leaves room to step left without changing page
DIGITS  = HEAT + 32 * 64        ; row 32, where the digits start
FUEL    = 250                   ; frames the digits burn for

        .zeropage
above:  .res 2
below:  .res 2
count:  .res 1
bits:   .res 1
tmp:    .res 1

        .rodata
fire:   .word fire_init, fire_frame, 310
        .byte 2
        PLAY fire

        .code
fire_init:
        lda #0
        tax
@loop:
        .repeat 13, I
        sta WORK + I * 256,x
        .endrepeat
        inx
        bne @loop
        rts

fire_frame:
; let the heat rise
        lda #<HEAT
        sta above
        lda #>HEAT
        sta above+1
        sta below+1             ; one row down is still in the same page
        lda #12                 ; 12 pages of 256 cells
        sta count
        ldy #0
@cell:
        ldx #2                  ; two steps: one leaves neighbours too alike
@random:
        lsr seed+1
        ror seed
        bcc @no_carry
        lda seed+1
        eor #$B4
        sta seed+1
@no_carry:
        dex
        bne @random
        tya
        and #63
        beq @store              ; column 0 stays cold, so no heat wraps around
        lda #<(HEAT + 64)
        sta below
        lda (below),y           ; the cell straight down
        sta tmp
        lda seed
        and #3
        tax
        lda drift,x
        sta below
        lda (below),y           ; its neighbour
        clc
        adc tmp
        lsr a
        cmp #14
        bcc @warm
        lda #13                 ; keep the flames cooler than the digits
@warm:
        tax
        beq @store              ; already cold
        lda seed
        and #$30
        bne @keep
        dex                     ; cool by 1, one time in four
@keep:
        txa
@store:
        sta (above),y
        iny
        bne @cell
        inc below+1
        inc above+1
        dec count
        bne @cell

; light the digits again
        lda t+1
        bne @draw
        lda t
        cmp #FUEL
        bcs @draw
        lda #<DIGITS
        sta above
        lda #>DIGITS
        sta above+1
        lda #0
        sta count               ; row, 0-13; each bitmap row is used twice
@digit_row:
        lda count
        and #$0E
        asl a
        asl a
        tax                     ; X = row / 2 * 8
        ldy #0
@byte:
        lda digits,x
        sta bits
@bit:
        asl bits
        bcc @unlit
        lda #15
        sta (above),y
@unlit:
        iny
        tya
        and #7
        bne @bit
        inx
        cpy #64
        bne @byte
        lda above
        clc
        adc #64
        sta above
        bcc @same_page
        inc above+1
@same_page:
        inc count
        lda count
        cmp #14
        bne @digit_row

; heat to colours
@draw:
        ldy #0
@pixel:
        .repeat 12, I
        ldx HEAT + I * 256,y
        lda heat_colours,x
        sta FB + I * 256,y
        .endrepeat
        iny
        bne @pixel
        rts

        .rodata
drift:  .byte <(HEAT + 63), <(HEAT + 64), <(HEAT + 64), <(HEAT + 65)

heat_colours:
        .byte  16, 233,  52,  52,  88,  88, 124, 124
        .byte 160, 160, 196, 202, 208, 214, 220, 231

digits: .byte %00000000, %11111100, %00001111, %11111100, %00001111, %11000000, %00111111, %00000000
        .byte %00000011, %00000000, %00001100, %00000000, %00110000, %00110000, %11000000, %11000000
        .byte %00000011, %00000000, %00001111, %11110000, %00110000, %00110000, %00000000, %11000000
        .byte %00000011, %11111100, %00000000, %00001100, %00110000, %00110000, %00001111, %00000000
        .byte %00000011, %00000011, %00000000, %00001100, %00110000, %00110000, %00110000, %00000000
        .byte %00000011, %00000011, %00001100, %00001100, %00110000, %00110000, %11000000, %00000000
        .byte %00000000, %11111100, %00000011, %11110000, %00001111, %11000000, %11111111, %11000000
