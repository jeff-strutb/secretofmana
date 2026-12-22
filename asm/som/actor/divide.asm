; Division and square root for the actors. The number to divide is at $0246, what it is divided by at
; $024E; the answer goes to $0256, what is left over to $025E. $02C5 is a word that is always 0.
; The routines with a sign leave their numbers without one; what is left over has the sign of the
; number that was divided.

; @routine C2:2C91 ActorDivideBytes
; WHAT IT DOES: Divides a byte by a byte, without sign.
; HOW: The processor's own divider. Dividing by 0 leaves answer and rest as they were.
; WAITS: no.
; Entry: nothing in registers. Exit: true when the division was made, false for a division by 0.
    %at($C22C91, $C22C6E)
ActorDivideBytes:
    lda.b multiply_a
    sta.l WRDIVL
    lda.b #$00
    sta.l WRDIVH
    lda.b multiply_b
    beq .L1
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.l RDDIVL
    sta.b product_low
    lda.l RDMPYL
    sta.b remainder
    lda.b word_zero
    rts
.L1:
    lda.b #$FF
    rts

; @routine C2:2CBF ActorDivideWords
; WHAT IT DOES: Divides a word by a word, without sign.
; HOW: Bit by bit; the number at $0246 is used up. Dividing by 0 leaves answer and rest as they were.
; A bit that falls out of the running rest is lost, so a number of $8000 or more to divide by can give
; a wrong answer.
; WAITS: no.
; Entry: index, X as it came. Exit: z, true when the division was made, false for a division by 0; x, 0
; or, after a division by 0, X as it came.
    %at($C22CBF, $C22C9C)
ActorDivideWords:
    lda.b multiply_b
    beq .L3
    php
    sep #$10
    stz.b product_low
    lda.b word_zero
    ldx.b #$10
.L1:
    asl.b product_low
    asl.b multiply_a
    rol a
    cmp.b multiply_b
    bcc .L2
    sbc.b multiply_b
    inc.b product_low
.L2:
    dex
    bne .L1
    sta.b remainder
    plp
    lda.b word_zero
    rts
.L3:
    lda.w #$FFFF
    rts

; @routine C2:2CE6 ActorDivideLongs
; WHAT IT DOES: Divides a number of 32 bits by another, without sign.
; HOW: Bit by bit; the number at $0246 is used up. Dividing by 0 leaves answer and rest as they were.
; WAITS: no.
; Entry: nothing in registers. Exit: true when the division was made, false for a division by 0.
    %at($C22CE6, $C22CC3)
ActorDivideLongs:
    lda.b multiply_b
    ora.b multiply_b_high
    beq .L3
    php
    sep #$10
    stz.b product_low
    stz.b product_word_1
    stz.b remainder
    stz.b remainder_high
    ldx.b #$20
.L1:
    asl.b product_low
    rol.b product_word_1
    asl.b multiply_a
    rol.b multiply_a_high
    rol.b remainder
    rol.b remainder_high
    sec
    lda.b remainder
    sbc.b multiply_b
    lda.b remainder_high
    sbc.b multiply_b_high
    bcc .L2
    sec
    lda.b remainder
    sbc.b multiply_b
    sta.b remainder
    lda.b remainder_high
    sbc.b multiply_b_high
    sta.b remainder_high
    inc.b product_low
    bne .L2
    inc.b product_word_1
.L2:
    dex
    bne .L1
    plp
    lda.b word_zero
    rts
.L3:
    lda.w #$FFFF
    rts

; @routine C2:2D2E ActorDivideSignedBytes
; WHAT IT DOES: Divides a byte by a byte, with sign; nothing calls it.
; HOW: Takes the signs off, divides, and puts the signs of answer and rest right.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22D2E, $C22D0B)
ActorDivideSignedBytes:
    lda.b multiply_a
    pha
    eor.b multiply_b
    pha
    lda.b multiply_a
    bpl .L1
    sec
    lda.b word_zero
    sbc.b multiply_a
    sta.b multiply_a
.L1:
    lda.b multiply_b
    bpl .L2
    sec
    lda.b word_zero
    sbc.b multiply_b
    sta.b multiply_b
.L2:
    jsr.w ActorDivideBytes
    bne .L5
    pla
    bpl .L3
    sec
    lda.b word_zero
    sbc.b product_low
    sta.b product_low
.L3:
    pla
    bpl .L4
    sec
    lda.b word_zero
    sbc.b remainder
    sta.b remainder
.L4:
    rts
.L5:
    pla
    pla
    lda.b #$FF
    rts

; @routine C2:2D69 ActorDivideSignedWords
; WHAT IT DOES: Divides a word by a word, with sign.
; HOW: Takes the signs off, divides, and puts the signs of answer and rest right. After a division by 0
; answer and rest are what they were before.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22D69, $C22D46)
ActorDivideSignedWords:
    lda.b multiply_a
    pha
    eor.b multiply_b
    pha
    lda.b multiply_a
    bpl .L1
    sec
    lda.b word_zero
    sbc.b multiply_a
    sta.b multiply_a
.L1:
    lda.b multiply_b
    bpl .L2
    sec
    lda.b word_zero
    sbc.b multiply_b
    sta.b multiply_b
.L2:
    jsr.w ActorDivideWords
    bne .L5
    pla
    bpl .L3
    sec
    lda.b word_zero
    sbc.b product_low
    sta.b product_low
.L3:
    pla
    bpl .L4
    sec
    lda.b word_zero
    sbc.b remainder
    sta.b remainder
.L4:
    rts
.L5:
    pla
    pla
    lda.w #$FFFF
    rts

; @routine C2:2DA5 ActorDivideSignedLongs
; WHAT IT DOES: Divides a number of 32 bits by another, with sign.
; HOW: As ActorDivideSignedWords, with twice the words.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22DA5, $C22D82)
ActorDivideSignedLongs:
    lda.b multiply_a_high
    pha
    eor.b multiply_b_high
    pha
    lda.b multiply_a_high
    bpl .L1
    sec
    lda.b word_zero
    sbc.b multiply_a
    sta.b multiply_a
    lda.b word_zero
    sbc.b multiply_a_high
    sta.b multiply_a_high
.L1:
    lda.b multiply_b_high
    bpl .L2
    sec
    lda.b word_zero
    sbc.b multiply_b
    sta.b multiply_b
    lda.b word_zero
    sbc.b multiply_b_high
    sta.b multiply_b_high
.L2:
    jsr.w ActorDivideLongs
    bne .L5
    pla
    bpl .L3
    sec
    lda.b word_zero
    sbc.b product_low
    sta.b product_low
    lda.b word_zero
    sbc.b product_word_1
    sta.b product_word_1
.L3:
    pla
    bpl .L4
    sec
    lda.b word_zero
    sbc.b remainder
    sta.b remainder
    lda.b word_zero
    sbc.b remainder_high
    sta.b remainder_high
.L4:
    rts
.L5:
    pla
    pla
    lda.w #$FFFF
    rts

; @routine C2:2DF9 ActorSquareRoot
; WHAT IT DOES: Square root of a number of 32 bits, rounded down.
; HOW: Digit by digit, two bits of the number for one of the root. The number at $0246 is used up while
; the rest grows above it in $024A; the root comes out in $024E. Each step tries the root so far with a
; bit pair 01 behind it, $4000 one word lower.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22DF9, $C22DD6)
ActorSquareRoot:
    sep #$10
    stz.b multiply_b
    stz.b body_half_width
    ldx.b #$10
.L1:
    lda.b multiply_a_high
    cmp.w #$4000
    lda.b body_half_width
    sbc.b multiply_b
    bcc .L2
    sta.b body_half_width
    lda.b multiply_a_high
    sbc.w #$4000
    sta.b multiply_a_high
    sec
.L2:
    rol.b multiply_b
    asl.b multiply_a
    rol.b multiply_a_high
    rol.b body_half_width
    asl.b multiply_a
    rol.b multiply_a_high
    rol.b body_half_width
    dex
    bne .L1
    rep #$10
    rts
