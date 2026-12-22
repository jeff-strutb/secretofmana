; A boss that catches a character: its choice of moves, the hold, its swaying flight and its end.

; @routine C2:7661 EnemyHolderChooseMove
; WHAT IT DOES: Picks the boss's next move by how far away the nearest character is and which way he stands.
; HOW: The distance counts in steps of 16. Nearer than 3 steps the move comes from a table by direction,
; one table for each form of the boss ($42). Farther off the first form takes another table by direction,
; but from 6 steps on one time in eight a script of its own; the second form takes one of three scripts by
; chance.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script, and false.
    %at($C27661, $C2766F)
EnemyHolderChooseMove:
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorHeroDirection4
    lda.b picture_scratch_2
    ldx.b actor_now
    sta.w actor_hero_direction,x
    lda.w actor_variant,x
    bne .L3
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0003
    bcs .L1
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l enemy_holder_near_scripts,x
    clc
    rts
.L1:
    cmp.w #$0006
    bcc .L2
    lda.w #$0007
    jsr.w ActorRandom
    bne .L2
    lda.w #ver($ED63,$ED87)
    clc
    rts
.L2:
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l enemy_holder_far_scripts,x
    clc
    rts
.L3:
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0003
    bcs .L4
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l enemy_holder_near_scripts_2,x
    clc
    rts
.L4:
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l enemy_holder_far_scripts_2,x
    clc
    rts

; @routine C2:76D1 EnemyHolderLookUpTurn
; WHAT IT DOES: Looks up the script for the direction the character is in.
; HOW: The direction ($AB) picks the script's address from a table.
; WAITS: no.
; Entry: self, the actor's record. Exit: the script's address.
    %at($C276D1, $C276DF)
EnemyHolderLookUpTurn:
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l enemy_holder_turn_scripts,x
    rts

; @routine C2:76E3 EnemyHolderCatch
; WHAT IT DOES: Catches the character the boss is after, so that he can do nothing.
; HOW: Only if fields $60 and $0E of his record are both 0. Then animation $24 goes to $1E5, bit 7 is set in
; $0E, bit 0 in $190, and $1B4 becomes $20.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C276E3, $C276F1)
EnemyHolderCatch:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    sep #$20
    lda.w actor_effect,y
    bne .L1
    lda.w actor_look_marks,y
    bne .L1
    lda.b #$24
    sta.w actor_act_wanted,y
    lda.b #$80
    ora.w actor_look_marks,y
    sta.w actor_look_marks,y
    lda.b #$01
    ora.w actor_conditions,y
    sta.w actor_conditions,y
    lda.b #$20
    sta.w actor_held_time,y
.L1:
    rep #$20
    rts

; @routine C2:7716 EnemyHolderSwayDown
; WHAT IT DOES: Movement each frame: goes on while swaying on a slant, right and down together.
; HOW: The middle of the sway moves at the actor's speed, the angle turns by $20 of $400, and the same sine
; is added to the place across and to the place up and down.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C27716, $C27724)
EnemyHolderSwayDown:
    jsr.w EnemyHolderMoveMiddle
    lda.w actor_mode,x
    clc
    adc.w #$0020
    sta.w actor_mode,x
    jsr.w EnemyHolderSwayAcross
    jsr.w EnemyHolderSwayWith
    rts

; @routine C2:772A EnemyHolderSwayUp
; WHAT IT DOES: Movement each frame: goes on while swaying on the other slant, right and up together.
; HOW: As the first sway, but the sine is taken from the place up and down.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C2772A, $C27738)
EnemyHolderSwayUp:
    jsr.w EnemyHolderMoveMiddle
    lda.w actor_mode,x
    clc
    adc.w #$0020
    sta.w actor_mode,x
    jsr.w EnemyHolderSwayAcross
    jsr.w EnemyHolderSwayAgainst
    rts

; @routine C2:773E EnemyHolderMoveMiddle
; WHAT IT DOES: Moves the middle of the sway on by the actor's speed.
; HOW: The middle is $0358 across and $035C down, the speed $3C and $40 of the record.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C2773E, $C2774C)
EnemyHolderMoveMiddle:
    lda.w boss_own_word_1
    clc
    adc.w actor_speed_x,x
    sta.w boss_own_word_1
    lda.w boss_own_word_2
    clc
    adc.w actor_speed_y,x
    sta.w boss_own_word_2
    rts

; @routine C2:7753 EnemyHolderSwayAcross
; WHAT IT DOES: Sets the place across from the middle and the sway.
; HOW: Sine of the angle in $7E times 8, plus the middle.
; WAITS: no.
; Entry: self, the actor's record. Exit: the actor's record.
    %at($C27753, $C27761)
EnemyHolderSwayAcross:
    lda.w actor_mode,x
    jsr.w ActorSine
    sta.b multiply_a
    lda.w #$0008
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    ldx.b actor_now
    lda.b product_low+1
    clc
    adc.w boss_own_word_1
    sta.w actor_map_x,x
    rts

; @routine C2:776F EnemyHolderSwayWith
; WHAT IT DOES: Sets the place up and down from the middle and the sway, down when the actor goes right.
; HOW: The middle plus the sine of the angle in $7E times 8.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C2776F, $C2777D)
EnemyHolderSwayWith:
    lda.w actor_mode,x
    jsr.w ActorSine
    sta.b multiply_a
    lda.w #$0008
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    ldx.b actor_now
    lda.w boss_own_word_2
    clc
    adc.b product_low+1
    sta.w actor_map_y,x
    rts

; @routine C2:778B EnemyHolderSwayAgainst
; WHAT IT DOES: Sets the place up and down from the middle and the sway, up when the actor goes right.
; HOW: The middle less the sine of the angle in $7E times 8.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C2778B, $C27799)
EnemyHolderSwayAgainst:
    lda.w actor_mode,x
    jsr.w ActorSine
    sta.b multiply_a
    lda.w #$0008
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    ldx.b actor_now
    lda.w boss_own_word_2
    sec
    sbc.b product_low+1
    sta.w actor_map_y,x
    rts

; @routine C2:7A29 EnemyHolderLetGo
; WHAT IT DOES: Lets the caught character go.
; HOW: If field $60 of his record is 0 and the boss itself is not beaten (bit 7 of $190) animation $0E goes
; to $1E5. In any case $1B4 becomes 1 and bit 7 of $0E is cleared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27A29, $C27A31)
EnemyHolderLetGo:
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    sep #$20
    lda.w actor_effect,y
    bne .L1
    lda.w actor_conditions,x
    bmi .L1
    lda.b #$0E
    sta.w actor_act_wanted,y
.L1:
    lda.b #$01
    sta.w actor_held_time,y
    lda.b #$7F
    and.w actor_look_marks,y
    sta.w actor_look_marks,y
    rep #$20
    rts

; @routine C2:7A56 EnemyHolderDeathStart
; WHAT IT DOES: First step of the boss's end: lets the character go and starts the end every boss has.
; HOW: Waits until the low byte of field $60 is 0.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C27A56, $C27A5E)
EnemyHolderDeathStart:
    ldx.b actor_now
    lda.w actor_effect,x
    and.w #$00FF
    bne .L1
    inc.w actor_state,x
    jsr.w EnemyHolderRelease
    jsr.w EnemyDefeatFlash
.L1:
    clc
    rts

; @routine C2:7A6B EnemyHolderDeathFlash
; WHAT IT DOES: Second step of the boss's end: its colours run for 24 frames.
; HOW: Turns its colour sets by one colour a frame; after that $A7 is cleared and the next step follows.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C27A6B, $C27A73)
EnemyHolderDeathFlash:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0018
    bcs .L1
    jsr.w ActorTurnRowColours
    clc
    rts
.L1:
    stz.w actor_shadow_size,x
    inc.w actor_state,x
    clc
    rts

; @routine C2:7A82 EnemyHolderDeathBurst
; WHAT IT DOES: Third step of the boss's end: it bursts, with a sound and a flash of colour.
; HOW: Look word $9811, animation $15C, sound order $8A00 and palette $48 into colour set 15.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C27A82, $C27A8A)
EnemyHolderDeathBurst:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w #$9811
    sta.w actor_look,x
    lda.w #$015C
    jsr.w ActorSetAnimation
    stz.w actor_frames,x
    jsr.w EnemyDefeatNothing
    lda.w #$8A00
    jsr.w ActorAskForMessage
    lda.w #$0048
    ldx.w #$000F
    jsr.w EffectColorsSet
    clc
    rts

; @routine C2:7AAA EnemyHolderDeathVanish
; WHAT IT DOES: Fourth step of the boss's end: once the burst is over the boss is no longer drawn.
; HOW: Waits for the end of the animation ($9E), then clears the use mark and the frame count.
; WAITS: no.
; Entry: nothing. the carry, handed back when the burst is over. Exit: false till then.
    %at($C27AAA, $C27AB2)
EnemyHolderDeathVanish:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    stz.w actor_in_use,x
    stz.w actor_frames,x
    inc.w actor_state,x
    rts
.L1:
    clc
    rts

; @routine C2:7ABD EnemyHolderDeathReward
; WHAT IT DOES: Fifth step of the boss's end: after 24 frames hands the actor to the main program's routine
; for a beaten enemy.
; HOW: Counts with $96, then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C27ABD, $C27AC5)
EnemyHolderDeathReward:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0018
    bcc .L1
    inc.w actor_state,x
    jsl StatusDoorActorEnd
.L1:
    clc
    rts

; @routine C2:7AD0 EnemyHolderDeathMessage
; WHAT IT DOES: Last step of the boss's end: when the characters are free and no window is open, starts the
; event that follows the fight.
; HOW: Waits while bit 7 of any of $D9 to $DB or bit 5 of $1D04 is set. The event is $72 of the record; with
; none the step goes on for good.
; WAITS: no.
; Entry: nothing. Exit: true when the event was started and the boss is done.
    %at($C27AD0, $C27AD8)
EnemyHolderDeathMessage:
    ldx.b actor_now
    lda.w player_hero_bits
    ora.w player_hero_bits+1
    ora.w player_hero_bits+2
    bit.w #$0080
    bne .L1
    lda.w text_status
    bit.w #$0020
    bne .L1
    lda.w actor_end_event,x
    beq .L1
if !JP == 0
    jsr.w EnemyStartEvent
else
    jsl low(EventDoorStart)
endif
    sec
    rts
.L1:
    clc
    rts
