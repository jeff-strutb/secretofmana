; The direction from one place to another, in 4, 8 or 256 parts of a turn.
; Given are the place looked at, across in $0246 and down in $024E, and the place it is seen from, in
; $0256 and $025E. Directions begin with 0 to the right and go on by way of down, left and up.
; $026A is the quarter of the turn, $026C the part within it.

; @routine C2:2E2A ActorDirectionOf4
; WHAT IT DOES: Direction to a place, one of four.
; HOW: The quarter, plus one if the way is nearer to the quarter's far edge.
; WAITS: no.
; Entry: nothing in registers. Exit: 0 right, 1 down, 2 left, 3 up.
    %at($C22E2A, $C22E07)
ActorDirectionOf4:
    jsr.w ActorDirectionWay
    jsr.w ActorDirectionQuarter
    jsr.w ActorDirectionLengths
    jsr.w ActorDirectionPartOf2
    lda.b picture_scratch_2
    lsr a
    bcs .L1
    lda.w #$0001
    sec
    sbc.b picture_scratch_3
    sta.b picture_scratch_3
.L1:
    lda.b picture_scratch_2
    clc
    adc.b picture_scratch_3
    cmp.w #$0004
    bne .L2
    lda.b word_zero
.L2:
    rts

; @routine C2:2E50 ActorDirectionOf8
; WHAT IT DOES: Direction to a place, one of eight.
; HOW: Twice the quarter, plus 0 to 2 for near its first edge, in its middle or near its far edge.
; WAITS: no.
; Entry: nothing in registers. Exit: 0 right, 2 down, 4 left, 6 up, and the odd ones between them.
    %at($C22E50, $C22E2D)
ActorDirectionOf8:
    jsr.w ActorDirectionWay
    jsr.w ActorDirectionQuarter
    jsr.w ActorDirectionLengths
    jsr.w ActorDirectionPartOf3
    lda.b picture_scratch_2
    lsr a
    bcs .L1
    lda.w #$0002
    sec
    sbc.b picture_scratch_3
    sta.b picture_scratch_3
.L1:
    lda.b picture_scratch_2
    asl a
    clc
    adc.b picture_scratch_3
    cmp.w #$0008
    bne .L2
    lda.b word_zero
.L2:
    rts

; @routine C2:2E77 ActorDirectionOf256
; WHAT IT DOES: Direction to a place, one of 256.
; HOW: 64 times the quarter, plus the part from ActorDirectionPartOf64.
; WAITS: no.
; Entry: nothing in registers. Exit: $00 right, $40 down, $80 left, $C0 up.
    %at($C22E77, $C22E54)
ActorDirectionOf256:
    jsr.w ActorDirectionWay
    jsr.w ActorDirectionQuarter
    jsr.w ActorDirectionLengths
    jsr.w ActorDirectionPartOf64
    lda.b picture_scratch_2
    lsr a
    bcc .L1
    lda.w #$003F
    sec
    sbc.b picture_scratch_3
    sta.b picture_scratch_3
.L1:
    lda.b picture_scratch_2
    xba
    lsr a
    lsr a
    clc
    adc.b picture_scratch_3
    cmp.w #$0100
    bcc .L2
    lda.b word_zero
.L2:
    rts

; @routine C2:2EA0 ActorDirectionWay
; WHAT IT DOES: The way from the place seen from to the place looked at.
; HOW: Takes one from the other, across and down.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22EA0, $C22E7D)
ActorDirectionWay:
    sec
    lda.b multiply_a
    sbc.b product_low
    sta.b multiply_a
    sec
    lda.b multiply_b
    sbc.b remainder
    sta.b multiply_b
    rts

; @routine C2:2EAF ActorDirectionQuarter
; WHAT IT DOES: Which quarter of the turn the way lies in.
; HOW: 0 right and down, 1 left and down, 2 left and up, 3 right and up; counted from the two signs, with
; the last two changed over so that the quarters follow each other round.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22EAF, $C22E8C)
ActorDirectionQuarter:
    stz.b picture_scratch_2
    lda.b multiply_b
    bpl .L1
    inc.b picture_scratch_2
    inc.b picture_scratch_2
.L1:
    lda.b multiply_a
    bpl .L2
    inc.b picture_scratch_2
.L2:
    lda.b picture_scratch_2
    cmp.w #$0002
    bcc .L3
    eor.w #$0001
    sta.b picture_scratch_2
.L3:
    rts

; @routine C2:2ECC ActorDirectionLengths
; WHAT IT DOES: Takes the signs off the way across and the way down.
; HOW: 0 less the number, where it is negative.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22ECC, $C22EA9)
ActorDirectionLengths:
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
    rts

; @routine C2:2EE3 ActorDirectionPartOf2
; WHAT IT DOES: Whether the way goes more down than across.
; HOW: 0 in $026C when it does or is even, 1 when it goes more across.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22EE3, $C22EC0)
ActorDirectionPartOf2:
    sec
    lda.b multiply_b
    sbc.b multiply_a
    bcc .L1
    stz.b picture_scratch_3
    bra .L2
.L1:
    lda.w #$0001
    sta.b picture_scratch_3
.L2:
    rts

; @routine C2:2EF4 ActorDirectionPartOf3
; WHAT IT DOES: Whether the way goes mostly down, mostly across, or slantwise.
; HOW: 0 in $026C when it goes down at least twice as far as across, 2 when it goes across at least
; twice as far as down, else 1. The halves are made in $025E and $0256.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22EF4, $C22ED1)
ActorDirectionPartOf3:
    lda.w #$0002
    sta.b picture_scratch_3
    lda.b multiply_b
    sta.b remainder
    lsr.b remainder
    sec
    lda.b remainder
    sbc.b multiply_a
    bcc .L1
    stz.b picture_scratch_3
    bra .L2
.L1:
    lda.b multiply_a
    sta.b product_low
    lsr.b product_low
    sec
    lda.b product_low
    sbc.b multiply_b
    bcs .L2
    dec.b picture_scratch_3
.L2:
    rts

; @routine C2:2F1A ActorDirectionPartOf64
; WHAT IT DOES: How steep the way is, from 0 for flat to 62 for straight down.
; HOW: Divides the longer way by the shorter, 31 at most, and takes that from 31 when the way is flat or
; adds it when it is steep: coarse near the slant, fine near the edges. For two equal places the division
; by 0 leaves $0256 as it was, so the part comes from the place seen from.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22F1A, $C22EF7)
ActorDirectionPartOf64:
    lda.w #$001F
    sta.b picture_scratch_3
    lda.b multiply_a
    cmp.b multiply_b
    bcc .L2
    jsr.w ActorDivideWords
    lda.b product_low
    cmp.w #$0020
    bcc .L1
    lda.w #$001F
.L1:
    sta.b product_low
    lda.b picture_scratch_3
    sec
    sbc.b product_low
    sta.b picture_scratch_3
    rts
.L2:
    lda.b multiply_a
    beq .L3
    sta.b product_low
    lda.b multiply_b
    sta.b multiply_a
    lda.b product_low
    sta.b multiply_b
    jsr.w ActorDivideWords
    lda.b product_low
    cmp.w #$0020
    bcc .L4
.L3:
    lda.w #$001F
.L4:
    sta.b product_low
    lda.b picture_scratch_3
    clc
    adc.b product_low
    sta.b picture_scratch_3
    rts
