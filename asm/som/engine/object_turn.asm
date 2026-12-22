; What has befallen an object since its last turn, and the running of the effect it is under.

; @routine C1:8089 ObjectTurnRules
; WHAT IT DOES: Asks the fighting rules what has happened to an object, unless the fight stands still.
; HOW: Not while $52, $FF, bit 7 of $F1 or bit 2 of $E8 is set, and not for the actor an event has in
; hand: of the enemies the one at $3A, of the heroes the led one. An enemy has its turn only with bit 7
; of $ED set.
; WAITS: as ObjectTurnBefell does.
; Entry: the high byte of a, the object's record, y and the overflow flag, all handed back when nothing
; is done. Exit: those, or what ObjectTurnBefell makes of them; the flag is bit 6 of $ED once that was read.
    %at($C18089, $C18089)
ObjectTurnRules:
    sep #$20
    lda.b logo_stage
    ora.b leave_state
    bne .L3
    lda.b hold_marks
    bmi .L3
    lda.b map_arrival_kind
    and.b #$04
    bne .L3
    lda.b event_state
    beq .L2
    cpx.w #$0600
    bcc .L1
    cpx.b event_object
    bne .L2
    beq .L3
.L1:
    cpx.b led_hero
    beq .L3
.L2:
    bit.b map_has_fights
    bmi .L4
    cpx.w #$0600
    bcc .L4
.L3:
    rtl
.L4:
    lda.b #$00

; @routine C1:80BA ObjectTurnBefell
; WHAT IT DOES: Has the fighting rules settle what happened to an actor and shows it.
; HOW: The rules answer with a kind in the low byte of A, a value in its high byte, one in X and one in Y.
; 1: the number Y over its head in the colours X. 2: the animation in the high byte, from the common
; list, with the speed taken away and the running animation forgotten. 3: the heroes' health is written
; anew. 4: the low four bits of X are changes that C1:939C sees to.
; WAITS: for kind 3, and for a hero's number, until the vertical blank interrupt has cleared bit 1 of $EC.
; Entry: a number for the rules, the actor's record, y and the overflow flag. Exit: what the last step
; leaves in a and y, the record, the overflow flag.
    %at($C180BA, $C180BA)
ObjectTurnBefell:
    phx
    jsl StatusDoorActorStruck
    sep #$20
    cmp.b #$00
    beq .L5
    cmp.b #$01
    bne .L1
    txa
    plx
    sta.w object_effect_colours,x
    sty.b work_o
    jsr.w EffectNumberStart
    rtl
.L1:
    cmp.b #$02
    bne .L2
    plx
    xba
    ora.b #$80
    sta.w object_animation,x
    jsr.w ObjectDropAttack
    lda.b #$40
    sta.w object_deed,x
    stz.w object_speed_x,x
    stz.w object_speed_y,x
    lda.b #$FF
    sta.w object_animated,x
    rtl
.L2:
    cmp.b #$03
    bne .L4
    jsr.w ScreenHealthShow
    rep #$10
    plx
.L3:
    rtl
.L4:
    cmp.b #$04
    bne .L5
    txa
    plx
    bit.b #$0F
    beq .L3
    jsr.w ObjectConditionChanged
    rtl
.L5:
    plx
    rtl

; @routine C1:833A ObjectEffectMove
; WHAT IT DOES: One frame of the effect an object is under. A number over the head swings up and down,
; less each time, then its digits close up and it goes; spells go on in routines of their own.
; HOW: The kind is in the top three bits of $E060: $E0 shots, $C0 a spell on its target, $40 a number,
; others nothing. A number's record: $E11C pace, $E11D height of the swing, $E11E its phase, $E11F time
; left once it has come to rest. The height is a quarter sine wave of 128 steps mirrored for the second
; half, times $E11D; the whole number goes up by it and the outer digits lie a half and a quarter of it
; lower. When the phase comes round to 0 the pace doubles and the height halves; under 2 the time starts
; at $FF and goes down by 7. From below $38 on the outer digits move towards the middle one. At the end
; the effect is cleared, the held weapon gets its colours back and the list of tiles is emptied; an
; enemy, with bit 7 of $5C set, only gets 1 in $E001.
; WAITS: no.
; Entry: the object's record and y. Exit: y as it is left.
    %at($C1833A, $C1833A)
ObjectEffectMove:
    sep #$20
    lda.w object_effect,x
    and.b #$E0
    cmp.b #$40
    beq .L3
    cmp.b #$E0
    bne .L1
    jsr.w MagicShotsMove
    rtl
.L1:
    cmp.b #$C0
    bne .L2
    jsr.w MagicLandedMove
.L2:
    rtl
.L3:
    lda.w object_free_pause_left,x
    bne .L4
    lda.w object_free_pause,x
    clc
    adc.w object_free_speed_x,x
    sta.w object_free_pause,x
    bne .L5
    asl.w object_free_speed_x,x
    lda.w object_free_speed_y,x
    lsr a
    sta.w object_free_speed_y,x
    cmp.b #$02
    bcs .L5
    lda.b #$FF
.L4:
    sec
    sbc.b #$07
    sta.w object_free_pause_left,x
    bcc .L11
    bra .L8
    %at($C18381, $C18381)
.L5:
    lda.w object_free_pause,x
    bpl .L6
    eor.b #$FF
.L6:
    rep #$20
    and.w #$007F
    asl a
    asl a
    phx
    tax
    lda.l bank0(quarter_sine),x
    plx
    cmp.w #$0100
    sep #$20
    bcc .L7
    lda.b #$FF
.L7:
    sta.l WRMPYA
    lda.w object_free_speed_y,x
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    xba
    pha
    and.w #$00FF
    eor.w #$FFFF
    inc a
    sta.w object_free_y,x
    lda.w object_height,x
    and.w #$007F
    clc
    adc.w object_free_y,x
    sta.w object_free_y,x
    pla
    sep #$20
    lsr a
    sta.w object_held_list_made+1,x
    lsr a
    sta.w object_held_list_made+9,x
    jsr.w EffectNumberColours
    rtl
.L8:
    cmp.b #$38
    bcs .L10
    lda.w object_held_list_made,x
    cmp.w object_held_list_made+4,x
    beq .L9
    inc.w object_held_list_made,x
.L9:
    lda.w object_held_list_made+8,x
    cmp.w object_held_list_made+4,x
    beq .L10
    dec.w object_held_list_made+8,x
.L10:
    jsr.w EffectNumberColours
    rtl
.L11:
    sep #$20
    stz.w object_new_frame,x
    stz.w object_hit_by,x
    stz.w object_effect,x
    stz.w object_held_pieces,x
    bit.b boss_flags
    bpl .L12
    cpx.w #$0600
    bcc .L12
    lda.b #$01
    sta.w object_effect_done,x
    rtl
.L12:
    lda.b #$01
    sta.w object_new_frame,x
    stx.b object_now
    jsl low(EffectColoursOfWeapon)
    jsr.w EffectTilesEmpty
    rtl
