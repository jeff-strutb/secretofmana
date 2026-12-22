; The spells that hurt: damage, damage with something added, and those that take points for the caster.

; @routine C8:EA8B MagicHarmPlain
; WHAT IT DOES: The plain attacking spells: damage and nothing else. Eleven spells are of this
; kind.
; HOW: The element's factor, the strength, the damage.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EA8B, $CA7884)
MagicHarmPlain:
    ldx.b rules_second
    jsr.w MagicElement
    jsr.w MagicStrength
    jsr.w MagicDealDamage
    rts

; @routine C8:EA97 MagicSlowDown
; WHAT IT DOES: The earth spirit's spell that makes the target slow.
; HOW: The strength is worked out, for the time it lasts, and the ailments in the spell's record are given.
; No damage.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EA97, $CA7890)
MagicSlowDown:
    ldx.b rules_second
    jsr.w MagicElement
    jsr.w MagicStrength
    jsr.w MagicGiveAilments
    rts

; @routine C8:EB39 MagicHarmDefence
; WHAT IT DOES: Damage, and the target's defence goes down for a time.
; HOW: The two lowest bits of $E1B0 become 2; the time is a quarter of the spell's strength.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EB39, $CA7932)
MagicHarmDefence:
    ldx.b rules_second
    jsr.w MagicElement
    jsr.w MagicStrength
    jsr.w MagicDealDamage
    lda.w actor_magic,x
    and.b #$FC
    ora.b #$02
    sta.w actor_magic,x
    lda.b rules_effect_time
    sta.w actor_defence_magic_time,x
    rts

; @routine C8:EB54 MagicDrainHitPoints
; WHAT IT DOES: Takes hit points from the target and gives them to the caster; with an undead target it goes
; the other way.
; HOW: Strength less defence, 1 at the least, and not more than the loser has. For an undead target the
; defence is worked out again, now the caster's. The damage replaces what was waiting, the healing is added.
; WAITS: no.
; Entry: the caster's record, the target's offset at $0385. Exit: the healing that now waits; only the high
; byte is wanted.
    %at($C8EB54, $CA794D)
MagicDrainHitPoints:
    ldx.b rules_second
    lda.b #$20
    sta.w actor_rest,y
    jsr.w MagicElement
    jsr.w MagicStrength
    lda.w actor_family,x
    bit.b #$20
    rep #$20
    beq .L1
    sep #$20
    ldx.b rules_first
    jsr.w MagicDefence
    rep #$20
    ldx.b rules_first
    ldy.b rules_second
.L1:
    lda.b magic_strength
    sec
    sbc.b magic_defence
    bpl .L2
    lda.w #$0001
.L2:
    bne .L3
    lda.w #$0001
.L3:
    cmp.w object_hit_points,x
    bcc .L4
    lda.w object_hit_points,x
.L4:
    sta.b rules_scratch
    sta.w actor_damage,x
    lda.b rules_scratch
    clc
    adc.w actor_healing,y
    sta.w actor_healing,y
    sep #$20
    rts

; @routine C8:EBCA MagicHarmAttack
; WHAT IT DOES: Damage, and the target's attack goes down for a time.
; HOW: The two highest bits of $E1B0 become 2; the time is a quarter of the spell's strength.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EBCA, $CA79C3)
MagicHarmAttack:
    ldx.b rules_second
    jsr.w MagicElement
    jsr.w MagicStrength
    jsr.w MagicDealDamage
    lda.w actor_magic,x
    and.b #$3F
    ora.b #$80
    sta.w actor_magic,x
    lda.b rules_effect_time
    sta.w actor_attack_magic_time,x
    rts

; @routine C8:EBE5 MagicHarmAilment
; WHAT IT DOES: Damage and an ailment.
; HOW: Which ailment is in the spell's record.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EBE5, $CA79DE)
MagicHarmAilment:
    ldx.b rules_second
    jsr.w MagicElement
    jsr.w MagicStrength
    jsr.w MagicDealDamage
    jsr.w MagicGiveAilments
    rts

; @routine C8:EBF4 MagicAilment
; WHAT IT DOES: The spells that give an ailment and do no damage: four of them.
; HOW: The same steps as MagicSlowDown; which ailment is in the spell's record.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EBF4, $CA79ED)
MagicAilment:
    ldx.b rules_second
    jsr.w MagicElement
    jsr.w MagicStrength
    jsr.w MagicGiveAilments
    rts

; @routine C8:EC3B MagicDrainMagicPoints
; WHAT IT DOES: Takes magic points from the target and gives them to the caster; with a target that has bit 6
; of $E192 it goes the other way.
; HOW: A tenth of strength less defence, 1 at the least, and not more than the loser has.
; WAITS: no.
; Entry: the caster's record, the target's offset at $0385. Exit: strength less defence; only the high byte
; is wanted.
    %at($C8EC3B, $CA7A34)
MagicDrainMagicPoints:
    ldx.b rules_second
    lda.b #$20
    sta.w actor_rest,y
    jsr.w MagicElement
    jsr.w MagicStrength
    rep #$20
    lda.b rules_strength
    sec
    sbc.b magic_defence
    bpl .L1
    lda.w #$0000
.L1:
    sta.l WRDIVL
    sep #$20
    lda.b #$0A
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    lda.w actor_family,x
    bit.b #$40
    bne .L4
    lda.l RDDIVL
    bne .L2
    lda.b #$01
.L2:
    cmp.w object_magic_points,x
    bcc .L3
    lda.w object_magic_points,x
.L3:
    sta.b rules_scratch
    lda.w actor_magic_loss,x
    clc
    adc.b rules_scratch
    sta.w actor_magic_loss,x
    lda.w actor_magic_gain,y
    clc
    adc.b rules_scratch
    sta.w actor_magic_gain,y
    rts
.L4:
    lda.l RDDIVL
    bne .L5
    lda.b #$01
.L5:
    cmp.w object_magic_points,y
    bcc .L6
    lda.w object_magic_points,y
.L6:
    sta.b rules_scratch
    lda.w actor_magic_loss,y
    clc
    adc.b rules_scratch
    sta.w actor_magic_loss,y
    lda.w actor_magic_gain,x
    clc
    adc.b rules_scratch
    sta.w actor_magic_gain,x
    rts

; @routine C8:ED82 MagicHarmByHalf
; WHAT IT DOES: The shade's spell that takes a part of the target's hit points, whatever its defence.
; HOW: The middle between the hit points now and at most, divided by 10 less the level for this target. One
; whose death ends the fight loses 1. The usual strength is worked out and thrown away; this spell does not
; set the element's factor for it, so that it goes by the one the last spell or blow left at $038F.
; WAITS: no.
; Entry: the caster's record, the target's offset at $0385. Exit: the damage that now waits; only the high
; byte is wanted.
    %at($C8ED82, $CA7B7B)
MagicHarmByHalf:
    ldx.b rules_second
    jsr.w MagicShareLevel
    jsr.w MagicStrength
    rep #$20
    lda.w object_hit_points,x
    clc
    adc.w object_hit_points_most,x
    lsr a
    sta.l WRDIVL
    sep #$20
    lda.b #$0A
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
    sta.b magic_strength
    lda.w actor_marks,x
    bit.w #$0040
    php
    lda.b magic_strength
    plp
    beq .L1
    lda.w #$0001
.L1:
    clc
    adc.w actor_damage,x
    sta.w actor_damage,x
    sep #$20
    rts
