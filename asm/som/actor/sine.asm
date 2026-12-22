; Sine and cosine. A full turn is 1024, and the result is in 1/256: 256 is one.

; @routine C2:2A59 ActorCosine
; WHAT IT DOES: Cosine of an angle.
; HOW: The sine a quarter turn further on; adds 1 to the angle's high byte.
; WAITS: no.
; Entry: angle, 1024 to a turn. Exit: a, the cosine, 256 for one; x, the place in the table it was read at.
    %at($C22A59, $C22A36)
ActorCosine:
    sep #$20
    xba
    inc a
    xba
    rep #$20

; @routine C2:2A60 ActorSine
; WHAT IT DOES: Sine of an angle.
; HOW: Takes full turns off, then goes by halves and quarters.
; WAITS: no.
; Entry: angle, 1024 to a turn. Exit: a, the sine, 256 for one; x, the place in the table it was read at.
    %at($C22A60, $C22A3D)
ActorSine:
    and.w #$03FF
    jsr.w ActorSineTurn
    rts

; @routine C2:2A67 ActorSineTurn
; WHAT IT DOES: Sine within one turn.
; HOW: The second half of the turn is the first with the other sign.
; WAITS: no.
; Entry: angle, 0 to 1023. Exit: a, the sine; x, the place in the table.
    %at($C22A67, $C22A44)
ActorSineTurn:
    cmp.w #$0200
    bcs .L1
    jsr.w ActorSineHalf
    rts
.L1:
    and.w #$01FF
    jsr.w ActorSineHalf
    eor.w #$FFFF
    inc a
    rts

; @routine C2:2A7B ActorSineHalf
; WHAT IT DOES: Sine within half a turn.
; HOW: The second quarter is the first read backwards.
; WAITS: no.
; Entry: angle, 0 to 511. Exit: a, the sine; x, the place in the table.
    %at($C22A7B, $C22A58)
ActorSineHalf:
    cmp.w #$00FF
    bcs .L1
    jsr.w ActorSineQuarter
    rts
.L1:
    sta.w actor_count_scratch
    lda.w #$0200
    sec
    sbc.w actor_count_scratch
    jsr.w ActorSineQuarter
    rts

; @routine C2:2A92 ActorSineQuarter
; WHAT IT DOES: Sine within a quarter turn.
; HOW: A table of bytes; from 246 on, where the byte would round to 256, the answer is one.
; WAITS: no.
; Entry: angle, 0 to 257. Exit: a, the sine; x, the angle.
    %at($C22A92, $C22A6F)
ActorSineQuarter:
    tax
    cmp.w #$00F6
    bcs .L1
    lda.l sine_table,x
    rep #$20
    and.w #$00FF
    rts
.L1:
    lda.w #$0100
    rts
