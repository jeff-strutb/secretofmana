; A boss that lifts a character off the ground: its start, its moves and attacks, the lift and its flight.

; @routine C2:6B1B EnemyGrabberStart
; WHAT IT DOES: Start of the boss that lifts characters.
; HOW: Height 64. All variants but the first get 1 in the lowest two bits of the look word at $98.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C26B1B, $C26B2B)
EnemyGrabberStart:
    lda.w #$0040
    sta.w actor_altitude,x
    lda.w actor_variant,x
    beq .L1
    lda.w actor_look,x
    and.w #$FFFC
    ora.w #$0001
    sta.w actor_look,x
.L1:
    rts

; @routine C2:6B33 EnemyGrabberChooseMove
; WHAT IT DOES: Picks the boss's next move.
; HOW: With $7E of the record at 0 one time in three a fixed script, else one by the direction of the nearest
; character. With $7E set one of two fixed scripts, the second one time in four.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C26B33, $C26B43)
EnemyGrabberChooseMove:
    jsr.w ActorLookAtNearestFour
    lda.w actor_mode,x
    bne .L2
    lda.w #$0002
    jsr.w ActorRandom
    beq .L1
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l grabber_moves,x
    rts
.L1:
    lda.w #ver($E5D6,$E5FA)
    rts
.L2:
    lda.w #$0003
    jsr.w ActorRandom
    beq .L3
    lda.w #ver($E5DC,$E600)
    rts
.L3:
    lda.w #ver($E5D9,$E5FD)
    rts

; @routine C2:6B63 EnemyGrabberChooseAttack
; WHAT IT DOES: Picks the boss's next attack.
; HOW: With $7E of the record at 0: within four steps of 16 of the character and in directions 0 to 2 a
; script by direction, else a fixed one. With $7E set one of three scripts by chance for the first variant,
; one of six for the others.
; WAITS: no.
; Entry: nothing. Exit: the script's address, and false.
    %at($C26B63, $C26B73)
EnemyGrabberChooseAttack:
    jsr.w ActorLookAtNearestFour
    lda.w actor_mode,x
    bne .L2
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0004
    bcs .L1
    lda.w actor_hero_direction,x
    cmp.w #$0003
    beq .L1
    asl a
    tax
    lda.l grabber_attacks_near,x
    clc
    rts
.L1:
    lda.w #ver($E5F0,$E614)
    clc
    rts
.L2:
    lda.w actor_variant,x
    bne .L3
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l grabber_attacks_first,x
    clc
    rts
.L3:
    lda.w #$0005
    jsr.w ActorRandom
    asl a
    tax
    lda.l grabber_attacks_other,x
    clc
    rts

; @routine C2:6BAD EnemyGrabberNothing
; WHAT IT DOES: Nothing: the boss has no routine of its own for this field of its record.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26BAD, $C26BBD)
EnemyGrabberNothing:
    rts

; @routine C2:6BAE EnemyGrabberShoot
; WHAT IT DOES: Sends out a shot that follows the character the boss is after.
; HOW: The shot is an actor of its own. It starts 32 dots above the boss's place with a speed taken from a
; table by the character's direction, and is told his number ($A9) and the boss's record ($B0). With no actor
; free there is no shot.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C26BAE, $C26BBE)
EnemyGrabberShoot:
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sta.b actor_scratch_2
    lda.w actor_nearest_hero,x
    sta.b actor_scratch_5
    stx.b actor_scratch_6
    lda.w actor_hero_direction,x
    asl a
    asl a
    tax
    lda.l grabber_shot_steering,x
    sta.b actor_scratch_3
    lda.l grabber_shot_steering+2,x
    sta.b actor_scratch_4
    ldy.w #$A901
    ldx.w #lo16(EnemyGrabberShotUpdate)
    jsr.w ActorMake
    bcs .L1
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sec
    sbc.w #$0020
    sta.w actor_map_y,x
    lda.b actor_scratch_3
    sta.w actor_speed_x,x
    lda.b actor_scratch_4
    sta.w actor_speed_y,x
    lda.b actor_scratch_5
    sta.w actor_nearest_hero,x
    lda.b actor_scratch_6
    sta.w actor_owner,x
.L1:
    rts

; @routine C2:6BFF EnemyGrabberMakePuff
; WHAT IT DOES: Makes a short picture where the boss is, at the boss's height.
; HOW: An actor of its own, with the lowest two bits of the boss's look word in its kind. If none is free the
; maker hands back 9 in place of a record, and the words go to that place all the same.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C26BFF, $C26C0F)
EnemyGrabberMakePuff:
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sta.b actor_scratch_2
    lda.w actor_altitude,x
    sta.b actor_scratch_3
    stx.b actor_scratch_4
    lda.w actor_look,x
    and.w #$0003
    ora.w #$A920
    tay
    ldx.w #lo16(EnemyGrabberPuffUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
    lda.b actor_scratch_3
    sta.w actor_altitude,x
    lda.b actor_scratch_4
    sta.w actor_owner,x
    rts

; @routine C2:6C35 EnemyGrabberLift
; WHAT IT DOES: Takes hold of the character the boss is after and carries him along, 24 dots off the ground.
; HOW: Only if none of the conditions $C568 is on him and field $60 of his record is 0. Animation $19 goes to
; $1E5, bit 0 is set in $190, $1B4 becomes $20, his height 24, and his place the boss's, one dot lower.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C26C35, $C26C45)
EnemyGrabberLift:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_conditions,y
    and.w #$C568
    bne .L1
    sep #$20
    lda.w actor_effect,y
    bne .L1
    lda.b #$19
    sta.w actor_act_wanted,y
    lda.b #$01
    ora.w actor_conditions,y
    sta.w actor_conditions,y
    lda.b #$20
    sta.w actor_held_time,y
    lda.b #$18
    sta.w actor_height,y
    rep #$20
    lda.w actor_map_x,x
    sta.w hero_x,y
    lda.w actor_map_y,x
    inc a
    sta.w hero_y,y
.L1:
    rep #$20
    rts

; @routine C2:6C77 EnemyGrabberDrop
; WHAT IT DOES: Lets the character go again.
; HOW: Puts him two dots lower, gives him animation $0E if field $60 of his record is 0, and sets $1B4 to 1.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C26C77, $C26C87)
EnemyGrabberDrop:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w hero_y,y
    clc
    adc.w #$0002
    sta.w hero_y,y
    sep #$20
    lda.w actor_effect,y
    bne .L1
    lda.b #$0E
    sta.w actor_act_wanted,y
.L1:
    lda.b #$01
    sta.w actor_held_time,y
    rep #$20
    rts

; @routine C2:6CCB EnemyGrabberRise
; WHAT IT DOES: Moves the boss for one frame, with a change of height.
; HOW: The word at $C6 of the record is added to the height, then the common movement runs.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C26CCB, $C26CDB)
EnemyGrabberRise:
    lda.w actor_rise,x
    clc
    adc.w actor_altitude,x
    sta.w actor_altitude,x
    jsr.w ActorMoveWhole
    rts

; @routine C2:6CD9 EnemyGrabberIsHigh
; WHAT IT DOES: Tells whether the boss is 96 dots up or more.
; HOW: One compare.
; WAITS: no.
; Entry: self, the actor's record. Exit: true at height 96 and above.
    %at($C26CD9, $C26CE9)
EnemyGrabberIsHigh:
    lda.w actor_altitude,x
    cmp.w #$0060
    rts

; @routine C2:6CE0 EnemyGrabberChase
; WHAT IT DOES: One frame of flight in which the boss is pulled towards the character it is after.
; HOW: His direction, one of four, picks four words from a table, a fraction and a whole word for each axis,
; which are added to the speeds. Then the common movement runs.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C26CE0, $C26CF0)
EnemyGrabberChase:
    lda.w actor_nearest_hero,x
    jsr.w ActorHeroDirection4
    ldx.b actor_now
    sta.w actor_hero_direction,x
    asl a
    asl a
    asl a
    tax
    lda.l grabber_pulls,x
    sta.b actor_scratch_1
    lda.l grabber_pulls+2,x
    sta.b actor_scratch_2
    lda.l grabber_pulls+4,x
    sta.b actor_scratch_3
    lda.l grabber_pulls+6,x
    sta.b actor_scratch_4
    ldx.b actor_now
    lda.w actor_speed_x_part,x
    clc
    adc.b actor_scratch_1
    sta.w actor_speed_x_part,x
    lda.w actor_speed_x,x
    adc.b actor_scratch_2
    sta.w actor_speed_x,x
    lda.w actor_speed_y_part,x
    clc
    adc.b actor_scratch_3
    sta.w actor_speed_y_part,x
    lda.w actor_speed_y,x
    adc.b actor_scratch_4
    sta.w actor_speed_y,x
    jsr.w ActorMoveWhole
    rts

; @routine C2:6D2F EnemyGrabberFlyByHero
; WHAT IT DOES: One frame of flight at two dots a frame, in a direction that goes by where the character is.
; HOW: The common routine finds the direction, one of eight, between the character's place and the boss's; a
; table gives the speeds for it. Then the common movement runs.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C26D2F, $C26D3F)
EnemyGrabberFlyByHero:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w hero_x,y
    sta.b multiply_a
    lda.w hero_y,y
    sta.b multiply_b
    lda.w actor_map_x,x
    sta.b product_low
    lda.w actor_map_y,x
    sta.b remainder
    jsr.w ActorDirectionOf8
    asl a
    asl a
    tax
    lda.l grabber_speeds,x
    sta.b actor_scratch_1
    lda.l grabber_speeds+2,x
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.b actor_scratch_1
    sta.w actor_speed_x,x
    lda.b actor_scratch_2
    sta.w actor_speed_y,x
    jsr.w ActorMoveWhole
    rts
