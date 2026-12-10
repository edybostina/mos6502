; Conway's Game of Life on a 64x48 torus, from a random start that is mirrored
; left-right and top-bottom, which the rules then keep symmetric.
;
; New cells are born white and settle to blue as they age; dead cells leave a
; trail that fades.

        .include "demo.inc"
        .import fb_lo, fb_hi, random
        .importzp seed
        .export life

START   = $264B                 ; a random seed whose pattern stays busy to the end

NOW     = WORK                  ; 48 rows of 64 cells, 0 or 1; the two swap places
NEXT    = WORK + $0C00
AGE     = WORK + $1800          ; what to show: 31-16 alive, 12-1 fading, 0 black
SUMS    = WORK + $2400          ; live cells in 3 rows of each column, plus one
                                ; column on each side for the wrap

        .zeropage
now_hi:  .res 1                 ; distance from FB to each grid, in pages
next_hi: .res 1
up:      .res 2
mid:     .res 2
down:    .res 2
new:     .res 2
age:     .res 2
dst:     .res 2
row:     .res 1
col:     .res 1

        .rodata
life:   .word life_init, life_frame, 260
        .byte 4
        PLAY life

        .code
life_init:
        lda #0
        tax
@clear:
        .repeat 36, I
        sta WORK + I * 256,x
        .endrepeat
        inx
        bne @clear
        lda #>(NOW - FB)
        sta now_hi
        lda #>(NEXT - FB)
        sta next_hi

        lda #<START             ; the same start every time
        sta seed
        lda #>START
        sta seed+1
        lda #23
        sta row
@row:
        ldx row                 ; the row and its mirror image
        lda fb_lo,x
        sta up
        lda fb_hi,x
        clc
        adc now_hi
        sta up+1
        lda #47
        sec
        sbc row
        tax
        lda fb_lo,x
        sta down
        lda fb_hi,x
        clc
        adc now_hi
        sta down+1
        ldy #31
@cell:
        jsr random
        cmp #90                 ; about one in three lives
        bcs @dead
        lda #1
        sta (up),y
        sta (down),y
        sty col
        lda #63
        sec
        sbc col
        tay
        lda #1
        sta (up),y
        sta (down),y
        ldy col
@dead:
        dey
        bpl @cell
        dec row
        bpl @row
        rts

life_frame:
        lda #0
        sta row
@row:
        ldx row
        lda fb_lo,x
        sta mid
        sta new
        sta age
        sta dst
        lda fb_hi,x
        sta dst+1
        clc
        adc now_hi
        sta mid+1
        lda fb_hi,x
        clc
        adc next_hi
        sta new+1
        lda fb_hi,x
        clc
        adc #>(AGE - FB)
        sta age+1
        dex                     ; the row above, or the last one
        bpl @have_up
        ldx #47
@have_up:
        lda fb_lo,x
        sta up
        lda fb_hi,x
        clc
        adc now_hi
        sta up+1
        ldx row                 ; the row below, or the first one
        inx
        cpx #48
        bne @have_down
        ldx #0
@have_down:
        lda fb_lo,x
        sta down
        lda fb_hi,x
        clc
        adc now_hi
        sta down+1

        ldy #63
@sum:
        lda (up),y
        clc
        adc (mid),y
        adc (down),y
        sta SUMS+1,y
        dey
        bpl @sum
        lda SUMS+64
        sta SUMS
        lda SUMS+1
        sta SUMS+65

; Three columns of three hold the cell and its 8 neighbours. If 3 of the 9 live,
; the cell lives; if 4 do, it stays as it is; otherwise it dies.
        ldy #63
@cell:
        lda SUMS,y
        clc
        adc SUMS+1,y
        adc SUMS+2,y
        cmp #3
        beq @lives
        cmp #4
        bne @dies
        lda (mid),y
        beq @dies
@lives:
        lda #1
        sta (new),y
        lda (age),y
        cmp #17
        bcs @older
        cmp #16
        beq @show
        lda #32                 ; just born
        sec
@older:
        sbc #1                  ; carry is set
        bne @show
@dies:
        lda #0
        sta (new),y
        lda (age),y
        beq @show
        cmp #16
        bcc @fade
        lda #13                 ; just died
@fade:
        sec
        sbc #1
@show:
        sta (age),y
        tax
        lda life_colours,x
        sta (dst),y
        dey
        bpl @cell

        inc row
        lda row
        cmp #48
        beq @swap
        jmp @row
@swap:
        ldx now_hi
        lda next_hi
        sta now_hi
        stx next_hi
        rts

        .rodata
life_colours:
        .byte  16,  16,  17,  17,  53,  53,  54,  54,  90,  90,  91, 127, 127,  16,  16,  16
        .byte  27,  27,  33,  33,  39,  39,  45,  45,  51,  51,  87,  87, 123, 159, 195, 231
