; Turning and sizing Flammie's picture in the show of its coming.

; @routine C6:44DB FlightFlammieSetMatrix
; WHAT IT DOES: Sets the Mode 7 matrix for the picture's angle and size.
; HOW: The sines at C6:46EA cover a turn in 72 steps of 5 degrees, $0100 being 1; the cosine is the sine a
; quarter turn on. A and B are cosine and sine divided by the size across at $40, D and C the cosine
; and the negative sine divided by the size down at $42. The angle is at $44.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C644DB, $C644DB)
FlightFlammieSetMatrix:
    phb
    lda.b #$C6
    pha
    plb
    rep #$20
    lda.b flammie_angle
    and.w #$00FF
    clc
    adc.w #$0012
    cmp.w #$0048
    bcc .L1
    sbc.w #$0048
.L1:
    asl a
    tax
    lda.w flammie_sines,x
    sta.b flammie_scratch_number
    lda.b flammie_size_across
    jsr.w FlightFlammieDivide
    sep #$20
    sta.l M7A
    xba
    sta.l M7A
    rep #$20
    lda.b flammie_size_down
    jsr.w FlightFlammieDivide
    sep #$20
    sta.l M7D
    xba
    sta.l M7D
    rep #$20
    lda.b flammie_angle
    and.w #$00FF
    asl a
    tax
    lda.w flammie_sines,x
    sta.b flammie_scratch_number
    lda.b flammie_size_across
    jsr.w FlightFlammieDivide
    sep #$20
    sta.l M7B
    xba
    sta.l M7B
    rep #$20
    lda.b flammie_scratch_number
    eor.w #$FFFF
    inc a
    sta.b flammie_scratch_number
    lda.b flammie_size_down
    jsr.w FlightFlammieDivide
    sep #$20
    sta.l M7C
    xba
    sta.l M7C
    plb
    rts

; @routine C6:4556 FlightFlammieDivide
; WHAT IT DOES: Divides a sine by a size: 128 times the number at $30, by the size given.
; HOW: Long division without the sign, 24 rounds: $36 and $34 shift the number out above and the
; quotient in below, $38 has the rest, $32 the size. A quotient's bit goes in with the next round, so
; the last one never does and stays in the carry. The carry on entry only shows in what is
; left at $36. A positive result of $8000 or more becomes $7FFF.
; WAITS: no.
; Entry: the size; the carry. Exit: the result with its sign; the last bit of the quotient, or for a number
; that is not negative whether the result was cut to $7FFF.
    %at($C64556, $C64556)
FlightFlammieDivide:
    sta.b flammie_scratch_factor
    lda.b flammie_scratch_number
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b flammie_scratch_dividend
    stz.b flammie_scratch_quotient
    ldx.w #$0018
    stz.b flammie_scratch_rest
.L2:
    rol.b flammie_scratch_quotient
    rol.b flammie_scratch_dividend
    rol.b flammie_scratch_rest
    lda.b flammie_scratch_rest
    bcc .L3
    sbc.b flammie_scratch_factor
    sta.b flammie_scratch_rest
    sec
    bra .L4
.L3:
    cmp.b flammie_scratch_factor
    bcc .L4
    sbc.b flammie_scratch_factor
    sta.b flammie_scratch_rest
.L4:
    dex
    bne .L2
    lda.b flammie_scratch_number
    bpl .L5
    lda.b flammie_scratch_quotient
    eor.w #$FFFF
    inc a
    bra .L6
.L5:
    lda.b flammie_scratch_quotient
    cmp.w #$8000
    bcc .L6
    lda.w #$7FFF
.L6:
    rts

; @routine C6:45D3 FlightFlammieMultiply
; WHAT IT DOES: Multiplies the word at $30 by the byte at $33.
; HOW: Two products of the hardware's multiplier, the second put on top of the first a byte higher. The
; result of three bytes takes the place of the word, $30 to $32.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C645D3, $C645D3)
FlightFlammieMultiply:
    phx
    lda.b flammie_scratch_factor+1
    sta.w WRMPYA
    lda.b flammie_scratch_number
    sta.w WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.w RDMPYL
    tax
    sep #$20
    lda.b flammie_scratch_number+1
    sta.w WRMPYB
    nop
    nop
    nop
    stx.b flammie_scratch_number
    lda.w RDMPYL
    clc
    adc.b flammie_scratch_number+1
    sta.b flammie_scratch_number+1
    lda.w RDMPYH
    adc.b #$00
    sta.b flammie_scratch_factor
    plx
    rts
