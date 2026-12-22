; Multiplication for the actors. The numbers are at $0246 and $024E, low byte first, the product at
; $0256. $02C5 is a word that is always 0. The routines with a sign leave their numbers without one.

; @routine C2:2AA6 ActorMultiplyBytes
; WHAT IT DOES: Multiplies two bytes without sign.
; HOW: The processor's own multiplier: $0246 times $024E, product at $0256 and $0257.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22AA6, $C22A83)
ActorMultiplyBytes:
    lda.b multiply_a
    sta.l WRMPYA
    lda.b multiply_b
    sta.l WRMPYB
    nop
    nop
    nop
    nop
    lda.l RDMPYL
    sta.b product_low
    lda.l RDMPYH
    sta.b product_low+1
    rts

; @routine C2:2AC3 ActorMultiplyWords
; WHAT IT DOES: Multiplies two words without sign, to 32 bits.
; HOW: Four products of bytes, added at their places. The first number of the next product is already
; written while the running one is worked out, which the multiplier allows. A carry out of the third
; byte in the middle two sums is lost, so the product of two very large numbers can be $1000000 short.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22AC3, $C22AA0)
ActorMultiplyWords:
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    stz.b product_word_1
    stz.b product_word_1+1
    lda.b multiply_a
    sta.w WRMPYA
    lda.b multiply_b
    sta.w WRMPYB
    lda.b multiply_a+1
    sta.w WRMPYA
    nop
    lda.w RDMPYL
    sta.b product_low
    lda.w RDMPYH
    sta.b product_low+1
    lda.b multiply_b
    sta.w WRMPYB
    lda.b multiply_a
    sta.w WRMPYA
    nop
    lda.w RDMPYL
    clc
    adc.b product_low+1
    sta.b product_low+1
    lda.w RDMPYH
    adc.b product_word_1
    sta.b product_word_1
    lda.b multiply_b+1
    sta.w WRMPYB
    lda.b multiply_a+1
    sta.w WRMPYA
    nop
    lda.w RDMPYL
    clc
    adc.b product_low+1
    sta.b product_low+1
    lda.w RDMPYH
    adc.b product_word_1
    sta.b product_word_1
    lda.b multiply_b+1
    sta.w WRMPYB
    plb
    rep #$20
    nop
    lda.l RDMPYL
    clc
    adc.b product_word_1
    sta.b product_word_1
    rts

; @routine C2:2B2F ActorMultiplyLongs
; WHAT IT DOES: Multiplies two numbers of 32 bits without sign, to 64 bits.
; HOW: Bit by bit, from the top of the number at $024E, which is used up. The product is at $0256 to $025D.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22B2F, $C22B0C)
ActorMultiplyLongs:
    php
    sep #$10
    stz.b product_low
    stz.b product_word_1
    stz.b product_word_2
    stz.b product_word_3
    ldx.b #$20
.L1:
    asl.b product_low
    rol.b product_word_1
    rol.b product_word_2
    rol.b product_word_3
    asl.b multiply_b
    rol.b multiply_b_high
    bcc .L2
    lda.b product_low
    clc
    adc.b multiply_a
    sta.b product_low
    lda.b product_word_1
    adc.b multiply_a_high
    sta.b product_word_1
    lda.b product_word_2
    adc.b word_zero
    sta.b product_word_2
    lda.b product_word_3
    adc.b word_zero
    sta.b product_word_3
.L2:
    dex
    bne .L1
    plp
    rts

; @routine C2:2B68 ActorMultiplySignedBytes
; WHAT IT DOES: Multiplies two bytes with sign; nothing calls it.
; HOW: Takes the signs off, multiplies, and should turn the product round. That end was put together for
; a 16-bit A but runs with 8 bits, so the processor reads other instructions there: it changes A alone,
; and a negative product stays positive in $0256.
; WAITS: no.
; Entry: index, X as it came, used by the wrong instruction. Exit: nothing.
    %at($C22B68, $C22B45)
ActorMultiplySignedBytes:
    sep #$20
    lda.b multiply_a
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
    jsr.w ActorMultiplyBytes
    pla
    bpl .L3
    lda.b product_low
    eor.b #$FF
    sbc.l wild_read_place,x
.L3:
    rts

; @routine C2:2B94 ActorMultiplySignedWords
; WHAT IT DOES: Multiplies two words with sign, to 32 bits.
; HOW: Takes the signs off, multiplies, and turns the product round if just one was negative.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22B94, $C22B71)
ActorMultiplySignedWords:
    lda.b multiply_a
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
    jsr.w ActorMultiplyWords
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
    rts

; @routine C2:2BC3 ActorMultiplySignedLongs
; WHAT IT DOES: Multiplies two numbers of 32 bits with sign, to 64 bits.
; HOW: As ActorMultiplySignedWords, with twice the words. Of two numbers with 16 bits of fraction the
; product's middle two words, from $0258, are the result.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22BC3, $C22BA0)
ActorMultiplySignedLongs:
    lda.b multiply_a_high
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
    jsr.w ActorMultiplyLongs
    pla
    bpl .L3
    sec
    lda.b word_zero
    sbc.b product_low
    sta.b product_low
    lda.b word_zero
    sbc.b product_word_1
    sta.b product_word_1
    lda.b word_zero
    sbc.b product_word_2
    sta.b product_word_2
    lda.b word_zero
    sbc.b product_word_3
    sta.b product_word_3
.L3:
    rts

; @routine C2:2C0A ActorMatrixMultiplyBytes
; WHAT IT DOES: Multiplies two bytes with sign, with the picture processor; nothing calls it.
; HOW: Mode 7's multiplier: the first number, stretched to 16 bits, goes to the matrix place A, the
; second to B. It would spoil a mode 7 picture being shown.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22C0A, $C22BE7)
ActorMatrixMultiplyBytes:
    lda.b multiply_a
    php
    sta.l M7A
    lda.b word_zero
    plp
    bpl .L1
    lda.b #$FF
.L1:
    sta.l M7A
    lda.b multiply_b
    sta.l M7B
    lda.l MPYL
    sta.b product_low
    lda.l MPYM
    sta.b product_low+1
    rts

; @routine C2:2C2F ActorMatrixMultiplyWords
; WHAT IT DOES: Multiplies two words, to 32 bits, with the picture processor; nothing calls it.
; HOW: The first number times the low byte of the second, then times its high byte, one place up.
; Mode 7's multiplier takes both bytes as signed, so a second number whose low byte is $80 or more
; gives a wrong product.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22C2F, $C22C0C)
ActorMatrixMultiplyWords:
    sep #$20
    lda.b multiply_a
    sta.l M7A
    lda.b multiply_a+1
    sta.l M7A
    lda.b multiply_b
    sta.l M7B
    lda.l MPYL
    sta.b product_low
    lda.l MPYM
    sta.b product_low+1
    lda.l MPYH
    sta.b product_word_1
    stz.b product_word_1+1
    bpl .L1
    lda.b #$FF
    sta.b product_word_1+1
.L1:
    lda.b multiply_a
    sta.l M7A
    lda.b multiply_a+1
    sta.l M7A
    lda.b multiply_b+1
    sta.l M7B
    clc
    lda.b word_zero
    adc.b product_low
    sta.b product_low
    lda.l MPYL
    adc.b product_low+1
    sta.b product_low+1
    lda.l MPYM
    adc.b product_word_1
    sta.b product_word_1
    lda.l MPYH
    adc.b product_word_1+1
    sta.b product_word_1+1
    rep #$20
    rts
