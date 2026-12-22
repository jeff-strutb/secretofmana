; The ailments of an actor: which of them hold, which shut out others, and how long they last.

; @routine C8:E301 StatusAilmentsEnforce
; WHAT IT DOES: Puts an actor's ailments into force: the ones a blow or a trap has just given, and any other
; change since the last time.
; HOW: The new ones at $039A, without those the actor is guarded against, join the word at $E190. $E1EE holds
; the ailments that were in force before; if nothing differs that is all. Else $0398 gathers what has begun
; and $03AE what has ended. The end of death makes a fresh start. Death takes all other ailments away.
; Then the rules of what shuts out what are applied, and what is left of the new ones gets its time: a
; quarter of the strength at $0396 less half the defence against magic, 20 at least, of which only the low
; byte is kept. At the end of an ailment of bit 7 the pads are given back their normal setup. The actor's
; values, shape and weapon's look are worked out again, and unless the whole party is without hit points
; the messages are made.
; WAITS: no.
; Entry: the actor record's offset, and Y, handed through. Exit: A, of which only the high byte means
; anything, 0 if nothing has changed; X, the offset; Y as the last step leaves it.
    %at($C8E301, $CA7060)
StatusAilmentsEnforce:
    rep #$20
    stz.b rules_ailments_begun
    lda.b rules_ailments_given
    ora.b rules_ailments_begun
    sta.b rules_ailments_begun
    lda.w actor_guarded_ailments,x
    eor.w #$FFFF
    sta.b rules_scratch
    and.b rules_ailments_begun
    sta.b rules_ailments_begun
    stz.b rules_ailments_given
    ora.w actor_condition_now,x
    and.b rules_scratch
    sta.w actor_condition_now,x
    lda.w actor_condition_in_force,x
    sta.b rules_scratch_second
    eor.w #$FFFC
    and.w actor_condition_now,x
    ora.b rules_ailments_begun
    sta.b rules_ailments_begun
    lda.w actor_condition_now,x
    and.w #$FFFC
    cmp.w actor_condition_in_force,x
    bne .L1
    lda.b rules_ailments_begun
    bne .L2
    sep #$20
    rtl
.L1:
    lda.w actor_changes,x
    ora.w #$0002
    sta.w actor_changes,x
.L2:
    lda.w #$FFFF
    sta.b rules_life_unchanged
    lda.w actor_condition_now,x
    eor.w #$FFFF
    and.w actor_condition_in_force,x
    sta.b ended_ailments_or_spell_y
    bpl .L3
    jsr.w StatusAilmentsRise
    rep #$20
.L3:
    lda.w actor_condition_now,x
    bpl .L4
    and.w #$8000
    sta.w actor_condition_now,x
    lda.b rules_ailments_begun
    and.w #$8000
    sta.b rules_ailments_begun
.L4:
    lda.b rules_ailments_begun
    bpl .L5
    lda.w #$8000
    sta.b rules_ailments_begun
    sta.w actor_condition_now,x
    stz.b rules_life_unchanged
.L5:
    lda.w actor_condition_now,x
    and.w #$FFFC
    sta.w actor_condition_in_force,x
    jsr.w StatusAilmentsLowGroup
    jsr.w StatusAilmentsShapeGroup
    jsr.w StatusAilmentsDrainGroup
    lda.b rules_ailments_begun
    and.w actor_condition_now,x
    sta.b rules_ailments_begun
    bit.w #$4560
    beq .L6
    lda.w actor_marks,x
    ora.w #$0002
    sta.w actor_marks,x
.L6:
    lda.w actor_magic_defence,x
    lsr a
    sta.b rules_scratch
    lda.b rules_strength
    lsr a
    lsr a
    sec
    sbc.b rules_scratch
    sep #$20
    bpl .L7
    lda.b #$00
.L7:
    cmp.b #$14
    bcs .L8
    lda.b #$14
.L8:
    sta.b rules_effect_time
    lda.b rules_ailments_begun+1
    bit.b #$60
    beq .L9
    lda.b rules_effect_time
    sta.w actor_ailment_timers+4,x
    lda.b rules_ailments_begun+1
.L9:
    bit.b #$1C
    beq .L10
    lda.b rules_effect_time
    sta.w actor_ailment_timers+3,x
.L10:
    rep #$20
    lda.b rules_ailments_begun
    bit.w #$0180
    sep #$20
    beq .L11
    lda.b rules_effect_time
    sta.w actor_ailment_timers+1,x
.L11:
    lda.b rules_ailments_begun
    bit.b #$7C
    beq .L12
    lda.b rules_effect_time
    sta.w actor_ailment_timers,x
.L12:
    lda.b rules_life_unchanged
    bne .L13
    lda.b #$FF
    sta.w actor_act,x
.L13:
    lda.b ended_ailments_or_spell_y
    bpl .L14
    jsl StatusPadsTurnFar
.L14:
    jsl StatusActorUpdate
    sep #$20
    lda.b #$05
    sta.w actor_look_timer,x
    jsr.w StatusLookSetBody
    jsr.w StatusLookSetHeld
    lda.b rules_flags
    ora.b #$40
    sta.b rules_flags
    lda.w object_state
    beq .L15
    ldy.w object_hit_points
    bne .L18
.L15:
    lda.w girl_state
    beq .L16
    ldy.w girl_hit_points
    bne .L18
.L16:
    lda.w sprite_child_state
    beq .L17
    ldy.w sprite_child_hit_points
    bne .L18
.L17:
    rtl
.L18:
    jsl TextSayAilments
    rtl

; @routine C8:E441 StatusAilmentsRise
; WHAT IT DOES: Gives an actor that is no longer dead a fresh start.
; HOW: All ailments, damage and magic points still to come are forgotten. A character's script is started
; again from its beginning, unless a player has the character. That last test has a bug: it takes the low
; three bits of the numbers $D9, $DA and $DB themselves, the addresses of the bytes that say who has whom,
; and not of what is there. So the first two characters always count as led by a player and the third never
; does.
; WAITS: no.
; Entry: the actor record's offset, and Y, handed through. Exit: the offset, and Y, which starting the script
; changes.
    %at($C8E441, $CA71A0)
StatusAilmentsRise:
    lda.w #$0000
    sta.b rules_ailments_begun
    sta.w actor_condition_now,x
    sta.b rules_life_unchanged
    sta.w actor_damage,x
    sta.w actor_magic_loss,x
    sep #$20
    lda.w actor_marks,x
    bmi .L1
    rts
.L1:
    lda.b rules_second_number
    inc a
    cmp.b #$03
    bne .L2
    inc a
.L2:
    sta.b rules_scratch_fifth
    lda.b #$D9
    and.b #$07
    cmp.b rules_scratch_fifth
    beq .L3
    lda.b #$DA
    and.b #$07
    cmp.b rules_scratch_fifth
    beq .L3
    lda.b #$DB
    and.b #$07
    cmp.b rules_scratch_fifth
    beq .L3
    lda.b rules_second_number
    clc
    adc.b #$80
    jsl ActorDoorScriptStart
    ldx.b rules_second
.L3:
    rts

; @routine C8:E487 StatusAilmentsLowGroup
; WHAT IT DOES: Of the ailments in bits 2 to 6 only the gravest is left, and it shuts out others too.
; HOW: Looks from bit 6 down and clears with one mask for each. A petrified actor also loses half of its hit
; points, with one added. Bit 4 is noted in $E1B1 for the act that goes with it.
; WAITS: no.
; Entry: the actor record's offset. Exit: nothing.
    %at($C8E487, $CA71E6)
StatusAilmentsLowGroup:
    rep #$20
    lda.w actor_condition_now,x
    bit.w #$0040
    beq .L1
    and.w #$9AC0
    sta.w actor_condition_now,x
    lsr.w object_hit_points,x
    inc.w object_hit_points,x
    rts
.L1:
    bit.w #$0020
    beq .L2
    and.w #$9AE0
    sta.w actor_condition_now,x
    rts
.L2:
    bit.w #$0010
    beq .L3
    and.w #$FBF0
    sta.w actor_condition_now,x
    lda.w actor_shields,x
    ora.w #$0001
    sta.w actor_shields,x
    rts
.L3:
    bit.w #$0008
    beq .L4
    and.w #$FBF0
    sta.w actor_condition_now,x
    rts
.L4:
    bit.w #$0004
    beq .L5
    and.w #$FFFC
    sta.w actor_condition_now,x
.L5:
    rts

; @routine C8:E4D7 StatusAilmentsShapeGroup
; WHAT IT DOES: Settles the ailments that give an actor another shape against each other and the rest.
; HOW: A moogle is nothing else of that kind. The shape by lot gives way to a tiny, petrified or bit 5 actor,
; else it shuts out nearly all others. The barrel gives way to any of $617B.
; WAITS: no.
; Entry: the actor record's offset. Exit: nothing.
    %at($C8E4D7, $CA7236)
StatusAilmentsShapeGroup:
    lda.w actor_condition_now,x
    bit.w #$1000
    beq .L1
    and.w #$92FF
    sta.w actor_condition_now,x
    rts
.L1:
    bit.w #$0800
    beq .L3
    bit.w #$0260
    bne .L2
    and.w #$9A13
    sta.w actor_condition_now,x
    rts
.L2:
    and.w #$F7FF
    sta.w actor_condition_now,x
    rts
.L3:
    bit.w #$0400
    beq .L4
    bit.w #$617B
    beq .L4
    and.w #$FBFF
    sta.w actor_condition_now,x
.L4:
    rts

; @routine C8:E50F StatusAilmentsDrainGroup
; WHAT IT DOES: Settles the two ailments that take hit points one by one.
; HOW: Bit 14 shuts out bit 13, the barrel and bit 8. Bit 13 gives way to $1860: moogle, other shape,
; petrified and bit 5.
; WAITS: no.
; Entry: the actor record's offset. Exit: nothing.
    %at($C8E50F, $CA726E)
StatusAilmentsDrainGroup:
    lda.w actor_condition_now,x
    bit.w #$4000
    beq .L1
    and.w #$DAFF
    sta.w actor_condition_now,x
    rts
.L1:
    bit.w #$2000
    beq .L2
    bit.w #$1860
    beq .L2
    and.w #$DFFF
    sta.w actor_condition_now,x
.L2:
    rts
