; Spell effects: sines and cosines. A full turn is 256 steps.
; 
; The table at DC:FEA8 has a quarter turn, 65 words, with 256 for 1. A sine from it is the
; amount in the low byte and in the high byte $FF if it is below 0, 1 for exactly 1, else 0.
; Exactly -1 is $FF00: an amount of 0 with the sign, so every user looks at that by itself.

; @routine C1:48D9 EffectSineOf
; WHAT IT DOES: Looks up an angle's sine.
; HOW: The table has a quarter turn: angles in the second quarter count back from half a turn,
; and those in the second half are the same with the sign.
; WAITS: no.
; Entry: the angle in A's low byte; X, not used. Exit: the sine, as described above, and in X
; the offset in the table.
    %at($C148D9, $C148D9)
EffectSineOf:
    phd
    php
    rep #$30
    pha
    tsc
    tcd
    pla
    phx
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    stz.b fp+1
    and.w #$00FF
    bit.w #$0080
    beq .L1
    sec
    sbc.w #$0080
    beq .L1
    dec.b fp+1
.L1:
    bit.w #$0040
    beq .L2
    sec
    sbc.w #$0080
    eor.w #$FFFF
    inc a
.L2:
    asl a
    tax
    lda.l sine_quarter,x
    asl.b fp+1
    bcc .L3
    ora.w #$FF00
.L3:
    plb
    sep #$20
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine C1:4923 EffectCosineOf
; WHAT IT DOES: Looks up an angle's cosine.
; HOW: The sine a quarter turn on.
; WAITS: no.
; Entry: the angle in A's low byte; X, not used. Exit: the cosine, in the form of a sine.
    %at($C14923, $C14923)
EffectCosineOf:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    clc
    adc.b #$40
    jsr.w EffectSineOf
    plb
    plp
    pld
    rts

; @routine C1:493A EffectSineTimes
; WHAT IT DOES: Multiplies an amount of 0 to 255 by an angle's sine.
; HOW: The hardware multiplies the sine's low byte; the sign is put on afterwards. A sine of
; exactly 1 or -1 is not multiplied.
; WAITS: no.
; Entry: the angle in A's low byte and the amount in the high one; X, not used. Exit: the
; signed product with 256 for 1, and X as the look-up leaves it.
    %at($C1493A, $C1493A)
EffectSineTimes:
    phd
    php
    rep #$30
    pha
    tsc
    tcd
    pla
    phx
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    xba
    sta.b fp+2
    xba
    jsr.w EffectSineOf
    cmp.b #$00
    beq .L1
    xba
    sta.b fp+1
    xba
    xba
    lda.b fp+2
    xba
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    sep #$20
    asl.b fp+1
    bcc .L3
    rep #$20
    eor.w #$FFFF
    inc a
    sep #$20
    bra .L3
.L1:
    xba
    bmi .L2
    beq .L3
    lda.b fp+2
    xba
    bra .L3
.L2:
    lda.b fp+2
    eor.b #$FF
    inc a
    xba
.L3:
    plb
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine C1:4993 EffectCosineTimes
; WHAT IT DOES: Multiplies an amount of 0 to 255 by an angle's cosine.
; HOW: As EffectSineTimes.
; WAITS: no.
; Entry: the angle in A's low byte and the amount in the high one; X, not used. Exit: the
; signed product with 256 for 1.
    %at($C14993, $C14993)
EffectCosineTimes:
    phd
    php
    rep #$30
    pha
    tsc
    tcd
    pla
    phx
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    xba
    sta.b fp+2
    xba
    jsr.w EffectCosineOf
    cmp.b #$00
    beq .L1
    xba
    sta.b fp+1
    xba
    xba
    lda.b fp+2
    xba
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    sep #$20
    asl.b fp+1
    bcc .L3
    rep #$20
    eor.w #$FFFF
    inc a
    sep #$20
    bra .L3
.L1:
    xba
    bmi .L2
    beq .L3
    lda.b fp+2
    xba
    bra .L3
.L2:
    lda.b fp+2
    eor.b #$FF
    inc a
    xba
.L3:
    plb
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine C1:49EC EffectSineTimesLong
; WHAT IT DOES: Multiplies a signed 16-bit amount by an angle's sine.
; HOW: Two hardware multiplications, for the amount's low and high byte, each given the sign
; by itself. Original bugs: at a sine of exactly 1 or -1 the amount's own sign is lost, and a
; product of the low byte of $8000 or more counts as below 0, which makes the result 256 too
; small (or, with a minus, 256 too large).
; WAITS: no.
; Entry: the angle in A's low byte, the amount. Exit: the product, whole numbers only. The
; original leaves the fraction in A, which nobody uses.
    %at($C149EC, $C149EC)
EffectSineTimesLong:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0007
    tcd
    tcs
    lda.b 8,s
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    sta.b fp+1
    stz.b fp+2
    txa
    bpl .L1
    eor.w #$FFFF
    inc a
    dec.b fp+2
.L1:
    sta.b fp+4
    sep #$20
    lda.b fp+1
    jsr.w EffectSineOf
    cmp.b #$00
    beq .L6
    xba
    eor.b fp+2
    sta.b fp+2
    xba
    sta.b fp+9
    xba
    lda.b fp+4
    xba
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    sep #$20
    asl.b fp+2
    rep #$20
    bcc .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b fp+6
    sep #$20
    stz.b fp+8
    xba
    and.b #$80
    beq .L3
    dec.b fp+8
.L3:
    ldx.b fp+7
    lda.b fp+5
    beq .L5
    xba
    lda.b fp+9
    xba
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    sep #$20
    asl.b fp+2
    rep #$20
    bcc .L4
    eor.w #$FFFF
    inc a
.L4:
    clc
    adc.b fp+7
    tax
    sep #$20
.L5:
    lda.b fp+6
    bra .L9
.L6:
    xba
    bmi .L7
    beq .L8
    ldx.b fp+4
    lda.b #$00
    bra .L9
.L7:
    rep #$20
    lda.b fp+4
    eor.w #$FFFF
    inc a
    tax
    sep #$20
    lda.b #$00
    bra .L9
.L8:
    ldx.w #$0000
.L9:
    plb
    rep #$20
    sta.b 8,s
    tsc
    clc
    adc.w #$0007
    tcs
    pla
    plp
    pld
    rts

; @routine C1:4AA8 EffectCosineTimesLong
; WHAT IT DOES: Multiplies a signed 16-bit amount by an angle's cosine.
; HOW: As EffectSineTimesLong, with the same bugs.
; WAITS: no.
; Entry: the angle in A's low byte, the amount. Exit: the product, whole numbers only.
    %at($C14AA8, $C14AA8)
EffectCosineTimesLong:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0007
    tcd
    tcs
    lda.b 8,s
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    sta.b fp+1
    stz.b fp+2
    txa
    bpl .L1
    eor.w #$FFFF
    inc a
    dec.b fp+2
.L1:
    sta.b fp+4
    sep #$20
    lda.b fp+1
    jsr.w EffectCosineOf
    cmp.b #$00
    beq .L6
    xba
    eor.b fp+2
    sta.b fp+2
    xba
    sta.b fp+9
    xba
    lda.b fp+4
    xba
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    sep #$20
    asl.b fp+2
    rep #$20
    bcc .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b fp+6
    sep #$20
    stz.b fp+8
    xba
    and.b #$80
    beq .L3
    dec.b fp+8
.L3:
    ldx.b fp+7
    lda.b fp+5
    beq .L5
    xba
    lda.b fp+9
    xba
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    sep #$20
    asl.b fp+2
    rep #$20
    bcc .L4
    eor.w #$FFFF
    inc a
.L4:
    clc
    adc.b fp+7
    tax
    sep #$20
.L5:
    lda.b fp+6
    bra .L9
.L6:
    xba
    bmi .L7
    beq .L8
    ldx.b fp+4
    lda.b #$00
    bra .L9
.L7:
    rep #$20
    lda.b fp+4
    eor.w #$FFFF
    inc a
    tax
    sep #$20
    lda.b #$00
    bra .L9
.L8:
    ldx.w #$0000
.L9:
    plb
    rep #$20
    sta.b 8,s
    tsc
    clc
    adc.w #$0007
    tcs
    pla
    plp
    pld
    rts
