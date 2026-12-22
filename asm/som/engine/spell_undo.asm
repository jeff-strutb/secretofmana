; The spells that end what others have done: the cure, the reviver, and the one that takes magic off.

; @routine C8:E9FC MagicCureAilments
; WHAT IT DOES: Cures the target's ailments, or makes them end sooner.
; HOW: Tiny size goes at once. At level 8, or from 4 up with one target, all timers become 1 and the ailments
; are cleared but for bits 10 and 15. Else each of the five timers loses a quarter of the spell's strength,
; and bit 2 of $E1B1 asks for a message if an ailment is left.
; WAITS: no.
; Entry: the target's record and the caster's; the level at $039D, the strength at $0396. Exit: the target's
; record.
    %at($C8E9FC, $CA77F5)
MagicCureAilments:
    lda.w actor_condition_now+1,x
    and.b #$FD
    sta.w actor_condition_now+1,x
    lda.b magic_level
    cmp.b #$08
    bne .L2
.L1:
    lda.b #$01
    sta.w actor_ailment_timers,x
    sta.w actor_ailment_timers+1,x
    sta.w actor_ailment_timers+2,x
    sta.w actor_ailment_timers+3,x
    sta.w actor_ailment_timers+4,x
    rep #$20
    lda.w actor_condition_now,x
    and.w #$8400
    sta.w actor_condition_now,x
    sep #$20
    rts
.L2:
    cmp.b #$04
    bcc .L3
    lda.w object_spell_target_count,y
    cmp.b #$01
    bne .L3
    bra .L1
.L3:
    rep #$20
    lda.b rules_strength
    lsr a
    lsr a
    sep #$20
    sta.b rules_scratch
    lda.b #$05
    sta.b rules_count
.L4:
    lda.w actor_ailment_timers,x
    sec
    sbc.b rules_scratch
    bcs .L5
    lda.b #$00
.L5:
    bne .L6
    lda.b #$01
.L6:
    sta.w actor_ailment_timers,x
    inx
    dec.b rules_count
    bne .L4
    ldx.b rules_second
    ldx.b rules_second
    ldy.b rules_first
    lda.w actor_shields,x
    ora.b #$04
    sta.w actor_shields,x
    rts

; @routine C8:EB9F MagicRemedy
; WHAT IT DOES: The water spirit's cure for ailments.
; HOW: Strength, level for each target, the cure; then the players' controller setups again, since a
; confused character's directions may be right once more.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EB9F, $CA7998)
MagicRemedy:
    ldx.b rules_second
    lda.b #$04
    sta.b magic_element_factor
    jsr.w MagicStrength
    jsr.w MagicShareLevel
    jsr.w MagicCureAilments
    jsl StatusPadsTurnFar
    rts

; @routine C8:ED04 MagicRevive
; WHAT IT DOES: Brings a dead character back.
; HOW: Only for a character or one whose death ends the fight. Cures the ailments, takes death away and sets
; the healing to the spell's strength divided by 9 less the level for this target. With no hit points left he
; gets one, and damage that waited is forgotten.
; WAITS: no.
; Entry: only A's high byte means anything; the target's offset at $0385. Exit: the hit points before; only
; the high byte is wanted.
    %at($C8ED04, $CA7AFD)
MagicRevive:
    ldx.b rules_second
    lda.w actor_marks,x
    bit.b #$C0
    beq .L2
    lda.b #$04
    sta.b magic_element_factor
    jsr.w MagicStrength
    jsr.w MagicShareLevel
    jsr.w MagicCureAilments
    lda.w actor_condition_now+1,x
    and.b #$7F
    sta.w actor_condition_now+1,x
    rep #$20
    lda.b magic_strength
    sta.l WRDIVL
    sep #$20
    lda.b #$09
    sec
    sbc.b magic_level
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda.l RDDIVL
    sta.w actor_healing,x
    lda.w object_hit_points,x
    bne .L1
    inc.w object_hit_points,x
.L1:
    stz.w actor_damage,x
    sep #$20
.L2:
    rts

; @routine C8:EDCB MagicTakeOff
; WHAT IT DOES: The shade's spell that takes magic off the target.
; HOW: Damage of its own it does none, though its strength is worked out with the element. The charge is
; cleared. At level 8, or from 4 up with one target, the four timers of $E1B0 become 1 and the counts of the
; weapon's magic and of the wall 0. Else a quarter of the strength less half the target's defence against
; magic comes off each timer (only the low byte of it), four times one more than the level off the weapon's
; count and the level plus 2 off the wall's. A wall at 0 falls. A weapon without magic has the actor's values
; worked out anew. A wall that still stands gets a message.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EDCB, $CA7BC4)
MagicTakeOff:
    ldx.b rules_second
    stz.w actor_charge,x
    jsr.w MagicElement
    jsr.w MagicStrength
    lda.w actor_changes,x
    ora.b #$04
    sta.w actor_changes,x
    lda.b magic_level
    cmp.b #$08
    bne .L2
.L1:
    lda.b #$01
    sta.w actor_attack_magic_time,x
    sta.w actor_hit_magic_time,x
    sta.w actor_evade_magic_time,x
    sta.w actor_defence_magic_time,x
    stz.w actor_weapon_magic_left,x
    stz.w actor_wall_count,x
    jmp.w .L15
.L2:
    cmp.b #$04
    bcc .L3
    lda.w object_spell_target_count,y
    cmp.b #$01
    bne .L3
    bra .L1
.L3:
    rep #$20
    lda.w actor_magic_defence,x
    lsr a
    sta.b rules_scratch
    lda.b rules_strength
    lsr a
    lsr a
    sec
    sbc.b rules_scratch
    bcs .L4
    lda.w #$0000
.L4:
    sep #$20
    sta.b rules_scratch
    lda.w actor_attack_magic_time,x
    sec
    sbc.b rules_scratch
    bcs .L5
    lda.b #$00
.L5:
    bne .L6
    lda.b #$01
.L6:
    sta.w actor_attack_magic_time,x
    lda.w actor_hit_magic_time,x
    sec
    sbc.b rules_scratch
    bcs .L7
    lda.b #$00
.L7:
    bne .L8
    lda.b #$01
.L8:
    sta.w actor_hit_magic_time,x
    lda.w actor_evade_magic_time,x
    sec
    sbc.b rules_scratch
    bcs .L9
    lda.b #$00
.L9:
    bne .L10
    lda.b #$01
.L10:
    sta.w actor_evade_magic_time,x
    lda.w actor_defence_magic_time,x
    sec
    sbc.b rules_scratch
    bcs .L11
    lda.b #$00
.L11:
    bne .L12
    lda.b #$01
.L12:
    sta.w actor_defence_magic_time,x
    ldx.b rules_second
    lda.b magic_level
    inc a
    asl a
    asl a
    sta.b rules_scratch
    lda.w actor_weapon_magic_left,x
    sec
    sbc.b rules_scratch
    bpl .L13
    lda.b #$00
.L13:
    sta.w actor_weapon_magic_left,x
    lda.b magic_level
    inc a
    inc a
    sta.b rules_scratch
    lda.w actor_wall_count,x
    sec
    sbc.b rules_scratch
    bpl .L14
    lda.b #$00
.L14:
    sta.w actor_wall_count,x
.L15:
    lda.w actor_wall_count,x
    bne .L16
    lda.w actor_shields,x
    and.b #$BF
    sta.w actor_shields,x
.L16:
    lda.w actor_weapon_magic_left,x
    bne .L17
    lda.w actor_changes,x
    ora.b #$04
    sta.w actor_changes,x
    jsl StatusActorUpdate
.L17:
    lda.w actor_shields,x
    bit.b #$40
    beq .L18
    jsl TextSayNoWallUndo
.L18:
    rts
