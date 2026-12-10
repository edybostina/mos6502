; 1000 digits of pi, printed four at a time as they are found.
;
; This is the Rabinowitz-Wagon spigot. It writes pi / 2 as
; 1 + 1/3 (1 + 2/5 (1 + 3/7 (1 + ...))), a number whose every digit has its own
; base, and then multiplies it by 10000 over and over; what comes out on top is
; the next four digits. Multiplying and dividing are done bit by bit.

OUT     = $FF00
EXIT    = $FF01

DIGITS  = 1000
TERMS   = DIGITS / 4 * 14       ; 14 terms are worth 4 digits
TERM    = $1000                 ; a word each

        .zeropage
d:      .res 4                  ; the sum so far, or the dividend, then the quotient
rest:   .res 2                  ; the remainder
product: .res 4
factor: .res 4
by:     .res 2                  ; multiplier or divisor
terms:  .res 2                  ; terms still worth computing
i:      .res 2                  ; the term
base:   .res 2                  ; 2i - 1
ptr:    .res 2
carry:  .res 2                  ; the low four digits, held back one round
number: .res 2
column: .res 1
digit:  .res 1
tmp:    .res 1

        .code
reset:
        cld
        ldx #$FF
        txs
        ldx #0
        jsr puts

        lda #<TERM              ; every term starts at 2000
        sta ptr
        lda #>TERM
        sta ptr+1
        ldx #>(TERMS * 2) + 1
        ldy #0
@fill:
        lda #<2000
        sta (ptr),y
        iny
        lda #>2000
        sta (ptr),y
        iny
        bne @fill
        inc ptr+1
        dex
        bne @fill
        lda #0
        sta TERM + TERMS * 2    ; but the last is 0
        sta TERM + TERMS * 2 + 1
        sta carry
        sta carry+1
        sta column
        lda #<TERMS
        sta terms
        lda #>TERMS
        sta terms+1

next_four:
        lda #0
        sta d
        sta d+1
        sta d+2
        sta d+3
        lda terms
        sta i
        asl a
        sta ptr
        sta base
        lda terms+1
        sta i+1
        rol a
        sta base+1
        clc
        adc #>TERM              ; TERM starts on a page
        sta ptr+1
        lda base                ; base = 2i - 1
        bne @no_borrow
        dec base+1
@no_borrow:
        dec base

next_term:
        ldy #0                  ; d += term * 10000
        lda (ptr),y
        sta factor
        iny
        lda (ptr),y
        sta factor+1
        lda #0
        sta factor+2
        sta factor+3
        lda #<10000
        sta by
        lda #>10000
        sta by+1
        jsr multiply
        clc
        ldx #0
        ldy #4
@add:
        lda d,x
        adc product,x
        sta d,x
        inx
        dey
        bne @add

        lda base                ; term = d % base, d = d / base
        sta by
        lda base+1
        sta by+1
        jsr divide
        ldy #0
        lda rest
        sta (ptr),y
        iny
        lda rest+1
        sta (ptr),y

        lda i                   ; on to the term before it
        bne @low_i
        dec i+1
@low_i:
        dec i
        lda i
        ora i+1
        beq four_digits

        ldx #3                  ; d *= i
@copy:
        lda d,x
        sta factor,x
        dex
        bpl @copy
        lda i
        sta by
        lda i+1
        sta by+1
        jsr multiply
        ldx #3
@copy_back:
        lda product,x
        sta d,x
        dex
        bpl @copy_back

        lda base                ; base -= 2
        sec
        sbc #2
        sta base
        bcs @base_done
        dec base+1
@base_done:
        lda ptr
        sec
        sbc #2
        sta ptr
        bcs @ptr_done
        dec ptr+1
@ptr_done:
        jmp next_term

; print carry + d / 10000, and keep d % 10000
four_digits:
        lda #<10000
        sta by
        lda #>10000
        sta by+1
        jsr divide
        clc
        lda d
        adc carry
        sta number
        lda d+1
        adc carry+1
        sta number+1
        lda rest
        sta carry
        lda rest+1
        sta carry+1
        ldx #3
@digit:
        lda #'0'
        sta digit
@subtract:
        lda number
        sec
        sbc powers_lo,x
        tay
        lda number+1
        sbc powers_hi,x
        bcc @print
        sta number+1
        sty number
        inc digit
        bne @subtract
@print:
        stx by
        jsr print_digit
        ldx by
        dex
        bpl @digit

        lda terms
        sec
        sbc #14
        sta terms
        bcs @more
        dec terms+1
@more:
        lda terms
        ora terms+1
        beq @done
        jmp next_four
@done:
        ldx #s_bye - strings
        jsr puts
        lda #0
        sta EXIT

; Print a digit in its own colour, 50 to a line
print_digit:
        ldx #s_colour - strings
        jsr puts
        lda digit
        and #15
        sta tmp
        asl a
        adc tmp
        tax
        ldy #3
@colour:
        lda colours,x
        sta OUT
        inx
        dey
        bne @colour
        lda #'m'
        sta OUT
        lda digit
        sta OUT
        inc column
        lda column
        cmp #50
        bne @done
        lda #0
        sta column
        ldx #s_newline - strings
        jmp puts
@done:
        rts

; product = factor * by, 32 bits. Destroys factor and by.
multiply:
        lda #0
        sta product
        sta product+1
        sta product+2
        sta product+3
@bit:
        lsr by+1
        ror by
        bcc @no_add
        clc
        lda product
        adc factor
        sta product
        lda product+1
        adc factor+1
        sta product+1
        lda product+2
        adc factor+2
        sta product+2
        lda product+3
        adc factor+3
        sta product+3
@no_add:
        asl factor
        rol factor+1
        rol factor+2
        rol factor+3
        lda by
        ora by+1
        bne @bit
        rts

; d = d / by, rest = d % by. by is less than 32768.
divide:
        lda #0
        sta rest
        sta rest+1
        ldx #32
@bit:
        asl d
        rol d+1
        rol d+2
        rol d+3
        rol rest
        rol rest+1
        lda rest
        sec
        sbc by
        tay
        lda rest+1
        sbc by+1
        bcc @too_big
        sta rest+1
        sty rest
        inc d
@too_big:
        dex
        bne @bit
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
powers_lo: .byte <1, <10, <100, <1000
powers_hi: .byte >1, >10, >100, >1000

colours:
        .byte "196", "208", "220", "154", "046", "048", "051", "039", "105", "207"

strings:
        .byte $1B, "[1mPi, four digits at a time:", $1B, "[0m", 10, 10, "  ", 0
s_colour:
        .byte $1B, "[38;5;", 0
s_newline:
        .byte 10, "  ", 0
s_bye:
        .byte $1B, "[0m", 10, "1000 digits, from a chip that can only add, subtract and shift.", 10, 0

        .segment "VECTORS"
        .word 0, reset, 0
