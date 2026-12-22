; The actors' random numbers: 55 bytes that are mixed with each other, one at each call.

; @routine C2:300B ActorRandom
; WHAT IT DOES: A random number from 0 to a highest one.
; HOW: Takes the next random byte. With a highest number above 0 the byte times (highest + 1) is worked out
; by the hardware and the high byte of the product is the answer; with 0 the byte itself is the answer, so 0
; means any number from 0 to 255.
; WAITS: no.
; Entry: highest, the highest number wanted, 0 for a whole byte. Exit: the number, the place in the ring that
; was used, 0 for y, and whether the number is 0.
    %at($C2300B, $C22FE8)
ActorRandom:
    sep #$30
    pha
    jsr.w ActorRandomByte
    sta.b multiply_a
    pla
    beq .L1
    inc a
    sta.b multiply_b
    jsr.w ActorMultiplyBytes
    lda.b product_low+1
    rep #$30
    and.w #$00FF
    rts
.L1:
    lda.b multiply_a
    rep #$30
    and.w #$00FF
    rts

; @routine C2:302C ActorRandomByte
; WHAT IT DOES: The next random byte.
; HOW: Moves both places on, then the byte at the first place takes the exclusive or with the byte at the
; second.
; WAITS: no.
; Entry: nothing. Exit: the byte, and the place in the ring where it stands.
    %at($C2302C, $C23009)
ActorRandomByte:
    ldx.b #$00
    jsr.w ActorRandomStep
    jsr.w ActorRandomStep
    ldx.w random_places+1
    lda.w random_ring,x
    sta.b multiply_a
    ldx.w random_places
    lda.w random_ring,x
    eor.b multiply_a
    sta.w random_ring,x
    rts

; @routine C2:3048 ActorRandomStep
; WHAT IT DOES: Moves one of the two places on by one byte.
; HOW: After the 55th byte comes the first again.
; WAITS: no.
; Entry: which, 0 for the first place, 1 for the second. Exit: which + 1.
    %at($C23048, $C23025)
ActorRandomStep:
    inc.w random_places,x
    lda.w random_places,x
    cmp.b #$37
    bne .L1
    stz.w random_places,x
.L1:
    inx
    rts

; @routine C2:3057 ActorRandomStart
; WHAT IT DOES: Sets the random numbers going from a seed.
; HOW: Copies the 55 starting bytes from ROM. The seed only chooses where in the ring the first place starts
; (seed * 55 / 256); the second starts 31 bytes further on.
; WAITS: no.
; Entry: seed. Exit: nothing.
    %at($C23057, $C23034)
ActorRandomStart:
    sep #$30
    sta.w random_places
    ldx.b #$00
.L1:
    lda.l random_first_bytes,x
    sta.w random_ring,x
    inx
    cpx.b #$37
    bne .L1
    lda.w random_places
    sta.b multiply_a
    lda.b #$37
    sta.b multiply_b
    jsr.w ActorMultiplyBytes
    lda.b product_low+1
    sta.w random_places
    clc
    adc.b #$1F
    cmp.b #$37
    bcc .L2
    sec
    sbc.b #$37
.L2:
    sta.w random_places+1
    rep #$30
    rts
