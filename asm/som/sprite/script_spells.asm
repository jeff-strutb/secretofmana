; Actor scripts: casting a spell.

; @routine C1:1E16 ActorScriptStartSpell
; WHAT IT DOES: Starts the spell written in an actor's record.
; HOW: A door to the routine in bank C0, with the data bank set for it. The actor is both
; the caster and the second record the routine is given.
; WAITS: no.
; Entry: the actor's record. Exit: nothing.
    %at($C11E16, $C11E16)
ActorScriptStartSpell:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    phy
    tyx
    jsl StatusDoorPairHit
    ply
    plb
    plp
    pld
    rts

; @routine C1:1E2C ActorScriptSpellPaid
; WHAT IT DOES: Tells whether an actor has the magic points for the spell the script names.
; HOW: The spell's number is the second byte after the command; the spells' records are 64
; bytes each and the cost lies in them.
; WAITS: no.
; Entry: the actor's record. Exit: true if the points are enough.
    %at($C11E2C, $C11E2C)
ActorScriptSpellPaid:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_2,x
    rep #$20
    and.w #$00FF
    xba
    lsr a
    lsr a
    tax
    sep #$20
    lda.w actor_magic_points,y
    sec
    sbc.l spell_record_cost,x
    rts

; @routine C1:1E47 ActorScriptCastOnSecond
; WHAT IT DOES: Script command $E9. Has the actor cast a spell from the script on its
; second target.
; HOW: Needs a target on the screen and the magic points, bit 7 of $0190 clear and $0060
; not $E0. If anything is missing the actor walks a little the way it faces instead.
; WAITS: no.
; Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
    %at($C11E47, $C11E47)
ActorScriptCastOnSecond:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorScriptSpellPaid
    bcc .L1
    lda.w actor_condition,y
    and.b #$80
    bne .L1
    lda.w actor_effect,y
    cmp.b #$E0
    beq .L1
    lda.b #$44
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_way,y
    lda.l actor_script_byte_2,x
    sta.w actor_spell,y
    tyx
    stz.w cast_spell_spirit,x
    lda.w actor_second_target,x
    inc a
    sta.w actor_spell_target_1,x
    stz.w actor_spell_target_2,x
    stz.w actor_spell_target_3,x
    lda.b #$01
    sta.w actor_spell_target_count,x
    jsr.w ActorScriptStartSpell
    bra .L2
.L1:
    jsr.w ActorScriptWalkAhead
.L2:
    lda.b #$03
    jmp.w ActorScriptAdvanceStop

; @routine C1:1E98 ActorScriptCastOnSide
; WHAT IT DOES: Script command $EA. Has the actor cast a spell from the script on the whole
; side its second target is on, heroes or enemies.
; HOW: Fills the list of up to three targets, each a number from 1 on, and counts them.
; Original bugs: bit 7 of $0190 and $E0 at $0060, which forbid casting, are looked at only
; when the magic points are too few, and if neither is there the spell is cast all the
; same; the loops never go on to the next record, so the first record of the side decides
; for all three; and once a target is listed the test that leaves out the caster is given
; the caster's record plus the number listed. With nobody listed the actor walks a little
; the way it faces instead.
; WAITS: no.
; Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
    %at($C11E98, $C11E98)
ActorScriptCastOnSide:
    jsr.w ActorScriptSpellPaid
    bcs .L2
    lda.w actor_effect,y
    cmp.b #$E0
    beq .L1
    lda.w actor_condition,y
    and.b #$80
    beq .L2
.L1:
    jmp.w .L10
.L2:
    tyx
    stz.w actor_spell_target_count,x
    stz.w cast_spell_spirit,x
    stz.w actor_spell_target_1,x
    stz.w actor_spell_target_2,x
    stz.w actor_spell_target_3,x
    ldx.w #$E000
    phy
    lda.b #$03
    pha
    cmp.w actor_second_target,y
    beq .L3
    bcs .L6
.L3:
    ldx.w #$E600
.L4:
    jsr.w ActorIsNoMonsterTarget
    bcs .L5
    lda.b #$07
    sec
    sbc.b 1,s
    sta.w actor_spell_target_1,y
    iny
.L5:
    pla
    dec a
    pha
    bne .L4
    pla
    ply
    bra .L8
.L6:
    jsr.w ActorIsTarget
    bne .L7
    lda.b #$04
    sec
    sbc.b 1,s
    sta.w actor_spell_target_1,y
    iny
.L7:
    pla
    dec a
    pha
    bne .L6
    pla
    ply
.L8:
    lda.w actor_spell_target_1,y
    beq .L10
    tyx
    inc.w actor_spell_target_count,x
    lda.w actor_spell_target_2,y
    beq .L9
    inc.w actor_spell_target_count,x
    lda.w actor_spell_target_3,y
    beq .L9
    inc.w actor_spell_target_count,x
.L9:
    lda.b #$44
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_way,y
    lda.l actor_script_byte_2,x
    sta.w actor_spell,y
    jsr.w ActorScriptStartSpell
    bra .L11
.L10:
    jsr.w ActorScriptWalkAhead
.L11:
    lda.b #$03
    jmp.w ActorScriptAdvanceStop
