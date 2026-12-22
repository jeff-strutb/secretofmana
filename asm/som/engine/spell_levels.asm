; The rules for spells: casting, the level, the skill that grows by it, the wall that throws a spell back.

; @routine D0:4C82 MagicSpellReach
; WHAT IT DOES: A spell reaches its target: it does its work, or the wall around the target
; throws it back at somebody else.
; HOW: A character with bit 7 of $E191 set gets bit 3 of $E1B1 first. Bit 6 of $E1B1 is the
; wall. It does not help against spells $20, $23 and $26, nor when the target is not one of
; those aimed at, so that a spell comes back only once. Each time takes one off $E1B8; at 0
; the wall is gone. The new target is of the other side, the first that can take the spell,
; in one of four orders picked by chance from a table with 8 bytes for each. If there is
; none the spell lands after all. $03CD is counted on by 2 for each one looked at, though
; nothing here uses it.
; WAITS: no.
; Entry: the caster's record, the target's. Exit: a $FF and in x the new target's record
; when the spell was thrown back, else 0 in both.
    %at($D04C82, $D04C82)
MagicSpellReach:
    phd
    phb
    php
    jsl StatusTakePairFar
    lda.w actor_marks,x
    bpl .L1
    lda.w actor_condition_now+1,x
    bpl .L1
    lda.w actor_shields,x
    ora.b #$08
    sta.w actor_shields,x
.L1:
    lda.w actor_shields,x
    bit.b #$40
    bne .L4
.L2:
    ldy.b rules_second
    ldx.b rules_first
    jsl MagicSpellWorks
    lda.b #$00
    ldx.w #$0000
.L3:
    plp
    plb
    pld
    rtl
.L4:
    lda.w object_cast_spell,y
    cmp.b #$20
    beq .L2
    cmp.b #$23
    beq .L2
    cmp.b #$26
    beq .L2
    ldx.w #$0003
    lda.b rules_second_number
    inc a
.L5:
    cmp.w actor_spell_targets,y
    beq .L6
    iny
    dex
    bne .L5
    bra .L2
.L6:
    ldy.b rules_second
    ldx.b rules_first
    lda.w actor_wall_count,y
    dec a
    sta.w actor_wall_count,y
    bne .L7
    lda.w actor_shields,y
    and.b #$BF
    sta.w actor_shields,y
.L7:
    lda.w actor_marks,y
    bmi .L8
    ldx.w #$0000
    bra .L9
.L8:
    ldx.w #$0600
.L9:
    lda.b #$03
    sta.b rules_count
    jsl StatusRandomByteFar
    rep #$20
    stx.b rules_first_factor
    and.w #$0003
    asl a
    asl a
    asl a
    sta.b rules_second_factor
    lda.w object_x,y
    sta.b rules_scratch_fifth
    lda.w object_y,y
    sta.b ended_ailments_or_spell_y
    sep #$20
.L10:
    rep #$20
    lda.b rules_second_factor
    tax
    lda.l wall_target_orders,x
    clc
    adc.b rules_first_factor
    tax
    sep #$20
    lda.w object_state,x
    cmp.b #$01
    bne .L13
    lda.w actor_condition_now+1,x
    bmi .L13
    lda.w actor_marks,x
    bit.b #$30
    bne .L13
    lda.w map_has_fights
    bpl .L13
    rep #$20
    lda.w object_x,x
    sec
    sbc.b rules_scratch_fifth
    bpl .L11
    eor.w #$FFFF
    inc a
.L11:
    sta.b rules_scratch_third
    lda.w object_y,x
    sec
    sbc.b ended_ailments_or_spell_y
    bpl .L12
    eor.w #$FFFF
    inc a
.L12:
    sta.b spell_way_down
    clc
    adc.b rules_scratch_third
    cmp.w #$00F0
    sep #$20
    bcs .L13
    phx
    jsl TextSayMagicRepelled
    plx
    lda.b #$FF
    jmp.w .L3
.L13:
    inc.b rules_place+1
    inc.b rules_place+1
    inc.b rules_second_factor
    inc.b rules_second_factor
    dec.b rules_count
    bne .L10
    jmp.w .L2

; @routine D0:4D9E MagicSpellCast
; WHAT IT DOES: An actor casts its spell: the level is settled and the magic points are looked at.
; HOW: The three places for those the spell has reached are emptied with $FF. The spell's
; number is given to the multiplier with 64, the size of a spell's record; the code that
; goes on reads the product, finds the cost and answers.
; WAITS: no.
; Entry: the caster's record, the target's, and the caller's direct page, which has no
; use. Exit: as the code that takes the cost leaves them.
    %at($D04D9E, $D04D9E)
MagicSpellCast:
    phd
    phb
    php
    jsl StatusTakePairFar
    ldx.b rules_first
    lda.b #$FF
    sta.w actor_spell_reached,x
    sta.w actor_spell_reached+1,x
    sta.w actor_spell_reached+2,x
    jsr.w MagicTakeLevel
    ldx.b rules_first
    jsr.w MagicSetSpellLevel
    ldx.b rules_first
    lda.w object_cast_spell,x
    sta.l WRMPYA
    lda.b #$40
    sta.l WRMPYB
if !JP == 0
    jml StatusSpellCost
else
    jml StatusSpellAfford
endif

; @routine D0:4DCD MagicSkillGain
; WHAT IT DOES: Gives a character skill points for a spell, and at 100 the next level with that
; spirit, with a message and a sound.
; HOW: Only below the limit at $7E:CFFC, where 8 stands for 9. A spell is worth 9 less the
; level, half of that on a map without fights. At level 8 the points stop at 99. Else they
; start at 0 again and the level goes up: it is half a byte at $E1C4, the even spirits'
; in the high half. The message changes $03CC and $03A8, which are put back after it.
; WAITS: as the sound code does.
; Entry: the caster's record. Exit: nothing.
    %at($D04DCD, $D04DCD)
MagicSkillGain:
    lda.w actor_marks,y
    bmi .L1
    rtl
.L1:
    jsr.w MagicTakeLevel
    lda.w event_flags+252
    cmp.b #$08
    bne .L2
    inc a
.L2:
    sta.b rules_scratch_second
    lda.b magic_level
    cmp.b rules_scratch_second
    bcc .L3
    lda.b rules_skill_points
    sta.b rules_scratch_third
    bra .L8
.L3:
    lda.b #$09
    sec
    sbc.b magic_level
    sta.b rules_scratch_fifth
    lda.w map_has_fights
    bmi .L4
    lsr.b rules_scratch_fifth
.L4:
    lda.w actor_spell_spirit,y
    sta.b rules_place
    ldy.b rules_place
    lda.w actor_magic_skill_points,y
    sta.b rules_skill_points
    clc
    adc.b rules_scratch_fifth
    sta.b rules_scratch_third
    cmp.b #$64
    bcc .L8
    lda.b #$08
    cmp.b magic_level
    bne .L5
    lda.b #$63
    sta.b rules_scratch_third
    jmp.w .L8
.L5:
    stz.b rules_scratch_third
    inc.b magic_level
    ldy.b rules_first
    lda.w actor_spell_spirit,y
    bit.b #$01
    bne .L6
    lsr a
    sta.b rules_place
    ldy.b rules_place
    lda.w actor_magic_skills,y
    clc
    adc.b #$10
    sta.w actor_magic_skills,y
    bra .L7
.L6:
    lsr a
    sta.b rules_place
    ldy.b rules_place
    lda.w actor_magic_skills,y
    inc a
    sta.w actor_magic_skills,y
.L7:
    lda.b rules_scratch_third
    pha
    phx
    phy
    ldx.b rules_first
    jsl TextSayMagicSkillUp
    lda.b #$CF
    jsl StatusPlaySoundFar
    ply
    sty.b rules_place
    plx
    pla
    sta.b rules_scratch_third
.L8:
    ldy.b rules_first
    lda.w actor_spell_spirit,y
    sta.b rules_place
    ldy.b rules_place
    lda.b rules_scratch_third
    sta.w actor_magic_skill_points,y
    ldy.b rules_first
    rtl

; @routine D0:4E6E MagicTakeLevel
; WHAT IT DOES: Looks up the level of an actor's magic and the points towards the next.
; HOW: An enemy has one of each. A character has them for each spirit, the points a byte
; and the level half a byte, the even spirits' in the high half. The low byte of a record's
; offset is 0, so the spirit's number is written over it to reach the field.
; WAITS: no.
; Entry: the actor's record; for a character it is also at $0383. Exit: that record.
    %at($D04E6E, $D04E6E)
MagicTakeLevel:
    lda.w actor_marks,y
    bmi .L1
    lda.w actor_magic_skills,y
    sta.b magic_level
    lda.w actor_magic_skill_points,y
    sta.b rules_skill_points
    rts
.L1:
    ldy.b rules_first
    sty.b rules_place
    lda.w actor_spell_spirit,y
    sta.b rules_place
    ldy.b rules_place
    lda.w actor_magic_skill_points,y
    sta.b rules_skill_points
    lsr.b rules_place
    php
    ldy.b rules_place
    lda.w actor_magic_skills,y
    sta.b rules_first_factor
    plp
    bcs .L2
    lsr.b rules_first_factor
    lsr.b rules_first_factor
    lsr.b rules_first_factor
    lsr.b rules_first_factor
.L2:
    lda.b rules_first_factor
    and.b #$0F
    sta.b magic_level
    ldy.b rules_first
    rts

; @routine D0:4EAC MagicSetSpellLevel
; WHAT IT DOES: Settles the level a spell is cast with.
; HOW: It is the caster's level. For one with bit 7 or 6 of $E1FB set, level 8 only comes by
; chance: a number from 1 to 128 must be below the points at $039E, else it is 7.
; WAITS: no.
; Entry: the caster's record, the level at $039D. Exit: nothing.
    %at($D04EAC, $D04EAC)
MagicSetSpellLevel:
    lda.w actor_marks,x
    bit.b #$C0
    bne .L2
.L1:
    lda.b magic_level
    sta.w actor_spell_level,x
    rts
.L2:
    lda.b magic_level
    cmp.b #$08
    bne .L3
    jsl StatusRandomByteFar
    lsr a
    inc a
    cmp.b rules_skill_points
    bcc .L1
    lda.b magic_level
    dec a
.L3:
    sta.w actor_spell_level,x
    rts
