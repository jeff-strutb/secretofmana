; An actor's values worked out anew: which kind of actor it is, and the order of the steps for each kind.

; @routine C0:4518 StatusBeginActor
; WHAT IT DOES: Notes which actor the routines that follow work on.
; HOW: The record's offset, cut to the 8 KB that the records take, goes to $03BD, and the actor's number,
; half the offset's high byte, to $03BA. The original also turns to the rules' direct page and to bank $7E
; here.
; WAITS: no.
; Entry: an actor record. Exit: its offset.
    %at($C04518, $C0447C)
StatusBeginActor:
    rep #$30
    lda.w #$0300
    tcd
    txa
    and.w #$1FFF
    sta.b update_actor
    tax
    sep #$20
    xba
    lsr a
    sta.b update_number
    lda.b #$7E
    pha
    plb
    rts

; @routine C0:4530 StatusActorUpdate
; WHAT IT DOES: Works out all fighting values of an actor from its level, weapon and armour.
; HOW: Finds out first what kind of actor it is. One with a number after the characters' has no values. For a
; character: the abilities of his level, where his weapon's and armour's data lie, his skill, what armour and
; weapon add to the abilities, then attack, critical hits, elements, defence, and the limits. Anything else
; goes on as an enemy. One caller comes in with a 16-bit A. The first routine called sets the width to 8
; bits, so that the same is done; the only difference is that the caller gets its width back at the end.
; WAITS: no.
; Entry: an actor record, Y, handed through for an actor without values, and the caller's direct page, which
; is put back. Exit: A, whose low byte is the last value read, X, the record's offset, and Y.
    %at($C04530, $C04494)
StatusActorUpdate:
    phd
    phb
    php
    jsr.w StatusBeginActor
    jsr.w StatusActorTellKind
    lda.w actor_marks,x
    bit.b #$20
    beq .L1
    jmp.w StatusUpdateReturn
.L1:
    lda.w actor_marks,x
    bmi .L2
    jmp.w StatusEnemyWorkOut
.L2:
    jsr.w StatusHeroAbilities
    jsr.w StatusFindEquipment
    jsr.w StatusWeaponSkill
    jsr.w StatusArmourBonuses
    jsr.w StatusWeaponBonuses
    jsr.w StatusLimitAbilities
    jsr.w StatusAttackValues
    jsr.w StatusCriticalChance
    jsr.w StatusHeroElements
    jsr.w StatusHeroDefence
    jsr.w StatusLimitDefence
    phy
    ldy.w #$100B
    lda.b [weapon_pointer],y
    ply
    sta.w actor_ailment_chance,x

; @routine C0:4576 StatusUpdateReturn
; WHAT IT DOES: The common way out for an actor without values.
; HOW: The original pulls the flags, the data bank and the direct page saved at the start. Nothing of that is
; left in the C.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C04576, $C044DA)
StatusUpdateReturn:
    plp
    plb
    pld
    rtl

; @routine C0:457C StatusEnemyUpdate
; WHAT IT DOES: Works out the values of an enemy that has just been set up, and has its look made anew.
; HOW: As the update of any actor, but one with a number after the characters' or one that waits for a spell
; is left as it is. There is no way to the steps for a character here.
; WAITS: no.
; Entry: an actor record and the caller's direct page, which is put back. Exit: the record's offset.
    %at($C0457C, $C044E0)
StatusEnemyUpdate:
    phd
    phb
    php
    jsr.w StatusBeginActor
    jsr.w StatusActorTellKind
    lda.w actor_marks,x
    bit.b #$30
    beq .L1
    jmp.w StatusUpdateReturn
.L1:
    lda.w actor_changes,x
    ora.b #$04
    sta.w actor_changes,x

; @routine C0:4597 StatusEnemyWorkOut
; WHAT IT DOES: Works out the values of an enemy that uses one of the common weapons.
; HOW: A boss goes to its own routine. For the others: skill, the abilities from the enemy table, where the
; weapon's data lie, what the weapon adds to the abilities, attack, and elements. Critical hits and the
; chance of an ailment come straight from the weapon. Bits 1 and 4 of the high byte of the ailments that
; cannot take hold are always set.
; WAITS: no.
; Entry: the record's offset. Exit: A as the limits leave it, X, the offset, and Y, the offset too.
    %at($C04597, $C044FB)
StatusEnemyWorkOut:
    lda.w actor_marks,x
    bit.b #$40
    bne StatusBossWorkOut
    jsr.w StatusWeaponSkill
    jsr.w StatusEnemyAbilities
    jsr.w StatusFindEquipment
    jsr.w StatusWeaponBonuses
    jsr.w StatusLimitAbilities
    jsr.w StatusAttackValues
    phy
    ldy.w #$1006
    lda.b [weapon_pointer],y
    ply
    sta.w actor_critical,x
    phy
    ldy.w #$100B
    lda.b [weapon_pointer],y
    ply
    sta.w actor_ailment_chance,x
    jsr.w StatusEnemyElements
    lda.w actor_guarded_ailments+1,x
    ora.b #$12
    sta.w actor_guarded_ailments+1,x
    jsr.w StatusLimitDefence
    plp
    plb
    pld
    rtl

; @routine C0:45D6 StatusActorSetWeapon
; WHAT IT DOES: Gives a boss another weapon and works out its values with it.
; HOW: The number is kept in two places, $E1E3 and $E1E8; the boss's routine reads the first.
; WAITS: no.
; Entry: the weapon and the actor record. Exit: nothing.
    %at($C045D6, $C0453A)
StatusActorSetWeapon:
    phd
    phb
    php
    sep #$20
    pha
    jsr.w StatusBeginActor
    pla
    sta.w actor_weapon_in_hand,x
    sta.w actor_first_weapon,x

; @routine C0:45E6 StatusBossWorkOut
; WHAT IT DOES: Works out the values of a boss, whose weapons stand in a table of their own.
; HOW: The abilities come from the enemy table. The weapon's 7 bytes are: what it is made against, elements,
; hit percentage, attack, to which the strength is added, ailments (2) and their chance. The skill level is
; also the charge of every blow.
; WAITS: no.
; Entry: the record's offset. Exit: A as the limits leave it, X and Y, the offset.
    %at($C045E6, $C0454A)
StatusBossWorkOut:
    jsr.w StatusActorTellKind
    jsr.w StatusEnemyAbilities
    jsr.w StatusFindEquipment
    jsr.w StatusLimitAbilities
    jsr.w StatusEnemyElements
    lda.w actor_guarded_ailments+1,x
    ora.b #$12
    sta.w actor_guarded_ailments+1,x
    txy
    lda.w actor_weapon_in_hand,x
    sta.l WRMPYA
    lda.b #$07
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    tax
    lda.l boss_weapon_ailments,x
    sta.w actor_weapon_ailments,y
    lda.l boss_weapon_elements,x
    sta.w actor_weapon_against,y
    sep #$20
    lda.l boss_weapon_hit,x
    sta.w actor_hit_percent,y
    lda.l boss_weapon_attack,x
    clc
    adc.w actor_strength,y
    sta.w actor_attack,y
    lda.l boss_weapon_ailment_chance,x
    sta.w actor_ailment_chance,y
    lda.w actor_weapon_skills,y
    sta.w actor_weapon_skill,y
    sta.w actor_charge,y
    tyx
    jsr.w StatusLimitDefence
    plp
    plb
    pld
    rtl

; @routine C0:47DD StatusActorTellKind
; WHAT IT DOES: Finds out what kind of actor this is, and notes it in the marks at $E1FB.
; HOW: The sound of its blows is the last of 16 bytes in a table by its kind. Of the marks bits 1 to 3 stay.
; By its name number: $80 to $82 are the characters, above that others without values; $20, $2E and $3F are
; special; $55 and $56 wait for a spell and get ailment bit 5; from $57 on they are bosses. The extra force
; of characters is at $CFFC, that of the rest at $CFFB; the three special ones get none. Entered with a
; 16-bit A it reads the kind as a word and throws the high byte away: the same result.
; WAITS: no.
; Entry: the record's offset. Exit: A, whose high byte is that of the kind times 16 (the low byte means
; nothing), and X, the offset.
    %at($C047DD, $C04741)
StatusActorTellKind:
    lda.w member_kind,x
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    tax
    sep #$20
    lda.l object_kinds+15,x
    ldx.b update_actor
    sta.w actor_blow_sound,x
    lda.w actor_marks,x
    and.b #$0E
    sta.w actor_marks,x
    lda.w actor_name,x
    bmi .L5
    cmp.b #$2E
    beq .L1
    cmp.b #$3F
    beq .L1
    cmp.b #$20
    beq .L1
    bra .L2
.L1:
    lda.w actor_marks,x
    ora.b #$01
    sta.w actor_marks,x
    rts
.L2:
    lda.w enemy_extra_force
    sta.w actor_extra_force,x
    lda.w actor_name,x
    cmp.b #$57
    bcc .L4
    lda.w actor_marks,x
    ora.b #$40
    sta.w actor_marks,x
.L3:
    rts
.L4:
    cmp.b #$55
    bcc .L3
    lda.w actor_marks,x
    ora.b #$10
    sta.w actor_marks,x
    lda.b #$20
    sta.w actor_condition_now,x
    rts
.L5:
    lda.w actor_name,x
    cmp.b #$83
    bcs .L6
    lda.w actor_marks,x
    ora.b #$80
    sta.w actor_marks,x
    lda.w hero_extra_force
    sta.w actor_extra_force,x
    rts
.L6:
    lda.w actor_marks,x
    ora.b #$20
    sta.w actor_marks,x
    rts
