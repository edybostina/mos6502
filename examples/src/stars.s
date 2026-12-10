; A flight through a starfield, with a message on a wave in front of it.
;
; A star is at (x, y, z), x and y from -128 to 127, z from 127 (far) down to 16.
; Its place on the screen is x * 32 / z, y * 32 / z.

        .include "demo.inc"
        .import fb_lo, fb_hi, random, clear, multiply
        .import nearness, wave, rainbow, font, glyph_lo, glyph_hi
        .importzp t, product
        .export stars

STARS   = 80
STAR_X  = WORK
STAR_Y  = WORK + $100
STAR_Z  = WORK + $200

        .zeropage
star:   .res 1
px:     .res 1
dst:    .res 2
text:   .res 2                  ; the character at the left edge, and its column
column: .res 1
ch:     .res 2                  ; the same for the column being drawn
col:    .res 1
glyph:  .res 2
xpos:   .res 1
ypos:   .res 1
bits:   .res 1
ink:    .res 1

        .rodata
stars:  .word stars_init, stars_frame, (message_end - message) * 6 + 20
        .byte 2
        PLAY stars

        .code
stars_init:
        lda #<message
        sta text
        lda #>message
        sta text+1
        lda #0
        sta column
        ldx #STARS - 1
@star:
        jsr random
        sta STAR_X,x
        jsr random
        sta STAR_Y,x
@depth:
        jsr random
        and #127
        cmp #16
        bcc @depth
        sta STAR_Z,x
        dex
        bpl @star
        rts

stars_frame:
        jsr clear
        lda #STARS - 1
        sta star
@star:
        ldx star
        dec STAR_Z,x
        dec STAR_Z,x
        lda STAR_Z,x
        cmp #16
        bcc @renew
        tay
        lda STAR_X,x
        jsr project
        cmp #32                 ; off the left or right
        bcs @renew
        ldx star
        ldy STAR_X,x
        bmi @left
        adc #32                 ; carry is clear
        bne @have_x
@left:
        eor #$FF
        adc #33                 ; 32 - A
@have_x:
        sta px
        ldy STAR_Z,x
        lda STAR_Y,x
        jsr project
        cmp #24                 ; off the top or bottom
        bcs @renew
        ldx star
        ldy STAR_Y,x
        bmi @up
        adc #24
        bne @have_y
@up:
        eor #$FF
        adc #25
@have_y:
        tay
        lda fb_lo,y
        sta dst
        lda fb_hi,y
        sta dst+1
        lda STAR_Z,x            ; near is bright: 255 - z/8 - z/16, in the greys
        lsr a
        lsr a
        lsr a
        sta bits
        lsr a
        clc
        adc bits
        eor #$FF
        ldy px
        sta (dst),y
        jmp @next
@renew:
        ldx star
        jsr random
        sta STAR_X,x
        jsr random
        sta STAR_Y,x
        lda #127
        sta STAR_Z,x
@next:
        dec star
        bpl @star

; the message, one font column for every two pixels
        lda text
        sta ch
        lda text+1
        sta ch+1
        lda column
        sta col
        jsr load_glyph
        lda #0
        sta xpos
@column:
        ldy col
        lda #0
        cpy #5                  ; the sixth column is the gap between letters
        beq @have_bits
        lda (glyph),y
@have_bits:
        sta bits
        beq @advance
        lda xpos                ; where the wave is here
        asl a
        asl a
        sta ink
        lda t
        asl a
        asl a
        adc ink
        tax
        lda wave,x
        sta ypos
        lda t
        asl a
        adc xpos
        adc xpos
        tax
        lda rainbow,x
        sta ink
@pixel:
        lsr bits
        bcc @no_pixel
        jsr plot
        inc ypos
        jsr plot
        inc ypos
        bne @pixel
@no_pixel:
        beq @advance            ; that was the last bit
        inc ypos
        inc ypos
        bne @pixel
@advance:
        inc col
        lda col
        cmp #6
        bne @same_letter
        lda #0
        sta col
        jsr next_letter
@same_letter:
        inc xpos
        inc xpos
        lda xpos
        cmp #64
        bne @column

; scroll by one font column
        inc column
        lda column
        cmp #6
        bne @done
        lda #0
        sta column
        ldy #0
        lda (text),y
        beq @done               ; stay at the end
        inc text
        bne @done
        inc text+1
@done:
        rts

; A pixel pair at xpos, ypos
plot:
        ldx ypos
        lda fb_lo,x
        sta dst
        lda fb_hi,x
        sta dst+1
        ldy xpos
        lda ink
        sta (dst),y
        iny
        sta (dst),y
        rts

next_letter:
        ldy #0
        lda (ch),y
        beq load_glyph
        inc ch
        bne load_glyph
        inc ch+1
load_glyph:
        ldy #0
        lda (ch),y
        bne @letter
        lda #' '                ; past the end
@letter:
        sec
        sbc #' '
        tax
        lda glyph_lo,x
        sta glyph
        lda glyph_hi,x
        sta glyph+1
        rts

; A = |A| * 32 / Y
project:
        cmp #$80
        bcc @positive
        eor #$FF
        adc #0                  ; carry is set
@positive:
        ldx nearness,y
        jsr multiply
        lda product             ; nearness is 128 * 32 / z
        asl a
        lda product+1
        rol a
        bcc @fits
        lda #255
@fits:
        rts

        .rodata
message:
        .byte "      HELLO FROM A 6502! NO GRAPHICS CHIP, "
        .byte "JUST 56 INSTRUCTIONS AND A LOT OF LOOPS..."
        .byte 0
message_end:
