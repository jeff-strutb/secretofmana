; The movements an actor makes when it is struck, dodges, falls or is healed.

; @routine C0:4E6B StatusActDodgeFar
; WHAT IT DOES: Has an actor dodge a blow; the far way in.
; HOW: A call.
; WAITS: no.
; Entry: the actor record's offset. Exit: nothing.
    %at($C04E6B, $C04DCF)
StatusActDodgeFar:
    jsr.w StatusActDodge
    rtl

; @routine C0:4E6F StatusActDodge
; WHAT IT DOES: Has an actor dodge a blow that missed.
; HOW: One of three acts by chance, $11 to $13 for a character or one of the special enemies, $0C to $0E for
; the others. Not for one who is down or held by an ailment, who has another act waiting, or whose number is
; still to be shown.
; WAITS: no.
; Entry: the actor record's offset. Exit: nothing.
    %at($C04E6F, $C04DD3)
StatusActDodge:
    rep #$20
    lda.w actor_condition_now,x
    bit.w #$C57D
    sep #$20
    bne .L4
    lda.w actor_act,x
    bmi .L1
    rts
.L1:
    lda.w actor_show_number,x
    bne .L4
    jsr.w StatusRandom
    sta.l WRMPYA
    lda.b #$03
    sta.l WRMPYB
    lda.w actor_marks,x
    bit.b #$81
    bne .L2
    lda.b #$0C
    bra .L3
.L2:
    lda.b #$11
.L3:
    clc
    adc.l RDMPYH
    sta.w actor_act,x
.L4:
    rts

; @routine C0:4EA9 StatusActFallDead
; WHAT IT DOES: Has an actor without hit points fall.
; HOW: The act after the one for being struck, whose number is at $03A4; it stays down for $20 turns.
; WAITS: no.
; Entry: the actor record's offset. Exit: nothing.
    %at($C04EA9, $C04E0D)
StatusActFallDead:
    sep #$20
    lda.b rules_scratch
    inc a
    sta.w actor_act,x
    lda.b #$02
    sta.w actor_condition_now,x
    lda.b #$20
    sta.w actor_ailment_timers+2,x
    rts

; @routine C0:4EBC StatusActStruck
; WHAT IT DOES: Has an actor flinch or fall from the damage it has taken.
; HOW: Damage above a quarter of its most hit points makes it fall (the next act, and bit 1 of $E190), less
; makes it flinch (bit 0). An enemy stays so for an eighth of the damage in turns, at least 6, a character
; for 1. Without hit points it falls dead. An actor held by an ailment does nothing.
; WAITS: no.
; Entry: the actor record's offset; the damage at $0389. Exit: A, of which only the high byte counts: that of
; the ailments, of an eighth of the damage, or 0.
    %at($C04EBC, $C04E20)
StatusActStruck:
    rep #$20
    lda.w actor_condition_now,x
    bit.w #$C578
    sep #$20
    bne .L6
    lda.b #$01
    sta.b rules_new_conditions
    lda.b #$0D
    sta.b rules_scratch
    lda.w actor_marks,x
    bit.b #$81
    bne .L1
    lda.b #$08
    sta.b rules_scratch
.L1:
    rep #$20
    lda.w object_hit_points,x
    beq StatusActFallDead
    lda.w object_hit_points_most,x
    lsr a
    lsr a
    sta.b rules_scratch_third
    cmp.b blow_strength
    bcs .L2
    inc.b rules_scratch
    asl.b rules_new_conditions
.L2:
    lda.b blow_strength
    lsr a
    lsr a
    lsr a
    sep #$20
    cmp.b #$06
    bcs .L3
    lda.b #$06
.L3:
    sta.b rules_scratch_fourth
    lda.b rules_scratch
    jsr.w StatusActSet
    lda.w actor_condition_now,x
    and.b #$FC
    ora.b rules_new_conditions
    sta.w actor_condition_now,x
    lda.w actor_marks,x
    bpl .L4
    lda.b #$01
    bra .L5
.L4:
    lda.b rules_scratch_fourth
.L5:
    sta.w actor_ailment_timers+2,x
.L6:
    rts

; @routine C0:4F1E StatusActMagicLost
; WHAT IT DOES: Has an actor flinch from the loss of magic points.
; HOW: The same acts as for damage; the stronger one when the loss is above a quarter of the most magic
; points. An actor held by an ailment does nothing.
; WAITS: no.
; Entry: the actor record's offset; the loss at $0389. Exit: A, of which only the high byte counts, that of
; the ailments.
    %at($C04F1E, $C04E82)
StatusActMagicLost:
    rep #$20
    lda.w actor_condition_now,x
    bit.w #$C578
    sep #$20
    bne .L3
    lda.b #$08
    sta.b rules_scratch
    lda.w actor_marks,x
    bit.b #$81
    beq .L1
    lda.b #$0D
    sta.b rules_scratch
.L1:
    lda.w object_magic_points_most,x
    lsr a
    lsr a
    cmp.b blow_strength
    bcs .L2
    inc.b rules_scratch
.L2:
    lda.b rules_scratch
    jsr.w StatusActSet
    lda.b #$03
    sta.w actor_ailment_timers+2,x
.L3:
    rts

; @routine C0:4F4F StatusActHealed
; WHAT IT DOES: Has an actor show that it was healed.
; HOW: Act $2B for a character or a special enemy, $12 for the others. An actor held by an ailment does
; nothing.
; WAITS: no.
; Entry: the actor record's offset. Exit: A, of which only the high byte counts, that of the ailments.
    %at($C04F4F, $C04EB3)
StatusActHealed:
    rep #$20
    lda.w actor_condition_now,x
    bit.w #$C578
    sep #$20
    bne .L1
    lda.w actor_marks,x
    bit.b #$81
    bne .L2
    lda.b #$12
    jsr.w StatusActSet
.L1:
    rts
.L2:
    lda.b #$2B
    jsr.w StatusActSet
    rts

; @routine C0:4F6E StatusActSet
; WHAT IT DOES: Sets the act an actor does next.
; HOW: Not while a number is still to be shown over its head.
; WAITS: no.
; Entry: the act and the actor record's offset. Exit: nothing.
    %at($C04F6E, $C04ED2)
StatusActSet:
    pha
    lda.w actor_show_number,x
    beq .L1
    pla
    rts
.L1:
    pla
    sta.w actor_act,x
    rts
