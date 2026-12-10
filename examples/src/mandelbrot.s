; A zoom into the Mandelbrot set, magnified 512 times.
;
; Pixels are computed in 24-bit fixed point: 8 bits before the point, 16 after.
; Doing that for every pixel of every frame would be too slow, so the zoom runs
; on key pictures. Each is 128x96, twice the size of the screen, and covers half
; the width of the one before it. While the screen zooms from the whole of one
; key picture to its middle half, the next one is computed, a bit every frame,
; and takes over when it is needed.

        .include "demo.inc"
        .import fb_lo, fb_hi, squares_lo, squares_hi, diffs_lo, diffs_hi
        .import zoom_lo, zoom_hi, escape_colours
        .export mandelbrot

STEPS   = 24                    ; frames from one key picture to the next
LEVELS  = 9
LIMIT   = 96                    ; iterations before a point counts as inside

CENTRE_R = -6626                ; -0.10110 + 0.95629i, where three spirals meet
CENTRE_I = 62671

KEY_A   = WORK                  ; the key pictures, $3000 bytes each
KEY_B   = WORK + $3000
COLUMNS = WORK + $6000          ; the key picture's column for each screen column
LINE    = WORK + $6040

        .zeropage
zr:     .res 3                  ; z, c and the squares of z's parts
zi:     .res 3
cr:     .res 3
ci:     .res 3
r2:     .res 3
i2:     .res 3
both2:  .res 3                  ; (zr + zi)^2
sum2:   .res 3                  ; zr^2 + zi^2
m:      .res 3                  ; the number being squared, made positive
t0:     .res 1
t1:     .res 1
sum_lo: .res 2                  ; see math.s
sum_hi: .res 2
dif_lo: .res 2
dif_hi: .res 2
iter:   .res 1
left:   .res 3                  ; c at the start of a row
step:   .res 2                  ; distance between two pixels
half_w: .res 3                  ; distance from the centre to the left and top
half_h: .res 3
put:    .res 2                  ; where the next pixel goes
column: .res 1
todo:   .res 2
now_hi: .res 1                  ; page of the picture on screen
new_hi: .res 1                  ; and of the one being computed
phase:  .res 1                  ; frames since the picture changed
scale:  .res 2                  ; key pixels per screen pixel, 8.8
pos:    .res 2
src:    .res 2
dst:    .res 2
row:    .res 1

        .rodata
mandelbrot:
        .word mandelbrot_init, mandelbrot_frame, STEPS * LEVELS
        .byte 4
        PLAY mandelbrot

; m = |from|
.macro MAGNITUDE from
        .local negative, done
        lda from+2
        bmi negative
        sta m+2
        lda from+1
        sta m+1
        lda from
        sta m
        jmp done
negative:
        lda #0
        sec
        sbc from
        sta m
        lda #0
        sbc from+1
        sta m+1
        lda #0
        sbc from+2
        sta m+2
done:
.endmacro

; Point the tables at multiplier A
.macro MULTIPLIER
        sta sum_lo
        sta sum_hi
        eor #$FF
        sta dif_lo
        sta dif_hi
.endmacro

; A:t0 = multiplier * Y
.macro MULTIPLY
        sec
        lda (sum_lo),y
        sbc (dif_lo),y
        sta t0
        lda (sum_hi),y
        sbc (dif_hi),y
.endmacro

; to = m * m. With m = a:b:c, that is a^2 * 65536 + 2ab * 256 + b^2 + 2ac +
; 2bc / 256, and c^2 is too small to matter.
.macro SQUARE to
        .local done
        lda m+1
        MULTIPLIER
        ldy m+1                 ; b^2
        MULTIPLY
        sta to+1
        lda t0
        sta to
        ldy m                   ; 2bc / 256
        MULTIPLY
        asl t0
        rol a
        sta t1
        lda #0
        rol a
        tax
        clc
        lda to
        adc t1
        sta to
        txa
        adc to+1
        sta to+1
        lda #0
        adc #0
        sta to+2
        ldy m+2
        beq done
        MULTIPLY                ; 2ab * 256
        asl t0
        rol a
        tax
        clc
        lda to+1
        adc t0
        sta to+1
        txa
        adc to+2
        clc
        adc small_squares,y     ; a^2 * 65536
        sta to+2
        lda m                   ; 2ac
        MULTIPLIER
        MULTIPLY
        asl t0
        rol a
        tax
        clc
        lda to
        adc t0
        sta to
        txa
        adc to+1
        sta to+1
        bcc done
        inc to+2
done:
.endmacro

        .code
mandelbrot_init:
        lda #>squares_lo
        sta sum_lo+1
        lda #>squares_hi
        sta sum_hi+1
        lda #>diffs_lo
        sta dif_lo+1
        lda #>diffs_hi
        sta dif_hi+1

        lda #<2048              ; the first picture is 4 wide and 3 high
        sta step
        lda #>2048
        sta step+1
        lda #0
        sta half_w
        sta half_w+1
        sta half_h
        sta phase
        lda #$02
        sta half_w+2
        lda #$80
        sta half_h+1
        lda #$01
        sta half_h+2
        lda #>KEY_A
        sta new_hi
        lda #>KEY_B
        sta now_hi
        jsr start_picture
        lda #STEPS
        sta row
@chunk:
        jsr compute
        dec row
        bne @chunk
        ; fall through: show it, and start on the second

; The new picture is complete: show it, and start on one half as wide
next_picture:
        ldx new_hi
        lda now_hi
        sta new_hi
        stx now_hi
        lsr step+1
        ror step
        lsr half_w+2
        ror half_w+1
        ror half_w
        lsr half_h+2
        ror half_h+1
        ror half_h
        ; fall through

start_picture:
        lda #<CENTRE_R
        sec
        sbc half_w
        sta left
        sta cr
        lda #>CENTRE_R
        sbc half_w+1
        sta left+1
        sta cr+1
        lda #^CENTRE_R
        sbc half_w+2
        sta left+2
        sta cr+2
        lda #<CENTRE_I
        sec
        sbc half_h
        sta ci
        lda #>CENTRE_I
        sbc half_h+1
        sta ci+1
        lda #^CENTRE_I
        sbc half_h+2
        sta ci+2
        lda #0
        sta put
        sta column
        lda new_hi
        sta put+1
        rts

mandelbrot_frame:
        jsr compute
        jsr draw
        inc phase
        lda phase
        cmp #STEPS
        bne @done
        lda #0
        sta phase
        jmp next_picture
@done:
        rts

; Compute the next 128 * 96 / STEPS pixels
compute:
        lda #<(128 * 96 / STEPS)
        sta todo
        lda #>(128 * 96 / STEPS)
        sta todo+1
@pixel:
        jsr escape_time
        tax
        lda escape_colours,x
        ldy #0
        sta (put),y
        inc put
        bne @same_page
        inc put+1
@same_page:
        clc                     ; one to the right
        lda cr
        adc step
        sta cr
        lda cr+1
        adc step+1
        sta cr+1
        bcc @no_carry
        inc cr+2
@no_carry:
        inc column
        bpl @same_row
        lda #0                  ; after 128, back to the left and one down
        sta column
        lda left
        sta cr
        lda left+1
        sta cr+1
        lda left+2
        sta cr+2
        clc
        lda ci
        adc step
        sta ci
        lda ci+1
        adc step+1
        sta ci+1
        bcc @same_row
        inc ci+2
@same_row:
        lda todo
        bne @low
        dec todo+1
@low:
        dec todo
        lda todo
        ora todo+1
        bne @pixel
        rts

; A = how many times z = z^2 + c runs, from 0, before |z| reaches 2
escape_time:
        lda #0
        sta iter
        ldx #5
@zero:
        sta zr,x
        dex
        bpl @zero
iterate:
        MAGNITUDE zr
        SQUARE r2
        MAGNITUDE zi
        SQUARE i2
        clc
        lda r2
        adc i2
        sta sum2
        lda r2+1
        adc i2+1
        sta sum2+1
        lda r2+2
        adc i2+2
        sta sum2+2
        cmp #4
        bcc inside
        lda iter
        rts
inside:
        clc                     ; 2 zr zi = (zr + zi)^2 - zr^2 - zi^2
        lda zr
        adc zi
        sta both2
        lda zr+1
        adc zi+1
        sta both2+1
        lda zr+2
        adc zi+2
        sta both2+2
        MAGNITUDE both2
        SQUARE both2
        sec
        lda both2
        sbc sum2
        sta zi
        lda both2+1
        sbc sum2+1
        sta zi+1
        lda both2+2
        sbc sum2+2
        sta zi+2
        clc
        lda zi
        adc ci
        sta zi
        lda zi+1
        adc ci+1
        sta zi+1
        lda zi+2
        adc ci+2
        sta zi+2
        sec
        lda r2
        sbc i2
        sta zr
        lda r2+1
        sbc i2+1
        sta zr+1
        lda r2+2
        sbc i2+2
        sta zr+2
        clc
        lda zr
        adc cr
        sta zr
        lda zr+1
        adc cr+1
        sta zr+1
        lda zr+2
        adc cr+2
        sta zr+2
        inc iter
        lda iter
        cmp #LIMIT
        beq give_up
        jmp iterate
give_up:
        rts

; Show the middle of the picture, at `scale` key pixels to a screen pixel
draw:
        ldx phase
        lda zoom_lo,x
        sta scale
        lda zoom_hi,x
        sta scale+1
        lda scale               ; the first column is 64 - 32 * scale
        sta pos
        lda scale+1
        ldx #5
@times_32:
        asl pos
        rol a
        dex
        bne @times_32
        sta pos+1
        lda #0
        sec
        sbc pos
        sta pos
        lda #64
        sbc pos+1
        sta pos+1
        ldx #0
@column:
        lda pos+1
        sta COLUMNS,x
        clc
        lda pos
        adc scale
        sta pos
        lda pos+1
        adc scale+1
        sta pos+1
        inx
        cpx #64
        bne @column

        lda scale               ; the first row is 48 - 24 * scale
        asl a
        sta pos
        lda scale+1
        rol a
        sta pos+1
        lda pos
        clc
        adc scale
        sta pos
        lda pos+1
        adc scale+1
        ldx #3
@times_8:
        asl pos
        rol a
        dex
        bne @times_8
        sta pos+1
        lda #0
        sec
        sbc pos
        sta pos
        lda #48
        sbc pos+1
        sta pos+1
        lda #0
        sta row
@row:
        lda pos+1               ; src = picture + 128 * row
        lsr a
        clc
        adc now_hi
        sta src+1
        lda pos+1
        and #1
        beq @even
        lda #128
@even:
        sta src
        ldx #63
@fetch:
        ldy COLUMNS,x
        lda (src),y
        sta LINE,x
        dex
        bpl @fetch
        ldx row
        lda fb_lo,x
        sta dst
        lda fb_hi,x
        sta dst+1
        ldy #63
@store:
        lda LINE,y
        sta (dst),y
        dey
        bpl @store
        clc
        lda pos
        adc scale
        sta pos
        lda pos+1
        adc scale+1
        sta pos+1
        inc row
        lda row
        cmp #48
        bne @row
        rts

        .rodata
small_squares:
        .repeat 16, I
        .byte <(I * I)
        .endrepeat
