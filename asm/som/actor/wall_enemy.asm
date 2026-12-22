; The wall that comes down on the characters: the wall itself, its turns with the two eyes and its fall.

; @routine C2:7AF4 EnemyWallUpdate
; WHAT IT DOES: Runs the wall for this frame: its fall, then its state.
; HOW: The state number ($94) picks the routine: start, wait, next turn, act, two steps of the end, gone.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the wall is done.
    %at($C27AF4, $C27AFD)
EnemyWallUpdate:
    jsr.w EnemyWallFall
    ldx.b actor_now
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyWallStateTable,x)

; @routine C2:7B0F EnemyWallStart
; WHAT IT DOES: State 0: brings the wall into play and makes its two eyes and the two pictures over them.
; HOW: Animation $121, everything it counts at 0, no speed, size number 6, the nearest character as target.
; The eyes keep the wall's record in $B0; the pictures keep their eye there and the wall in $B2. All get the
; wall's form ($42). If no actor is free the maker hands back 9 in place of a record and the words go to
; $7E:00B9 and its like. Then state 1 at once.
; WAITS: no.
; Entry: nothing. Exit: false, the wall stays.
    %at($C27B0F, $C27B18)
EnemyWallStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    inc.w actor_state,x
    lda.w #$0121
    jsr.w ActorSetAnimation
    stz.w actor_owner,x
    stz.w actor_script_place,x
    stz.w actor_start_routine,x
    stz.w actor_move_choice,x
    stz.w actor_attack_choice,x
    stz.w actor_speed_x,x
    stz.w actor_speed_y,x
    lda.w #$0006
    sta.w actor_body_size,x
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorSetAttackWait
    lda.w actor_variant,x
    sta.b actor_scratch_3
    ldy.w #$1801
    ldx.w #lo16(EnemyWallLeftEyeUpdate)
    jsr.w ActorMake
    lda.b actor_now
    sta.w actor_owner,x
    lda.b actor_scratch_3
    sta.w actor_variant,x
    lda.w #$0001
    sta.w actor_hit_points,x
    stx.b actor_scratch_1
    ldy.w #$1801
    ldx.w #lo16(EnemyWallRightEyeUpdate)
    jsr.w ActorMake
    lda.b actor_now
    sta.w actor_owner,x
    lda.b actor_scratch_3
    sta.w actor_variant,x
    lda.w #$0001
    sta.w actor_hit_points,x
    stx.b actor_scratch_2
    ldy.w #$2A29
    ldx.w #lo16(EnemyWallLeftLidUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_owner,x
    lda.b actor_scratch_3
    sta.w actor_variant,x
    lda.b actor_now
    sta.w actor_script_place,x
    ldy.w #$2A29
    ldx.w #lo16(EnemyWallRightLidUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_2
    sta.w actor_owner,x
    lda.b actor_scratch_3
    sta.w actor_variant,x
    lda.b actor_now
    sta.w actor_script_place,x

; @routine C2:7BAE EnemyWallWait
; WHAT IT DOES: State 1: waits 60 frames before the wall begins.
; HOW: The frame count is $96 of the record; it starts over for the next state.
; WAITS: no.
; Entry: nothing. Exit: false, the wall stays.
    %at($C27BAE, $C27BB4)
EnemyWallWait:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$003C
    bcc .L1
    inc.w actor_state,x
    stz.w actor_frames,x
.L1:
    clc
    rts

; @routine C2:7BC0 EnemyWallWatch
; WHAT IT DOES: State 2: the wall watches its character until it is time for the next turn.
; HOW: The direction to him, in 256 steps, goes to $AB each frame. When the count $AD is up to the actor's
; own waiting time ($2D) the waiting time is worked out anew, the nearest character becomes the target and
; state 3 follows. A beaten wall stops and goes to state 4. $B6 is read and compared with 0 to no end.
; WAITS: no.
; Entry: nothing. Exit: false, the wall stays.
    %at($C27BC0, $C27BC6)
EnemyWallWatch:
    sep #$20
    lda.w rules_flags
    and.b #$7F
    sta.w rules_flags
    rep #$20
    ldx.b actor_now
    lda.w actor_conditions,x
    bmi .L3
    lda.w actor_nearest_hero,x
    jsr.w ActorHeroDirection256
    ldx.b actor_now
    sta.w actor_hero_direction,x
    lda.w actor_rested,x
    cmp.w actor_pause,x
    bcc .L2
    inc.w actor_state,x
    stz.w actor_rested,x
    jsr.w ActorSetAttackWait
    lda.w actor_move_choice,x
    bne .L1
.L1:
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
.L2:
    clc
    rts
.L3:
    lda.w #$0004
    sta.w actor_state,x
    stz.w actor_speed_y_part,x
    stz.w actor_speed_y,x
    clc
    rts

; @routine C2:7C0C EnemyWallAct
; WHAT IT DOES: State 3: the wall or one of its eyes takes its turn, then the watching goes on.
; HOW: Back to state 2 after the turn.
; WAITS: no.
; Entry: nothing. Exit: false, the wall stays.
    %at($C27C0C, $C27C12)
EnemyWallAct:
    sep #$20
    lda.w rules_flags
    and.b #$7F
    sta.w rules_flags
    rep #$20
    ldx.b actor_now
    jsr.w EnemyWallNextTurn
    dec.w actor_state,x
    clc
    rts

; @routine C2:7C22 EnemyWallEnd
; WHAT IT DOES: State 6: the last of the wall's end, and the event that follows the fight.
; HOW: Goes on with the end every boss has; when that is done it starts the event in $72, if there is one.
; WAITS: no.
; Entry: nothing. Exit: true when the wall is done.
    %at($C27C22, $C27C28)
EnemyWallEnd:
    ldx.b actor_now
    stz.w actor_speed_y_part,x
    jsr.w EnemyDefeatVanish
    bcc .L2
    ldx.b actor_now
    lda.w actor_end_event,x
    beq .L1
if !JP == 0
    jsr.w EnemyStartEvent
else
    jsl low(EventDoorStart)
endif
.L1:
    sec
.L2:
    rts

; @routine C2:7C38 EnemyWallNextTurn
; WHAT IT DOES: Gives the turn to the next of the three, the wall, its left eye and its right eye.
; HOW: $B0 goes round 0, 1, 2; one that is beaten is passed over. A beaten wall does nothing. The records
; looked at are the first three from $E600 on, so the wall must be the first boss.
; WAITS: no.
; Entry: self, the wall's record. Exit: the wall's record.
    %at($C27C38, $C27C3F)
EnemyWallNextTurn:
    lda.w actor_conditions,x
    bpl .L1
    rts
.L1:
    inc.w actor_owner,x
    lda.w actor_owner,x
    cmp.w #$0003
    bcc .L2
    stz.w actor_owner,x
.L2:
    lda.w actor_owner,x
    xba
    asl a
    clc
    adc.w #$E600
    tay
    lda.w actor_conditions,y
    bmi .L1
    jsr.w EnemyWallTakeTurn
    rts

; @routine C2:7C5F EnemyWallTakeTurn
; WHAT IT DOES: Runs the turn of the one whose turn it is.
; HOW: $B0 picks the routine: the wall, the left eye, the right eye.
; WAITS: no.
; Entry: self, the wall's record; spare, a byte only passed on. Exit: the wall's record.
    %at($C27C5F, $C27C66)
EnemyWallTakeTurn:
    lda.w actor_owner,x
    asl a
    tax
    jmp.w (EnemyWallTurnTable,x)

; @routine C2:7C6D EnemyWallTurnLeft
; WHAT IT DOES: Tells the left eye to act.
; HOW: One of three acts by chance goes to $B4 with bit 15, which the left eye waits for. The wall starts
; animation $12F.
; WAITS: no.
; Entry: nothing. Exit: the wall's record.
    %at($C27C6D, $C27C74)
EnemyWallTurnLeft:
    lda.w #$0002
    jsr.w ActorRandom
    ora.w #$8000
    ldx.b actor_now
    sta.w actor_start_routine,x
    lda.w #$012F
    jsr.w ActorSetAnimation
    stz.w actor_script_place,x
    rts

; @routine C2:7C85 EnemyWallTurnRight
; WHAT IT DOES: Tells the right eye to act.
; HOW: One of two acts by chance goes to $B4 with bit 14, which the right eye waits for. The wall starts
; animation $12F.
; WAITS: no.
; Entry: nothing. Exit: the wall's record.
    %at($C27C85, $C27C8C)
EnemyWallTurnRight:
    lda.w #$0001
    jsr.w ActorRandom
    ora.w #$4000
    ldx.b actor_now
    sta.w actor_start_routine,x
    lda.w #$012F
    jsr.w ActorSetAnimation
    stz.w actor_script_place,x
    rts

; @routine C2:7C9D EnemyWallTurnOwn
; WHAT IT DOES: The wall's own turn.
; HOW: The form ($42) picks one of two routines.
; WAITS: no.
; Entry: spare, a byte only passed on. Exit: the wall's record.
    %at($C27C9D, $C27CA4)
EnemyWallTurnOwn:
    ldx.b actor_now
    lda.w actor_variant,x
    asl a
    tax
    jmp.w (EnemyWallTurnFormTable,x)

; @routine C2:7CAB EnemyWallTurnFirstForm
; WHAT IT DOES: The first form's own turn: looks after its eyes, and starts to fall once it has none.
; HOW: With one eye down, one time in three it casts spell $21 on it. With both down it counts its turns in
; $B2; at the third animation $120 starts and the speed downwards becomes half a dot a frame.
; WAITS: no.
; Entry: spare, only passed on to the spell. Exit: the wall's record.
    %at($C27CAB, $C27CB2)
EnemyWallTurnFirstForm:
    ldx.b actor_now
    lda.w second_enemy_conditions
    and.w third_enemy_conditions
    bmi .L3
    lda.w second_enemy_conditions
    bpl .L1
    lda.w #$0002
    jsr.w ActorRandom
    bne .L2
    lda.w #$0005
    sta.b actor_scratch_1
    jsr.w EnemyWallCastOnEye
    bra .L2
.L1:
    lda.w third_enemy_conditions
    bpl .L2
    lda.w #$0002
    jsr.w ActorRandom
    bne .L2
    lda.w #$0006
    sta.b actor_scratch_1
    jsr.w EnemyWallCastOnEye
.L2:
    ldx.b actor_now
    lda.w #$012F
    jsr.w ActorSetAnimation
    rts
.L3:
    lda.w actor_script_place,x
    bne .L4
    inc.w actor_script_place,x
    rts
.L4:
    inc.w actor_script_place,x
    lda.w actor_script_place,x
    cmp.w #$0003
    bne .L5
    lda.w #$0120
    jsr.w ActorSetAnimation
    lda.w #$8000
    sta.w actor_speed_y_part,x
.L5:
    rts

; @routine C2:7D0B EnemyWallTurnSecondForm
; WHAT IT DOES: The second form's own turn: looks after its eyes, and attacks by itself once it has none.
; HOW: With one eye down, one time in three it casts spell $21 on it. With both down $B6 is marked with $FFFF
; and one of two attacks follows. This form never falls.
; WAITS: no.
; Entry: spare, only passed on to the spell. Exit: the wall's record.
    %at($C27D0B, $C27D12)
EnemyWallTurnSecondForm:
    ldx.b actor_now
    lda.w second_enemy_conditions
    and.w third_enemy_conditions
    bmi .L3
    lda.w second_enemy_conditions
    bpl .L1
    lda.w #$0002
    jsr.w ActorRandom
    bne .L2
    lda.w #$0005
    sta.b actor_scratch_1
    jsr.w EnemyWallCastOnEye
    bra .L2
.L1:
    lda.w third_enemy_conditions
    bpl .L2
    lda.w #$0002
    jsr.w ActorRandom
    bne .L2
    lda.w #$0006
    sta.b actor_scratch_1
    jsr.w EnemyWallCastOnEye
.L2:
    ldx.b actor_now
    lda.w #$012F
    jsr.w ActorSetAnimation
    rts
.L3:
    ldx.b actor_now
    lda.b word_ones
    sta.w actor_move_choice,x
    lda.w #$012F
    jsr.w ActorSetAnimation
    jsr.w EnemyWallAttack
    rts

; @routine C2:7D5B EnemyWallAttack
; WHAT IT DOES: Sends something at a character: the farthest or the nearest, by chance.
; HOW: One time in two the farthest character is the target; nearer than 8 steps of 16 the thing of kind $1C
; goes at him, and bit 0 of $B8 changes over either way. Else the nearest is the target and kind $1E goes.
; WAITS: no.
; Entry: nothing. Exit: the wall's record.
    %at($C27D5B, $C27D62)
EnemyWallAttack:
    lda.w #$0001
    jsr.w ActorRandom
    bne .L2
    ldx.b actor_now
    jsr.w ActorFindFarthestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0008
    bcs .L1
    stz.b actor_scratch_1
    stz.b actor_scratch_2
    ldy.w actor_nearest_hero,x
    lda.w #$001C
    jsr.w EnemyMakeSpellActor
    lda.w #$002E
    ldx.b actor_now
    jsl StatusDoorActorSetKind
.L1:
    ldx.b actor_now
    lda.w #$0001
    eor.w actor_attack_choice,x
    sta.w actor_attack_choice,x
    rts
.L2:
    ldx.b actor_now
    jsr.w ActorLookAtNearestEight
    stz.b actor_scratch_1
    stz.b actor_scratch_2
    ldy.w actor_nearest_hero,x
    lda.w #$001E
    jsr.w EnemyMakeSpellActor
    lda.w #$002E
    ldx.b actor_now
    jsl StatusDoorActorSetKind
    ldx.b actor_now
    rts

; @routine C2:7DB5 EnemyWallCastOnEye
; WHAT IT DOES: The wall casts spell $21, which brings one back, on one target.
; HOW: Fills in the spell, one target and its number, and asks for the cast. If the answer's low byte is 0
; the battle program is told about it with the actor's offset.
; WAITS: no.
; Entry: spare, only passed on; the target's number plus 1 is at $0295. Exit: nothing.
    %at($C27DB5, $C27DBC)
EnemyWallCastOnEye:
    ldx.b actor_now
    sep #$20
    lda.b #$21
    sta.w actor_spell,x
    lda.b #$01
    sta.w actor_target_count,x
    stz.w cast_spell_spirit,x
    lda.b actor_scratch_1
    sta.w actor_targets,x
    stz.w actor_targets+1,x
    stz.w actor_targets+2,x
    rep #$20
    jsl StatusDoorPairHit
    and.w #$00FF
    bne .L1
    lda.b actor_now
    and.w #$1FFF
    tax
    jsl low(EffectDoorCastSpell)
.L1:
    rts

; @routine C2:7DE7 EnemyWallFall
; WHAT IT DOES: Moves the falling wall, and crushes all three characters when it is down.
; HOW: Only with a speed in $3E. At place $118 or lower, unless the wall is beaten, the hit points of all
; three records are set to 0.
; WAITS: no.
; Entry: self, the wall's record. Exit: nothing.
    %at($C27DE7, $C27DEE)
EnemyWallFall:
    lda.w actor_speed_y_part,x
    beq .L1
    jsr.w EnemyWallMoveDown
    ldx.b actor_now
    lda.w actor_map_y,x
    cmp.w #$0118
    bcc .L1
    lda.w actor_conditions,x
    bmi .L1
    stz.w object_hit_points
    stz.w girl_hit_points
    stz.w sprite_child_hit_points
.L1:
    rts

; @routine C2:7E08 EnemyWallMoveDown
; WHAT IT DOES: Moves the wall by its speed, unless the ground or a character is in the way.
; HOW: Place and speed are 32 bits, the low word a fraction: $30/$32 and $3E/$40. If the new place is taken
; the same sum is taken off again.
; WAITS: no.
; Entry: self, the wall's record. Exit: nothing.
    %at($C27E08, $C27E0F)
EnemyWallMoveDown:
    lda.w actor_y_part,x
    clc
    adc.w actor_speed_y_part,x
    sta.w actor_y_part,x
    lda.w actor_map_y,x
    adc.w actor_speed_y,x
    sta.w actor_map_y,x
    jsr.w ActorTouchesWall
    bcs .L1
    jsr.w EnemyWallTouchHeroes
    bcc .L2
.L1:
    lda.w actor_y_part,x
    sec
    sbc.w actor_speed_y_part,x
    sta.w actor_y_part,x
    lda.w actor_map_y,x
    sbc.w actor_speed_y,x
    sta.w actor_map_y,x
.L2:
    rts

; @routine C2:7E39 EnemyWallTouchHeroes
; WHAT IT DOES: Finds out whether the wall stands on a character, and pushes each such character.
; HOW: Compares the wall's middle and size with each character in play. The half sizes come from a table,
; the wall's by $1E, a character's by the low bits of $89 plus 1. A character touched gets 5 in $07 and $0A
; of his record. The mark at $0264 is the record's high byte with a 5 under it.
; WAITS: no.
; Entry: self, the wall's record. Exit: the wall's record, and true if any character was touched.
    %at($C27E39, $C27E40)
EnemyWallTouchHeroes:
    stz.b strike_height
    lda.w actor_map_x,x
    sta.b multiply_a
    lda.w actor_map_y,x
    clc
    adc.w actor_feet,x
    sta.b multiply_b
    lda.w actor_body_size,x
    asl a
    tax
    lda.l actor_half_sizes,x
    and.w #$00FF
    sta.b multiply_a_high
    lda.l actor_half_sizes+1,x
    and.w #$00FF
    sta.b multiply_b_high
    ldy.w #$0000
.L1:
    tya
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w actor_in_use,x
    cmp.w #$0001
    bne .L2
    lda.w hero_x,x
    sta.b product_low
    lda.w hero_y,x
    sta.b remainder
    lda.w actor_picture_shift+1,x
    and.w #$0003
    inc a
    asl a
    tax
    lda.l actor_half_sizes,x
    and.w #$00FF
    sta.b product_word_1
    lda.l actor_half_sizes+1,x
    and.w #$00FF
    sta.b remainder_high
    jsr.w ActorMeetsHero
    bcc .L2
    tya
    xba
    asl a
    clc
    adc.w #$E000
    tax
    sep #$20
    lda.b #$05
    sta.w hero_speed_y,x
    sta.w hero_stun,x
    rep #$20
    sta.b strike_height
.L2:
    iny
    cpy.w #$0003
    bne .L1
    ldx.b actor_now
    lda.b strike_height
    beq .L3
    sec
    rts
.L3:
    clc
    rts

; The jump table of EnemyWallUpdate.
    %at($C27B01, $C27B0A)
EnemyWallStateTable:
    dw lo16(EnemyWallStart)
    dw lo16(EnemyWallWait)
    dw lo16(EnemyWallWatch)
    dw lo16(EnemyWallAct)
    dw lo16(EnemyDefeatBegin)
    dw lo16(EnemyDefeatSparks)
    dw lo16(EnemyWallEnd)

; The jump table of EnemyWallTakeTurn.
    %at($C27C67, $C27C6E)
EnemyWallTurnTable:
    dw lo16(EnemyWallTurnOwn)
    dw lo16(EnemyWallTurnLeft)
    dw lo16(EnemyWallTurnRight)

; The jump table of EnemyWallTurnOwn.
    %at($C27CA7, $C27CAE)
EnemyWallTurnFormTable:
    dw lo16(EnemyWallTurnFirstForm)
    dw lo16(EnemyWallTurnSecondForm)
