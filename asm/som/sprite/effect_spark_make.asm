; Spell effects: the spark that runs in right angles to its target, effect number 6, spell $28:
; its record made and given back.
; 
; The record of one spark, $156 bytes: 20 pieces of 16 bytes, the trail, used in turn:
; +0 its sprite   +2 line   +4 place across   +6 its next picture, counted from DC:F800
; +8 frames until then   +10 the turn it was drawn for   +12 how many pictures are left
; then
; +$140 the target's line   +$142 its place across
; +$144 the spark's line   +$146 its place across
; +$148 dots a step down   +$14A dots a step to the right
; +$14C direction in bits 0 and 1: 0 right, 1 down, 2 left, 3 up; bits 2 and 3 the last one
; +$14E steps until the next turn   +$150 the piece that was laid last
; +$152 frames until the next step   +$154 what the spark does: 0 runs, 1 to 3 the flash
; at the target, 4 is over

; @routine D3:F8C2 EffectSparkMake
; WHAT IT DOES: Makes a spark that sets out from a given place for a target.
; HOW: Takes $156 cleared bytes and reads where the target stands. The angle's upper two bits are
; the first direction, 16 dots a step; the first turn comes after 2 to 5 steps. Each of the 20
; pieces gets a sprite in the colours of the effect's pictures. The direction is written behind
; the colours, into the sprite's line, where it does no harm.
; WAITS: no.
; Entry: the angle and the target's number, high and low; the record of the pictures; line and
; place across to start from, high and low. Exit: the record of the spark.
    %at($D3F8C2, $D3F8C2)
EffectSparkMake:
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
    sta.b fp+1
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b fp+5
    sty.b fp+6
    lda.w effect_colours_place,x
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$07
    sta.b fp+4
    ldx.w #$0156
    lda.b #$00
    jsl EffectDoorMemoryTake
    stx.b fp+2
    clc
    rep #$20
    txa
    adc.w #$0140
    tax
    sep #$20
    lda.b fp+1
    jsl EffectDoorActorPlace
    ldx.b fp+2
    lda.b fp+6
    sta.w actor_script_counters,x
    lda.b fp+7
    sta.w actor_script_pos,x
    lda.b #$01
    sta.w actor_script_stack+2,x
    lda.b #$04
    jsl EffectDoorRandomBelow
    inc a
    inc a
    ldx.b fp+2
    sta.w spark_steps_left,x
    lda.b fp+5
    sta.w actor_script_flags,x
    rep #$20
    and.w #$00FF
    beq .L1
    dec a
    beq .L2
    dec a
    beq .L3
    lda.w #$FFF0
    sta.w actor_kept_x,x
    bra .L4
.L1:
    lda.w #$0010
    sta.w actor_kept_line,x
    bra .L4
.L2:
    lda.w #$0010
    sta.w actor_kept_x,x
    bra .L4
.L3:
    lda.w #$FFF0
    sta.w actor_kept_line,x
.L4:
    lda.w #$0014
    sta.b fp+8
.L5:
    phx
    lda.w #$000F
    jsl EffectDoorSpriteTake
    lda.b fp+4
    sta.w record_head+1,x
    txa
    plx
    sta.w record_head,x
    clc
    txa
    adc.w #$0010
    tax
    dec.b fp+8
    bne .L5
    ldx.b fp+2
    tsc
    clc
    adc.w #$0009
    tcs
    plp
    pld
    rts

; @routine D3:F97F EffectSparkCloseFar
; WHAT IT DOES: Far door to the end of a spark.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the record of the spark. Exit: nothing.
    %at($D3F97F, $D3F97F)
EffectSparkCloseFar:
    jsr.w EffectSparkClose
    rtl

; @routine D3:F983 EffectSparkClose
; WHAT IT DOES: Gives back all that a spark had taken.
; HOW: The sprites of its 20 pieces, then the record.
; WAITS: no.
; Entry: the record of the spark. Exit: nothing.
    %at($D3F983, $D3F983)
EffectSparkClose:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    stx.b fp+3
    txy
    lda.w #$0014
    sta.b fp+1
.L1:
    ldx.w record_head,y
    phy
    jsl EffectDoorSpriteGive
    ply
    clc
    tya
    adc.w #$0010
    tay
    dec.b fp+1
    bne .L1
    ldx.b fp+3
    jsl EffectDoorMemoryGive
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts
