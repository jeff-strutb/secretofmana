; A boss with six parts that circle about it: its choice of moves and attacks, its flight, and the parts.

; @routine C2:62B8 EnemyOrbitStart
; WHAT IT DOES: Start of the boss.
; HOW: Field $7A at 1, $7E, which says that an attack has just been chosen, at 0.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C262B8, $C262CE)
EnemyOrbitStart:
    lda.w #$0001
    sta.w actor_step,x
    stz.w actor_mode,x
    rts

; @routine C2:62C2 EnemyOrbitChooseMove
; WHAT IT DOES: Picks the boss's next move.
; HOW: Right after an attack one time in two, otherwise one time in five, it goes after a character taken
; by chance. Else it is the nearest one, and one of three scripts goes by the direction he is in: 1 or 3,
; 0, 2.
; WAITS: no.
; Entry: self, the actor's record. Exit: the address of the move's script.
    %at($C262C2, $C262D8)
EnemyOrbitChooseMove:
    lda.w actor_mode,x
    beq .L1
    stz.w actor_mode,x
    lda.w #$0001
    jsr.w ActorRandom
    beq .L2
.L1:
    lda.w #$0004
    jsr.w ActorRandom
    bne .L3
.L2:
    lda.w #$0002
    jsr.w ActorRandom
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    lda.w #ver($DFC2,$DFE6)
    rts
.L3:
    ldx.b actor_now
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorHeroDirection4
    sta.w actor_hero_direction,x
    bit.w #$0001
    beq .L4
    lda.w #ver($DFBC,$DFE0)
    rts
.L4:
    bit.w #$0002
    bne .L5
    lda.w #ver($DFBE,$DFE2)
    rts
.L5:
    lda.w #ver($DFC0,$DFE4)
    rts

; @routine C2:630F EnemyOrbitChooseAttack
; WHAT IT DOES: Picks the boss's next attack.
; HOW: With the nearest character in direction 1 and near (under 3 in the common count) the form in $42
; picks the script; one time in three it does so in another table. Otherwise by chance from the form's own
; list. One script of the third form needs a character whose $190 is 0; if it is not there is no attack.
; WAITS: no.
; Entry: nothing. Exit: the address of the attack's script and false; or true, with the character's $190,
; if there is none.
    %at($C2630F, $C26325)
EnemyOrbitChooseAttack:
    ldx.b actor_now
    lda.b word_ones
    sta.w actor_mode,x
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorHeroDirection4
    sta.w actor_hero_direction,x
    cmp.w #$0001
    bne .L1
    lda.w actor_nearest_hero,x
    jsr.w ActorNearnessOfHero
    cmp.w #$0003
    bcs .L1
    ldx.b actor_now
    lda.w actor_variant,x
    asl a
    tax
    lda.l orbit_near_attacks,x
    clc
    rts
.L1:
    lda.w #$0002
    jsr.w ActorRandom
    bne .L2
    ldx.b actor_now
    lda.w actor_variant,x
    asl a
    tax
    lda.l orbit_special_attacks,x
    clc
    rts
.L2:
    ldx.b actor_now
    lda.w actor_variant,x
    bne .L3
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l orbit_attacks_first,x
    clc
    rts
.L3:
    cmp.w #$0002
    beq .L4
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l orbit_attacks_second,x
    clc
    rts
.L4:
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l orbit_attacks_third,x
    cmp.w #ver($DFD4,$DFF8)
    bne .L5
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_conditions,y
    bne .L6
    lda.w #ver($DFD4,$DFF8)
.L5:
    clc
    rts
.L6:
    stz.w actor_mode,x
    sec
    rts

; @routine C2:63AB EnemyOrbitNothing
; WHAT IT DOES: Nothing: the boss has nothing to put right when it ends.
; HOW: An empty routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C263AB, $C263C1)
EnemyOrbitNothing:
    rts

; @routine C2:63AC EnemyOrbitChase
; WHAT IT DOES: Flies after the nearest character, gaining speed.
; HOW: The direction to him, one of 8, picks what is added to the speed from the table at DC:E2F3, 1 a
; frame along either axis, with 4 as the limit. The pointer to the table is written bank first. Then the
; common movement that turns away from walls.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C263AC, $C263C2)
EnemyOrbitChase:
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorHeroDirection8
    ldx.b actor_now
    sta.w actor_hero_direction,x
    lda.w #$0004
    sta.b setup_progress
    lda.w #$DC00
    sta.b actor_scratch_pointer+1
    lda.w #$E2F3
    sta.b actor_scratch_pointer
    jsr.w ActorSpeedUpTowards
    lda.b word_zero
    jsr.w ActorMoveChoosing
    rts

; @routine C2:63D4 EnemyOrbitMakeParts
; WHAT IT DOES: Script order: sends out the six parts that circle about the boss.
; HOW: Each is an actor of its own. From tables come the middle of its circle ($B6, $B8, seen from the
; boss) and the two angles it starts with ($B0, $B2); the boss's record goes to $BA. Stops early when no
; actor is free.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C263D4, $C263EA)
EnemyOrbitMakeParts:
    lda.b actor_now
    sta.b actor_scratch_1
    lda.w #$0000
    sta.b setup_progress
.L1:
    ldy.w #$A901
    ldx.w #lo16(EnemyOrbitPartUpdate)
    jsr.w ActorMake
    bcs .L2
    txy
    lda.b setup_progress
    asl a
    asl a
    tax
    lda.l orbit_part_middles,x
    sta.w actor_move_choice,y
    lda.l orbit_part_middles+2,x
    sta.w actor_attack_choice,y
    lda.b setup_progress
    asl a
    tax
    lda.l orbit_part_angles_x,x
    sta.w actor_owner,y
    lda.l orbit_part_angles_y,x
    sta.w actor_script_place,y
    lda.b actor_scratch_1
    sta.w actor_struck_choice,y
    inc.b setup_progress
    lda.b setup_progress
    cmp.w #$0006
    bne .L1
.L2:
    rts

; @routine C2:641D EnemyOrbitPartUpdate
; WHAT IT DOES: One frame of a circling part.
; HOW: Goes at once if the boss is beaten (bit 15 of its $190). Else the state in $94 picks the routine:
; start, out, round, in.
; WAITS: no.
; Entry: self, the part's record. Exit: true when the part is to go.
    %at($C2641D, $C26433)
EnemyOrbitPartUpdate:
    ldy.w actor_struck_choice,x
    lda.w actor_conditions,y
    bmi .L1
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyOrbitPartStateTable,x)
.L1:
    sec
    rts

; @routine C2:6437 EnemyOrbitPartStart
; WHAT IT DOES: Start of a circling part.
; HOW: Next state, animation $C0, in play, the circle's size in $B4 at 1. The first step comes at once.
; WAITS: no.
; Entry: nothing. Exit: false, the part stays.
    %at($C26437, $C2644D)
EnemyOrbitPartStart:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w #$00C0
    jsr.w ActorSetAnimation
    lda.w #$0001
    sta.w actor_in_use,x
    sta.w actor_start_routine,x

; @routine C2:644B EnemyOrbitPartOut
; WHAT IT DOES: The part circles outward.
; HOW: The size grows by 4 a frame; when it would reach $50 the next state begins, in the same frame, for
; which the angles then turn a second time.
; WAITS: no.
; Entry: nothing. Exit: true when the part is to go.
    %at($C2644B, $C26461)
EnemyOrbitPartOut:
    ldx.b actor_now
    jsr.w EnemyCirclerTurn
    ldx.b actor_now
    lda.w actor_start_routine,x
    clc
    adc.w #$0004
    cmp.w #$0050
    bcs .L1
    sta.w actor_start_routine,x
    jsr.w EnemyCirclerPlace
    clc
    rts
.L1:
    inc.w actor_state,x
    stz.w actor_frames,x

; @routine C2:646C EnemyOrbitPartRound
; WHAT IT DOES: The part circles at its widest for 80 frames.
; HOW: Watches the frame count in $96; the angles turn and the place is worked out by common steps.
; WAITS: no.
; Entry: nothing. Exit: true when the part is to go.
    %at($C2646C, $C26482)
EnemyOrbitPartRound:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0050
    bcs .L1
    jsr.w EnemyCirclerTurn
    ldx.b actor_now
    jsr.w EnemyCirclerPlace
    clc
    rts
.L1:
    inc.w actor_state,x

; @routine C2:6483 EnemyOrbitPartIn
; WHAT IT DOES: The part circles inward again and goes.
; HOW: The size shrinks by 4 a frame; when it would fall below 0 the part is done.
; WAITS: no.
; Entry: nothing. Exit: true when the part is to go.
    %at($C26483, $C26499)
EnemyOrbitPartIn:
    ldx.b actor_now
    jsr.w EnemyCirclerTurn
    ldx.b actor_now
    lda.w actor_start_routine,x
    sec
    sbc.w #$0004
    bmi .L1
    sta.w actor_start_routine,x
    jsr.w EnemyCirclerPlace
    clc
    rts
.L1:
    sec
    rts

; The jump table of EnemyOrbitPartUpdate.
    %at($C2642F, $C26445)
EnemyOrbitPartStateTable:
    dw lo16(EnemyOrbitPartStart)
    dw lo16(EnemyOrbitPartOut)
    dw lo16(EnemyOrbitPartRound)
    dw lo16(EnemyOrbitPartIn)
