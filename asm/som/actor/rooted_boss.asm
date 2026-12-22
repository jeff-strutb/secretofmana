; A boss that comes out of the ground in changing places, grows two arms, throws balls and casts spells.

; @routine C2:44A8 EnemyRootedUpdate
; WHAT IT DOES: Runs the boss that comes out of the ground.
; HOW: Its state picks one of 17 routines, which also get the place of its sprite list.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the actor is to go.
    %at($C244A8, $C244CE)
EnemyRootedUpdate:
    lda.b actor_pieces_now
    sec
    sbc.w #$F800
    tay
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyRootedStateTable,x)

; @routine C2:44D9 EnemyRootedStart
; WHAT IT DOES: First frame of the boss: everything at 0, animation 0, under the ground.
; HOW: $62 becomes -16 and $45 the same with the sign turned. The colours come from the status program, kind
; $1C and the variant. The US version sets $A2 to $C7 first.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C244D9, $C244FF)
EnemyRootedStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    stz.w actor_owner,x
    stz.w actor_struck_choice,x
    stz.w actor_first_script,x
    stz.w actor_struck_script,x
    lda.w #$0003
    sta.w actor_body_size,x
    lda.w #$0000
    jsr.w ActorSetAnimation
    lda.w #$000B
    sta.w actor_state,x
    lda.w #$FFF0
    sta.w actor_burst_offset,x
    eor.b word_ones
    inc a
    sta.w actor_height,x
    lda.w #$001C
    clc
    adc.w actor_variant,x
    jsl StatusDoorActorSetKind
    ldx.b actor_now
    clc
    rts

; @routine C2:4517 EnemyRootedComeUp
; WHAT IT DOES: Waits until the boss has come out of the ground, then lets it stand a moment.
; HOW: When the animation is over the waiting state comes, with the arms not yet looked at.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24517, $C2453A)
EnemyRootedComeUp:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    lda.w #$0002
    sta.w actor_state,x
    lda.w #$0003
    sta.w actor_body_size,x
    stz.w actor_frames,x
    stz.w actor_script_place,x
    stz.w actor_step_table,x
.L1:
    clc
    rts

; @routine C2:4535 EnemyRootedMakeGlow
; WHAT IT DOES: Makes the actor that lets the boss's colours glow. Nothing calls this.
; HOW: The glow gets the boss's variant and its record. If no actor is free the maker hands back 9 in place
; of a record, and the words go near the start of work RAM.
; WAITS: no.
; Entry: self, the boss's record. Exit: nothing.
    %at($C24535, $C24558)
EnemyRootedMakeGlow:
    lda.w actor_variant,x
    sta.b actor_scratch_1
    ldy.w #$2000
    ldx.w #lo16(EnemyRootedGlowUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_variant,x
    lda.b actor_now
    sta.w actor_start_routine,x
    rts

; @routine C2:454E EnemyRootedWait
; WHAT IT DOES: Lets the boss stand for 12 frames; then it looks after its arms, or turns to a character.
; HOW: $B2 tells whether the arms were looked after. If so, the direction of the nearest character says from
; a table whether the picture is mirrored, and animation $72 begins.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C2454E, $C24571)
EnemyRootedWait:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$000C
    bcc .L2
    lda.w actor_script_place,x
    beq .L1
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorHeroDirection8
    asl a
    tax
    lda.l rooted_mirrors,x
    sta.b actor_scratch_1
    ldx.b actor_now
    lda.w actor_look,x
    and.w #$FF3F
    ora.b actor_scratch_1
    sta.w actor_look,x
    lda.w #$0004
    sta.w actor_state,x
    lda.w #$0072
    jsr.w ActorSetAnimation
    bra .L2
.L1:
    lda.w #$0003
    sta.w actor_state,x
    stz.w actor_struck_choice,x
.L2:
    clc
    rts

; @routine C2:4596 EnemyRootedGrowArms
; WHAT IT DOES: Makes the arms that are missing.
; HOW: The arms are always the actors 4 and 5; each is made if its record is free, at a place from a table by
; variant and side. The first variant makes them only while fewer than two were made; after that $BE is set.
; Original bug: when the first arm was made the second's place is looked up with 1 in place of the boss's
; record, so the variant is read from $7E:0043.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24596, $C245B9)
EnemyRootedGrowArms:
    ldx.b actor_now
    lda.w actor_variant,x
    bne .L1
    lda.w actor_owner,x
    cmp.w #$0002
    bcc .L1
    lda.w #$0001
    sta.w actor_struck_script,x
    bra .L3
.L1:
    lda.w second_enemy_in_use
    bit.w #$0001
    bne .L2
    lda.w #$0000
    jsr.w EnemyRootedArmPlace
    inc.w actor_owner,x
    ldy.w #$1811
    ldx.w #lo16(EnemyArmUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
    stz.w actor_nearest_hero,x
    lda.b actor_now
    sta.w actor_owner,x
    lda.w #$0001
    sta.w actor_hit_points,x
    tax
.L2:
    lda.w third_enemy_in_use
    bit.w #$0001
    bne .L3
    lda.w #$0004
    jsr.w EnemyRootedArmPlace
    inc.w actor_owner,x
    ldy.w #$1911
    ldx.w #lo16(EnemyArmUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
    lda.w #$0001
    sta.w actor_nearest_hero,x
    lda.b actor_now
    sta.w actor_owner,x
    lda.w #$0001
    sta.w actor_hit_points,x
.L3:
    ldx.b actor_now
    lda.w #$0002
    sta.w actor_state,x
    lda.w #$0001
    sta.w actor_script_place,x
    stz.w actor_frames,x
    clc
    rts

; @routine C2:4628 EnemyRootedArmPlace
; WHAT IT DOES: Looks up where an arm comes out of the ground.
; HOW: Two words, across and down, from a table with two places for each variant, left in $0295 and $0297.
; WAITS: no.
; Entry: side, 0 or 4 for the first or second arm; self, the boss's record. Exit: the running actor's record.
    %at($C24628, $C2464B)
EnemyRootedArmPlace:
    sta.b actor_scratch_1
    lda.w actor_variant,x
    asl a
    asl a
    asl a
    clc
    adc.b actor_scratch_1
    tax
    lda.l rooted_arm_places,x
    sta.b actor_scratch_1
    lda.l rooted_arm_places+2,x
    sta.b actor_scratch_2
    ldx.b actor_now
    rts

; @routine C2:4653 EnemyRootedLiftHead
; WHAT IT DOES: When the boss has opened, puts its head high up, from where it falls.
; HOW: The two pieces go to 96 and 48 dots above the middle, at rest.
; WAITS: no.
; Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
    %at($C24653, $C24676)
EnemyRootedLiftHead:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    inc.w actor_state,x
    sep #$20
    lda.b #$A0
    sta.w actor_piece_lists+18,y
    lda.b #$D0
    sta.w actor_piece_lists+14,y
    rep #$20
    stz.w actor_frames,x
    stz.w actor_speed_x,x
    stz.w actor_speed_y,x
    lda.w #$A000
    sta.w actor_start_routine,x
    lda.w #$D000
    sta.w actor_move_choice,x
.L1:
    clc
    rts

; @routine C2:4682 EnemyRootedHeadFalls
; WHAT IT DOES: Lets the head fall into place; then the boss stands and picks its attacks.
; HOW: Six frames, unless it is hit.
; WAITS: no.
; Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
    %at($C24682, $C246A5)
EnemyRootedHeadFalls:
    ldx.b actor_now
    jsr.w EnemyRootedCheckHit
    bcs .L2
    lda.w actor_frames,x
    cmp.w #$0006
    bne .L1
    lda.w #$000C
    sta.w actor_state,x
    stz.w actor_frames,x
    sep #$20
    lda.b #$C1
    sta.w actor_piece_lists+18,y
    lda.b #$DE
    sta.w actor_piece_lists+14,y
    lda.b #$40
    sta.w actor_piece_lists+19,y
    rep #$20
    clc
    rts
.L1:
    jsr.w EnemyRootedHeadFallStep
.L2:
    clc
    rts

; @routine C2:46B4 EnemyRootedHeadFallStep
; WHAT IT DOES: One frame of the head's fall from above.
; HOW: The speeds grow by $02C0 and $0160, in 1/256 dots a frame.
; WAITS: no.
; Entry: self, the actor's record; pieces, the place of the sprite list. Exit: nothing.
    %at($C246B4, $C246D7)
EnemyRootedHeadFallStep:
    lda.w actor_speed_x,x
    clc
    adc.w #$02C0
    sta.w actor_speed_x,x
    lda.w actor_speed_y,x
    clc
    adc.w #$0160
    sta.w actor_speed_y,x
    lda.w actor_start_routine,x
    clc
    adc.w actor_speed_x,x
    sta.w actor_start_routine,x
    lda.w actor_move_choice,x
    clc
    adc.w actor_speed_y,x
    sta.w actor_move_choice,x
    sep #$20
    lda.w actor_start_routine+1,x
    sta.w actor_piece_lists+18,y
    lda.w actor_move_choice+1,x
    sta.w actor_piece_lists+14,y
    rep #$20
    rts

; @routine C2:46ED EnemyRootedThrow
; WHAT IT DOES: Throws a ball at the character the boss has picked.
; HOW: The ball is made in the third frame, at the boss's place, with the character's number and sound $3D.
; When the animation is over the head goes back to rest; the next state is the choice of an attack, or the
; wait for the ball if $76 is set. With $BE set nothing else is done in that frame.
; WAITS: no.
; Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
    %at($C246ED, $C24710)
EnemyRootedThrow:
    ldx.b actor_now
    jsr.w EnemyRootedCheckBeaten
    bcs .L1
    lda.w actor_animation_runs,x
    bne .L4
    lda.w actor_struck_script,x
    beq .L2
    lda.w #$000C
    sta.w actor_state,x
    sep #$20
    lda.b #$C1
    sta.w actor_piece_lists+18,y
    lda.b #$DE
    sta.w actor_piece_lists+14,y
    lda.b #$40
    sta.w actor_piece_lists+19,y
    rep #$20
.L1:
    clc
    rts
.L2:
    lda.w #$000C
    sta.w actor_state,x
    sep #$20
    lda.w actor_step_table,x
    beq .L3
    inc.w actor_state,x
.L3:
    lda.b #$C1
    sta.w actor_piece_lists+18,y
    lda.b #$DE
    sta.w actor_piece_lists+14,y
    lda.b #$40
    sta.w actor_piece_lists+19,y
    rep #$20
.L4:
    lda.w actor_frames,x
    cmp.w #$0003
    bne .L5
    ldx.b actor_now
    lda.w #$001C
    clc
    adc.w actor_variant,x
    jsl StatusDoorActorSetKind
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    sta.b actor_scratch_4
    stz.w actor_attack_choice,x
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sta.b actor_scratch_2
    stx.b actor_scratch_3
    ldy.w #$A801
    ldx.w #lo16(EnemyBallUpdate)
    jsr.w ActorMake
    bcs .L5
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
    lda.b actor_scratch_3
    sta.w actor_owner,x
    lda.b actor_scratch_4
    sta.w actor_nearest_hero,x
    lda.w #$003D
    ldx.w #$000F
    jsr.w SoundActorEffect
.L5:
    clc
    rts

; @routine C2:478F EnemyRootedHeadSinks
; WHAT IT DOES: Draws the head in before the boss goes back into the ground.
; HOW: The two pieces go down by two dots and one dot a frame, until the first is at -40 or lower. Then
; animation $73 begins.
; WAITS: no.
; Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
    %at($C2478F, $C247B2)
EnemyRootedHeadSinks:
    ldx.b actor_now
    sep #$20
    lda.w actor_piece_lists+18,y
    clc
    adc.b #$02
    sta.w actor_piece_lists+18,y
    lda.w actor_piece_lists+14,y
    clc
    adc.b #$01
    sta.w actor_piece_lists+14,y
    rep #$20
    lda.w actor_piece_lists+17,y
    cmp.w #$D800
    bcc .L1
    lda.w #$0008
    sta.w actor_state,x
    lda.w #$0073
    jsr.w ActorSetAnimation
.L1:
    clc
    rts

; @routine C2:47BD EnemyRootedGoDown
; WHAT IT DOES: Waits until the boss is under the ground.
; HOW: When the animation is over the state for that comes, and $1E becomes 0.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C247BD, $C247E0)
EnemyRootedGoDown:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    lda.w #$000B
    sta.w actor_state,x
    stz.w actor_body_size,x
    stz.w actor_frames,x
.L1:
    clc
    rts

; @routine C2:47D2 EnemyRootedCast
; WHAT IT DOES: Swings the head round for 24 frames and casts a spell at the end.
; HOW: Before the swing the head's place across was kept in $7A and $7B; it is put back afterwards.
; WAITS: no.
; Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
    %at($C247D2, $C247F5)
EnemyRootedCast:
    ldx.b actor_now
    jsr.w EnemyRootedCheckBeaten
    bcs .L2
    lda.w actor_frames,x
    cmp.w #$0018
    bcc .L1
    jsr.w EnemyRootedPickSpell
    ldx.b actor_now
    lda.w #$000C
    sta.w actor_state,x
    stz.w actor_frames,x
    lda.b actor_pieces_now
    sec
    sbc.w #$F800
    tay
    sep #$20
    lda.w actor_step,x
    sta.w actor_piece_lists+17,y
    lda.w actor_step+1,x
    sta.w actor_piece_lists+13,y
    lda.b #$40
    sta.w actor_piece_lists+19,y
    rep #$20
    clc
    rts
.L1:
    jsr.w EnemyRootedSwingHead
.L2:
    clc
    rts

; @routine C2:4812 EnemyRootedPickSpell
; WHAT IT DOES: Picks a spell and casts it.
; HOW: There are three spells. With half the hit points or fewer left it is any of the three. With more it is
; the first or second by chance if the character has a condition, else the second or third. If the cast's
; answer has 0 in its low byte the battle program is told, by the offset of the boss's record. The choice of
; the spell leaves a byte that is only passed on: the low byte of the character's record, or spare.
; WAITS: no.
; Entry: spare, only passed on. Exit: nothing.
    %at($C24812, $C24835)
EnemyRootedPickSpell:
    jsr.w ActorOwnLoss
    cmp.w #$0002
    bcs .L2
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_conditions,y
    bne .L1
    lda.w #$0001
    jsr.w ActorRandom
    inc a
    bra .L3
.L1:
    lda.w #$0001
    jsr.w ActorRandom
    bra .L3
.L2:
    lda.w #$0002
    jsr.w ActorRandom
.L3:
    asl a
    tax
    lda.l rooted_spells,x
    ldx.b actor_now
    jsr.w EnemyPrepareSpell
    jsl StatusDoorPairHit
    and.w #$00FF
    bne .L4
    lda.b actor_now
    and.w #$1FFF
    tax
    jsl low(EffectDoorCastSpell)
.L4:
    rts

; @routine C2:4865 EnemyRootedSwingHead
; WHAT IT DOES: One frame of the head's swing while the boss casts.
; HOW: The angle in $B4 goes on by $40 of $400. The two pieces swing across against each other, by three and
; two times the sine; the middle of one is 8 to the left, of the other 20, or 12 when the boss is mirrored.
; The head opens every fourth frame, and again every eighth.
; WAITS: no.
; Entry: self, the actor's record; pieces, the place of the sprite list. Exit: nothing.
    %at($C24865, $C24888)
EnemyRootedSwingHead:
    lda.w #$0014
    sta.b actor_scratch_3
    lda.w actor_look,x
    bit.w #$0040
    beq .L1
    lda.w #$000C
    sta.b actor_scratch_3
.L1:
    lda.w actor_start_routine,x
    jsr.w ActorSine
    sta.b actor_scratch_1
    ldx.b actor_now
    lda.w actor_start_routine,x
    clc
    adc.w #$0200
    jsr.w ActorSine
    sta.b actor_scratch_2
    lda.b actor_scratch_1
    sta.b multiply_a
    lda.w #$0003
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    sec
    sbc.w #$0008
    sta.b actor_scratch_1
    lda.b actor_scratch_2
    sta.b multiply_a
    lda.w #$0002
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    sec
    sbc.b actor_scratch_3
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.w actor_start_routine,x
    clc
    adc.w #$0040
    sta.w actor_start_routine,x
    sep #$20
    lda.b actor_scratch_2
    sta.w actor_piece_lists+17,y
    lda.b actor_scratch_1
    sta.w actor_piece_lists+13,y
    rep #$20
    lda.w actor_frames,x
    and.w #$0003
    bne .L2
    sep #$20
    lda.b #$44
    sta.w actor_piece_lists+19,y
    rep #$20
.L2:
    lda.w actor_frames,x
    and.w #$0007
    bne .L3
    sep #$20
    lda.b #$44
    sta.w actor_piece_lists+19,y
    rep #$20
.L3:
    rts

; @routine C2:48F1 EnemyRootedHeadKnocked
; WHAT IT DOES: The head flies up from a hit and falls back; then the boss goes into the ground, or ends.
; HOW: Until the upper piece is at -62 or lower. Then the head is drawn in; if the boss is beaten its end
; begins.
; WAITS: no.
; Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
    %at($C248F1, $C24914)
EnemyRootedHeadKnocked:
    ldx.b actor_now
    lda.w actor_piece_lists+17,y
    cmp.w #$C200
    bcc .L2
    lda.w #$0007
    sta.w actor_state,x
    sta.w actor_step_table,x
    stz.w actor_frames,x
    sep #$20
    lda.b #$C1
    sta.w actor_piece_lists+18,y
    lda.b #$DE
    sta.w actor_piece_lists+14,y
    lda.b #$40
    sta.w actor_piece_lists+19,y
    rep #$20
    lda.w actor_conditions,x
    bpl .L1
    lda.w #$000E
    sta.w actor_state,x
.L1:
    clc
    rts
.L2:
    jsr.w EnemyRootedHeadKnockStep
    clc
    rts

; @routine C2:492C EnemyRootedHeadKnockStep
; WHAT IT DOES: One frame of the head's flight after a hit.
; HOW: As the fall from above, with $0600 and $0400 more speed each frame.
; WAITS: no.
; Entry: self, the actor's record; pieces, the place of the sprite list. Exit: nothing.
    %at($C2492C, $C2494F)
EnemyRootedHeadKnockStep:
    lda.w actor_speed_x,x
    clc
    adc.w #$0600
    sta.w actor_speed_x,x
    lda.w actor_speed_y,x
    clc
    adc.w #$0400
    sta.w actor_speed_y,x
    lda.w actor_start_routine,x
    clc
    adc.w actor_speed_x,x
    sta.w actor_start_routine,x
    lda.w actor_move_choice,x
    clc
    adc.w actor_speed_y,x
    sta.w actor_move_choice,x
    sep #$20
    lda.w actor_start_routine+1,x
    sta.w actor_piece_lists+18,y
    lda.w actor_move_choice+1,x
    sta.w actor_piece_lists+14,y
    rep #$20
    rts

; @routine C2:4965 EnemyRootedCheckBeaten
; WHAT IT DOES: Knocks the head up if the boss was beaten during an attack.
; HOW: Bit 15 of $0190. A plain hit does not stop the attack.
; WAITS: no.
; Entry: self, the actor's record; pieces, the place of the sprite list. Exit: the record; true if it was so.
    %at($C24965, $C24988)
EnemyRootedCheckBeaten:
    lda.w actor_conditions,x
    bmi EnemyRootedKnockHead
    clc
    rts

; @routine C2:496C EnemyRootedCheckHit
; WHAT IT DOES: Knocks the head up if the boss was hit or beaten.
; HOW: The first of two signals of a hit is only cleared, the second decides.
; WAITS: no.
; Entry: self, the actor's record; pieces, the place of the sprite list. Exit: the record; true if it was so.
    %at($C2496C, $C2498F)
EnemyRootedCheckHit:
    jsr.w ActorTakeSecondMark
    jsr.w ActorWasStruck
    bcc EnemyRootedCheckEnd

; @routine C2:4974 EnemyRootedKnockHead
; WHAT IT DOES: Starts the head's flight upwards.
; HOW: 21 and 14 dots a frame up from the resting place, with the picture for a hit.
; WAITS: no.
; Entry: pieces, the place of the sprite list. Exit: the actor's record, and true.
    %at($C24974, $C24997)
EnemyRootedKnockHead:
    ldx.b actor_now
    lda.w #$000A
    sta.w actor_state,x
    stz.w actor_frames,x
    stz.w actor_animation_runs,x
    lda.w #$EB00
    sta.w actor_speed_x,x
    lda.w #$F200
    sta.w actor_speed_y,x
    lda.w #$C100
    sta.w actor_start_routine,x
    lda.w #$DE00
    sta.w actor_move_choice,x
    sep #$20
    lda.b #$C1
    sta.w actor_piece_lists+18,y
    lda.b #$DE
    sta.w actor_piece_lists+14,y
    lda.b #$80
    sta.w actor_piece_lists+19,y
    rep #$20
    sec

; @routine C2:49AE EnemyRootedCheckEnd
; WHAT IT DOES: The common end of the looks for a hit.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C249AE, $C249D1)
EnemyRootedCheckEnd:
    rts

; @routine C2:49AF EnemyRootedNewPlace
; WHAT IT DOES: After 24 frames under the ground the boss comes up in a place picked by chance.
; HOW: One of 12 places from a table with 16 for each variant; animation $74.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C249AF, $C249D2)
EnemyRootedNewPlace:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0018
    bne .L1
    lda.w #$0001
    sta.w actor_state,x
    lda.w #$0074
    jsr.w ActorSetAnimation
    lda.w actor_variant,x
    xba
    lsr a
    lsr a
    sta.b actor_scratch_1
    lda.w #$000B
    jsr.w ActorRandom
    asl a
    asl a
    clc
    adc.b actor_scratch_1
    tax
    lda.l rooted_places,x
    sta.b actor_scratch_1
    lda.l rooted_places+2,x
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
.L1:
    clc
    rts

; @routine C2:4A63 EnemyRootedRest
; WHAT IT DOES: The boss stands until its pause is over, then casts or throws.
; HOW: The pause goes by the speed of the actor. The second variant, when the nearest character is six steps
; of 16 away or more, casts one time in three: the head's place across is kept and the head opens. Else a
; ball is thrown, with animation $76.
; WAITS: no.
; Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
    %at($C24A63, $C24A86)
EnemyRootedRest:
    ldx.b actor_now
    jsr.w EnemyRootedCheckHit
    bcs .L2
    lda.w actor_rested,x
    cmp.w actor_pause,x
    bcc .L2
    jsr.w ActorSetAttackWait
    stz.w actor_rested,x
    stz.w actor_frames,x
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    lda.w actor_variant,x
    beq .L1
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    ldx.b actor_now
    cmp.w #$0006
    bcc .L1
    lda.w #$0002
    jsr.w ActorRandom
    bne .L1
    ldx.b actor_now
    lda.w #$0009
    sta.w actor_state,x
    stz.w actor_start_routine,x
    lda.b actor_pieces_now
    sec
    sbc.w #$F800
    tay
    sep #$20
    lda.w actor_piece_lists+17,y
    sta.w actor_step,x
    lda.w actor_piece_lists+13,y
    sta.w actor_step+1,x
    lda.b #$44
    sta.w actor_piece_lists+19,y
    rep #$20
    clc
    rts
.L1:
    ldx.b actor_now
    lda.w #$0006
    sta.w actor_state,x
    lda.w #$0076
    jsr.w ActorSetAnimation
.L2:
    clc
    rts

; @routine C2:4AD6 EnemyRootedWatchBall
; WHAT IT DOES: Waits until the ball has burst, then draws the head in.
; HOW: The ball sets $B8 of its boss at its end.
; WAITS: no.
; Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
    %at($C24AD6, $C24AF9)
EnemyRootedWatchBall:
    ldx.b actor_now
    jsr.w EnemyRootedCheckHit
    bcs .L1
    lda.w actor_attack_choice,x
    beq .L1
    lda.w #$0007
    sta.w actor_state,x
.L1:
    clc
    rts

; @routine C2:4AEA EnemyRootedEnd
; WHAT IT DOES: Shows the boss's end, then starts the event that goes with it.
; HOW: The common end of all bosses starts the event in $72 already; it is started a second time here, even
; if its number is 0.
; WAITS: no.
; Entry: nothing. Exit: true when the actor is to go.
    %at($C24AEA, $C24B0D)
EnemyRootedEnd:
    ldx.b actor_now
    jsr.w EnemyDefeatVanish
    bcc .L1
    ldx.b actor_now
    lda.w actor_end_event,x
if !JP == 0
    jsr.w EnemyStartEvent
else
    jsl low(EventDoorStart)
endif
    sec
.L1:
    rts

; The jump table of EnemyRootedUpdate.
    %at($C244B7, $C244DD)
EnemyRootedStateTable:
    dw lo16(EnemyRootedStart)
    dw lo16(EnemyRootedComeUp)
    dw lo16(EnemyRootedWait)
    dw lo16(EnemyRootedGrowArms)
    dw lo16(EnemyRootedLiftHead)
    dw lo16(EnemyRootedHeadFalls)
    dw lo16(EnemyRootedThrow)
    dw lo16(EnemyRootedHeadSinks)
    dw lo16(EnemyRootedGoDown)
    dw lo16(EnemyRootedCast)
    dw lo16(EnemyRootedHeadKnocked)
    dw lo16(EnemyRootedNewPlace)
    dw lo16(EnemyRootedRest)
    dw lo16(EnemyRootedWatchBall)
    dw lo16(EnemyDefeatBegin)
    dw lo16(EnemyDefeatSparks)
    dw lo16(EnemyRootedEnd)
