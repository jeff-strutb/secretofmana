; What the party learns from a beaten enemy: weapon skill and experience.

; @routine C0:419C StatusSkillPercent
; WHAT IT DOES: Turns the points of a weapon skill into a percentage of what the next level takes.
; HOW: The points times 99, divided by the table's number for the skill's level. A character's levels are
; kept two in a byte, the odd weapons in the low half. The table holds 99 for each level, so that the
; points come out as they went in.
; WAITS: no.
; Entry: the points; the character's record offset, in X's high byte only; the weapon's number. Exit: the
; percentage.
    %at($C0419C, $C04100)
StatusSkillPercent:
    phd
    phb
    php
    rep #$30
    pha
    lda.w #$0300
    tcd
    pla
    and.w #$00FF
    sep #$20
    sta.l WRMPYA
    lda.b #$63
    sta.l WRMPYB
    lda.b #$7E
    pha
    plb
    sty.b rules_scratch
    rep #$20
    txa
    sep #$20
    tya
    lsr a
    tay
    lda.b #$00
    xba
    lda.w actor_weapon_skills,y
    sta.b rules_scratch_second
    lda.b #$01
    bit.b rules_scratch
    bne .L1
    lsr.b rules_scratch_second
    lsr.b rules_scratch_second
    lsr.b rules_scratch_second
    lsr.b rules_scratch_second
.L1:
    lda.b rules_scratch_second
    and.b #$0F
    tax
    rep #$20
    lda.l RDMPYL
    sta.l WRDIVL
    sep #$20
    lda.l skill_points_needed,x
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
    plp
    plb
    pld
    rtl

; @routine C0:4358 StatusSkillForAll
; WHAT IT DOES: Gives the three characters weapon skill points for a beaten enemy.
; HOW: The points are 9 less the skill level of the one who beat it, half of that if his level is above the
; enemy's. The attacker gets them first and the other two half. Without an attacker nobody gets any.
; WAITS: as the sound code does.
; Entry: the enemy's and the winner's record offsets. Exit: Y, the last character's offset, or the winner's.
    %at($C04358, $C042BC)
StatusSkillForAll:
    lda.b #$09
    sec
    sbc.w actor_weapon_skill,y
    sta.b rules_scratch_second
    lda.w actor_level,x
    cmp.w actor_level,y
    bcs .L1
    lsr.b rules_scratch_second
.L1:
    lda.w actor_attacker,x
    bpl .L2
    rts
.L2:
    bne .L3
    jsr.w StatusSkillGain
    lsr.b rules_scratch_second
    ldy.w #$0200
    jsr.w StatusSkillGain
    ldy.w #$0400
    jsr.w StatusSkillGain
    rts
.L3:
    cmp.b #$02
    beq .L4
    jsr.w StatusSkillGain
    lsr.b rules_scratch_second
    ldy.w #$0000
    jsr.w StatusSkillGain
    ldy.w #$0400
    jsr.w StatusSkillGain
    rts
.L4:
    jsr.w StatusSkillGain
    lsr.b rules_scratch_second
    ldy.w #$0000
    jsr.w StatusSkillGain
    ldy.w #$0200
    jsr.w StatusSkillGain
    rts

; @routine C0:43B7 StatusSkillGain
; WHAT IT DOES: Gives one character weapon skill points for the weapon in hand, and maybe a skill level.
; HOW: Only for one who is in play and alive. The level may go as far as the weapon's own ($CFB0) allows;
; there the points stay at 0. When the points reach the table's number the level's half byte goes up by
; one, the points start at 0, the character's values are worked out anew, and a message and a sound tell
; of it. At level 8 the points stay full.
; WAITS: as the sound code does.
; Entry: the character's record offset; the points at $03A6. Exit: Y as the last step leaves it.
    %at($C043B7, $C0431B)
StatusSkillGain:
    lda.w member_in_use,y
    cmp.b #$01
    beq .L1
    rts
.L1:
    lda.w actor_condition_now+1,y
    bpl .L2
    rts
.L2:
    rep #$20
    lda.w actor_weapon_skill,y
    and.w #$00FF
    tax
    sep #$20
    lda.l skill_points_needed,x
    sta.b rules_work_number
    lda.w actor_weapon_type,y
    tax
    lda.w weapon_levels,x
    inc a
    sta.b rules_count_or_limit
    sty.b rules_product
    sty.b rules_factor
    lda.w actor_weapon_skill,y
    cmp.b rules_count_or_limit
    bne .L3
    stz.b rules_sum
    jmp.w StatusSkillKeepPoints
.L3:
    lda.w actor_weapon_type,y
    sta.b rules_factor
    ldy.b rules_factor
    lda.w actor_weapon_skill_points,y
    clc
    adc.b rules_scratch_second
    sta.b rules_sum
    ldy.b rules_product
    lda.b rules_sum
    cmp.b rules_work_number
    bcc StatusSkillKeepPoints
    lda.w actor_weapon_skill,y
    cmp.b #$08
    bne .L4
    lda.b rules_work_number
    sta.b rules_sum
    bra StatusSkillKeepPoints
.L4:
    stz.b rules_sum
    lda.w actor_weapon_type,y
    sta.b rules_work_number
    lsr a
    sta.b rules_factor
    ldy.b rules_factor
    lda.b rules_work_number
    bit.b #$01
    bne .L5
    lda.w actor_weapon_skills,y
    clc
    adc.b #$10
    sta.w actor_weapon_skills,y
    bra .L6
.L5:
    lda.w actor_weapon_skills,y
    inc a
    sta.w actor_weapon_skills,y
.L6:
    jsr.w StatusSkillKeepPoints
    ldx.b rules_product
    jsl StatusActorUpdate
    jsr.w TextSayWeaponSkillUp
    lda.b #$CE
    jsr.w StatusPlaySound
    rts

; @routine C0:444A StatusSkillKeepPoints
; WHAT IT DOES: Puts a character's new skill points in his record.
; HOW: One byte for each weapon, at the number of the one in hand.
; WAITS: no.
; Entry: the record's offset at $03CC, the points at $03D0. Exit: Y, the offset plus the weapon.
    %at($C0444A, $C043AE)
StatusSkillKeepPoints:
    ldy.b rules_product
    lda.w actor_weapon_type,y
    sta.b rules_factor
    ldy.b rules_factor
    lda.b rules_sum
    sta.w actor_weapon_skill_points,y
    rts

; @routine C0:445B StatusExperienceForAll
; WHAT IT DOES: Gives each character the experience for a beaten enemy, and new levels.
; HOW: The third character first. Only those in play with hit points left get it, each the whole of it. The
; sum is capped at 9,999,999. As long as it reaches what the next level takes, and the level is below 99,
; the level goes up: the values are worked out anew, a message and a sound tell of it, and all hit points
; are given back.
; WAITS: as the sound code does.
; Entry: Y, handed through. Exit: Y as the last step leaves it.
    %at($C0445B, $C043BF)
StatusExperienceForAll:
    lda.b #$04
    sta.b rules_first+1
.L1:
    ldx.b rules_first
    lda.w member_in_use,x
    cmp.b #$01
    bne .L2
    ldy.w object_hit_points,x
    beq .L2
    bra .L3
.L2:
    dec.b rules_first+1
    dec.b rules_first+1
    bpl .L1
    rts
.L3:
    ldy.b rules_second
    rep #$20
    lda.w actor_experience,y
    clc
    adc.w actor_experience,x
    sta.b rules_sum
    sep #$20
    lda.b #$00
    adc.w actor_experience+2,x
    sta.b rules_sum+2
    jsr.w StatusCapSum
    rep #$20
    lda.b rules_sum
    sta.w actor_experience,x
    sep #$20
    lda.b rules_sum+2
    sta.w actor_experience+2,x
.L4:
    lda.w actor_level,x
    cmp.b #$62
    beq .L7
    lda.w actor_next_level_at+2,x
    cmp.w actor_experience+2,x
    beq .L5
    bcs .L7
.L5:
    bcc .L6
    rep #$20
    lda.w actor_next_level_at,x
    cmp.w actor_experience,x
    beq .L6
    bcs .L7
.L6:
    sep #$20
    lda.w actor_level,x
    inc a
    sta.w actor_level,x
    jsl StatusActorUpdate
    jsr.w TextSayLevelUp
    lda.b #$AF
    jsr.w StatusPlaySound
    rep #$20
    lda.w object_hit_points_most,x
    sta.w object_hit_points,x
    sep #$20
    lda.b rules_flags
    ora.b #$40
    sta.b rules_flags
    jmp.w .L4
.L7:
    sep #$20
    dec.b rules_first+1
    dec.b rules_first+1
    bmi .L8
    jmp.w .L1
.L8:
    rts
