; What weapon, skill and armour make of an actor: attack, hits, critical hits, elements and defence.

; @routine C0:4860 StatusFindEquipment
; WHAT IT DOES: Makes the pointers to the records of an actor's weapon and three pieces of armour.
; HOW: Four 24-bit pointers from $03C0 on in bank $D0: the weapon's number times 12, and each piece's times
; 10. The tables' own offsets, $1000 and $3ED0, are added where the pointers are used. A boss gets no weapon.
; An actor whose weapon type has its top bit set has the number in the next byte. A character's weapon type
; is then taken from the weapon's record.
; WAITS: no.
; Entry: the record's offset. Exit: nothing.
    %at($C04860, $C047C4)
StatusFindEquipment:
    lda.b #$D0
    sta.b armour_pointer_1+2
    sta.b armour_pointer_2+2
    sta.b armour_pointer_3+2
    sta.b weapon_pointer+2
    lda.b #$0A
    sta.l WRMPYA
    lda.w actor_armour,x
    sta.l WRMPYB
    rep #$20
    nop
    nop
    nop
    lda.l RDMPYL
    sta.b armour_pointer_1
    sep #$20
    lda.w actor_armour+1,x
    sta.l WRMPYB
    rep #$20
    nop
    nop
    nop
    lda.l RDMPYL
    sta.b armour_pointer_2
    sep #$20
    lda.w actor_armour+2,x
    sta.l WRMPYB
    rep #$20
    nop
    nop
    nop
    lda.l RDMPYL
    sta.b armour_pointer_3
    sep #$20
    lda.w actor_marks,x
    bit.b #$40
    beq .L1
    rts
.L1:
    ldy.b update_actor
    lda.w actor_weapon_type,x
    bpl .L2
    iny
.L2:
    lda.w actor_first_weapon,y
    sta.l WRMPYA
    lda.b #$0C
    sta.l WRMPYB
    rep #$20
    nop
    nop
    nop
    lda.l RDMPYL
    sta.b weapon_pointer
    sep #$20
    lda.w actor_marks,x
    bpl .L3
    phy
    ldy.w #$1000
    lda.b [weapon_pointer],y
    ply
    sta.w actor_weapon_type,x
.L3:
    rts

; @routine C0:48E6 StatusWeaponSkill
; WHAT IT DOES: Notes an actor's skill level with the weapon in hand, and with the first character how strong
; the Mana Sword is.
; HOW: The levels are kept two in a byte, those of odd weapons in the low half; an actor that is no character
; has one level, the low half of the first byte. The rest is for actor 0 with a sword, while both Mana Magic
; timers run: the sword's strength, $CC76, is the points of all eight skills divided by 100 plus an eighth of
; the sum of the eight levels.
; WAITS: no.
; Entry: the record's offset; the actor's number at $03BA. Exit: nothing.
    %at($C048E6, $C0484A)
StatusWeaponSkill:
    lda.b #$00
    xba
    stx.b rules_sum
    lda.w actor_weapon_type,x
    sta.b rules_work_number
    lda.w actor_marks,x
    bmi .L1
    lda.b #$01
    sta.b rules_work_number
.L1:
    lda.b rules_work_number
    lsr a
    sta.b rules_sum
    ldy.b rules_sum
    lda.w actor_weapon_skills,y
    sta.b rules_factor
    lda.b #$01
    bit.b rules_work_number
    bne .L2
    lsr.b rules_factor
    lsr.b rules_factor
    lsr.b rules_factor
    lsr.b rules_factor
.L2:
    lda.b rules_factor
    and.b #$0F
    sta.w actor_weapon_skill,x
    lda.b update_number
    beq .L4
.L3:
    rts
.L4:
    stz.w mana_sword_strength
    jsr.w StatusBothManaMagics
    bcc .L3
    lda.w actor_weapon_type
    cmp.b #$01
    beq .L5
    rts
.L5:
    lda.b #$80
    sta.w actor_weapon_elements,x
    rep #$20
    stz.b rules_scratch
    ldy.w #$0007
.L6:
    lda.w actor_weapon_skill_points,y
    and.w #$00FF
    clc
    adc.b rules_scratch
    sta.b rules_scratch
    dey
    bpl .L6
    sta.l WRDIVL
    sep #$20
    lda.b #$64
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
    sta.b rules_scratch
    lda.b #$07
    sta.b rules_scratch_second
    lda.b #$00
    sta.b rules_scratch_fourth
    xba
.L7:
    lda.b rules_scratch_second
    lsr a
    php
    tay
    lda.w actor_weapon_skills,y
    sta.b rules_scratch_third
    plp
    bcs .L8
    lsr.b rules_scratch_third
    lsr.b rules_scratch_third
    lsr.b rules_scratch_third
    lsr.b rules_scratch_third
.L8:
    lda.b rules_scratch_third
    and.b #$0F
    clc
    adc.b rules_scratch_fourth
    sta.b rules_scratch_fourth
    dec.b rules_scratch_second
    bpl .L7
    lda.b rules_scratch_fourth
    lsr a
    lsr a
    lsr a
    clc
    adc.b rules_scratch
    sta.w mana_sword_strength
    rts

; @routine C0:499A StatusBothManaMagics
; WHAT IT DOES: Tells whether both Mana Magic spells are at work, which makes the Mana Sword.
; HOW: Neither of the two timers is 0.
; WAITS: no.
; Entry: nothing. Exit: the answer.
    %at($C0499A, $C048FE)
StatusBothManaMagics:
    lda.w mana_magic_timers+1
    bne .L1
    clc
    rts
.L1:
    lda.w mana_magic_timers
    bne .L2
    clc
    rts
.L2:
    sec
    rts

; @routine C0:49AA StatusAttackValues
; WHAT IT DOES: Works out hit percentage and attack, and loads the weapon's ailments and what it is made
; against.
; HOW: The hit percentage is the weapon's plus a quarter of the agility, 99 at the most; the attack is the
; weapon's plus the strength. The ailments are loaded, and the bits at $E195 cleared, only while no Mana
; Magic is at work and no magic lies on the weapon. At the end the original puts the weapon's type together
; with the top bit of $E1E4 and then leaves the result unused; only the note at $03A4 stays of it.
; WAITS: no.
; Entry: the record's offset; the weapon's pointer at $03C0. Exit: nothing.
    %at($C049AA, $C0490E)
StatusAttackValues:
    lda.w actor_agility,x
    lsr a
    lsr a
    sta.b rules_scratch
    phy
    ldy.w #$1007
    lda.b [weapon_pointer],y
    ply
    clc
    adc.b rules_scratch
    cmp.b #$63
    bcc .L1
    lda.b #$63
.L1:
    sta.w actor_hit_percent,x
    phy
    ldy.w #$1008
    lda.b [weapon_pointer],y
    ply
    clc
    adc.w actor_strength,x
    sta.w actor_attack,x
    rep #$20
    lda.w mana_magic_timers
    sep #$20
    bne .L2
    lda.w actor_weapon_magic_left,x
    bne .L2
    stz.w actor_weapon_elements,x
    rep #$20
    phy
    ldy.w #$1009
    lda.b [weapon_pointer],y
    ply
    sta.w actor_weapon_ailments,x
    sep #$20
.L2:
    phy
    ldy.w #$1005
    lda.b [weapon_pointer],y
    ply
    sta.w actor_weapon_against,x
    phy
    ldy.w #$1000
    lda.b [weapon_pointer],y
    ply
    sta.b rules_scratch
    lda.w actor_weapon_type,x
    and.b #$80
    ora.b rules_scratch
    rts

; @routine C0:4A0C StatusCriticalChance
; WHAT IT DOES: Works out how often a character's blows are critical hits.
; HOW: Three times the skill level plus the weapon's own number; half of that for the weapon types above 4.
; WAITS: no.
; Entry: the record's offset; the weapon's pointer at $03C0. Exit: nothing.
    %at($C04A0C, $C04970)
StatusCriticalChance:
    lda.w actor_weapon_skill,x
    asl a
    clc
    adc.w actor_weapon_skill,x
    sta.b rules_scratch
    ldy.w #$1006
    clc
    adc.b [weapon_pointer],y
    sta.b rules_scratch
    lda.b #$04
    cmp.w actor_weapon_type,x
    bcs .L1
    lsr.b rules_scratch
.L1:
    lda.b rules_scratch
    sta.w actor_critical,x
    rts

; @routine C0:4A2D StatusHeroElements
; WHAT IT DOES: Works out which elements a character resists and which hurt him more.
; HOW: Resisted is what any of the three pieces of armour resists; the partner of each of those elements
; hurts more. The low bytes of both words are cleared.
; WAITS: no.
; Entry: the record's offset; the pieces' pointers at $03C9, $03C6 and $03C3. Exit: nothing.
    %at($C04A2D, $C04991)
StatusHeroElements:
    ldy.w #$3ED6
    lda.b [armour_pointer_1],y
    ora.b [armour_pointer_2],y
    ora.b [armour_pointer_3],y
    sta.w actor_resisted_elements+1,x
    stz.w actor_resisted_elements,x
    sta.b rules_scratch_second
    asl a
    and.b #$2A
    sta.b rules_scratch
    lda.b rules_scratch_second
    lsr a
    and.b #$15
    ora.b rules_scratch
    and.b #$3F
    sta.w actor_weak_elements+1,x
    stz.w actor_weak_elements,x
    rts

; @routine C0:4A53 StatusEnemyElements
; WHAT IT DOES: Works out which elements an enemy resists and which hurt it more.
; HOW: The resisted elements are the byte at $E193 from the enemy table; the partner of each hurts more. The
; original also reads $E192, the kinds of being the enemy counts as, but then drops it and clears $E1A2. So
; what a weapon is made against ($E194) never comes into play.
; WAITS: no.
; Entry: the record's offset. Exit: nothing.
    %at($C04A53, $C049B7)
StatusEnemyElements:
    lda.w actor_elements,x
    sta.b rules_scratch_second
    sta.w actor_resisted_elements+1,x
    lda.w actor_family,x
    stz.w actor_resisted_elements,x
    lda.b rules_scratch_second
    asl a
    and.b #$2A
    sta.b rules_scratch
    lda.b rules_scratch_second
    lsr a
    and.b #$15
    ora.b rules_scratch
    and.b #$3F
    sta.w actor_weak_elements+1,x
    rts

; @routine C0:4A75 StatusHeroDefence
; WHAT IT DOES: Works out a character's evade percentages and defences, against blows and against magic, and
; the ailments that cannot take hold of him.
; HOW: Evade is a quarter of the agility plus the armour's, magic evade a quarter of the wisdom plus the
; armour's. Defence is the constitution plus the armour's, magic defence the wisdom plus the armour's. The
; ailments are those of all three pieces, and always bit 11.
; WAITS: no.
; Entry: the record's offset; the pieces' pointers at $03C9, $03C6 and $03C3. Exit: Y, the last field's
; offset, $3ED7.
    %at($C04A75, $C049D9)
StatusHeroDefence:
    ldy.w #$3ED2
    lda.w actor_agility,x
    lsr a
    lsr a
    clc
    adc.b [armour_pointer_1],y
    clc
    adc.b [armour_pointer_2],y
    clc
    adc.b [armour_pointer_3],y
    sta.w actor_evade_percent,x
    lda.w actor_wisdom,x
    lsr a
    lsr a
    ldy.w #$3ED4
    clc
    adc.b [armour_pointer_1],y
    clc
    adc.b [armour_pointer_2],y
    clc
    adc.b [armour_pointer_3],y
    sta.w actor_magic_evade_percent,x
    lda.b #$00
    sta.b rules_scratch+1
    sta.b rules_scratch_second+1
    sta.b rules_scratch_third+1
    lda.w actor_constitution,x
    sta.b rules_scratch
    ldy.w #$3ED1
    lda.b [armour_pointer_1],y
    sta.b rules_scratch_second
    lda.b [armour_pointer_2],y
    sta.b rules_scratch_third
    lda.b [armour_pointer_3],y
    rep #$20
    and.w #$00FF
    clc
    adc.b rules_scratch
    clc
    adc.b rules_scratch_second
    clc
    adc.b rules_scratch_third
    sta.w actor_defence,x
    sep #$20
    lda.w actor_wisdom,x
    sta.b rules_scratch
    ldy.w #$3ED3
    lda.b [armour_pointer_1],y
    sta.b rules_scratch_second
    lda.b [armour_pointer_2],y
    sta.b rules_scratch_third
    lda.b [armour_pointer_3],y
    rep #$20
    and.w #$00FF
    clc
    adc.b rules_scratch
    clc
    adc.b rules_scratch_second
    clc
    adc.b rules_scratch_third
    sta.w actor_magic_defence,x
    ldy.w #$3ED7
    lda.b [armour_pointer_1],y
    ora.b [armour_pointer_2],y
    ora.b [armour_pointer_3],y
    ora.w #$0800
    sta.w actor_guarded_ailments,x
    sep #$20
    rts
