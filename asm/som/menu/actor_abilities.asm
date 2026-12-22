; An actor's five abilities (strength, agility, constitution, intelligence, wisdom) and what changes them.

; @routine C0:464F StatusHeroAbilities
; WHAT IT DOES: Loads what a character has at his level: most hit points and magic points, the five
; abilities, and the experience the next level takes.
; HOW: The table has 99 levels of 8 bytes for each character: hit points (2), magic points, strength,
; agility, constitution, intelligence, wisdom. The original multiplies by adding. A second table has the
; experience, 3 bytes a level. A character no player leads then gets small changes by the square of the
; action grid he is set to: a byte with two bits each for strength, agility and constitution: 1 and 2 add as
; much, 3 takes 1 away.
; WAITS: no.
; Entry: the record's offset; his number at $03BA. Exit: the offset.
    %at($C0464F, $C045B3)
StatusHeroAbilities:
    lda.w actor_name,x
    sec
    sbc.b #$80
    rep #$20
    and.w #$00FF
    tay
    lda.w #$0318
    sta.b rules_scratch
    lda.w #$0000
.L1:
    dey
    bmi .L2
    clc
    adc.b rules_scratch
    bra .L1
.L2:
    sta.b rules_seed
    lda.w actor_level,x
    and.w #$00FF
    asl a
    asl a
    asl a
    clc
    adc.b rules_seed
    txy
    tax
    lda.l hero_level_table,x
    sta.w object_hit_points_most,y
    sep #$20
    lda.l hero_level_table+2,x
    sta.w object_magic_points_most,y
    lda.l hero_level_table+3,x
    sta.w actor_strength,y
    lda.l hero_level_table+4,x
    sta.w actor_agility,y
    lda.l hero_level_table+5,x
    sta.w actor_constitution,y
    lda.l hero_level_table+6,x
    sta.w actor_intelligence,y
    lda.l hero_level_table+7,x
    sta.w actor_wisdom,y
    lda.w actor_level,y
    sta.l WRMPYA
    lda.b #$03
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    tax
    lda.l level_experience,x
    sta.w actor_next_level_at,y
    sep #$20
    lda.l level_experience+2,x
    sta.w actor_next_level_at+2,y
    ldx.b update_actor
    lda.b update_number
    inc a
    cmp.b #$03
    bne .L3
    inc a
.L3:
    sta.b rules_scratch
    lda.w player_hero_bits
    and.b #$0F
    cmp.b rules_scratch
    beq .L4
    lda.w player_hero_bits+1
    and.b #$0F
    cmp.b rules_scratch
    beq .L4
    lda.w player_hero_bits+2
    and.b #$0F
    cmp.b rules_scratch
    beq .L4
    bra .L5
.L4:
    rts
.L5:
    lda.b #$00
    xba
    lda.b update_number
    tay
    lda.w action_grid_chosen,y
    tax
    lda.l action_grid_abilities,x
    sta.b rules_scratch
    lda.b #$03
    sta.b rules_scratch_second
    ldx.b update_actor
.L6:
    lda.b rules_scratch
    and.b #$03
    beq .L9
    cmp.b #$01
    bne .L7
    inc.w actor_strength,x
    bra .L9
.L7:
    cmp.b #$02
    bne .L8
    inc.w actor_strength,x
    inc.w actor_strength,x
    bra .L9
.L8:
    dec.w actor_strength,x
.L9:
    lsr.b rules_scratch
    lsr.b rules_scratch
    inx
    dec.b rules_scratch_second
    bne .L6
    ldx.b update_actor
    rts

; @routine C0:474F StatusEnemyAbilities
; WHAT IT DOES: Loads an enemy's abilities, defence and other values from the enemy table.
; HOW: The table has 29 bytes for each enemy. It is read by the name number, or by the kind for one that has
; been changed into another enemy, unless that is a character. Everything is copied in words that overlap;
; one of them, $E1A8, is written twice with the same. Bit 0 of byte $19 goes to bit 1 of $E1B1.
; WAITS: no.
; Entry: the record's offset. Exit: the offset.
    %at($C0474F, $C046B3)
StatusEnemyAbilities:
    lda.w actor_shields,x
    and.b #$FD
    sta.w actor_shields,x
    lda.w actor_condition_now+1,x
    bit.b #$08
    beq .L1
    lda.w member_kind,x
    bmi .L1
    bra .L2
.L1:
    lda.w actor_name,x
.L2:
    sta.l WRMPYA
    lda.b #$1D
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    tax
    ldy.b update_actor
    lda.l enemy_strength,x
    sta.w actor_strength,y
    lda.l enemy_intelligence,x
    sta.w actor_intelligence,y
    lda.l enemy_evade_percent,x
    sta.w actor_evade_percent,y
    lda.l enemy_defence+1,x
    sta.w actor_defence+1,y
    lda.l enemy_magic_defence,x
    sta.w actor_magic_defence,y
    lda.l enemy_family,x
    sta.w actor_family,y
    lda.l enemy_defence,x
    sta.w actor_defence,y
    lda.l enemy_magic_defence,x
    sta.w actor_magic_defence,y
    lda.l enemy_magic_forces,x
    sta.w actor_magic_forces,y
    lda.l enemy_guarded_ailments,x
    sta.w actor_guarded_ailments,y
    lda.l enemy_flags,x
    and.w #$0001
    asl a
    ora.w actor_shields,y
    sta.w actor_shields,y
    lda.l enemy_weapons,x
    sta.w actor_first_weapon,y
    tyx
    sep #$20
    rts

; @routine C0:4AFF StatusWeaponBonuses
; WHAT IT DOES: Adds what the weapon in hand gives to the five abilities.
; HOW: Two bits an ability pick 0, 1, 5 or -5 from a table: strength is in the weapon's third byte, the other
; four are in its second one from the top down.
; WAITS: no.
; Entry: the record's offset; the weapon's pointer at $03C0. Exit: X, the offset from $03BD, and Y, the
; offset as it was given.
    %at($C04AFF, $C04A63)
StatusWeaponBonuses:
    lda.b #$00
    xba
    txy
    phy
    ldy.w #$1002
    lda.b [weapon_pointer],y
    ply
    and.b #$03
    tax
    lda.l weapon_bonus_values,x
    clc
    adc.w actor_strength,y
    sta.w actor_strength,y
    phy
    ldy.w #$1001
    lda.b [weapon_pointer],y
    ply
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda.l weapon_bonus_values,x
    clc
    adc.w actor_agility,y
    sta.w actor_agility,y
    phy
    ldy.w #$1001
    lda.b [weapon_pointer],y
    ply
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$03
    tax
    lda.l weapon_bonus_values,x
    clc
    adc.w actor_constitution,y
    sta.w actor_constitution,y
    phy
    ldy.w #$1001
    lda.b [weapon_pointer],y
    ply
    lsr a
    lsr a
    and.b #$03
    tax
    lda.l weapon_bonus_values,x
    clc
    adc.w actor_intelligence,y
    sta.w actor_intelligence,y
    phy
    ldy.w #$1001
    lda.b [weapon_pointer],y
    ply
    and.b #$03
    tax
    lda.l weapon_bonus_values,x
    clc
    adc.w actor_wisdom,y
    sta.w actor_wisdom,y
    ldx.b update_actor
    rts

; @routine C0:4B7D StatusArmourBonuses
; WHAT IT DOES: Adds what the three pieces of armour give to the abilities.
; HOW: The first byte of each piece's record says it; one call a piece.
; WAITS: no.
; Entry: the record's offset; the pieces' pointers at $03C9, $03C6 and $03C3. Exit: the offset.
    %at($C04B7D, $C04AE1)
StatusArmourBonuses:
    ldy.w #$3ED0
    lda.b [armour_pointer_1],y
    jsr.w StatusArmourBonus
    lda.b [armour_pointer_2],y
    jsr.w StatusArmourBonus
    lda.b [armour_pointer_3],y
    jsr.w StatusArmourBonus
    rts

; @routine C0:4B90 StatusArmourBonus
; WHAT IT DOES: Adds what one piece of armour gives to the abilities.
; HOW: Bits 4, 3, 2 and 1 stand for strength, agility, constitution and intelligence; each set one gives 5
; more. Or 2 less, if the byte has a bit in common with work RAM $40: the original looks at that place where
; it most likely meant the number $40, bit 6 of the byte.
; WAITS: no.
; Entry: the byte and the record's offset. Exit: the offset.
    %at($C04B90, $C04AF4)
StatusArmourBonus:
    sta.b rules_scratch
    lda.b #$04
    sta.b rules_scratch_second
    lda.b #$05
    sta.b rules_scratch_fourth
    lda.b rules_scratch
    bit.w text_layer_y
    beq .L1
    lda.b #$FE
    sta.b rules_scratch_fourth
.L1:
    lda.b rules_scratch
    bit.b #$10
    beq .L2
    lda.b rules_scratch_fourth
    clc
    adc.w actor_strength,x
    sta.w actor_strength,x
.L2:
    asl.b rules_scratch
    inx
    dec.b rules_scratch_second
    bne .L1
    ldx.b update_actor
    rts

; @routine C0:4BBE StatusLimitAbilities
; WHAT IT DOES: Slows an actor with the ailment that does that, and holds the five abilities between 1 and
; 99.
; HOW: Ailment bit 3 takes a sixteenth of the agility. The compares are unsigned, so an ability that fell
; below 0 comes out as 99.
; WAITS: no.
; Entry: the record's offset. Exit: the offset.
    %at($C04BBE, $C04B22)
StatusLimitAbilities:
    lda.w actor_condition_now,x
    bit.b #$08
    beq .L1
    lda.w actor_agility,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b rules_scratch
    lda.w actor_agility,x
    sec
    sbc.b rules_scratch
    sta.w actor_agility,x
.L1:
    lda.b #$05
    sta.b rules_scratch
.L2:
    lda.b #$63
    cmp.w actor_strength,x
    bcs .L3
    sta.w actor_strength,x
.L3:
    lda.b #$01
    cmp.w actor_strength,x
    bcc .L4
    sta.w actor_strength,x
.L4:
    inx
    dec.b rules_scratch
    bne .L2
    ldx.b update_actor
    rts

; @routine C0:4BF9 StatusLimitDefence
; WHAT IT DOES: Holds the two defences at 999 and the two evade percentages at 99.
; HOW: Four compares, each with a write only when it is too much.
; WAITS: no.
; Entry: the record's offset. Exit: A: the 3 of 999 is still in its high byte, 99 in the low one.
    %at($C04BF9, $C04B5D)
StatusLimitDefence:
    rep #$20
    lda.w #$03E7
    cmp.w actor_magic_defence,x
    bcs .L1
    sta.w actor_magic_defence,x
.L1:
    lda.w #$03E7
    cmp.w actor_defence,x
    bcs .L2
    sta.w actor_defence,x
.L2:
    sep #$20
    lda.b #$63
    cmp.w actor_evade_percent,x
    bcs .L3
    sta.w actor_evade_percent,x
.L3:
    lda.b #$63
    cmp.w actor_magic_evade_percent,x
    bcs .L4
    sta.w actor_magic_evade_percent,x
.L4:
    rts
