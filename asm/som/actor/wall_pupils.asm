; The pupils of the wall's eyes: they look at the target and do what the wall orders the eye to do.

; @routine C2:8138 EnemyWallLeftPupilUpdate
; WHAT IT DOES: Runs the state of the left eye's pupil.
; HOW: The state number ($94) picks the routine: start, watch, act.
; WAITS: no.
; Entry: self, the actor's record; spare, only passed on. Exit: true when the pupil may go.
    %at($C28138, $C28139)
EnemyWallLeftPupilUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyWallLeftPupilStateTable,x)

; @routine C2:8146 EnemyWallLeftPupilStart
; WHAT IT DOES: State 0: brings the pupil into play.
; HOW: Animation $11B, height 0; then state 1 at once.
; WAITS: no.
; Entry: nothing. Exit: true when the wall is gone.
    %at($C28146, $C28147)
EnemyWallLeftPupilStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$011B
    jsr.w ActorSetAnimation
    stz.w actor_altitude,x
    inc.w actor_state,x

; @routine C2:815D EnemyWallLeftPupilWatch
; WHAT IT DOES: State 1: looks at the target until the wall has an order for the left eye.
; HOW: An order is $B4 of the wall with bit 15. Its low byte is kept in the pupil's own $B4, the wall's is
; cleared, animation $11C starts and state 2 follows.
; WAITS: no.
; Entry: nothing. Exit: true when the wall is gone.
    %at($C2815D, $C2815B)
EnemyWallLeftPupilWatch:
    ldx.b actor_now
    jsr.w EnemyWallPupilPlace
    ldy.w actor_script_place,x
    lda.w actor_state,y
    cmp.w #$0006
    beq .L2
    ldy.w actor_script_place,x
    lda.w actor_start_routine,y
    bit.w #$8000
    beq .L1
    and.w #$00FF
    sta.w actor_start_routine,x
    inc.w actor_state,x
    lda.w #$011C
    jsr.w ActorSetAnimation
    lda.w #$0000
    sta.w actor_start_routine,y
.L1:
    clc
    rts
.L2:
    sec
    rts

; @routine C2:8191 EnemyWallLeftPupilAct
; WHAT IT DOES: State 2: when the opening animation is over, does what the wall has ordered.
; HOW: Back to state 1 with animation $11D, then the act.
; WAITS: no.
; Entry: spare, only passed on. Exit: false, the pupil stays.
    %at($C28191, $C2818F)
EnemyWallLeftPupilAct:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    dec.w actor_state,x
    lda.w #$011D
    jsr.w ActorSetAnimation
    lda.w actor_start_routine,x
    jsr.w EnemyWallLeftEyeOrder
.L1:
    clc
    rts

; @routine C2:81A9 EnemyWallLeftEyeOrder
; WHAT IT DOES: Does one of the left eye's three acts.
; HOW: A table of routines, four for each form of the wall ($42), the fourth never used. First form: the
; thing of kind $17, that of kind $0A, a spell on the wall; second form: $17, $10, the spell.
; WAITS: no.
; Entry: order, 0 to 2; self, the pupil's record; spare, only passed on. Exit: nothing.
    %at($C281A9, $C281A7)
EnemyWallLeftEyeOrder:
    asl a
    sta.b actor_scratch_1
    lda.w actor_variant,x
    asl a
    asl a
    asl a
    clc
    adc.b actor_scratch_1
    tax
    jmp.w (EnemyWallLeftEyeOrderTable,x)

; @routine C2:81B9 EnemyWallEyeSend17
; WHAT IT DOES: The left eye sends out the thing of kind $17 at the target.
; HOW: From 24 right of the eye.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C281B9, $C281B7)
EnemyWallEyeSend17:
    lda.w #$0018
    sta.b actor_scratch_1
    stz.b actor_scratch_2
    lda.w #$0017
    jsr.w EnemyWallEyeSend
    rts

; @routine C2:81C7 EnemyWallEyeSend0A
; WHAT IT DOES: The left eye sends out the thing of kind $0A at the target.
; HOW: From 24 right of the eye.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C281C7, $C281C5)
EnemyWallEyeSend0A:
    lda.w #$0018
    sta.b actor_scratch_1
    stz.b actor_scratch_2
    lda.w #$000A
    jsr.w EnemyWallEyeSend
    rts

; @routine C2:81D5 EnemyWallEyeCastOnWall
; WHAT IT DOES: The left eye casts spell $0B on the wall.
; HOW: The target is number 3 of the actors, the first boss. The caster is the eye, not its pupil.
; WAITS: no.
; Entry: spare, only passed on. Exit: nothing.
    %at($C281D5, $C281D3)
EnemyWallEyeCastOnWall:
    ldx.b actor_now
    lda.w actor_owner,x
    sta.b actor_scratch_1
    tax
    sep #$20
    lda.b #$0B
    sta.w actor_spell,x
    lda.b #$01
    sta.w actor_target_count,x
    stz.w cast_spell_spirit,x
    lda.b #$04
    sta.w actor_targets,x
    stz.w actor_targets+1,x
    stz.w actor_targets+2,x
    rep #$20
    jsl StatusDoorPairHit
    and.w #$00FF
    bne .L1
    lda.b actor_scratch_1
    and.w #$1FFF
    tax
    jsl low(EffectDoorCastSpell)
.L1:
    rts

; @routine C2:820D EnemyWallEyeSend10
; WHAT IT DOES: The left eye sends out the thing of kind $10 at the target.
; HOW: From 24 right of the eye.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2820D, $C2820B)
EnemyWallEyeSend10:
    lda.w #$0018
    sta.b actor_scratch_1
    stz.b actor_scratch_2
    lda.w #$0010
    jsr.w EnemyWallEyeSend
    rts

; @routine C2:821B EnemyWallRightPupilUpdate
; WHAT IT DOES: Runs the state of the right eye's pupil.
; HOW: The state number ($94) picks the routine: start, watch, act.
; WAITS: no.
; Entry: self, the actor's record; spare, only passed on. Exit: true when the pupil may go.
    %at($C2821B, $C28219)
EnemyWallRightPupilUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyWallRightPupilStateTable,x)

; @routine C2:8229 EnemyWallRightPupilStart
; WHAT IT DOES: State 0: brings the pupil into play.
; HOW: Animation $11B with the picture turned over, height 0; then state 1 at once.
; WAITS: no.
; Entry: nothing. Exit: true when the wall is gone.
    %at($C28229, $C28227)
EnemyWallRightPupilStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$011B
    jsr.w ActorSetAnimation
    lda.w actor_look,x
    ora.w #$0040
    sta.w actor_look,x
    stz.w actor_altitude,x
    inc.w actor_state,x

; @routine C2:8249 EnemyWallRightPupilWatch
; WHAT IT DOES: State 1: looks at the target until the wall has an order for the right eye.
; HOW: As the left one, but the order has bit 14.
; WAITS: no.
; Entry: nothing. Exit: true when the wall is gone.
    %at($C28249, $C28244)
EnemyWallRightPupilWatch:
    ldx.b actor_now
    jsr.w EnemyWallPupilPlace
    ldy.w actor_script_place,x
    lda.w actor_state,y
    cmp.w #$0006
    beq .L2
    ldy.w actor_script_place,x
    lda.w actor_start_routine,y
    bit.w #$4000
    beq .L1
    and.w #$00FF
    sta.w actor_start_routine,x
    inc.w actor_state,x
    lda.w #$011C
    jsr.w ActorSetAnimation
    lda.w #$0000
    sta.w actor_start_routine,y
.L1:
    clc
    rts
.L2:
    sec
    rts

; @routine C2:827D EnemyWallRightPupilAct
; WHAT IT DOES: State 2: when the opening animation is over, does what the wall has ordered.
; HOW: Back to state 1 with animation $11D, then the act.
; WAITS: no.
; Entry: spare, only passed on. Exit: false, the pupil stays.
    %at($C2827D, $C28278)
EnemyWallRightPupilAct:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    dec.w actor_state,x
    lda.w #$011D
    jsr.w ActorSetAnimation
    lda.w actor_start_routine,x
    jsr.w EnemyWallRightEyeOrder
.L1:
    clc
    rts

; @routine C2:8295 EnemyWallRightEyeOrder
; WHAT IT DOES: Does one of the right eye's two acts.
; HOW: A table of routines, two for each form of the wall ($42), each a spell: $08 or $06, then $13 or $08.
; WAITS: no.
; Entry: order, 0 or 1; self, the pupil's record; spare, only passed on. Exit: nothing.
    %at($C28295, $C28290)
EnemyWallRightEyeOrder:
    asl a
    sta.b actor_scratch_1
    lda.w actor_variant,x
    asl a
    asl a
    clc
    adc.b actor_scratch_1
    tax
    jmp.w (EnemyWallRightEyeOrderTable,x)

; @routine C2:82A4 EnemyWallEyeCast08
; WHAT IT DOES: The right eye casts spell $08 on the target.
; HOW: The first form, order 0.
; WAITS: no.
; Entry: spare, only passed on. Exit: nothing.
    %at($C282A4, $C2829F)
EnemyWallEyeCast08:
    lda.w #$0008
    jsr.w EnemyWallEyeCastOnTarget
    rts

; @routine C2:82AB EnemyWallEyeCast06
; WHAT IT DOES: The right eye casts spell $06 on the target.
; HOW: The first form, order 1.
; WAITS: no.
; Entry: spare, only passed on. Exit: nothing.
    %at($C282AB, $C282A6)
EnemyWallEyeCast06:
    lda.w #$0006
    jsr.w EnemyWallEyeCastOnTarget
    rts

; @routine C2:82B2 EnemyWallEyeCast13
; WHAT IT DOES: The right eye casts spell $13 on the target.
; HOW: The second form, order 0.
; WAITS: no.
; Entry: spare, only passed on. Exit: nothing.
    %at($C282B2, $C282AD)
EnemyWallEyeCast13:
    lda.w #$0013
    jsr.w EnemyWallEyeCastOnTarget
    rts

; @routine C2:82B9 EnemyWallEyeCast08Second
; WHAT IT DOES: The right eye casts spell $08 on the target.
; HOW: The second form, order 1.
; WAITS: no.
; Entry: spare, only passed on. Exit: nothing.
    %at($C282B9, $C282B4)
EnemyWallEyeCast08Second:
    lda.w #$0008
    jsr.w EnemyWallEyeCastOnTarget
    rts

; @routine C2:82C0 EnemyWallEyeSend
; WHAT IT DOES: Sends out a thing from the eye this pupil belongs to at the target.
; HOW: Clears $5A of the pupil, hands the kind with the eye's record to the main program and then makes the
; thing with the pupil's target.
; WAITS: no.
; Entry: kind, the number of the thing; how far right and below it starts is at $0295 and $0297. Exit:
; nothing.
    %at($C282C0, $C282BB)
EnemyWallEyeSend:
    sta.b multiply_a
    ldx.b actor_now
    sep #$20
    stz.w actor_has_hit,x
    rep #$20
    lda.w actor_owner,x
    tax
    lda.b multiply_a
    jsl StatusDoorActorSetKind
    ldx.b actor_now
    ldy.w actor_nearest_hero,x
    lda.w actor_owner,x
    tax
    lda.b multiply_a
    jsr.w EnemyMakeSpellActor
    rts

; @routine C2:82E4 EnemyWallEyeCastOnTarget
; WHAT IT DOES: The eye this pupil belongs to casts a spell on the eye's target.
; HOW: Fills in the spell, one target and its number plus 1, and asks for the cast.
; WAITS: no.
; Entry: spell, its number; spare, only passed on. Exit: nothing.
    %at($C282E4, $C282DF)
EnemyWallEyeCastOnTarget:
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.w actor_owner,x
    sta.b actor_scratch_1
    tax
    sep #$20
    lda.b actor_scratch_2
    sta.w actor_spell,x
    lda.b #$01
    sta.w actor_target_count,x
    stz.w cast_spell_spirit,x
    lda.w actor_nearest_hero,x
    inc a
    sta.w actor_targets,x
    stz.w actor_targets+1,x
    stz.w actor_targets+2,x
    rep #$20
    ldx.b actor_scratch_1
    jsl StatusDoorPairHit
    and.w #$00FF
    bne .L1
    lda.b actor_scratch_1
    and.w #$1FFF
    tax
    jsl low(EffectDoorCastSpell)
.L1:
    rts

; @routine C2:8322 EnemyWallPupilPlace
; WHAT IT DOES: Puts a pupil in its eye, moved to the side the target is on.
; HOW: 24 right of the eye, or left if the eye is the turned one, and 18 below. Target and direction are
; copied from the eye. The direction, in 256 steps, gives an angle of $400 steps whose cosine divided by 32
; moves the pupil left or right by up to 8.
; WAITS: no.
; Entry: self, the pupil's record. Exit: the pupil's record.
    %at($C28322, $C2831D)
EnemyWallPupilPlace:
    ldy.w actor_owner,x
    lda.w actor_look,y
    bit.w #$0040
    bne .L1
    lda.w actor_map_x,y
    clc
    adc.w #$0018
    sta.w actor_map_x,x
    bra .L2
.L1:
    lda.w actor_map_x,y
    sec
    sbc.w #$0018
    sta.w actor_map_x,x
.L2:
    lda.w actor_map_y,y
    clc
    adc.w #$0012
    sta.w actor_map_y,x
    lda.w actor_nearest_hero,y
    sta.w actor_nearest_hero,x
    lda.w actor_hero_direction,y
    sta.w actor_hero_direction,x
    asl a
    asl a
    jsr.w ActorCosine
    sta.b multiply_a
    lda.w #$0020
    sta.b multiply_b
    jsr.w ActorDivideSignedWords
    ldx.b actor_now
    lda.w actor_map_x,x
    clc
    adc.b product_low
    sta.w actor_map_x,x
    rts

; The jump table of EnemyWallLeftPupilUpdate.
    %at($C28140, $C28141)
EnemyWallLeftPupilStateTable:
    dw lo16(EnemyWallLeftPupilStart)
    dw lo16(EnemyWallLeftPupilWatch)
    dw lo16(EnemyWallLeftPupilAct)

; The jump table of EnemyWallRightPupilUpdate.
    %at($C28223, $C28221)
EnemyWallRightPupilStateTable:
    dw lo16(EnemyWallRightPupilStart)
    dw lo16(EnemyWallRightPupilWatch)
    dw lo16(EnemyWallRightPupilAct)

; The jump table of EnemyWallRightEyeOrder.
    %at($C2EFDC, $C2F000)
EnemyWallRightEyeOrderTable:
    dw lo16(EnemyWallEyeCast08)
    dw lo16(EnemyWallEyeCast06)
    dw lo16(EnemyWallEyeCast13)
    dw lo16(EnemyWallEyeCast08Second)

; The jump table of EnemyWallLeftEyeOrder.
    %at($C2EFE4, $C2F008)
EnemyWallLeftEyeOrderTable:
    dw lo16(EnemyWallEyeSend17)
    dw lo16(EnemyWallEyeSend0A)
    dw lo16(EnemyWallEyeCastOnWall)
    dw lo16(ActorDoorBigSetup)
    dw lo16(EnemyWallEyeSend17)
    dw lo16(EnemyWallEyeSend10)
    dw lo16(EnemyWallEyeCastOnWall)
    dw lo16(ActorDoorBigSetup)
