; The spells that help: magic on weapons, better values, healing, walls, and the one that analyzes.

; @routine C8:EAA3 MagicSaberEarth
; WHAT IT DOES: Puts the earth spirit's magic on the target's weapon.
; HOW: MagicSaber with element bit 0.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EAA3, $CA789C)
MagicSaberEarth:
    lda.b #$01
    pha
    bra MagicSaber

; @routine C8:EAA8 MagicSaberWater
; WHAT IT DOES: Puts the water spirit's magic on the target's weapon.
; HOW: MagicSaber with element bit 2.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EAA8, $CA78A1)
MagicSaberWater:
    lda.b #$04
    pha
    bra MagicSaber

; @routine C8:EAAD MagicSaberFire
; WHAT IT DOES: Puts the fire spirit's magic on the target's weapon.
; HOW: MagicSaber with element bit 3.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EAAD, $CA78A6)
MagicSaberFire:
    lda.b #$08
    pha
    bra MagicSaber

; @routine C8:EAB2 MagicSaberWind
; WHAT IT DOES: Puts the wind spirit's magic on the target's weapon.
; HOW: MagicSaber with element bit 1.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EAB2, $CA78AB)
MagicSaberWind:
    lda.b #$02
    pha
    bra MagicSaber

; @routine C8:EAB7 MagicSaberLight
; WHAT IT DOES: Puts the light spirit's magic on the target's weapon.
; HOW: MagicSaber with element bit 5.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EAB7, $CA78B0)
MagicSaberLight:
    lda.b #$20
    pha
    bra MagicSaber

; @routine C8:EABC MagicSaberMoon
; WHAT IT DOES: Puts the moon spirit's magic on the target's weapon, whose blows then drain hit points.
; HOW: MagicSaber with bit 6, which the rules of a blow take for draining.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EABC, $CA78B5)
MagicSaberMoon:
    lda.b #$40
    pha

; @routine C8:EABF MagicSaber
; WHAT IT DOES: Puts magic on a weapon: an element, an ailment and more strength for a number of blows.
; HOW: The count of blows is cleared and the actor's values are worked out anew, which takes older magic off
; the weapon. Then the element and the ailments of the spell's record are added. The level for this target
; goes to the low half of $E1AE, and four times one more than it is the count of blows. Both Mana Magic
; timers are cleared, whoever the target is.
; WAITS: no.
; Entry: the element's bit; the target's offset at $0385. Exit: only the high byte means anything, that of
; the ailments.
    %at($C8EABF, $CA78B8)
MagicSaber:
    ldx.b rules_second
    stz.w actor_weapon_magic_left,x
    phy
    phx
    jsl StatusActorUpdate
    plx
    ply
    lda.b #$04
    sta.b magic_element_factor
    jsr.w MagicStrength
    pla
    ora.w actor_weapon_elements,x
    sta.w actor_weapon_elements,x
    rep #$20
    stz.w mana_magic_timers
    ldy.w #$2ADD
    lda.b [spell_pointer],y
    ldy.b rules_first
    ora.w actor_weapon_ailments,x
    sta.w actor_weapon_ailments,x
    sep #$20
    jsr.w MagicShareLevel
    lda.b magic_level
    inc a
    asl a
    asl a
    sta.w actor_weapon_magic_left,x
    lda.w actor_weapon_magic,x
    and.b #$F0
    ora.b magic_level
    sta.w actor_weapon_magic,x
    rts

; @routine C8:EB04 MagicSpeedUp
; WHAT IT DOES: Raises the target's hit and evade for a time.
; HOW: Their two pairs of bits in $E1B0 become 1; the time is a quarter of the spell's strength.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EB04, $CA78FD)
MagicSpeedUp:
    ldx.b rules_second
    lda.b #$04
    sta.b magic_element_factor
    jsr.w MagicStrength
    lda.w actor_magic,x
    and.b #$C3
    ora.b #$14
    sta.w actor_magic,x
    lda.b rules_effect_time
    sta.w actor_evade_magic_time,x
    sta.w actor_hit_magic_time,x
    rts

; @routine C8:EB20 MagicDefenceUp
; WHAT IT DOES: Raises the target's defence for a time.
; HOW: The two lowest bits of $E1B0 become 1; the time is a quarter of the spell's strength.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EB20, $CA7919)
MagicDefenceUp:
    ldx.b rules_second
    lda.b #$04
    sta.b magic_element_factor
    jsr.w MagicStrength
    lda.w actor_magic,x
    and.b #$FC
    ora.b #$01
    sta.w actor_magic,x
    lda.b rules_effect_time
    sta.w actor_defence_magic_time,x
    rts

; @routine C8:EBB3 MagicHeal
; WHAT IT DOES: Gives the target hit points.
; HOW: The spell's whole strength is added to the healing that waits.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: the healing that now waits; only the high byte is wanted.
    %at($C8EBB3, $CA79AC)
MagicHeal:
    ldx.b rules_second
    lda.b #$04
    sta.b magic_element_factor
    jsr.w MagicStrength
    rep #$20
    lda.w actor_healing,x
    clc
    adc.b magic_strength
    sta.w actor_healing,x
    sep #$20
    rts

; @routine C8:EC00 MagicAnalyze
; WHAT IT DOES: Looks into the target: tells an actor's values, or notices the trap in a chest.
; HOW: An actor's values go to the messages. For a chest the low half of the second byte of its drop record
; is the trap's level; if the spell's level reaches it $E184 is set to $FF, for the one who opens it.
; WAITS: no.
; Entry: only A's high byte means anything; the target's offset at $0385. Exit: only the high byte means
; anything.
    %at($C8EC00, $CA79F9)
MagicAnalyze:
    ldx.b rules_second
    lda.w object_body_kind,x
    cmp.b #$EA
    beq .L1
    jsl TextSayAnalyzed
    rts
.L1:
    lda.w actor_drop_number,x
    sta.l WRMPYA
    lda.b #$05
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    tax
    sep #$20
    lda.l drop_lock_and_trap,x
    and.b #$0F
    cmp.b magic_level
    beq .L2
    bcs .L3
.L2:
    ldx.b rules_second
    lda.b #$FF
    sta.w object_hit_points_most,x
.L3:
    rts

; @routine C8:ECB5 MagicMoonBoost
; WHAT IT DOES: Raises the target's attack and lowers its evade for a time.
; HOW: The bits of the two in $E1B0 become 1 and 2; the time is a quarter of the spell's strength.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8ECB5, $CA7AAE)
MagicMoonBoost:
    ldx.b rules_second
    lda.b #$04
    sta.b magic_element_factor
    jsr.w MagicStrength
    lda.w actor_magic,x
    and.b #$33
    ora.b #$48
    sta.w actor_magic,x
    lda.b rules_effect_time
    sta.w actor_attack_magic_time,x
    sta.w actor_evade_magic_time,x
    rts

; @routine C8:ECD1 MagicMoonEnergy
; WHAT IT DOES: Gives the target a number of blows that are sure to be critical.
; HOW: One more than the level for this target goes to the high half of $E1AE.
; WAITS: no.
; Entry: the caster's record, the target's offset at $0385. Exit: nothing.
    %at($C8ECD1, $CA7ACA)
MagicMoonEnergy:
    ldx.b rules_second
    jsr.w MagicShareLevel
    lda.b magic_level
    inc a
    asl a
    asl a
    asl a
    asl a
    sta.b rules_scratch
    lda.w actor_weapon_magic,x
    and.b #$0F
    ora.b rules_scratch
    sta.w actor_weapon_magic,x
    rts

; @routine C8:ECEA MagicManaFirst
; WHAT IT DOES: The first half of the Mana Magic, the one that goes by intelligence.
; HOW: Only with a sword in the first character's hand. Other magic on it ends, and the first timer gets a
; quarter of the spell's strength.
; WAITS: no.
; Entry: only A's high byte means anything; the target's offset at $0385. Exit: only the high byte means
; anything.
    %at($C8ECEA, $CA7AE3)
MagicManaFirst:
    ldx.b rules_second
    lda.w actor_weapon_in_hand+1
    cmp.b #$01
    beq .L1
    rts
.L1:
    stz.w actor_weapon_magic_left
    lda.b #$04
    sta.b magic_element_factor
    jsr.w MagicStrength
    lda.b rules_effect_time
    sta.w mana_magic_timers
    rts

; @routine C8:ED53 MagicWall
; WHAT IT DOES: Puts a wall around the target that throws spells back.
; HOW: Bit 6 of $E1B1, and at $E1B8 the number of spells it holds against: the level for this target plus 2.
; WAITS: no.
; Entry: the caster's record, the target's offset at $0385. Exit: nothing.
    %at($C8ED53, $CA7B4C)
MagicWall:
    ldx.b rules_second
    jsr.w MagicShareLevel
    lda.w actor_shields,x
    ora.b #$40
    sta.w actor_shields,x
    lda.b magic_level
    inc a
    inc a
    sta.w actor_wall_count,x
    rts

; @routine C8:ED68 MagicManaSecond
; WHAT IT DOES: The second half of the Mana Magic, the one that goes by wisdom.
; HOW: As the first, with the second timer.
; WAITS: no.
; Entry: only A's high byte means anything; the target's offset at $0385. Exit: only the high byte means
; anything.
    %at($C8ED68, $CA7B61)
MagicManaSecond:
    ldx.b rules_second
    lda.w actor_weapon_in_hand+1
    cmp.b #$01
    beq .L1
    rts
.L1:
    stz.w actor_weapon_magic_left
    lda.b #$04
    sta.b magic_element_factor
    jsr.w MagicStrength
    lda.b rules_effect_time
    sta.w mana_magic_timers+1
    rts

; @routine C8:EEB7 MagicBarrier
; WHAT IT DOES: Puts a barrier around the target that takes damage in its place.
; HOW: Bit 4 of $E1B1. It takes as much as the spell's strength, but not more than the target's most hit
; points, and off each blow half the target's defence divided by the number of targets.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: what the barrier can take; only the high byte is wanted.
    %at($C8EEB7, $CA7CB0)
MagicBarrier:
    ldx.b rules_second
    lda.b #$04
    sta.b magic_element_factor
    jsr.w MagicStrength
    lda.w actor_shields,x
    ora.b #$10
    sta.w actor_shields,x
    rep #$20
    lda.w actor_defence,x
    lsr a
    sta.l WRDIVL
    sep #$20
    lda.w object_spell_target_count,y
    sta.l WRDIVB
    rep #$20
    lda.w object_hit_points_most,x
    cmp.b magic_strength
    bcs .L1
    sta.b magic_strength
.L1:
    lda.b magic_strength
    sta.w actor_wall_points,x
    sep #$20
    lda.l RDDIVL
    sta.w actor_wall_strength,x
    rts
