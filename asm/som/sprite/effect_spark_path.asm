; Spell effects: how the spark of effect number 6 finds its way. Its record is described where
; it is made.

; @routine D3:FA1D EffectSparkTurn
; WHAT IT DOES: Turns the spark a quarter, to the side its target is on.
; HOW: From up or down it goes left or right, and the other way round. The old direction moves
; to bits 2 and 3. Original bug: the test is made for a signed compare, which needs the
; overflow flag, but CMP does not set it; the flag is still that of a sum in the calling routine.
; It is clear there unless the spark's record lies across $7E:8000.
; WAITS: no.
; Entry: the record of the spark, the overflow flag. Exit: nothing.
    %at($D3FA1D, $D3FA1D)
EffectSparkTurn:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    lda.w actor_script_flags,x
    and.w #$0003
    sta.b fp+1
    and.w #$0001
    beq .L4
    lda.w actor_order_pose,x
    cmp.w actor_script_counters,x
    bmi .L1
    bvs .L3
    bra .L2
.L1:
    bvc .L3
.L2:
    lda.w #$0000
    bra .L8
.L3:
    lda.w #$0002
    bra .L8
.L4:
    lda.w actor_order,x
    cmp.w actor_script_pos,x
    bmi .L5
    bvs .L7
    bra .L6
.L5:
    bvc .L7
.L6:
    lda.w #$0001
    bra .L8
.L7:
    lda.w #$0003
.L8:
    asl.b fp+1
    asl.b fp+1
    ora.b fp+1
    sta.w actor_script_flags,x
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine D3:FA6F EffectSparkSetSpeed
; WHAT IT DOES: Sets speed and length of the spark's next straight run.
; HOW: 16 dots a step in the new direction, for 2 to 5 steps by chance. One more if the first
; step ends 16 to 31 dots past the target, one less if it ends 16 to 31 dots before it. The
; original also works out the length in dots and does not use it.
; WAITS: no.
; Entry: A, not used; the record of the spark. Exit: nothing.
    %at($D3FA6F, $D3FA6F)
EffectSparkSetSpeed:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    lda.b 5,s
    stz.b fp+3
    stz.b fp+5
    phx
    lda.w #$0004
    jsl EffectDoorRandomBelow
    inc a
    inc a
    plx
    sta.w spark_steps_left,x
    asl a
    asl a
    asl a
    asl a
    sta.b fp+1
    lda.w actor_script_flags,x
    and.w #$0003
    beq .L6
    dec a
    beq .L2
    dec a
    beq .L4
    lda.w #$FFF0
    sta.b fp+5
    clc
    adc.w actor_script_pos,x
    sec
    sbc.w actor_order,x
    bcs .L3
    eor.w #$FFFF
    inc a
.L1:
    cmp.w #$0020
    bcs .L8
    cmp.w #$0010
    bcc .L8
    inc.w spark_steps_left,x
    bra .L8
.L2:
    lda.w #$0010
    sta.b fp+5
    clc
    adc.w actor_script_pos,x
    sec
    sbc.w actor_order,x
    bcs .L1
    eor.w #$FFFF
    inc a
.L3:
    cmp.w #$0020
    bcs .L8
    cmp.w #$0010
    bcc .L8
    dec.w spark_steps_left,x
    bra .L8
.L4:
    lda.w #$FFF0
    sta.b fp+3
    clc
    adc.w actor_script_counters,x
    sec
    sbc.w actor_order_pose,x
    bcs .L7
    eor.w #$FFFF
    inc a
.L5:
    cmp.w #$0020
    bcs .L8
    cmp.w #$0010
    bcc .L8
    inc.w spark_steps_left,x
    bra .L8
.L6:
    lda.w #$0010
    sta.b fp+3
    clc
    adc.w actor_script_counters,x
    sec
    sbc.w actor_order_pose,x
    bcs .L5
    eor.w #$FFFF
    inc a
.L7:
    cmp.w #$0020
    bcs .L8
    cmp.w #$0010
    bcc .L8
    dec.w spark_steps_left,x
.L8:
    lda.b fp+3
    sta.w actor_kept_line,x
    lda.b fp+5
    sta.w actor_kept_x,x
    sta.b 5,s
    tsc
    clc
    adc.w #$0004
    tcs
    pla
    plp
    pld
    rts

; @routine D3:FB3F EffectSparkLayPiece
; WHAT IT DOES: Takes the next piece of the trail for the place the spark has reached, and turns
; the spark when its straight run is over.
; HOW: The 20 pieces are used in turn. The old and the new direction together choose one of 16
; rows of six pictures at DC:FD5A, a bend or a straight; the piece goes through the row.
; WAITS: no.
; Entry: the record of the spark. Exit: the same record; the piece.
    %at($D3FB3F, $D3FB3F)
EffectSparkLayPiece:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    stx.b fp+1
    lda.w actor_script_flags,x
    and.w #$0003
    sta.b fp+3
    lda.w actor_script_stack,x
    inc a
    cmp.w #$0014
    bcc .L1
    lda.w #$0000
.L1:
    sta.w actor_script_stack,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b fp+1
    sta.b fp+5
    dec.w spark_steps_left,x
    bne .L2
    jsr.w EffectSparkTurn
    lda.w actor_script_flags,x
    ldy.b fp+5
    sta.w record_head+10,y
    sta.b fp+3
    jsr.w EffectSparkSetSpeed
    bra .L3
.L2:
    lda.b fp+3
    asl a
    asl a
    ora.b fp+3
    sta.b fp+3
    ldy.b fp+5
    sta.w record_head+10,y
.L3:
    lda.b fp+3
    asl a
    clc
    adc.b fp+3
    asl a
    asl a
    clc
    adc.w #$FD5A
    sec
    sbc.w #$F800
    ldy.b fp+5
    sta.w record_head+6,y
    lda.w #$0006
    sta.w record_head+12,y
    ldx.b fp+1
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts
