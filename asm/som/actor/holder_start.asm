; The boss that catches a character: its start with the row of parts behind it, and its choice of steps.

if !JP == 0
; @routine C2:74F9 EnemyHolderStartMarked
; WHAT IT DOES: Start of the catching boss in the American version.
; HOW: Sets $A2 of the record to $C7 first, then goes on into the common start.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C274F9, $C274F9)
EnemyHolderStartMarked:
    jsr.w ActorSetPictureC7
endif

; @routine C2:74FC EnemyHolderStart
; WHAT IT DOES: Start of the catching boss: notes the middle of its flight, puts it on the ground and makes
; the row of parts that trail behind it.
; HOW: Each part is an actor whose $B0 names the one before it, the first one's the boss. Their swing starts
; 204 of 1024 apart ($B2) and grows wider from part to part ($B4: 1, 2, 4, then 8). There are seven parts, or
; eight for the first variant; the last two are of the second kind, with their form 0 or 1 in $42. If no
; actor is free the maker hands back 9 in place of a record, and the words go there all the same.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C274FC, $C2750A)
EnemyHolderStart:
    lda.w actor_map_x,x
    sta.w boss_own_word_1
    lda.w actor_map_y,x
    sta.w boss_own_word_2
    lda.w #$0002
    sta.w actor_body_size,x
    sta.w actor_plane,x
    stz.w actor_altitude,x
    ldy.w #$1801
    ldx.w #lo16(EnemyTrailUpdate)
    jsr.w ActorMake
    lda.b actor_now
    sta.w actor_owner,x
    lda.w #$0000
    sta.w actor_script_place,x
    lda.w #$0001
    sta.w actor_start_routine,x
    stx.b actor_scratch_1
    ldy.w #$1801
    ldx.w #lo16(EnemyTrailUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_owner,x
    lda.w #$00CC
    sta.w actor_script_place,x
    lda.w #$0002
    sta.w actor_start_routine,x
    stx.b actor_scratch_1
    ldy.w #$3801
    ldx.w #lo16(EnemyTrailUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_owner,x
    lda.w #$0198
    sta.w actor_script_place,x
    lda.w #$0004
    sta.w actor_start_routine,x
    stx.b actor_scratch_1
    ldy.w #$3801
    ldx.w #lo16(EnemyTrailUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_owner,x
    lda.w #$0264
    sta.w actor_script_place,x
    lda.w #$0008
    sta.w actor_start_routine,x
    stx.b actor_scratch_1
    ldy.w #$3801
    ldx.w #lo16(EnemyTrailUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_owner,x
    lda.w #$0330
    sta.w actor_script_place,x
    lda.w #$0008
    sta.w actor_start_routine,x
    stx.b actor_scratch_1
    ldx.b actor_now
    lda.w actor_variant,x
    bne .L1
    ldy.w #$3801
    ldx.w #lo16(EnemyTrailUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_owner,x
    lda.w #$03FC
    sta.w actor_script_place,x
    lda.w #$0008
    sta.w actor_start_routine,x
    stx.b actor_scratch_1
.L1:
    ldy.w #$3801
    ldx.w #lo16(EnemyTrailTurningUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_owner,x
    lda.w #$04C8
    sta.w actor_script_place,x
    lda.w #$0008
    sta.w actor_start_routine,x
    stz.w actor_variant,x
    stx.b actor_scratch_1
    ldy.w #$3801
    ldx.w #lo16(EnemyTrailTurningUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_owner,x
    lda.w #$0594
    sta.w actor_script_place,x
    lda.w #$0008
    sta.w actor_start_routine,x
    lda.w #$0001
    sta.w actor_variant,x
    stx.b actor_scratch_1
    rts

; @routine C2:7605 EnemyHolderChooseStep
; WHAT IT DOES: Picks the direction of the boss's next step, turning by a quarter at most.
; HOW: One time in four the script for the direction it has already ($AB). Else the direction of the nearest
; character, one of four, is taken; if that is just opposite, the one before or after it by chance.
; WAITS: no.
; Entry: nothing. Exit: the address of the step's script.
    %at($C27605, $C27613)
EnemyHolderChooseStep:
    lda.w #$0003
    jsr.w ActorRandom
    bne .L1
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l holder_steps_same,x
    rts
.L1:
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorHeroDirection4
    lda.b picture_scratch_2
    sta.b actor_scratch_1
    ldx.b actor_now
    sec
    sbc.w actor_hero_direction,x
    bpl .L2
    eor.b word_ones
    inc a
.L2:
    cmp.w #$0002
    bne .L4
    lda.w #$0001
    jsr.w ActorRandom
    bne .L3
    lda.b actor_scratch_1
    inc a
    and.w #$0003
    sta.b actor_scratch_1
    bra .L4
.L3:
    lda.b actor_scratch_1
    dec a
    and.w #$0003
    sta.b actor_scratch_1
.L4:
    lda.b actor_scratch_1
    ldx.b actor_now
    sta.w actor_hero_direction,x
    asl a
    tax
    lda.l holder_steps_turned,x
    clc
    rts
