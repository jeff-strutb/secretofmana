; A boss that comes down from above: its start, its choice of moves and attacks, its flight.

if !JP == 0
; @routine C2:53F1 EnemyFallerStartMarked
; WHAT IT DOES: Start of the boss in the US version.
; HOW: Writes $C7 to field $A2, then goes on as the Japanese version does.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C253F1, $C253F1)
EnemyFallerStartMarked:
    jsr.w ActorSetPictureC7
endif

; @routine C2:53F4 EnemyFallerStart
; WHAT IT DOES: Start of the boss: puts it high up, with nothing done yet.
; HOW: Clears $7E and $BE, height $400, field $A7 at 5. The form ($42) is looked at but makes no
; difference.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C253F4, $C2540F)
EnemyFallerStart:
    stz.w actor_mode,x
    stz.w actor_struck_script,x
    lda.w #$0400
    sta.w actor_altitude,x
    lda.w #$0005
    sta.w actor_shadow_size,x
    lda.w actor_variant,x
    beq .L1
.L1:
    rts

; @routine C2:540C EnemyFallerChooseMove
; WHAT IT DOES: Picks the boss's next move by the nearest character's distance and direction.
; HOW: One table of four scripts for under 3 steps of 16 away, one for farther off.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C2540C, $C25427)
EnemyFallerChooseMove:
    jsr.w ActorLookAtNearestFour
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0003
    bcs .L1
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l faller_near_moves,x
    rts
.L1:
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l faller_far_moves,x
    rts

; @routine C2:542E EnemyFallerChooseAttack
; WHAT IT DOES: Picks the boss's next attack.
; HOW: Turns to the nearest character; then the form in the record ($42) picks one of two routines.
; WAITS: no.
; Entry: nothing. Exit: the address of the attack's script, and false.
    %at($C2542E, $C25449)
EnemyFallerChooseAttack:
    jsr.w ActorLookAtNearestFour
    lda.w actor_variant,x
    asl a
    tax
    jmp.w (EnemyFallerAttackTable,x)

; @routine C2:543D EnemyFallerAttackFirst
; WHAT IT DOES: The first form's choice of attack.
; HOW: With $7E at 0: one time in four a script of the seldom pair, else the close attack if the character
; is near and well placed, else one of the usual pair. With $7E set: two times in three one of three
; scripts as long as bits 5 and 6 of $34 are off, else a last script. The seldom and the last one clear
; bits 4 to 7 of $34.
; WAITS: no.
; Entry: nothing. Exit: the address of the attack's script, and false.
    %at($C2543D, $C25458)
EnemyFallerAttackFirst:
    ldx.b actor_now
    lda.w actor_mode,x
    bne .L4
    lda.w #$0003
    jsr.w ActorRandom
    bne .L1
    ldx.b actor_now
    lda.w actor_struck_marks,x
    and.w #$FF0F
    sta.w actor_struck_marks,x
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l faller_seldom_attacks,x
    clc
    rts
.L1:
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0003
    bcs .L3
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    jsr.w ActorHeroDirection8
    cmp.w #$0003
    bcc .L2
    cmp.w #$0007
    bcc .L3
.L2:
    lda.w #ver($DB26,$DB4A)
    clc
    rts
.L3:
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l faller_usual_attacks,x
    clc
    rts
.L4:
    lda.w #$0002
    jsr.w ActorRandom
    beq .L5
    ldx.b actor_now
    lda.w actor_struck_marks,x
    bit.w #$0060
    bne .L5
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l faller_second_attacks,x
    clc
    rts
.L5:
    ldx.b actor_now
    lda.w actor_struck_marks,x
    and.w #$FF0F
    sta.w actor_struck_marks,x
    lda.w #ver($DB29,$DB4D)
    clc
    rts

; @routine C2:54C7 EnemyFallerAttackSecond
; WHAT IT DOES: The second form's choice of attack.
; HOW: Once, as long as $BE is 0 and the hit points count as 3 quarters or more, a script of its own. After
; that as the first form, with other scripts.
; WAITS: no.
; Entry: nothing. Exit: the address of the attack's script, and false.
    %at($C254C7, $C254E2)
EnemyFallerAttackSecond:
    ldx.b actor_now
    lda.w actor_struck_script,x
    bne .L1
    jsr.w ActorOwnLoss
    ldx.b actor_now
    cmp.w #$0003
    bcc .L1
    lda.w #$0001
    sta.w actor_struck_script,x
    lda.w #ver($DB38,$DB5C)
    clc
    rts
.L1:
    ldx.b actor_now
    lda.w actor_mode,x
    bne .L5
    lda.w #$0003
    jsr.w ActorRandom
    bne .L2
    ldx.b actor_now
    lda.w actor_struck_marks,x
    and.w #$FF0F
    sta.w actor_struck_marks,x
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l faller_form2_seldom_attacks,x
    clc
    rts
.L2:
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0003
    bcs .L4
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    jsr.w ActorHeroDirection8
    cmp.w #$0003
    bcc .L3
    cmp.w #$0007
    bcc .L4
.L3:
    lda.w #ver($DB26,$DB4A)
    clc
    rts
.L4:
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l faller_form2_usual_attacks,x
    clc
    rts
.L5:
    lda.w #$0002
    jsr.w ActorRandom
    beq .L6
    ldx.b actor_now
    lda.w actor_struck_marks,x
    bit.w #$0060
    bne .L6
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l faller_form2_second_attacks,x
    clc
    rts
.L6:
    ldx.b actor_now
    lda.w actor_struck_marks,x
    and.w #$FF0F
    sta.w actor_struck_marks,x
    lda.w #ver($DB48,$DB6C)
    clc
    rts

; @routine C2:556D EnemyFallerHurtScript
; WHAT IT DOES: Names the script to go on with when the boss is hit.
; HOW: It is always the same one.
; WAITS: no.
; Entry: nothing. Exit: the script's address.
    %at($C2556D, $C25588)
EnemyFallerHurtScript:
    lda.w #ver($DB08,$DB2C)
    rts

; @routine C2:5571 EnemyFallerNothing
; WHAT IT DOES: Nothing: the boss has no work of its own here.
; HOW: An empty routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25571, $C2558C)
EnemyFallerNothing:
    rts

; @routine C2:5572 EnemyFallerDie
; WHAT IT DOES: Script order: starts the common end of a boss.
; HOW: A call.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C25572, $C2558D)
EnemyFallerDie:
    jsr.w EnemyDefeatFlash
    rts

; @routine C2:5576 EnemyFallerDeathFlash
; WHAT IT DOES: A frame of the boss's end: bursts and turning colours.
; HOW: A burst every fourth frame, by the count in $96; the colours turn every frame.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C25576, $C25591)
EnemyFallerDeathFlash:
    lda.w actor_frames,x
    and.w #$0003
    bne .L1
    jsr.w EnemyDefeatMakeFlash
.L1:
    jsr.w ActorTurnRowColours
    clc
    rts

; @routine C2:5586 EnemyFallerWake
; WHAT IT DOES: Script order: ends the boss's condition in $60 and puts its colours right.
; HOW: Clears $60, asks for message $8A00, loads colour set $2F into rows 13 and 14.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C25586, $C255A1)
EnemyFallerWake:
    stz.w actor_effect,x
    lda.w #$8A00
    jsr.w ActorAskForMessage
    lda.w #$002F
    ldx.w #$000D
    jsr.w EffectColorsSet
    lda.w #$002F
    ldx.w #$000E
    jsr.w EffectColorsSet
    rts

; @routine C2:55A2 EnemyFallerCatch
; WHAT IT DOES: Catches the character the boss is after and draws him to it.
; HOW: Only if none of the bits $C568 of his $190 is on and his $60 is 0. He gets animation 7, bit 0 of
; $190 and 32 in $1B4, and is put 16 dots right of the boss and 1 in front.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C255A2, $C255BD)
EnemyFallerCatch:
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
    lda.b #$07
    sta.w actor_act_wanted,y
    lda.b #$01
    ora.w actor_conditions,y
    sta.w actor_conditions,y
    lda.b #$20
    sta.w actor_held_time,y
    rep #$20
    lda.w actor_map_x,x
    clc
    adc.w #$0010
    sta.w hero_x,y
    lda.w actor_map_y,x
    inc a
    sta.w hero_y,y
.L1:
    rep #$20
    rts

; @routine C2:55E3 EnemyFallerThrow
; WHAT IT DOES: Lets go of the character the boss had caught.
; HOW: He comes 2 dots forward, gets animation $0E unless his $60 is in use, and his $1B4 becomes 1.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C255E3, $C255FE)
EnemyFallerThrow:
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

; @routine C2:560B EnemyFallerAim
; WHAT IT DOES: Script order: sets the speed so that the boss is at the character's place soon.
; HOW: Hands 12 to the common routine that shares the way out among so many steps.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C2560B, $C25626)
EnemyFallerAim:
    lda.w #$000C
    jsr.w ActorSpeedStraightAtHero
    rts

; @routine C2:5612 EnemyFallerBounce
; WHAT IT DOES: Movement each frame: a straight flight that bounces off walls and characters.
; HOW: Across first, then up and down; a blocked axis goes back and its speed changes sign.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C25612, $C2562D)
EnemyFallerBounce:
    lda.w actor_map_x,x
    clc
    adc.w actor_speed_x,x
    sta.w actor_map_x,x
    jsr.w ActorTouchesWall
    bcs .L1
    jsr.w ActorTouchesHero
    bcc .L2
.L1:
    lda.w actor_map_x,x
    sec
    sbc.w actor_speed_x,x
    sta.w actor_map_x,x
    lda.w actor_speed_x,x
    eor.w #$FFFF
    inc a
    sta.w actor_speed_x,x
.L2:
    lda.w actor_map_y,x
    clc
    adc.w actor_speed_y,x
    sta.w actor_map_y,x
    jsr.w ActorTouchesWall
    bcs .L3
    jsr.w ActorTouchesHero
    bcc .L4
.L3:
    lda.w actor_map_y,x
    sec
    sbc.w actor_speed_y,x
    sta.w actor_map_y,x
    lda.w actor_speed_y,x
    eor.w #$FFFF
    inc a
    sta.w actor_speed_y,x
.L4:
    rts

; @routine C2:5663 EnemyFallerChase
; WHAT IT DOES: Movement each frame: straight after the character the boss is after.
; HOW: The direction to him, one of 8, picks a speed of 2 dots a frame from a table; the common movement
; routine does the rest.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C25663, $C2567E)
EnemyFallerChase:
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
    lda.l faller_chase_speeds,x
    sta.b actor_scratch_1
    lda.l faller_chase_speeds+2,x
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.b actor_scratch_1
    sta.w actor_speed_x,x
    lda.b actor_scratch_2
    sta.w actor_speed_y,x
    jsr.w ActorMoveWhole
    rts

; @routine C2:56C3 EnemyFallerLanded
; WHAT IT DOES: Tells whether the boss is down, and if so puts it on the ground.
; HOW: From a height of 32 or less the height becomes 0 and the movement routine is taken off.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when it is down.
    %at($C256C3, $C256DE)
EnemyFallerLanded:
    lda.w actor_altitude,x
    sec
    sbc.w #$0020
    beq .L1
    bpl .L2
.L1:
    stz.w actor_altitude_part,x
    stz.w actor_altitude,x
    stz.w actor_move_routine,x
    sec
    rts
.L2:
    clc
    rts

; The jump table of EnemyFallerChooseAttack.
    %at($C25439, $C25454)
EnemyFallerAttackTable:
    dw lo16(EnemyFallerAttackFirst)
    dw lo16(EnemyFallerAttackSecond)
