; The blocks of the packed picture: reading 8 by 8 numbers, scaling them, turning them into dots.

; @routine E0:995C TitleBlockRead
; WHAT IT DOES: Reads the 64 numbers of a block out of the packed picture.
; HOW: The first is the difference to the block before. The others go along the diagonals. This is the
; routine as it runs with an 8-bit A, which the program never does: only the low byte of each word is
; written. The other width, the one in use, stores whole words. The original has the 64 calls written out
; one by one.
; WAITS: no.
; Entry: the first number of the block before, the place in bank 7F of the reader of the packed bits, the
; direct page with the block. Exit: the first number.
    %title_at($E0995C, $E0995C)
TitleBlockRead:
    sta.b dp+0
    jsr.w TitleBitsReadNumber
    clc
    adc.b dp+0
    sta.b dp+0
    jsr.w TitleBitsReadNumber
    sta.b dp+2
    jsr.w TitleBitsReadNumber
    sta.b dp+16
    jsr.w TitleBitsReadNumber
    sta.b dp+32
    jsr.w TitleBitsReadNumber
    sta.b dp+18
    jsr.w TitleBitsReadNumber
    sta.b dp+4
    jsr.w TitleBitsReadNumber
    sta.b dp+6
    jsr.w TitleBitsReadNumber
    sta.b dp+20
    jsr.w TitleBitsReadNumber
    sta.b dp+34
    jsr.w TitleBitsReadNumber
    sta.b dp+48
    jsr.w TitleBitsReadNumber
    sta.b dp+64
    jsr.w TitleBitsReadNumber
    sta.b dp+50
    jsr.w TitleBitsReadNumber
    sta.b dp+36
    jsr.w TitleBitsReadNumber
    sta.b dp+22
    jsr.w TitleBitsReadNumber
    sta.b dp+8
    jsr.w TitleBitsReadNumber
    sta.b dp+10
    jsr.w TitleBitsReadNumber
    sta.b dp+24
    jsr.w TitleBitsReadNumber
    sta.b dp+38
    jsr.w TitleBitsReadNumber
    sta.b dp+52
    jsr.w TitleBitsReadNumber
    sta.b dp+66
    jsr.w TitleBitsReadNumber
    sta.b dp+80
    jsr.w TitleBitsReadNumber
    sta.b dp+96
    jsr.w TitleBitsReadNumber
    sta.b dp+82
    jsr.w TitleBitsReadNumber
    sta.b dp+68
    jsr.w TitleBitsReadNumber
    sta.b dp+54
    jsr.w TitleBitsReadNumber
    sta.b dp+40
    jsr.w TitleBitsReadNumber
    sta.b dp+26
    jsr.w TitleBitsReadNumber
    sta.b dp+12
    jsr.w TitleBitsReadNumber
    sta.b dp+14
    jsr.w TitleBitsReadNumber
    sta.b dp+28
    jsr.w TitleBitsReadNumber
    sta.b dp+42
    jsr.w TitleBitsReadNumber
    sta.b dp+56
    jsr.w TitleBitsReadNumber
    sta.b dp+70
    jsr.w TitleBitsReadNumber
    sta.b dp+84
    jsr.w TitleBitsReadNumber
    sta.b dp+98
    jsr.w TitleBitsReadNumber
    sta.b dp+112
    jsr.w TitleBitsReadNumber
    sta.b dp+114
    jsr.w TitleBitsReadNumber
    sta.b dp+100
    jsr.w TitleBitsReadNumber
    sta.b dp+86
    jsr.w TitleBitsReadNumber
    sta.b dp+72
    jsr.w TitleBitsReadNumber
    sta.b dp+58
    jsr.w TitleBitsReadNumber
    sta.b dp+44
    jsr.w TitleBitsReadNumber
    sta.b dp+30
    jsr.w TitleBitsReadNumber
    sta.b dp+46
    jsr.w TitleBitsReadNumber
    sta.b dp+60
    jsr.w TitleBitsReadNumber
    sta.b dp+74
    jsr.w TitleBitsReadNumber
    sta.b dp+88
    jsr.w TitleBitsReadNumber
    sta.b dp+102
    jsr.w TitleBitsReadNumber
    sta.b dp+116
    jsr.w TitleBitsReadNumber
    sta.b dp+118
    jsr.w TitleBitsReadNumber
    sta.b dp+104
    jsr.w TitleBitsReadNumber
    sta.b dp+90
    jsr.w TitleBitsReadNumber
    sta.b dp+76
    jsr.w TitleBitsReadNumber
    sta.b dp+62
    jsr.w TitleBitsReadNumber
    sta.b dp+78
    jsr.w TitleBitsReadNumber
    sta.b dp+92
    jsr.w TitleBitsReadNumber
    sta.b dp+106
    jsr.w TitleBitsReadNumber
    sta.b dp+120
    jsr.w TitleBitsReadNumber
    sta.b dp+122
    jsr.w TitleBitsReadNumber
    sta.b dp+108
    jsr.w TitleBitsReadNumber
    sta.b dp+94
    jsr.w TitleBitsReadNumber
    sta.b dp+110
    jsr.w TitleBitsReadNumber
    sta.b dp+124
    jsr.w TitleBitsReadNumber
    sta.b dp+126
    lda.b dp+0
    rts

; @routine E0:9AA4 TitleBlockScale
; WHAT IT DOES: Multiplies each number of a block by its step.
; HOW: The 64 steps lie at $1D00, a byte each, with a 0 after them that ends the loop. The screen's
; multiplier does it: the step without a sign, times the number's low byte with one; that byte is written
; twice, for the register takes the last. The low 16 bits of the product replace the number.
; WAITS: no.
; Entry: the direct page with the block. Exit: nothing.
    %title_at($E09AA4, $E09AA4)
TitleBlockScale:
    phd
    tdc
    sec
    sbc.w #$2100
    tax
    ldy.w #$1D00
    lda.w #$2100
    tcd
    sep #$20
.L1:
    lda.w title_pointed_bytes,y
    beq .L2
    iny
    sta.b M7A
    lda.b #$00
    sta.b M7A
    lda.b INIDISP,x
    sta.b M7B
    sta.b M7B
    lda.b MPYL
    sta.b INIDISP,x
    inx
    lda.b MPYM
    sta.b INIDISP,x
    inx
    bra .L1
.L2:
    pld
    rts

; @routine E0:9AD4 TitleBlockTransform
; WHAT IT DOES: Turns a block's 64 numbers into the values of its 8 by 8 dots.
; HOW: A Walsh transform, which needs only sums and differences: each result is the sum of eight numbers,
; each added or taken away as one of eight patterns says. The first pass goes from the block's columns to
; lines of the work space at 128, the second from the columns there back to lines of the block, so that it
; ends the right way round; the second one divides by 8 and rounds. The original has all sums written out.
; WAITS: no.
; Entry: the direct page with the block, a multiple of 256. Exit: nothing.
    %title_at($E09AD4, $E09AD4)
TitleBlockTransform:
    rep #$20
    ldx.w #$0000
.L1:
    lda.b dp+0
    clc
    adc.b dp+16
    clc
    adc.b dp+32
    clc
    adc.b dp+48
    clc
    adc.b dp+64
    clc
    adc.b dp+80
    clc
    adc.b dp+96
    clc
    adc.b dp+112
    sta.b dp+128,x
    lda.b dp+0
    clc
    adc.b dp+16
    clc
    adc.b dp+32
    clc
    adc.b dp+48
    sec
    sbc.b dp+64
    sec
    sbc.b dp+80
    sec
    sbc.b dp+96
    sec
    sbc.b dp+112
    sta.b dp+130,x
    lda.b dp+0
    clc
    adc.b dp+16
    sec
    sbc.b dp+32
    sec
    sbc.b dp+48
    sec
    sbc.b dp+64
    sec
    sbc.b dp+80
    clc
    adc.b dp+96
    clc
    adc.b dp+112
    sta.b dp+132,x
    lda.b dp+0
    clc
    adc.b dp+16
    sec
    sbc.b dp+32
    sec
    sbc.b dp+48
    clc
    adc.b dp+64
    clc
    adc.b dp+80
    sec
    sbc.b dp+96
    sec
    sbc.b dp+112
    sta.b dp+134,x
    lda.b dp+0
    sec
    sbc.b dp+16
    sec
    sbc.b dp+32
    clc
    adc.b dp+48
    clc
    adc.b dp+64
    sec
    sbc.b dp+80
    sec
    sbc.b dp+96
    clc
    adc.b dp+112
    sta.b dp+136,x
    lda.b dp+0
    sec
    sbc.b dp+16
    sec
    sbc.b dp+32
    clc
    adc.b dp+48
    sec
    sbc.b dp+64
    clc
    adc.b dp+80
    clc
    adc.b dp+96
    sec
    sbc.b dp+112
    sta.b dp+138,x
    lda.b dp+0
    sec
    sbc.b dp+16
    clc
    adc.b dp+32
    sec
    sbc.b dp+48
    sec
    sbc.b dp+64
    clc
    adc.b dp+80
    sec
    sbc.b dp+96
    clc
    adc.b dp+112
    sta.b dp+140,x
    lda.b dp+0
    sec
    sbc.b dp+16
    clc
    adc.b dp+32
    sec
    sbc.b dp+48
    clc
    adc.b dp+64
    sec
    sbc.b dp+80
    clc
    adc.b dp+96
    sec
    sbc.b dp+112
    sta.b dp+142,x
    txa
    clc
    adc.w #$000E
    tax
    tdc
    inc a
    inc a
    tcd
    and.w #$000F
    beq .L2
    jmp.w .L1
.L2:
    tdc
    and.w #$FF00
    tcd
    ldx.w #$0000
.L3:
    lda.w #$0004
    clc
    adc.b dp+128
    clc
    adc.b dp+144
    clc
    adc.b dp+160
    clc
    adc.b dp+176
    clc
    adc.b dp+192
    clc
    adc.b dp+208
    clc
    adc.b dp+224
    clc
    adc.b dp+240
    lsr a
    lsr a
    lsr a
    bit.w #$1000
    beq .L4
    ora.w #$F000
.L4:
    sta.b dp+0,x
    lda.w #$0004
    clc
    adc.b dp+128
    clc
    adc.b dp+144
    clc
    adc.b dp+160
    clc
    adc.b dp+176
    sec
    sbc.b dp+192
    sec
    sbc.b dp+208
    sec
    sbc.b dp+224
    sec
    sbc.b dp+240
    lsr a
    lsr a
    lsr a
    bit.w #$1000
    beq .L5
    ora.w #$F000
.L5:
    sta.b dp+2,x
    lda.w #$0004
    clc
    adc.b dp+128
    clc
    adc.b dp+144
    sec
    sbc.b dp+160
    sec
    sbc.b dp+176
    sec
    sbc.b dp+192
    sec
    sbc.b dp+208
    clc
    adc.b dp+224
    clc
    adc.b dp+240
    lsr a
    lsr a
    lsr a
    bit.w #$1000
    beq .L6
    ora.w #$F000
.L6:
    sta.b dp+4,x
    lda.w #$0004
    clc
    adc.b dp+128
    clc
    adc.b dp+144
    sec
    sbc.b dp+160
    sec
    sbc.b dp+176
    clc
    adc.b dp+192
    clc
    adc.b dp+208
    sec
    sbc.b dp+224
    sec
    sbc.b dp+240
    lsr a
    lsr a
    lsr a
    bit.w #$1000
    beq .L7
    ora.w #$F000
.L7:
    sta.b dp+6,x
    lda.w #$0004
    clc
    adc.b dp+128
    sec
    sbc.b dp+144
    sec
    sbc.b dp+160
    clc
    adc.b dp+176
    clc
    adc.b dp+192
    sec
    sbc.b dp+208
    sec
    sbc.b dp+224
    clc
    adc.b dp+240
    lsr a
    lsr a
    lsr a
    bit.w #$1000
    beq .L8
    ora.w #$F000
.L8:
    sta.b dp+8,x
    lda.w #$0004
    clc
    adc.b dp+128
    sec
    sbc.b dp+144
    sec
    sbc.b dp+160
    clc
    adc.b dp+176
    sec
    sbc.b dp+192
    clc
    adc.b dp+208
    clc
    adc.b dp+224
    sec
    sbc.b dp+240
    lsr a
    lsr a
    lsr a
    bit.w #$1000
    beq .L9
    ora.w #$F000
.L9:
    sta.b dp+10,x
    lda.w #$0004
    clc
    adc.b dp+128
    sec
    sbc.b dp+144
    clc
    adc.b dp+160
    sec
    sbc.b dp+176
    sec
    sbc.b dp+192
    clc
    adc.b dp+208
    sec
    sbc.b dp+224
    clc
    adc.b dp+240
    lsr a
    lsr a
    lsr a
    bit.w #$1000
    beq .L10
    ora.w #$F000
.L10:
    sta.b dp+12,x
    lda.w #$0004
    clc
    adc.b dp+128
    sec
    sbc.b dp+144
    clc
    adc.b dp+160
    sec
    sbc.b dp+176
    clc
    adc.b dp+192
    sec
    sbc.b dp+208
    clc
    adc.b dp+224
    sec
    sbc.b dp+240
    lsr a
    lsr a
    lsr a
    bit.w #$1000
    beq .L11
    ora.w #$F000
.L11:
    sta.b dp+14,x
    txa
    clc
    adc.w #$000E
    tax
    tdc
    inc a
    inc a
    tcd
    and.w #$000F
    beq .L12
    jmp.w .L3
.L12:
    rts
