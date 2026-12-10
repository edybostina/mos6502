; Prints a string through the output port, then stops through the exit port.

OUT     = $FF00
EXIT    = $FF01

        .segment "TAILCODE"     ; at $FF10, so the whole program is 256 bytes
reset:
        ldx #0
loop:
        lda text,x
        beq done                ; 0 ends the string
        sta OUT
        inx
        jmp loop
done:
        sta EXIT                ; A = 0

text:   .byte "Hello World!", 10, 0

        .segment "VECTORS"
        .word 0, reset, 0       ; NMI, reset, IRQ
