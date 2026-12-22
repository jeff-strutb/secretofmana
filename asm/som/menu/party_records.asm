; The three characters' records: joining, new weapons, and what fighting left in them; money from enemies.

; @routine C0:44F0 StatusMoneyFromEnemy
; WHAT IT DOES: Gives the party the money of a beaten enemy.
; HOW: The sum is made in three bytes at $03D0, capped at 9,999,999 and written back.
; WAITS: no.
; Entry: the enemy's record offset at $0385. Exit: nothing.
    %at($C044F0, $C04454)
StatusMoneyFromEnemy:
    ldx.b rules_second
    rep #$20
    lda.w actor_money,x
    clc
    adc.w party_money
    sta.b rules_sum
    sep #$20
    lda.b #$00
    adc.w party_money+2
    sta.b rules_sum+2
    jsr.w StatusCapSum
    rep #$20
    lda.b rules_sum
    sta.w party_money
    sep #$20
    lda.b rules_sum+2
    sta.w party_money+2
    rts

; @routine C0:4C28 StatusPartyClear
; WHAT IT DOES: Clears what is waiting in the three characters' records, takes over the controller setups and
; works all values out anew.
; HOW: Damage, healing, magic points to come, the waiting act and number, the attacker and the magic on the
; weapon go. The two Mana Magic timers are cleared in the same loop, with the record's offset added although
; there is only one pair: with the second and third character that clears a word at $CE78 and one at $D078
; too. A dead character's act is lying dead, with bit 3 of $E1B1.
; WAITS: no.
; Entry: an actor record, which is only noted. Exit: Y, 0.
    %at($C04C28, $C04B8C)
StatusPartyClear:
    phd
    phb
    php
    jsr.w StatusBeginActor
    rep #$20
    ldx.w #$0000
    stx.b rules_seed
    lda.w #$0003
    sta.b rules_count
.L1:
    lda.w #$0000
    sta.w actor_damage,x
    sta.w actor_healing,x
    sta.w actor_magic_loss,x
    sta.w mana_magic_timers,x
    sep #$20
    sta.w actor_act,x
    sta.w actor_weapon_magic_left,x
    sta.w actor_show_number,x
    lda.b #$FF
    sta.w actor_act,x
    sta.w actor_attacker,x
    rep #$20
    inc.b rules_seed+1
    inc.b rules_seed+1
    ldx.b rules_seed
    dec.b rules_count
    bne .L1
    sep #$20
    lda.w pad_layouts
    sta.w pad_setups_chosen
    lda.w pad_layouts+1
    sta.w pad_setups_chosen+1
    lda.w pad_layouts+2
    sta.w pad_setups_chosen+2
    ldx.w #$0000
    jsl StatusActorUpdate
    ldx.w #$0200
    jsl StatusActorUpdate
    ldx.w #$0400
    jsl StatusActorUpdate
    ldx.w #$0000
    stx.b rules_seed
    ldy.w #$0003
.L2:
    lda.w actor_condition_now+1,x
    bpl .L3
    lda.b #$2F
    sta.w actor_act,x
    lda.w actor_shields,x
    ora.b #$08
    sta.w actor_shields,x
.L3:
    inc.b rules_seed+1
    inc.b rules_seed+1
    ldx.b rules_seed
    dey
    bne .L2
    plp
    plb
    pld
    rtl

; @routine C0:4CB8 StatusPartyWeapons
; WHAT IT DOES: Puts the best forged weapons in the three characters' hands: each gets the party's weapon of
; the type he is using, at the level it has now.
; HOW: The party has one weapon of each of eight types at $CC54, whose number is the type's place times 9
; plus the level. The weapon's record tells its type. The number goes into the character's record, and the
; look is marked as changed; the picture's number is only written when no ailment hides the weapon. At the
; end all values are worked out anew.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C04CB8, $C04C1C)
StatusPartyWeapons:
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
    ldy.w #$0000
    sty.b rules_product
    stz.b rules_sum+1
    lda.b #$03
    sta.b rules_count_or_limit
.L1:
    lda.b #$07
    sta.b rules_sum
    lda.w actor_weapon_type,y
    sta.b rules_new_conditions
.L2:
    ldx.b rules_sum
    lda.w weapon_kinds_owned,x
    cmp.b #$FF
    beq .L3
    and.b #$3F
    beq .L3
    sta.b rules_scratch
    lda.b rules_sum
    sta.l WRMPYA
    lda.b #$09
    sta.l WRMPYB
    nop
    nop
    nop
    nop
    lda.l RDMPYL
    clc
    adc.b rules_scratch
    sta.b rules_scratch_third
    sta.l WRMPYA
    lda.b #$0C
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    tax
    sep #$20
    lda.l kind_look_table,x
    cmp.b rules_new_conditions
    beq .L4
.L3:
    dec.b rules_sum
    bpl .L2
    bra .L5
.L4:
    ldx.b rules_sum
    lda.b rules_scratch_third
    sta.w actor_first_weapon,y
    sta.b rules_scratch_second
    lda.w actor_changes,y
    ora.b #$04
    sta.w actor_changes,y
    rep #$20
    lda.w actor_condition_now,y
    bit.w #$C760
    sep #$20
    bne .L5
    lda.b rules_scratch_second
    sta.w actor_weapon_in_hand,y
    sta.w actor_first_weapon,y
.L5:
    inc.b rules_product+1
    inc.b rules_product+1
    ldy.b rules_product
    dec.b rules_count_or_limit
    beq .L6
    jmp.w .L1
.L6:
    ldx.w #$0000
    jsl StatusActorUpdate
    ldx.w #$0200
    jsl StatusActorUpdate
    ldx.w #$0400
    jsl StatusActorUpdate
    plp
    plb
    pld
    rtl

; @routine C0:4D72 StatusHeroBuild
; WHAT IT DOES: Builds the record of a character who joins, with the things he brings along.
; HOW: Empties the record, loads the level's values and fills hit points and magic points. A table has the
; place of four bytes for each character: three pieces of armour and the weapon. The armour goes into the
; party's bags too, marked with the character's number plus 1; so does the weapon, with $80 added to its
; number. A 0 is no piece.
; WAITS: no.
; Entry: the character's record offset. Exit: nothing.
    %at($C04D72, $C04CD6)
StatusHeroBuild:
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
    stx.b update_actor
    jsr.w StatusRecordClear
    ldx.b update_actor
    sep #$20
    lda.b update_actor+1
    lsr a
    sta.b update_number
    clc
    adc.b #$80
    sta.w member_kind,x
    sta.w actor_name,x
    jsr.w StatusHeroAbilities
    rep #$20
    lda.w object_hit_points_most,x
    sta.w object_hit_points,x
    lda.w #$0000
    sep #$20
    lda.w object_magic_points_most,x
    sta.w object_magic_points,x
    lda.b #$07
    sta.w actor_changes,x
    lda.b update_number
    asl a
    tax
    rep #$20
    lda.l hero_brings_table,x
    sta.b rules_seed
    tax
    ldy.b update_actor
    sep #$20
    lda.b #$80
    sta.w actor_marks,y
    lda.l rules_data_bank,x
    sta.w actor_armour,y
    lda.l rules_data_bank+1,x
    sta.w actor_armour+1,y
    lda.l rules_data_bank+2,x
    sta.w actor_armour+2,y
    lda.l rules_data_bank+3,x
    sta.w actor_weapon_in_hand,y
    sta.w actor_first_weapon,y
    inc.b update_number
    lda.l rules_data_bank,x
    beq .L1
    ldx.b update_number
    jsl SaveBagAddMarkedDoor
.L1:
    ldx.b rules_seed
    lda.l rules_data_bank+1,x
    beq .L2
    ldx.b update_number
    jsl SaveBagAddMarkedDoor
.L2:
    ldx.b rules_seed
    lda.l rules_data_bank+2,x
    beq .L3
    ldx.b update_number
    jsl SaveBagAddMarkedDoor
.L3:
    ldx.b rules_seed
    lda.l rules_data_bank+3,x
    clc
    adc.b #$80
    ldx.b update_number
    jsl SaveBagAddMarkedDoor
    ldx.b update_actor
    jsl StatusActorUpdate
    plp
    plb
    pld
    rtl

; @routine C0:4E31 StatusRecordClear
; WHAT IT DOES: Empties the part of an actor's record that belongs to the fighting rules.
; HOW: Clears the 144 bytes from $E170 to $E1FF, eight rows of 18 side by side, then sets the places where
; "none" is not 0: the one who gets the reward ($0F), the attacker, the waiting act and $E1FC ($FF).
; WAITS: no.
; Entry: the record's offset. Exit: nothing.
    %at($C04E31, $C04D95)
StatusRecordClear:
    phx
    rep #$20
    lda.w #$0000
    ldy.w #$0009
.L1:
    sta.w menu_actor_spell,x
    sta.w object_hit_points,x
    sta.w actor_weapon_against,x
    sta.w actor_defence+1,x
    sta.w actor_wall_count,x
    sta.w actor_drop_number,x
    sta.w actor_magic_skill_points+4,x
    sta.w actor_condition_in_force,x
    inx
    inx
    dey
    bne .L1
    sep #$20
    plx
    lda.b #$0F
    sta.w actor_killer,x
    lda.b #$FF
    sta.w actor_attacker,x
    sta.w actor_act,x
    sta.w actor_effect_turns,x
    rts
