; A great enemy with a second part that is an actor of its own: its moves, its anger, the part's picture.

if !JP == 0
; @routine C2:3F78 EnemyTwoPartStartFirstLook
; WHAT IT DOES: Start of this enemy in the US version.
; HOW: Sets the byte $C7 in the record ($A2), which the Japanese version does not do, then starts as there.
; WAITS: no.
; Entry: self, the enemy's record. Exit: nothing.
    %at($C23F78, $C23F78)
EnemyTwoPartStartFirstLook:
    jsr.w ActorSetPictureC7
endif

; @routine C2:3F7B EnemyTwoPartStart
; WHAT IT DOES: Start of this enemy: a height of 16, not angry, and the second part.
; HOW: The part keeps this enemy's record in $B0. That there may be no free actor is not looked at.
; WAITS: no.
; Entry: self, the enemy's record. Exit: nothing.
    %at($C23F7B, $C23F52)
EnemyTwoPartStart:
    lda.w #$0010
    sta.w actor_altitude,x
    stz.w actor_mode,x
    ldy.w #$3801
    ldx.w #lo16(EnemySecondPartUpdate)
    jsr.w ActorMake
    lda.b actor_now
    sta.w actor_owner,x
    rts

; @routine C2:3F93 EnemyTwoPartChooseMove
; WHAT IT DOES: Picks the enemy's next move.
; HOW: Looks whether it gets angry first. The move is by the direction of the nearest character, out of four;
; the angry enemy has four of its own. The character's number goes into the record the search hands back,
; which is that of the third character if that one is not in play.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C23F93, $C23F6A)
EnemyTwoPartChooseMove:
    jsr.w ActorFindNearestHero
    sta.w actor_nearest_hero,x
    jsr.w ActorHeroDirection4
    sta.w actor_hero_direction,x
    lda.w actor_mode,x
    bne .L1
    jsr.w EnemyTwoPartGetAngry
.L1:
    lda.w actor_hero_direction,x
    asl a
    clc
    adc.w actor_mode,x
    tax
    lda.l two_part_moves,x
    rts

; @routine C2:3FB5 EnemyTwoPartGetAngry
; WHAT IT DOES: Makes the enemy angry once it has lost half its hit points.
; HOW: Compares half of the word at $184 with the one at $182. Angry, it has 8 in $7E and stands at height
; 32; the second form ($42 not 0) stands at 40 in the Japanese version.
; WAITS: no.
; Entry: self, the enemy's record. Exit: true if it is angry now.
    %at($C23FB5, $C23F8C)
EnemyTwoPartGetAngry:
    lda.w actor_hit_points_full,x
    lsr a
    cmp.w actor_hit_points,x
    bcc .L3
    lda.w #$0008
    sta.w actor_mode,x
    lda.w actor_variant,x
    bne .L1
    lda.w #$0020
    sta.w actor_altitude,x
    bra .L2
.L1:
    lda.w #ver($0020,$0028)
    sta.w actor_altitude,x
.L2:
    sec
.L3:
    rts

; @routine C2:3FD9 EnemyTwoPartChooseAttack
; WHAT IT DOES: Picks the enemy's attack.
; HOW: Looks whether it is or gets angry; either way the choice goes alike, with scripts of its own for each.
; WAITS: no.
; Entry: self, the enemy's record. Exit: the script's address, and true if there is no attack now.
    %at($C23FD9, $C23FB0)
EnemyTwoPartChooseAttack:
    lda.w actor_mode,x
    bne .L5
    jsr.w EnemyTwoPartGetAngry
    bcs .L5
    jsr.w ActorLookAtNearestFour
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0004
    bcc .L2
    lda.w #$0000
    jsr.w ActorRandom
    bne .L1
    lda.w #$D25C
    clc
    rts
.L1:
    sec
    rts
.L2:
    lda.w #$0002
    jsr.w ActorRandom
    ldx.b actor_now
    and.w #$00FF
    bne .L3
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l two_part_attacks_first,x
    clc
    rts
.L3:
    cmp.w #$0001
    bne .L4
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l two_part_attacks_second,x
    clc
    rts
.L4:
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l two_part_attacks_third,x
    clc
    rts
.L5:
    jsr.w ActorLookAtNearestFour
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0004
    bcc .L7
    lda.w #$0000
    jsr.w ActorRandom
    bne .L6
    lda.w #$D270
    clc
    rts
.L6:
    sec
    rts
.L7:
    lda.w #$0002
    jsr.w ActorRandom
    ldx.b actor_now
    and.w #$00FF
    bne .L8
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l two_part_angry_first,x
    clc
    rts
.L8:
    cmp.w #$0001
    bne .L9
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l two_part_angry_second,x
    clc
    rts
.L9:
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l two_part_angry_third,x
    clc
    rts

; @routine C2:4083 EnemyTwoPartLookUpStruck
; WHAT IT DOES: Looks up the script for the enemy when it is struck.
; HOW: D226 in bank C2, or D228 when it is angry.
; WAITS: no.
; Entry: self, the enemy's record. Exit: the script's address.
    %at($C24083, $C2405A)
EnemyTwoPartLookUpStruck:
    lda.w actor_mode,x
    bne .L1
    lda.w #$D226
    rts
.L1:
    lda.w #$D228
    rts

; @routine C2:4090 EnemyTwoPartNothing
; WHAT IT DOES: Nothing.
; HOW: A plain return, for the place in the description at $78.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24090, $C24067)
EnemyTwoPartNothing:
    rts

; @routine C2:4091 EnemySecondPartUpdate
; WHAT IT DOES: The state routine of the second part.
; HOW: The state in $94 picks one of two routines.
; WAITS: no.
; Entry: self, the part's record. Exit: true when it is over.
    %at($C24091, $C24068)
EnemySecondPartUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemySecondPartStateTable,x)

; @routine C2:409D EnemySecondPartStart
; WHAT IT DOES: First frame of the second part.
; HOW: Animation $34 on the ground, and the routine that moves it with its enemy. The US version also sets
; the byte $C7 in the record ($A2).
; WAITS: no.
; Entry: nothing. Exit: true when it is over.
    %at($C2409D, $C24074)
EnemySecondPartStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    stz.w actor_altitude,x
    lda.w #$0034
    sta.w actor_move_choice,x
    jsr.w ActorSetAnimation
    lda.w #$0001
    sta.w actor_in_use,x
    inc.w actor_state,x
    stz.w actor_script_place,x
    stz.w actor_hero_direction,x
    lda.w #lo16(EnemyRiderPartFollow)
    sta.w actor_move_routine,x

; @routine C2:40C3 EnemySecondPartWatch
; WHAT IT DOES: Gives the second part the picture that goes with what its enemy is doing.
; HOW: Only when the enemy's step ($7A) or the direction it looks in ($AB) has changed. The step picks an
; animation from the list for the enemy's form: 0 leaves the picture as it is, $FF hides the part. A third
; list says how it is mirrored. The part is over when the enemy is two states into its end.
; WAITS: no.
; Entry: nothing. Exit: true when it is over.
    %at($C240C3, $C24097)
EnemySecondPartWatch:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_state,y
    cmp.w #$0006
    bcc .L1
    sec
    rts
.L1:
    lda.w actor_step,y
    sta.b actor_scratch_5
    lda.w actor_hero_direction,y
    sta.b actor_scratch_6
    lda.b actor_scratch_5
    cmp.w actor_script_place,x
    bne .L2
    lda.b actor_scratch_6
    cmp.w actor_hero_direction,x
    beq .L6
.L2:
    lda.b actor_scratch_5
    sta.w actor_script_place,x
    lda.b actor_scratch_6
    sta.w actor_hero_direction,x
    lda.w actor_variant,y
    bne .L3
    lda.w actor_script_place,x
    tax
    lda.l second_part_animations,x
    bra .L4
.L3:
    lda.w actor_script_place,x
    tax
    lda.l second_part_animations_other,x
.L4:
    and.w #$00FF
    beq .L6
    cmp.w #$00FF
    bne .L5
    ldx.b actor_now
    stz.w actor_in_use,x
    clc
    rts
.L5:
    ldx.b actor_now
    jsr.w ActorSetAnimation
    lda.w actor_script_place,x
    tax
    lda.l second_part_mirrors,x
    and.w #$00C0
    sta.b actor_scratch_1
    ldx.b actor_now
    lda.w actor_look,x
    and.w #$FF3F
    ora.b actor_scratch_1
    sta.w actor_look,x
    lda.w #$0001
    sta.w actor_in_use,x
.L6:
    clc
    rts

; The jump table of EnemySecondPartUpdate.
    %at($C24099, $C24070)
EnemySecondPartStateTable:
    dw lo16(EnemySecondPartStart)
    dw lo16(EnemySecondPartWatch)
