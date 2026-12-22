; A boss that catches a character and holds him: moves, attacks, the hold, and its end.

; @routine C2:5FE0 EnemyCatcherDeathStart
; WHAT IT DOES: First state of the beaten boss: a last animation, and whoever is held comes free.
; HOW: Animation $AE, next state, frame count at 0. The first frame of that state is done at once.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C25FE0, $C25FF8)
EnemyCatcherDeathStart:
    ldx.b actor_now
    lda.w #$00AE
    jsr.w ActorSetAnimation
    inc.w actor_state,x
    stz.w actor_frames,x
    jsr.w EnemyCatcherFree

; @routine C2:5FF1 EnemyCatcherDeathEvent
; WHAT IT DOES: After 36 frames starts the event that belongs to the boss's end and gives the reward.
; HOW: The event's number is in $72 of the record. The Japanese version starts it directly, the US version
; through a routine that does some more first.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C25FF1, $C26009)
EnemyCatcherDeathEvent:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0024
    bne .L1
    stz.w actor_frames,x
    inc.w actor_state,x
    lda.w actor_end_event,x
if !JP == 0
    jsr.w EnemyStartEvent
else
    jsl low(EventDoorStart)
endif
    ldx.b actor_now
    jsl StatusDoorActorEnd
.L1:
    clc
    rts

; @routine C2:600F EnemyCatcherDeathVanish
; WHAT IT DOES: 24 frames later takes the boss's picture away.
; HOW: Next state, bit 2 of $70 on, field $A7 at 0.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C2600F, $C26028)
EnemyCatcherDeathVanish:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0018
    bcc .L1
    stz.w actor_frames,x
    inc.w actor_state,x
    lda.w actor_flags,x
    ora.w #$0004
    sta.w actor_flags,x
    stz.w actor_shadow_size,x
.L1:
    clc
    rts

; @routine C2:602D EnemyCatcherDeathEnd
; WHAT IT DOES: Last state of the beaten boss: after 24 more frames the actor may go.
; HOW: Looks at the count in $96. Nothing in memory changes.
; WAITS: no.
; Entry: nothing. Exit: true once the count is at 24.
    %at($C2602D, $C26046)
EnemyCatcherDeathEnd:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0018
    bcc .L1
    sec
    rts
.L1:
    clc
    rts

if !JP == 0
; @routine C2:603B EnemyCatcherStartMarked
; WHAT IT DOES: Start of the boss in the US version.
; HOW: Writes $C7 to field $A2, then goes on as the Japanese version does.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C2603B, $C2603B)
EnemyCatcherStartMarked:
    jsr.w ActorSetPictureC7
endif

; @routine C2:603E EnemyCatcherStart
; WHAT IT DOES: Start of the boss: the first form begins at rest, the second hunting.
; HOW: The form in $42 is copied to $7E; field $1E becomes 16.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C2603E, $C26054)
EnemyCatcherStart:
    lda.w actor_variant,x
    sta.w actor_mode,x
    lda.w #$0010
    sta.w actor_body_size,x
    rts

; @routine C2:604B EnemyCatcherChooseMove
; WHAT IT DOES: Picks the boss's next move.
; HOW: What it is about ($7E: at rest, hunting, holding) picks one of three routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: the address of the move's script.
    %at($C2604B, $C26061)
EnemyCatcherChooseMove:
    lda.w actor_mode,x
    asl a
    tax
    jmp.w (EnemyCatcherMoveTable,x)

; @routine C2:6059 EnemyCatcherMoveAtRest
; WHAT IT DOES: The move while the boss is at rest; it wakes when it is hurt enough.
; HOW: With under 2 quarters of its hit points in the common count one script; else it goes over to hunting
; with another.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C26059, $C2606F)
EnemyCatcherMoveAtRest:
    ldx.b actor_now
    jsr.w ActorOwnLoss
    cmp.w #$0002
    bcs .L1
    lda.w #ver($DD60,$DD84)
    rts
.L1:
    ldx.b actor_now
    lda.w #$0001
    sta.w actor_mode,x
    lda.w #ver($DD63,$DD87)
    rts

; @routine C2:6073 EnemyCatcherMoveHunting
; WHAT IT DOES: The move while the boss hunts: by the nearest character's distance and direction.
; HOW: Under 3 steps of 16 away a table by direction, unless that is the script it has just had ($B0);
; then, and at 3 steps, the second table; from 4 steps on the third.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C26073, $C26089)
EnemyCatcherMoveHunting:
    ldx.b actor_now
    jsr.w ActorLookAtNearestFour
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0003
    bcs .L1
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l catcher_near_moves,x
    ldx.b actor_now
    cmp.w actor_owner,x
    beq .L2
    rts
.L1:
    cmp.w #$0004
    bcs .L3
.L2:
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l catcher_middle_moves,x
    rts
.L3:
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l catcher_far_moves,x
    rts

; @routine C2:60AD EnemyCatcherLookUpUnused
; WHAT IT DOES: Nothing that shows: looks up a script by direction; no code reaches it.
; HOW: All four words of its table are the same script. The word is only left in the accumulator.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing in memory.
    %at($C260AD, $C260C3)
EnemyCatcherLookUpUnused:
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l catcher_unused_moves,x
    rts

; @routine C2:60B7 EnemyCatcherMoveHolding
; WHAT IT DOES: The move while the boss holds somebody.
; HOW: Always the same script.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C260B7, $C260CD)
EnemyCatcherMoveHolding:
    lda.w #ver($DD77,$DD9B)
    rts

; @routine C2:60BB EnemyCatcherChooseAttack
; WHAT IT DOES: Picks the boss's next attack.
; HOW: What it is about ($7E) picks one of three routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: the address of the attack's script, and true if there is none.
    %at($C260BB, $C260D1)
EnemyCatcherChooseAttack:
    lda.w actor_mode,x
    asl a
    tax
    jmp.w (EnemyCatcherAttackTable,x)

; @routine C2:60C9 EnemyCatcherAttackAtRest
; WHAT IT DOES: The attack while the boss is at rest.
; HOW: Always the same script.
; WAITS: no.
; Entry: nothing. Exit: the address of the attack's script, and false.
    %at($C260C9, $C260DF)
EnemyCatcherAttackAtRest:
    lda.w #ver($DD82,$DDA6)
    clc
    rts

; @routine C2:60CE EnemyCatcherAttackHunting
; WHAT IT DOES: The attack while the boss hunts: a turn, the catch, or an attack from afar.
; HOW: Very near (under 2 in the common count) one time in three only a move by direction. Under 4, with
; the character closer than 16 across or 8 down, the boss well inside the screen and the character free, it
; goes over to holding, with a script by direction. Otherwise, with 2 or more quarters in the count of hit
; points, one script for each form; with less it has no attack.
; WAITS: no.
; Entry: nothing. Exit: the address of the attack's script and false; or true, with the count of hit
; points, if there is none.
    %at($C260CE, $C260E4)
EnemyCatcherAttackHunting:
    ldx.b actor_now
    jsr.w ActorLookAtNearestFour
    lda.w actor_nearest_hero,x
    jsr.w ActorNearnessOfHero
    cmp.w #$0002
    bcs .L2
    lda.w #$0002
    jsr.w ActorRandom
    bne .L1
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l catcher_near_moves,x
    clc
    rts
.L1:
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    jsr.w ActorNearnessOfHero
.L2:
    cmp.w #$0004
    bcs .L3
    lda.w actor_nearest_hero,x
    jsr.w ActorIsOffHeroLines
    bcs .L3
    lda.w actor_screen_x,x
    cmp.w #ver($0040,$0030)
    bcc .L3
    cmp.w #ver($00C0,$00D0)
    bcs .L3
    lda.w actor_screen_y,x
    cmp.w #ver($0040,$0030)
    bcc .L3
    cmp.w #ver($00A0,$00B0)
    bcs .L3
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_plane,y
    cmp.w actor_plane,x
    bne .L3
    lda.w actor_effect,y
    bne .L3
    lda.w actor_look_marks,y
    bne .L3
    lda.w actor_act_wanted,y
    cmp.w #$0024
    beq .L3
    lda.w #$0002
    sta.w actor_mode,x
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l catcher_catch_scripts,x
    clc
    rts
.L3:
    jsr.w ActorOwnLoss
    cmp.w #$0002
    bcc .L5
    lda.w actor_variant,x
    bne .L4
    lda.w #ver($DD84,$DDA8)
    clc
    rts
.L4:
    lda.w #ver($DD92,$DDB6)
    clc
    rts
.L5:
    sec
    rts

; @routine C2:6170 EnemyCatcherAttackHolding
; WHAT IT DOES: The attack while the boss holds somebody.
; HOW: Always the same script.
; WAITS: no.
; Entry: nothing. Exit: the address of the attack's script, and false.
    %at($C26170, $C26186)
EnemyCatcherAttackHolding:
    lda.w #ver($DD60,$DD84)
    clc
    rts

; @routine C2:6175 EnemyCatcherHurtScript
; WHAT IT DOES: Looks up the script to go on with when the boss is hit, by what it is about.
; HOW: From a table.
; WAITS: no.
; Entry: self, the actor's record. Exit: the script's address.
    %at($C26175, $C2618B)
EnemyCatcherHurtScript:
    lda.w actor_mode,x
    asl a
    tax
    lda.l catcher_hurt_scripts,x
    rts

; @routine C2:617F EnemyCatcherCleanUp
; WHAT IT DOES: What the boss has to put right when it ends: whoever it holds comes free.
; HOW: A call.
; WAITS: no.
; Entry: self, the actor's record. Exit: what the letting go hands back.
    %at($C2617F, $C26195)
EnemyCatcherCleanUp:
    jsr.w EnemyCatcherFree
    rts

; @routine C2:6183 EnemyCatcherSetWeapon
; WHAT IT DOES: Script order: gives the boss the attack values of its own weapon number.
; HOW: Number $25 for the first form, $26 for the second.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26183, $C26199)
EnemyCatcherSetWeapon:
    ldx.b actor_now
    lda.w actor_variant,x
    bne .L1
    lda.w #$0025
    jsl StatusDoorActorSetKind
    rts
.L1:
    lda.w #$0026
    jsl StatusDoorActorSetKind
    rts

; @routine C2:619A EnemyCatcherReady
; WHAT IT DOES: Tells whether the boss may go on with its script.
; HOW: The second form always; the first when the nearest character is under 4 steps of 16 away.
; WAITS: no.
; Entry: self, the actor's record. Exit: true if it may.
    %at($C2619A, $C261B0)
EnemyCatcherReady:
    lda.w actor_variant,x
    bne .L1
    jsr.w ActorLookAtNearestFour
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0004
    bcc .L1
    clc
    rts
.L1:
    sec
    rts

; @routine C2:61B1 EnemyCatcherRandomWay
; WHAT IT DOES: Script order: a random speed.
; HOW: Across and down each -1, 0 or 1 dot a frame.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C261B1, $C261C7)
EnemyCatcherRandomWay:
    lda.w #$0002
    jsr.w ActorRandom
    dec a
    sta.b actor_scratch_1
    lda.w #$0002
    jsr.w ActorRandom
    dec a
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.b actor_scratch_1
    sta.w actor_speed_x,x
    lda.b actor_scratch_2
    sta.w actor_speed_y,x
    rts

; @routine C2:61D0 EnemyCatcherCatch
; WHAT IT DOES: Script order: catches the character the boss is after.
; HOW: Only if his $60 and $0E are 0 and he is not held already. He gets animation $24 and is held. If it
; does not work the script's place at $0236 goes one on and the boss is hunting again.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C261D0, $C261E6)
EnemyCatcherCatch:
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
    lda.w actor_act_wanted,y
    cmp.b #$24
    beq .L1
    lda.b #$24
    sta.w actor_act_wanted,y
    lda.b #$01
    ora.w actor_conditions,y
    sta.w actor_conditions,y
    lda.b #$20
    sta.w actor_held_time,y
    rep #$20
    rts
.L1:
    rep #$20
    inc.b script_place_next
    lda.w #$0001
    sta.w actor_mode,x
    rts

; @routine C2:620D EnemyCatcherHideHeld
; WHAT IT DOES: Takes the held character out of sight.
; HOW: Only if his $60 and $0E are 0 and $11 shows animation $A4, the one of being held. Bit 7 of $0E is
; set and the hold begins anew. Another boss uses it too.
; WAITS: no.
; Entry: self, the actor's record. Exit: the character's record.
    %at($C2620D, $C26223)
EnemyCatcherHideHeld:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    sep #$20
    lda.w actor_effect,y
    bne .L1
    lda.w hero_animation_now,y
    cmp.b #$A4
    bne .L1
    lda.w actor_look_marks,y
    bne .L1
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

; @routine C2:6242 EnemyCatcherSpit
; WHAT IT DOES: Script order: lets the held character go and hunts again.
; HOW: Unless his $60 is in use or the boss is beaten (bit 15 of $190) he gets animation $0E. In any case
; the hold ends and he is seen again.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C26242, $C26258)
EnemyCatcherSpit:
    lda.w #$0001
    sta.w actor_mode,x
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

; @routine C2:6273 EnemyCatcherFree
; WHAT IT DOES: Lets the held character go without more ado, and puts the boss's colours right.
; HOW: Ends the hold, then runs on into the routine for the colours.
; WAITS: no.
; Entry: self, the actor's record. Exit: what the loading of the colours hands back.
    %at($C26273, $C26289)
EnemyCatcherFree:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    sep #$20
    lda.b #$01
    sta.w actor_held_time,y
    lda.b #$7F
    and.w actor_look_marks,y
    sta.w actor_look_marks,y
    rep #$20
    jsr.w EnemyCatcherColours
    rts

; @routine C2:6292 EnemyCatcherLoadValues
; WHAT IT DOES: Script order: loads the values of enemy number $7A into the boss's record.
; HOW: A far call with the actor's record.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26292, $C262A8)
EnemyCatcherLoadValues:
    ldx.b actor_now
    lda.w #$007A
    jsl EnemyDoorLoadValues
    rts

; @routine C2:629C EnemyCatcherColours
; WHAT IT DOES: Loads the boss's usual colours.
; HOW: Colour set $31 plus twice the form into the row kept in $18, then the sound program gets order 1
; with the number 4.
; WAITS: no.
; Entry: nothing. Exit: what the loading of the colours hands back.
    %at($C2629C, $C262B2)
EnemyCatcherColours:
    ldx.b actor_now
    lda.w actor_palettes,x
    and.w #$00FF
    tay
    lda.w actor_variant,x
    asl a
    clc
    adc.w #$0031
    tyx
    jsr.w EffectColorsSet
    lda.w #$0004
    jsr.w SoundActorOrderOne
    rts

; The jump table of EnemyCatcherChooseMove.
    %at($C26053, $C26069)
EnemyCatcherMoveTable:
    dw lo16(EnemyCatcherMoveAtRest)
    dw lo16(EnemyCatcherMoveHunting)
    dw lo16(EnemyCatcherMoveHolding)

; The jump table of EnemyCatcherChooseAttack.
    %at($C260C3, $C260D9)
EnemyCatcherAttackTable:
    dw lo16(EnemyCatcherAttackAtRest)
    dw lo16(EnemyCatcherAttackHunting)
    dw lo16(EnemyCatcherAttackHolding)
