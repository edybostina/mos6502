; Multiplication by table: a * b = (a + b)^2 / 4 - (a - b)^2 / 4

        .export multiply, smultiply, squares_lo, squares_hi, diffs_lo, diffs_hi
        .exportzp product

        .zeropage
product: .res 2
sum_lo:  .res 2                 ; pointers into the tables, offset by the multiplier
sum_hi:  .res 2
diff_lo: .res 2
diff_hi: .res 2
sign:    .res 1

        .code
; product = A * X, unsigned. Keeps X.
multiply:
        sta sum_lo
        sta sum_hi
        eor #$FF
        sta diff_lo
        sta diff_hi
        lda #>squares_lo
        sta sum_lo+1
        lda #>squares_hi
        sta sum_hi+1
        lda #>diffs_lo
        sta diff_lo+1
        lda #>diffs_hi
        sta diff_hi+1
        stx product
        ldy product
        lda (sum_lo),y
        sec
        sbc (diff_lo),y
        sta product
        lda (sum_hi),y
        sbc (diff_hi),y
        sta product+1
        rts

; A = A * X / 128, all signed, for -127 to 127. 127 stands for 1.
smultiply:
        sta sign
        cmp #$80
        bcc @a_positive
        eor #$FF
        adc #0                  ; carry is set
@a_positive:
        pha
        txa
        eor sign
        sta sign
        txa
        bpl @x_positive
        eor #$FF
        clc
        adc #1
        tax
@x_positive:
        pla
        jsr multiply
        lda product
        asl a
        lda product+1
        rol a
        bit sign
        bpl @done
        eor #$FF
        clc
        adc #1
@done:
        rts

        .segment "TABLES"
squares_lo:                     ; n^2 / 4
        .repeat 512, I
        .byte <(I * I / 4)
        .endrepeat
squares_hi:
        .repeat 512, I
        .byte >(I * I / 4)
        .endrepeat
diffs_lo:                       ; (n - 255)^2 / 4
        .repeat 512, I
        .byte <((I - 255) * (I - 255) / 4)
        .endrepeat
diffs_hi:
        .repeat 512, I
        .byte >((I - 255) * (I - 255) / 4)
        .endrepeat
