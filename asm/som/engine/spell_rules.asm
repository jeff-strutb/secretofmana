; What every spell goes through when it reaches a target: cost, strength, and what stands against it.

; @routine C8:E6D4 MagicSpellWorks
; WHAT IT DOES: What a spell does to one actor it has reached. The first time the caster also pays for it.
; HOW: The spell's number times 64 gives its record in bank D0. While all three places for actors already
; reached ($E172) have their top bit set, the spell is paid for; the points do not go under 0. The target's
; number is then put in the first free place; one that is there already, or no free place, ends it. A dead
; caster ends it too, and a dead target unless the spell is the reviving one or the target is a chest. A
; target that waits for a spell does nothing but mark the caster's player at $00D9. For a target whose death
; ends the fight the spell's number goes to $E00A. Damage a character still had to take is forgotten on both
; sides. The strength is the caster's own, for a character the spell's. Then the spell's own routine runs by
; the spell's number, and the bits of $E1B0 that are new are told in messages.
; WAITS: no.
; Entry: the caster's record and the target's. Exit: nothing.
    %at($C8E6D4, $CA74CD)
MagicSpellWorks:
    jsl StatusTakePairFar
    lda.b #$10
    sta.w actor_rest,x
    sta.w actor_rest,y
    lda.w object_cast_spell,y
    sta.l WRMPYA
    lda.b #$40
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    sta.b spell_pointer
    sep #$20
    lda.b #$D0
    sta.b spell_pointer+2
    lda.w actor_spell_reached,y
    bpl .L2
    lda.w actor_spell_reached+1,y
    bpl .L2
    lda.w actor_spell_reached+2,y
    bpl .L2
    jsl MagicSkillGain
    ldy.w #$2ADF
    lda.b [spell_pointer],y
    ldy.b rules_first
    sta.b rules_scratch
    lda.w object_magic_points,y
    sec
    sbc.b rules_scratch
    bpl .L1
    lda.b #$00
.L1:
    sta.w object_magic_points,y
.L2:
    stz.b magic_ability
    stz.b rules_ailments_given
    stz.b rules_ailments_given+1
    ldx.b rules_first
    lda.w actor_spell_level,x
    sta.b magic_level
    ldy.w #$0003
    lda.b rules_second_number
.L3:
    cmp.w actor_spell_reached,x
    beq .L4
    inx
    dey
    bne .L3
    bra .L5
.L4:
    rtl
.L5:
    ldx.b rules_first
    ldy.w #$0003
.L6:
    lda.w actor_spell_reached,x
    bmi .L7
    inx
    dey
    bne .L6
    bra .L4
.L7:
    lda.b rules_second_number
    sta.w actor_spell_reached,x
    ldx.b rules_second
    ldy.b rules_first
    lda.w actor_condition_now+1,y
    bmi .L8
    lda.w actor_marks,x
    bit.b #$10
    bne .L9
    lda.w object_cast_spell,y
    cmp.b #$21
    beq .L9
    lda.w object_body_kind,x
    cmp.b #$EA
    beq .L9
    lda.w actor_condition_now+1,x
    bpl .L9
.L8:
    rtl
.L9:
    lda.b rules_first_number
    sta.w actor_killer,x
    lda.b #$FF
    sta.w actor_attacker,x
    lda.b #$00
    xba
    lda.w actor_marks,x
    bit.b #$10
    beq .L12
    lda.w object_player,y
    beq .L11
    dec a
    cmp.b #$03
    bne .L10
    dec a
.L10:
    tax
    lda.w player_hero_bits,x
    ora.b #$80
    sta.w player_hero_bits,x
.L11:
    rtl
.L12:
    lda.w actor_marks,x
    bit.b #$40
    beq .L13
    lda.w object_cast_spell,y
    sta.w object_stun,x
.L13:
    lda.w actor_marks,x
    bpl .L14
    stz.w actor_damage,x
    stz.w actor_damage+1,x
.L14:
    lda.w actor_marks,y
    bpl .L15
    lda.b #$00
    sta.w actor_damage,y
    sta.w actor_damage+1,y
.L15:
    jsr.w MagicTakeAbility
    lda.w actor_marks,y
    bpl .L16
    ldy.w #$2ADA
    lda.b [spell_pointer],y
    ldy.b rules_first
    sta.b rules_strength
.L16:
    lda.w object_spell_target_count,y
    beq .L17
    lda.w actor_magic,x
    pha
    lda.b #$00
    xba
    lda.w object_cast_spell,y
    asl a
    tax
    jsr.w (MagicSpellEffectTable,x)
    sep #$20
    ldx.b rules_second
    pla
    eor.b #$FF
    and.w actor_magic,x
    tay
    jsl TextSayStrengthChanges
.L17:
    rtl

; @routine C8:E855 MagicTakeAbility
; WHAT IT DOES: Picks the ability the spell goes by: intelligence, or wisdom.
; HOW: The spirits have six spells each, the first three by intelligence, the other three by wisdom. The
; hardware divides the number by 6 and what is left tells. An enemy's own strength for each of the two kinds
; is taken with it.
; WAITS: no.
; Entry: the caster's record. Exit: nothing; the ability at $0391, the strength at $0396.
    %at($C8E855, $CA764E)
MagicTakeAbility:
    lda.w object_cast_spell,y
    sta.l WRDIVL
    lda.b #$00
    sta.l WRDIVH
    lda.b #$06
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.l RDMPYL
    cmp.b #$03
    bcc .L1
    lda.w actor_magic_forces+1,y
    sta.b rules_strength
    lda.w actor_wisdom,y
    sta.b magic_ability
    rts
.L1:
    lda.w actor_intelligence,y
    sta.b magic_ability
    lda.w actor_magic_forces,y
    sta.b rules_strength
    rts

; @routine C8:E88E MagicGiveAilments
; WHAT IT DOES: Gives the target the ailments of the spell.
; HOW: Puts the word of the spell's record down as the ailments just given and lets the common rule work
; them in.
; WAITS: no.
; Entry: the target's record. Exit: only the high byte means anything, as the rule leaves it.
    %at($C8E88E, $CA7687)
MagicGiveAilments:
    rep #$20
    ldy.w #$2ADD
    lda.b [spell_pointer],y
    ldy.b rules_first
    sta.b rules_ailments_given
    sep #$20
    jsl StatusAilmentsEnforce
    rts

; @routine C8:E8A0 MagicElement
; WHAT IT DOES: Finds what the spell's element does to the target.
; HOW: One bit is looked for among the elements the target resists, then among those that hurt it.
; WAITS: no.
; Entry: the target's record. Exit: nothing; $038F has 1, 2 or 4: half, whole or double.
    %at($C8E8A0, $CA7699)
MagicElement:
    ldy.w #$2ADC
    lda.b [spell_pointer],y
    ldy.b rules_first
    bit.w actor_resisted_elements+1,x
    beq .L1
    lda.b #$01
    sta.b magic_element_factor
    rts
.L1:
    bit.w actor_weak_elements+1,x
    beq .L2
    lda.b #$04
    sta.b magic_element_factor
    rts
.L2:
    lda.b #$02
    sta.b magic_element_factor
    rts

; @routine C8:E8C0 MagicStrength
; WHAT IT DOES: Works out how strong the spell comes down on one target.
; HOW: First the target's defence. The hit percentage is the spell's plus a quarter of the ability, 99 at the
; most. Strength plus ability (kept to a byte) times the spell's level plus 2, halved, is the base, 999 at
; the most. If a roll of 0 to 100 is under the percentage the square of $E1E6 and a random part of up to a
; sixteenth are added; else only that percentage of the base is left. Then the element's factor, in halves,
; by adding, and the whole is shared among the number of targets, 999 at the most.
; WAITS: no.
; Entry: the target's record; the ability at $0391, strength at $0396, level at $039D, factor at $038F.
; Exit: A, a quarter of the result, whose high byte alone is wanted; Y, the caster's record. The result is
; at $0389 and $0396, a quarter of it at $039C.
    %at($C8E8C0, $CA76B9)
MagicStrength:
    jsr.w MagicDefence
    lda.b magic_ability
    lsr a
    lsr a
    sta.b magic_hit_percent
    ldy.w #$2ADB
    lda.b [spell_pointer],y
    ldy.b rules_first
    clc
    adc.b magic_hit_percent
    cmp.b #$63
    bcc .L1
    lda.b #$63
.L1:
    sta.b magic_hit_percent
    lda.b rules_strength
    clc
    adc.b magic_ability
    sta.b rules_second_factor
    stz.b rules_second_factor+1
    lda.b magic_level
    clc
    adc.b #$02
    sta.b rules_first_factor
    jsl StatusMultiplyFar
    rep #$20
    lda.b rules_place
    lsr a
    cmp.w #$03E7
    bcc .L2
    lda.w #$03E7
.L2:
    sta.b magic_strength
    sep #$20
    lda.b #$65
    jsl StatusRandomBelowFar
    cmp.b magic_hit_percent
    rep #$20
    bcs .L3
    sep #$20
    lda.w actor_extra_force,y
    sta.l WRMPYA
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    clc
    adc.b magic_strength
    sta.b magic_strength
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    jsl StatusRandomBelowFar
    rep #$20
    and.w #$00FF
    clc
    adc.b magic_strength
    sta.b magic_strength
    bra .L4
.L3:
    lda.b magic_strength
    sta.b rules_scratch_third
    sep #$20
    lda.b magic_hit_percent
    sta.b rules_scratch_second
    jsl StatusPercentOfFar
    rep #$20
    lda.b rules_scratch
    sta.b magic_strength
.L4:
    lda.b magic_element_factor
    and.w #$00FF
    sta.b rules_scratch
    lda.w #$0000
.L5:
    clc
    adc.b magic_strength
    dec.b rules_scratch
    bne .L5
    lsr a
    sta.l WRDIVL
    sep #$20
    lda.w object_spell_target_count,y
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
    cmp.w #$03E7
    bcc .L6
    lda.w #$03E7
.L6:
    sta.b magic_strength
    sta.b rules_strength
    lsr a
    lsr a
    sep #$20
    sta.b rules_effect_time
    rts

; @routine C8:E990 MagicDefence
; WHAT IT DOES: Works out an actor's defence against this spell.
; HOW: If a roll of 0 to 100 is under his evade percentage against magic it is his defence and a random part
; of up to a sixteenth, 999 at the most. Else it is that percentage of five quarters of his defence.
; WAITS: no.
; Entry: the actor's record. Exit: nothing; the defence is at $0394.
    %at($C8E990, $CA7789)
MagicDefence:
    lda.b #$65
    jsl StatusRandomBelowFar
    cmp.w actor_magic_evade_percent,x
    rep #$20
    bcs .L2
    lda.w actor_magic_defence,x
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    jsl StatusRandomBelowFar
    rep #$20
    and.w #$00FF
    clc
    adc.w actor_magic_defence,x
    cmp.w #$03E7
    bcc .L1
    lda.w #$03E7
.L1:
    sta.b magic_defence
    sep #$20
    rts
.L2:
    lda.w actor_magic_defence,x
    lsr a
    lsr a
    clc
    adc.w actor_magic_defence,x
    sta.b rules_scratch_third
    sep #$20
    lda.w actor_magic_evade_percent,x
    sta.b rules_scratch_second
    jsl StatusPercentOfFar
    rep #$20
    lda.b rules_scratch
    sta.b magic_defence
    sep #$20
    rts

; @routine C8:E9DF MagicDealDamage
; WHAT IT DOES: Gives the target the spell's damage.
; HOW: Strength less defence, 1 at the least, is added to the damage that waits to be worked in.
; WAITS: no.
; Entry: the target's record. Exit: the damage that now waits, of which only the high byte is wanted.
    %at($C8E9DF, $CA77D8)
MagicDealDamage:
    rep #$20
    lda.b magic_strength
    sec
    sbc.b magic_defence
    bpl .L1
    lda.w #$0001
.L1:
    bne .L2
    lda.w #$0001
.L2:
    sta.b magic_strength
    clc
    adc.w actor_damage,x
    sta.w actor_damage,x
    sep #$20
    rts

; @routine C8:EA69 MagicShareLevel
; WHAT IT DOES: Shares the spell's level among its targets.
; HOW: The hardware divides; what is left over is dropped.
; WAITS: no.
; Entry: the caster's record. Exit: nothing; the share is at $039D, where the level was.
    %at($C8EA69, $CA7862)
MagicShareLevel:
    lda.b #$00
    sta.l WRDIVH
    lda.b magic_level
    sta.l WRDIVL
    lda.w object_spell_target_count,y
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.l RDDIVL
    sta.b magic_level
    rts

; The jump table of MagicSpellWorks.
    %at($C8E801, $CA75FA)
MagicSpellEffectTable:
    dw lo16(MagicHarmPlain)
    dw lo16(MagicHarmPlain)
    dw lo16(MagicSlowDown)
    dw lo16(MagicSaberEarth)
    dw lo16(MagicSpeedUp)
    dw lo16(MagicDefenceUp)
    dw lo16(MagicHarmPlain)
    dw lo16(MagicHarmDefence)
    dw lo16(MagicDrainHitPoints)
    dw lo16(MagicSaberWater)
    dw lo16(MagicRemedy)
    dw lo16(MagicHeal)
    dw lo16(MagicHarmPlain)
    dw lo16(MagicHarmPlain)
    dw lo16(MagicHarmPlain)
    dw lo16(MagicSaberFire)
    dw lo16(MagicHarmAttack)
    dw lo16(MagicHarmAilment)
    dw lo16(MagicHarmPlain)
    dw lo16(MagicHarmPlain)
    dw lo16(MagicAilment)
    dw lo16(MagicSaberWind)
    dw lo16(MagicAilment)
    dw lo16(MagicAnalyze)
    dw lo16(MagicAilment)
    dw lo16(MagicDrainMagicPoints)
    dw lo16(MagicLunarRandom)
    dw lo16(MagicSaberMoon)
    dw lo16(MagicMoonBoost)
    dw lo16(MagicMoonEnergy)
    dw lo16(MagicAilment)
    dw lo16(MagicHarmPlain)
    dw lo16(MagicManaFirst)
    dw lo16(MagicRevive)
    dw lo16(MagicWall)
    dw lo16(MagicManaSecond)
    dw lo16(MagicHarmByHalf)
    dw lo16(MagicHarmPlain)
    dw lo16(MagicTakeOff)
    dw lo16(MagicSaberLight)
    dw lo16(MagicHarmPlain)
    dw lo16(MagicBarrier)
