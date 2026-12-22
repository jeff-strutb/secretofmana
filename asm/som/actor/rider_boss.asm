; A boss with a loose part that rides on it: its start, its choice of moves and attacks.

; @routine C2:4143 EnemyRiderPartFollow
; WHAT IT DOES: Keeps the loose part on its boss, a little higher on the screen.
; HOW: The place of the record in $B0 is taken over, the place on the screen less 8.
; WAITS: no.
; Entry: part, the part's record. Exit: nothing.
    %at($C24143, $C24117)
EnemyRiderPartFollow:
    ldy.w actor_owner,x
    lda.w actor_map_x,y
    sta.w actor_map_x,x
    lda.w actor_map_y,y
    sta.w actor_map_y,x
    lda.w actor_screen_y,y
    sec
    sbc.w #$0008
    sta.w actor_screen_y,x
    rts

if !JP == 0
; @routine C2:41F8 EnemyRiderStartMarked
; WHAT IT DOES: Start of the boss with the loose part in the US version.
; HOW: The record's $A2 is set to $C7, then it runs on into the start proper. In the Japanese version the
; boss starts with that at once.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C241F8, $C241F8)
EnemyRiderStartMarked:
    jsr.w ActorSetPictureC7
endif

; @routine C2:41FB EnemyRiderStart
; WHAT IT DOES: Start of the boss: height 16, first mode, and its loose part is made.
; HOW: The part is an actor of its own that keeps this boss's record in $B0. If no actor is free the maker
; hands back 9 in place of a record, and the word goes to $7E:00B9.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C241FB, $C24224)
EnemyRiderStart:
    lda.w #$0010
    sta.w actor_altitude,x
    stz.w actor_mode,x
    ldy.w #$3801
    ldx.w #lo16(EnemySecondPartUpdate)
    jsr.w ActorMake
    lda.b actor_now
    sta.w actor_owner,x
    rts

; @routine C2:4213 EnemyRiderChooseMove
; WHAT IT DOES: Picks the boss's next move by the direction of the nearest character.
; HOW: In the first mode it looks whether half the hit points are gone, which changes to the second mode ($7E
; is 0 or 8). A table has a row of four scripts for each mode.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C24213, $C2423C)
EnemyRiderChooseMove:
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
    lda.l rider_moves,x
    rts

; @routine C2:4235 EnemyRiderChooseAttack
; WHAT IT DOES: Picks the boss's next attack.
; HOW: Each mode has its own scripts. From four blocks of 16 on it attacks one time in 256. Nearer there are
; three chances alike: two tables by direction and one script for all directions.
; WAITS: no.
; Entry: self, the actor's record. Exit: false and the script's address, or true for no attack.
    %at($C24235, $C2425E)
EnemyRiderChooseAttack:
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
    lda.w #ver($D4B3,$D45B)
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
    lda.l rider_attacks_a,x
    clc
    rts
.L3:
    cmp.w #$0001
    bne .L4
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l rider_attacks_b,x
    clc
    rts
.L4:
    lda.w #ver($D4B5,$D45D)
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
    lda.w #ver($D4CB,$D473)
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
    lda.l rider_attacks_c,x
    clc
    rts
.L8:
    cmp.w #$0001
    bne .L9
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l rider_attacks_d,x
    clc
    rts
.L9:
    lda.w #ver($D4CD,$D475)
    clc
    rts

; @routine C2:42D3 EnemyRiderHitScript
; WHAT IT DOES: Names the script that runs when the boss was hit.
; HOW: The script is at $D46D in the first mode and at $D46F in the second (Japan: $D415 and $D417).
; WAITS: no.
; Entry: self, the actor's record. Exit: the script's address.
    %at($C242D3, $C242FC)
EnemyRiderHitScript:
    lda.w actor_mode,x
    bne .L1
    lda.w #ver($D46D,$D415)
    rts
.L1:
    lda.w #ver($D46F,$D417)
    rts

; @routine C2:42E0 EnemyRiderNothing
; WHAT IT DOES: Nothing: the boss has no doings of its own at its end.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C242E0, $C24309)
EnemyRiderNothing:
    rts
