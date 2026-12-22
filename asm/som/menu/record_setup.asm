; Filling an actor's record for a fight, and the party's bags for a new game.

; @routine C0:55EC EnemySetUpRecord
; WHAT IT DOES: Fills an actor's record: with an enemy's numbers, or, for a
; number of $80 and more, with nothing but the number, for one who does not fight.
; HOW: An enemy has 29 bytes in the table at D0:1C00: level, hit points, magic
; points, the numbers for hitting and defending, what it leaves. The record is
; cleared, the table's fields are spread over it, and the sums that follow from
; them are worked out by a call. A byte of the drop record goes in last. One
; already marked by bit 0 of $E1FB gets $D2 in $E033 besides.
; WAITS: no.
; Entry: the enemy's number and the record's address. Exit: nothing.
    %at($C055EC, $C05793)
EnemySetUpRecord:
    phd
    phb
    php
    sep #$20
    pha
    rep #$20
    lda.w #$0300
    tcd
    txa
    and.w #$1FFF
    tay
    sty.b rules_first
    sep #$20
    lda.b #$7E
    pha
    plb
    ldx.b rules_first
    pla
    sta.b rules_count
    bpl .L1
    jmp.w .L4
.L1:
    sta.l WRMPYA
    lda.b #$1D
    sta.l WRMPYB
    jsr.w StatusRecordClear
    rep #$20
    ldy.b rules_first
    lda.l RDMPYL
    tax
    lda.l enemy_hit_points,x
    sta.w object_hit_points,y
    sta.w object_hit_points_most,y
    lda.l enemy_family,x
    sta.w actor_family,y
    lda.l enemy_defence,x
    sta.w actor_defence,y
    lda.l enemy_magic_defence,x
    sta.w actor_magic_defence,y
    lda.l enemy_guarded_ailments,x
    sta.w actor_guarded_ailments,y
    lda.l enemy_weapons,x
    sta.w actor_first_weapon,y
    lda.l enemy_strength,x
    sta.w actor_strength,y
    lda.l enemy_intelligence,x
    sta.w actor_intelligence,y
    lda.l enemy_experience,x
    sta.w actor_experience,y
    lda.l enemy_money,x
    sta.w actor_money,y
    sep #$20
    lda.b rules_count
    sta.w member_kind,y
    sta.w actor_name,y
    lda.l enemy_level,x
    sta.w actor_level,y
    lda.l enemy_magic_points,x
    sta.w object_magic_points,y
    sta.w object_magic_points_most,y
    lda.l enemy_evade_percent,x
    sta.w actor_evade_percent,y
    lda.l enemy_magic_evade_percent,x
    sta.w actor_magic_evade_percent,y
    lda.l enemy_flags,x
    sta.w actor_drop_number,y
    sta.b rules_scratch
    and.b #$01
    sta.w actor_shields,y
    lda.b rules_scratch
    and.b #$80
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    ora.w actor_shields,y
    sta.w actor_shields,y
    lda.b rules_scratch
    and.b #$40
    lsr a
    lsr a
    lsr a
    lsr a
    ora.w actor_shields,y
    sta.w actor_shields,y
    lda.l enemy_skill_levels,x
    and.b #$0F
    sta.w actor_magic_skills,y
    lda.l enemy_skill_levels,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w actor_weapon_skills,y
    lda.w actor_first_weapon,y
    sta.w actor_weapon_in_hand,y
    ldx.b rules_first
    jsl StatusEnemyUpdate
    lda.w actor_name,x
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
    ldy.b rules_first
    lda.l drop_chest_chance,x
    sta.w actor_chest_chance,y
    ldx.b rules_first
    lda.w actor_marks,x
    bit.b #$01
    bne .L3
.L2:
    plp
    plb
    pld
    rtl
.L3:
    lda.b #$D2
    sta.w object_body_bank,x
    bra .L2
.L4:
    sta.w member_kind,y
    sta.w actor_name,y
    rep #$20
    stz.w actor_condition_now,x
    stz.w actor_condition_in_force,x
    stz.w actor_condition_before,x
    sep #$20
    stz.w actor_weapon_in_hand,x
    stz.w actor_second_weapon,x
    stz.w actor_first_weapon,x
    stz.w actor_marks,x
    lda.b #$07
    sta.w actor_changes,x
    jsl StatusActorUpdate
    plp
    plb
    pld
    rtl

; @routine C0:5745 SaveNewGameBags
; WHAT IT DOES: Empties the party's bags and sets the money and a few other
; numbers as a new game has them.
; HOW: 92 bytes of $FF from $7E:CC00 on are the places for spells, armor,
; items and weapons with nothing in them. The twelfth place of the three armor
; rows is $FE, which closes the row. The rest comes from a small table in ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C05745, $C058EC)
SaveNewGameBags:
    phd
    phb
    php
    rep #$30
    lda.w #$0300
    tcd
    sep #$20
    lda.b #$7E
    pha
    plb
    ldx.w #$CC00
    lda.b #$FF
    ldy.w #$0024
.L1:
    sta.w at_pointer,x
    inx
    dey
    bne .L1
    lda.b #$FF
    ldy.w #$0038
.L2:
    sta.w at_pointer,x
    inx
    dey
    bne .L2
    lda.b #$FE
    sta.w pack_armour+11
    sta.w pack_armour+23
    sta.w pack_armour+35
    rep #$20
    lda.l new_game_money
    sta.w party_money
    lda.l new_game_extra_force
    sta.w hero_extra_force
    lda.l new_game_fighting_ways
    sta.w member_fighting_ways
    sep #$20
    lda.l new_game_fighting_ways+2
    sta.w member_fighting_ways+2
    lda.l new_game_grid_squares
    sta.w action_grid_chosen
    lda.l new_game_grid_squares+1
    sta.w action_grid_chosen+1
    lda.l new_game_grid_squares+2
    sta.w action_grid_chosen+2
    plp
    plb
    pld
    rtl
