; The end of an actor: the reward for it, and what it leaves behind.

; @routine C0:4177 StatusEnemyBeaten
; WHAT IT DOES: Deals with a beaten enemy when the actor code asks for it: reward, chest, clean table.
; HOW: Takes the actor as both of the pair, clears the message queue, gives out the reward, takes the mark
; for the end of the fight away, and clears in the three characters the marks of who hit them.
; WAITS: no.
; Entry: the actor record. Exit: nothing.
    %at($C04177, $C040DB)
StatusEnemyBeaten:
    phd
    phb
    php
    rep #$30
    txy
    jsr.w StatusTakePair
    jsl TextQueueReset
    ldx.b rules_second
    jsr.w StatusEnemyReward
    lda.b rules_flags
    and.b #$7F
    sta.b rules_flags
    stz.w menu_actor_hit_by
    stz.w girl_hit_by
    stz.w sprite_child_hit_by
    plp
    plb
    pld
    rtl

; @routine C0:4203 StatusActorDies
; WHAT IT DOES: What follows when an actor has lost its last hit point.
; HOW: Its magic and flags are cleared and nobody aims at it any more. A plain one goes on to the reward.
; With one whose death ends the fight, the mark for that is set, the three characters lose all ailments
; but death and bit 9, the dead one keeps only death, and the message queue is cleared; its reward comes
; later.
; WAITS: no.
; Entry: the actor record's offset. Exit: X, the offset, and Y as the last step leaves it.
    %at($C04203, $C04167)
StatusActorDies:
    sep #$20
    stz.w actor_shields,x
    stz.w actor_magic,x
    jsr.w StatusForgetActor
    lda.w actor_marks,x
    bit.b #$40
    beq StatusEnemyReward
    lda.b rules_flags
    ora.b #$80
    sta.b rules_flags
    rep #$20
    lda.w actor_condition_now
    and.w #$8200
    sta.w actor_condition_now
    lda.w girl_condition
    and.w #$8200
    sta.w girl_condition
    lda.w sprite_child_condition
    and.w #$8200
    sta.w sprite_child_condition
    lda.w #$8000
    sta.w actor_condition_now,x
    sep #$20
    jsl TextQueueReset
    ldx.b rules_second
    rts

; @routine C0:4247 StatusEnemyReward
; WHAT IT DOES: Gives the reward for an enemy and settles whether it leaves a chest.
; HOW: If one of the three characters did it, weapon skill, experience and money are given. A character, a
; boss or a kind with bit 0 set leaves nothing. Any other enemy is dead now and takes the kind of a chest,
; $F9 and up by bits 1 to 4 of $E1CA. The chest stays if bit 6 of its chance ($E1CE) is set or the low six
; bits reach a random number from 1 to 64; with bit 7 the low byte of the hit points goes from 0 to $FF.
; What the chest does when opened is given with the enemy ($E1CF), or it is a trap chosen by level: up to
; level 9 one of the first three, above that a worse one with each step.
; WAITS: no.
; Entry: the actor record's offset, and Y, handed through. Exit: X, the offset, and Y as the last step
; leaves it.
    %at($C04247, $C041AB)
StatusEnemyReward:
    lda.w actor_killer,x
    cmp.b #$03
    bcs .L1
    sta.b rules_first_number
    asl a
    sta.b rules_first+1
    ldy.b rules_first
    jsr.w StatusSkillForAll
    jsr.w StatusExperienceForAll
    jsr.w StatusMoneyFromEnemy
    ldx.b rules_second
.L1:
    lda.w actor_marks,x
    bit.b #$C1
    bne .L2
    lda.b #$80
    sta.w actor_condition_now+1,x
    stz.w actor_condition_now,x
    lda.w actor_drop_number,x
    and.b #$1E
    lsr a
    clc
    adc.b #$F9
    sta.w member_kind,x
    stz.w actor_weapon_in_hand,x
    lda.w actor_changes,x
    ora.b #$07
    sta.w actor_changes,x
    jsl StatusAilmentsEnforce
    jsr.w StatusRandom
    and.b #$3F
    inc a
    sta.b rules_scratch_third
    lda.w actor_chest_chance,x
    sta.b rules_scratch
    bit.b #$40
    bne .L3
    and.b #$3F
    cmp.b rules_scratch_third
    bcs .L3
    ldx.b rules_second
.L2:
    rts
.L3:
    lda.b rules_scratch
    bpl .L4
    dec.w object_hit_points,x
.L4:
    lda.b #$80
    sta.w actor_shields,x
    stz.w actor_magic,x
    lda.w actor_chest_effect,x
    beq .L5
    dec a
    bra .L7
.L5:
    lda.b #$03
    jsr.w StatusRandomBelow
    sta.b rules_scratch
    lda.w actor_level,x
    cmp.b #$0A
    bcc .L6
    lda.b #$02
    sta.b rules_scratch
    lda.w actor_level,x
    cmp.b #$0F
    bcc .L6
    inc.b rules_scratch
    cmp.b #$19
    bcc .L6
    inc.b rules_scratch
    cmp.b #$1E
    bcc .L6
    inc.b rules_scratch
    cmp.b #$24
    bcc .L6
    inc.b rules_scratch
    jsr.w StatusRandom
    cmp.b #$20
    bcs .L6
    inc.b rules_scratch
.L6:
    phx
    lda.b #$00
    xba
    lda.b rules_scratch
    tax
    lda.l chest_trap_table,x
    plx
.L7:
    sta.w actor_money,x
    lda.w actor_name,x
    sta.w actor_drop_number,x
    stz.w actor_level,x
    stz.w object_hit_points_most,x
    rts

; @routine C0:4315 StatusForgetActor
; WHAT IT DOES: Makes all six actors forget a dead one as their target or as the one who hit them.
; HOW: Goes through the records for its number: the two targets become $FF, the killer's place $0F. An
; original bug: if the attacker ($E1F0) is the dead one, $FF is written to the killer's place $E1EC and
; not to $E1F0.
; WAITS: no.
; Entry: nothing. Exit: Y, the last record's offset.
    %at($C04315, $C04279)
StatusForgetActor:
    stz.b rules_scratch_second
    stz.b rules_scratch_second+1
    lda.b #$06
    sta.b rules_count
.L1:
    ldy.b rules_scratch_second
    lda.b rules_second_number
    cmp.w menu_actor_targets,y
    bne .L2
    lda.b #$FF
    sta.w menu_actor_targets,y
.L2:
    lda.b rules_second_number
    cmp.w menu_actor_targets+1,y
    bne .L3
    lda.b #$FF
    sta.w menu_actor_targets+1,y
.L3:
    lda.b rules_second_number
    cmp.w actor_killer,y
    bne .L4
    lda.b #$0F
    sta.w actor_killer,y
.L4:
    lda.b rules_second_number
    cmp.w actor_attacker,y
    bne .L5
    lda.b #$FF
    sta.w actor_killer,y
.L5:
    inc.b rules_scratch_second+1
    inc.b rules_scratch_second+1
    dec.b rules_count
    bne .L1
    rts
