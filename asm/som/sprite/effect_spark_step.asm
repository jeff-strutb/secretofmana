; Spell effects: one frame of the spark of effect number 6. Its record is described where it is
; made.

; @routine D3:F9B8 EffectSparkDrawTrail
; WHAT IT DOES: Brings the pictures of the spark's trail on by a frame.
; HOW: A piece whose wait has run out shows its next picture. Pictures follow each other every
; frame, but with three left the piece waits 32 frames. After the last one it stays as it is.
; The original counts the pieces it drew and hands the count back; nobody reads it.
; WAITS: no.
; Entry: the record of the spark. Exit: nothing.
    %at($D3F9B8, $D3F9B8)
EffectSparkDrawTrail:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    stz.b fp+5
    lda.w #$0014
    sta.b fp+1
.L1:
    dec.w record_head+8,x
    bne .L2
    inc.b fp+5
    txy
    ldx.w record_head+6,y
    lda.w record_head+2,y
    pha
    lda.w record_head+4,y
    pha
    sty.b fp+3
    jsl EffectDoorPieceDraw
    txa
    ldx.b fp+3
    sta.w record_head+6,x
    ply
    ply
    dec.w record_head+12,x
    beq .L2
    lda.w #$0001
    sta.w record_head+8,x
    lda.w record_head+12,x
    cmp.w #$0003
    bne .L2
    lda.w #$0020
    sta.w record_head+8,x
.L2:
    clc
    txa
    adc.w #$0010
    tax
    tax
    dec.b fp+1
    bne .L1
    lda.b fp+5
    sta.b 5,s
    tsc
    clc
    adc.w #$0004
    tcs
    pla
    plp
    pld
    rts

; @routine D3:FBB6 EffectSparkArrive
; WHAT IT DOES: Takes the last piece of the trail when the spark is at its target, and stops it.
; HOW: One of two sets of four rows at DC:FE1A and DC:FE3A, four pictures for each direction: the
; second while the target is still ahead, the first once it was passed. The speeds become 0, and
; after 120 frames the flash follows.
; WAITS: no.
; Entry: the record of the spark. Exit: the piece.
    %at($D3FBB6, $D3FBB6)
EffectSparkArrive:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0008
    tcd
    tcs
    stx.b fp+1
    ldy.w #$FE3A
    lda.w actor_script_flags,x
    bit.w #$0001
    beq .L1
    lda.w actor_script_pos,x
    sec
    sbc.w actor_order,x
    bra .L2
.L1:
    lda.w actor_script_counters,x
    sec
    sbc.w actor_order_pose,x
.L2:
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    xba
    eor.w actor_script_flags,x
    and.w #$0002
    bne .L3
    ldy.w #$FE1A
.L3:
    sty.b fp+7
    lda.w actor_script_flags,x
    and.w #$0003
    asl a
    asl a
    asl a
    clc
    adc.b fp+7
    sta.b fp+7
    lda.w actor_script_stack,x
    inc a
    cmp.w #$0014
    bcc .L4
    lda.w #$0000
.L4:
    sta.w actor_script_stack,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b fp+1
    tay
    lda.w actor_script_flags,x
    sta.w record_head+10,y
    lda.b fp+7
    sec
    sbc.w #$F800
    sta.w record_head+6,y
    lda.w #$0004
    sta.w record_head+12,y
    stz.w actor_kept_line,x
    stz.w actor_kept_x,x
    lda.w #$0078
    sta.w actor_script_stack+2,x
    inc.w actor_script_stack+4,x
    tsc
    clc
    adc.w #$0008
    tcs
    plp
    pld
    rts

; @routine D3:FC44 EffectSparkRun
; WHAT IT DOES: Moves the spark one step on and leaves a piece of its trail there.
; HOW: Adds the speeds. Less than 16 dots from the target both ways it has arrived and lays its
; last piece, else the next one; the piece gets the place and is drawn in the same frame.
; WAITS: no.
; Entry: X, the jump's offset, not used; the record of the spark. Exit: the record.
    %at($D3FC44, $D3FC44)
EffectSparkRun:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    tyx
    stz.b fp+1
    lda.w actor_script_counters,x
    clc
    adc.w actor_kept_line,x
    sta.w actor_script_counters,x
    sec
    sbc.w actor_order_pose,x
    bcs .L1
    eor.w #$FFFF
    inc a
.L1:
    cmp.w #$0010
    bcs .L2
    inc.b fp+1
.L2:
    lda.w actor_script_pos,x
    clc
    adc.w actor_kept_x,x
    sta.w actor_script_pos,x
    sec
    sbc.w actor_order,x
    bcs .L3
    eor.w #$FFFF
    inc a
.L3:
    cmp.w #$0010
    bcs .L4
    ldy.b fp+1
    beq .L4
    jsr.w EffectSparkArrive
    bra .L5
.L4:
    jsr.w EffectSparkLayPiece
.L5:
    lda.w actor_script_counters,x
    sta.w record_head+4,y
    lda.w actor_script_pos,x
    sta.w record_head+2,y
    lda.w #$0001
    sta.w record_head+8,y
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine D3:FCA7 EffectSparkFlash
; WHAT IT DOES: Plays the sound of the hit and begins the flash.
; HOW: Sound $C1; then the blending register is set to add to the first two backgrounds, for a
; frame. Original bug: the sound's side is read with the jump's offset in place of the record, so
; it comes from $7E:0144 and not from the target's place across.
; WAITS: as the sound program's call does.
; Entry: the jump's offset, the record of the spark. Exit: the record.
    %at($D3FCA7, $D3FCA7)
EffectSparkFlash:
    phd
    php
    rep #$20
    sep #$20
    phy
    lda.w actor_order_pose,x
    xba
    lda.b #$C1
    jsl EffectDoorSound
    lda.b #$31
    jsl EffectDoorRegisterTake
    lda.b #$03
    sta.w record_head+2,x
    jsl EffectDoorRegisterAdd
    plx
    lda.b #$01
    sta.w actor_script_stack+2,x
    inc.w actor_script_stack+4,x
    plp
    pld
    rts

; @routine D3:FCD3 EffectSparkFlashBack
; WHAT IT DOES: Goes on with the flash: darkens where it had lightened.
; HOW: The blending register is set to subtract from the first two backgrounds.
; WAITS: no.
; Entry: the record of the spark. Exit: the record.
    %at($D3FCD3, $D3FCD3)
EffectSparkFlashBack:
    phd
    php
    rep #$20
    sep #$20
    phy
    lda.b #$31
    jsl EffectDoorRegisterTake
    lda.b #$83
    sta.w record_head+2,x
    jsl EffectDoorRegisterAdd
    plx
    lda.b #$01
    sta.w actor_script_stack+2,x
    inc.w actor_script_stack+4,x
    plp
    pld
    rts

; @routine D3:FCF5 EffectSparkFinish
; WHAT IT DOES: Marks the spark as over.
; HOW: What it does becomes 4, which the step tells to its caller. A wait of 0 is 65536 frames.
; WAITS: no.
; Entry: the record of the spark. Exit: the record.
    %at($D3FCF5, $D3FCF5)
EffectSparkFinish:
    phd
    php
    rep #$20
    sep #$20
    tyx
    stz.w actor_script_stack+2,x
    inc.w actor_script_stack+4,x
    plp
    pld
    rts

; @routine D3:FD0D EffectSparkStepFar
; WHAT IT DOES: Far door to one frame of a spark.
; HOW: A call and a far return.
; WAITS: as the step does.
; Entry: the record of the spark. Exit: 0 when it is over, else $FFFF.
    %at($D3FD0D, $D3FD0D)
EffectSparkStepFar:
    jsr.w EffectSparkStep
    rtl

; @routine D3:FD11 EffectSparkStep
; WHAT IT DOES: One frame of a spark.
; HOW: When its wait has run out, it does what it is at: run, flash, flash back or finish; a wait
; of 2 frames is set first, which the others but the running change. The trail is drawn in every
; frame.
; WAITS: no, but for the sound of the hit.
; Entry: the record of the spark. Exit: 0 when it is over, else $FFFF.
    %at($D3FD11, $D3FD11)
EffectSparkStep:
    phd
    php
    rep #$20
    dec.w actor_script_stack+2,x
    bne .L1
    lda.w #$0002
    sta.w actor_script_stack+2,x
    txy
    lda.w actor_script_stack+4,x
    asl a
    tax
    jsr.w (EffectSparkStepTable,x)
.L1:
    phx
    jsr.w EffectSparkDrawTrail
    plx
    lda.w actor_script_stack+4,x
    and.w #$0004
    beq .L2
    lda.w #$FFFF
.L2:
    eor.w #$FFFF
    plp
    pld
    rts

; The jump table of EffectSparkStep.
    %at($D3FD05, $D3FD05)
EffectSparkStepTable:
    dw lo16(EffectSparkRun)
    dw lo16(EffectSparkFlash)
    dw lo16(EffectSparkFlashBack)
    dw lo16(EffectSparkFinish)
