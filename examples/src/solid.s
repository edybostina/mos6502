; A spinning icosahedron: 12 corners, 20 triangles, flat shading, perspective.
;
; Corners and face normals are signed bytes and turn together, around the y axis
; and then the x axis. A face is drawn if its normal points at the camera; its
; colour is how squarely it faces the light. The shape is convex, so the faces
; that are drawn never overlap and need no sorting.

        .include "demo.inc"
        .import fb_lo, fb_hi, clear, smultiply, sine
        .import solid_x, solid_y, solid_z, solid_faces, perspective, shades
        .importzp t
        .export solid

CORNERS = 12
FACES   = 20
POINTS  = CORNERS + FACES       ; the normals follow the corners

TURN_X  = WORK                  ; the points, turned
TURN_Y  = WORK + $40
TURN_Z  = WORK + $80
LEFT    = WORK + $100           ; the triangle's edges, for every row
RIGHT   = WORK + $140

LIGHT_X = <-60                  ; from the upper left, behind the camera
LIGHT_Y = <-70
LIGHT_Z = 85
FACING  = 27                    ; a normal is 120 long; beyond this z, the camera
                                ; sees the face

        .zeropage
sin_a:  .res 1
cos_a:  .res 1
sin_b:  .res 1
cos_b:  .res 1
point:  .res 1
z1:     .res 1
tmp:    .res 1
centre: .res 1
face:   .res 1
ink:    .res 1
tri_x:  .res 4                  ; the triangle's corners, the first one twice
tri_y:  .res 4
y_min:  .res 1
y_max:  .res 1
corner: .res 1
x0:     .res 1                  ; the edge, from its top (x0, y0) to (x1, y1)
y0:     .res 1
x1:     .res 1
y1:     .res 1
x_pos:  .res 2                  ; x along the edge, and its step per row, 8.8
x_step: .res 2
rest:   .res 1
dst:    .res 2

        .rodata
solid:  .word solid_init, solid_frame, 300
        .byte 2
        PLAY solid

; A = A * factor / 128
.macro TIMES factor
        ldx factor
        jsr smultiply
.endmacro

        .code
solid_init:
        rts

solid_frame:
        jsr clear
        lda t                   ; the angles
        tax
        lda sine,x
        sta sin_a
        txa
        clc
        adc #64
        tax
        lda sine,x
        sta cos_a
        lda t
        asl a
        tax
        lda sine,x
        sta sin_b
        txa
        clc
        adc #64
        tax
        lda sine,x
        sta cos_b
        ldx t                   ; sway from side to side
        lda sine,x
        .repeat 4
        cmp #$80
        ror a
        .endrepeat
        clc
        adc #32
        sta centre

; turn every point
        lda #POINTS - 1
        sta point
@turn:
        ldy point
        lda solid_x,y           ; x' = x cos b + z sin b
        TIMES cos_b
        sta tmp
        ldy point
        lda solid_z,y
        TIMES sin_b
        clc
        adc tmp
        ldy point
        sta TURN_X,y
        lda solid_x,y           ; z' = z cos b - x sin b
        TIMES sin_b
        sta tmp
        ldy point
        lda solid_z,y
        TIMES cos_b
        sec
        sbc tmp
        sta z1
        TIMES sin_a             ; y' = y cos a - z' sin a
        sta tmp
        ldy point
        lda solid_y,y
        TIMES cos_a
        sec
        sbc tmp
        ldy point
        sta TURN_Y,y
        lda solid_y,y           ; z'' = y sin a + z' cos a
        TIMES sin_a
        sta tmp
        lda z1
        TIMES cos_a
        clc
        adc tmp
        ldy point
        sta TURN_Z,y
        cpy #CORNERS
        bcs @next_point

; corners go to screen coordinates
        eor #$80
        lsr a
        lsr a
        tax
        lda perspective,x
        sta z1
        lda TURN_X,y
        TIMES z1
        clc
        adc centre
        ldy point
        sta TURN_X,y
        lda TURN_Y,y
        TIMES z1
        clc
        adc #24
        ldy point
        sta TURN_Y,y
@next_point:
        dec point
        bmi @draw
        jmp @turn

; draw the faces that face us
@draw:
        lda #FACES - 1
        sta face
@face:
        ldy face
        lda TURN_Z + CORNERS,y
        bmi @hidden
        cmp #FACING
        bcc @hidden
        ldx #LIGHT_Z
        jsr smultiply
        sta tmp
        ldy face
        lda TURN_X + CORNERS,y
        ldx #LIGHT_X
        jsr smultiply
        clc
        adc tmp
        sta tmp
        ldy face
        lda TURN_Y + CORNERS,y
        ldx #LIGHT_Y
        jsr smultiply
        clc
        adc tmp
        bpl @lit
        lda #0
@lit:
        lsr a
        lsr a
        lsr a
        sta tmp                 ; 0-15
        lda face
        and #1
        asl a
        asl a
        asl a
        asl a
        ora tmp                 ; two colours, 16 shades each
        tax
        lda shades,x
        sta ink
        lda face                ; its three corners
        asl a
        adc face
        tay
        ldx #0
@corner:
        sty tmp
        lda solid_faces,y
        tay
        lda TURN_X,y
        sta tri_x,x
        lda TURN_Y,y
        sta tri_y,x
        ldy tmp
        iny
        inx
        cpx #3
        bne @corner
        jsr triangle
@hidden:
        dec face
        bpl @face
        rts

triangle:
        lda tri_x
        sta tri_x+3
        lda tri_y
        sta tri_y+3
        sta y_min
        sta y_max
        ldx #2
@range:
        lda tri_y,x
        cmp y_min
        bcs @not_less
        sta y_min
@not_less:
        cmp y_max
        bcc @not_more
        sta y_max
@not_more:
        dex
        bne @range
        ldx y_min
@reset:
        lda #63
        sta LEFT,x
        lda #0
        sta RIGHT,x
        cpx y_max
        inx
        bcc @reset
        lda #2
        sta corner
@edge:
        jsr edge
        dec corner
        bpl @edge

        ldx y_min
@row:
        lda fb_lo,x
        sta dst
        lda fb_hi,x
        sta dst+1
        ldy LEFT,x
        lda RIGHT,x
        sta tmp
        lda ink
@pixel:
        sta (dst),y
        cpy tmp
        iny
        bcc @pixel
        cpx y_max
        inx
        bcc @row
        rts

; Widen LEFT and RIGHT to take in the edge from this corner to the next
edge:
        ldx corner
        lda tri_y,x
        cmp tri_y+1,x
        bcs @upward
        sta y0
        lda tri_x,x
        sta x0
        lda tri_y+1,x
        sta y1
        lda tri_x+1,x
        sta x1
        jmp @sorted
@upward:
        sta y1
        lda tri_x,x
        sta x1
        lda tri_y+1,x
        sta y0
        lda tri_x+1,x
        sta x0
@sorted:
        lda y1
        sec
        sbc y0
        bne @slope
        ldx y0                  ; level: just the two ends
        lda x0
        jsr widen
        lda x1
        jmp widen

@slope:
        sta tmp                 ; step = |x1 - x0| * 256 / (y1 - y0)
        lda #0
        sta x_step
        sta rest
        lda x1
        sec
        sbc x0
        bcs @rightward
        eor #$FF
        adc #1
@rightward:
        sta x_step+1
        ldy #16
@divide:
        asl x_step
        rol x_step+1
        rol rest
        lda rest
        sec
        sbc tmp
        bcc @too_big
        sta rest
        inc x_step
@too_big:
        dey
        bne @divide
        lda x1
        cmp x0
        bcs @start
        lda #0
        sec
        sbc x_step
        sta x_step
        lda #0
        sbc x_step+1
        sta x_step+1
@start:
        lda #128                ; start in the middle of the pixel
        sta x_pos
        lda x0
        sta x_pos+1
        ldx y0
@row:
        lda x_pos+1
        jsr widen
        lda x_pos
        clc
        adc x_step
        sta x_pos
        lda x_pos+1
        adc x_step+1
        sta x_pos+1
        cpx y1
        inx
        bcc @row
        rts

; Make sure that row X of the triangle takes in column A
widen:
        cmp LEFT,x
        bcs @not_left
        sta LEFT,x
@not_left:
        cmp RIGHT,x
        bcc @not_right
        sta RIGHT,x
@not_right:
        rts
