; A blow with a weapon: whether it hits, and what it does to the one struck and the one who struck.

; @routine C0:4F7B StatusBlowsTaken
; WHAT IT DOES: Works out all blows an actor has been dealt since the last turn.
; HOW: The sprite code leaves a bit in $E059 for each of three actors that touched this one with a weapon:
; the characters for an enemy, actors 3 to 5 for a character. An actor in a barrel or without hit points
; takes none. For each attacker who still has hit points it is rolled whether he hits; then the damage and
; the ailments are worked out, or the actor dodges. At the end new ailments are put into force.
; WAITS: no.
; Entry: the actor record's offset, and Y, handed through. Exit: X, the offset, and Y as the last step leaves
; it.
    %at($C04F7B, $C04EDF)
StatusBlowsTaken:
    lda.w actor_condition_now+1,x
    bit.b #$04
    bne .L1
    ldy.w object_hit_points,x
    beq .L1
    lda.w menu_actor_hit_by,x
    bne .L2
.L1:
    stz.w menu_actor_hit_by,x
    rtl
.L2:
    sta.b blow_attackers
    stz.w menu_actor_hit_by,x
    jsr.w StatusStruckValues
    lda.b #$02
    sta.b blow_attacker_count
    stz.b rules_first
.L3:
    lsr.b blow_attackers
    bcs .L4
    dec.b blow_attacker_count
    bpl .L3
    jmp.w .L8
.L4:
    lda.b #$05
    sta.b rules_scratch
    lda.w actor_marks,x
    bmi .L5
    lda.b #$02
    sta.b rules_scratch
.L5:
    lda.b rules_scratch
    sec
    sbc.b blow_attacker_count
    sta.b rules_first_number
    asl a
    sta.b rules_first+1
    ldy.b rules_first
    rep #$20
    lda.w object_hit_points,y
    sep #$20
    beq .L7
    jsr.w StatusBlowHits
    bcc .L6
    lda.b rules_first_number
    sta.w actor_attacker,x
    jsr.w StatusBlowElements
    jsr.w StatusBlowDamage
    jsr.w StatusBlowAilments
    bra .L7
.L6:
    jsl StatusActDodgeFar
.L7:
    dec.b blow_attacker_count
    bpl .L3
.L8:
    jsl StatusAilmentsEnforce
    rtl

; @routine C0:4FED StatusStruckValues
; WHAT IT DOES: Works out evade and defence of the actor that is struck, with the magic that is on it.
; HOW: Magic makes each a quarter more or a quarter less. A tiny actor has a quarter of the defence. The
; evade is held at 99 at $038E, the defence at 999 at $0387.
; WAITS: no.
; Entry: the actor record's offset. Exit: nothing.
    %at($C04FED, $C04F51)
StatusStruckValues:
    lda.w actor_evade_percent,x
    sta.b blow_evade_percent
    lsr a
    lsr a
    sta.b rules_scratch_second
    lda.w actor_magic,x
    bit.b #$04
    beq .L1
    lda.b blow_evade_percent
    clc
    adc.b rules_scratch_second
    sta.b blow_evade_percent
    bra .L2
.L1:
    bit.b #$08
    beq .L2
    lda.b blow_evade_percent
    sec
    sbc.b rules_scratch_second
    sta.b blow_evade_percent
.L2:
    lda.b #$63
    cmp.b blow_evade_percent
    bcs .L3
    sta.b blow_evade_percent
.L3:
    rep #$20
    lda.w actor_defence,x
    sta.b blow_defence_full
    lsr a
    lsr a
    sta.b rules_share
    lda.w actor_magic,x
    bit.w #$0001
    beq .L4
    lda.b blow_defence_full
    clc
    adc.b rules_share
    sta.b blow_defence_full
    bra .L5
.L4:
    bit.w #$0002
    beq .L5
    lda.b blow_defence_full
    sec
    sbc.b rules_share
    sta.b blow_defence_full
.L5:
    lda.w actor_condition_now+1,x
    bit.w #$0002
    beq .L6
    lda.b blow_defence_full
    lsr a
    lsr a
    sta.b blow_defence_full
.L6:
    lda.w #$03E7
    cmp.b blow_defence_full
    bcs .L7
    sta.b blow_defence_full
.L7:
    sep #$20
    rts

; @routine C0:505B StatusBlowHits
; WHAT IT DOES: Rolls whether a blow hits.
; HOW: The attacker's hit percentage, a sixteenth less with ailment bit 2, a quarter more or less by magic,
; 99 at the most, and half of it while the weapon recharges. It must reach half the evade at $038E plus a
; random part of that half. A bug: without that ailment the quarter is taken from the byte with the ailments
; instead of the percentage, so that the magic does next to nothing.
; WAITS: no.
; Entry: the attacker's record offset. Exit: whether it hits.
    %at($C0505B, $C04FBF)
StatusBlowHits:
    lda.w actor_hit_percent,y
    sta.b blow_hit_percent
    lda.w actor_condition_now,y
    bit.b #$04
    beq .L1
    lda.b blow_hit_percent
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b rules_scratch
    lda.b blow_hit_percent
    sec
    sbc.b rules_scratch
    sta.b blow_hit_percent
.L1:
    lsr a
    lsr a
    sta.b rules_scratch_second
    lda.w actor_magic,y
    bit.b #$10
    beq .L2
    lda.b blow_hit_percent
    clc
    adc.b rules_scratch_second
    sta.b blow_hit_percent
    bra .L3
.L2:
    bit.b #$20
    beq .L3
    lda.b blow_hit_percent
    sec
    sbc.b rules_scratch_second
    sta.b blow_hit_percent
.L3:
    lda.b #$63
    cmp.b blow_hit_percent
    bcs .L4
    sta.b blow_hit_percent
.L4:
    lda.w actor_recharge,y
    beq .L5
    lda.b blow_hit_percent
    lsr a
    sta.b blow_hit_percent
.L5:
    jsl StatusRandomByteFar
    sta.l WRMPYA
    lda.b blow_evade_percent
    lsr a
    sta.l WRMPYB
    sta.b rules_scratch
    nop
    nop
    nop
    nop
    lda.l RDMPYH
    clc
    adc.b rules_scratch
    sta.b rules_scratch
    lda.b blow_hit_percent
    cmp.b rules_scratch
    rts

; @routine C0:50CA StatusBlowElements
; WHAT IT DOES: Finds how the elements change a blow, and counts the magic on the attacker's weapon.
; HOW: $038F is the damage's factor in halves: 1 if the elements are resisted, 4 if they hurt more, else 2.
; The elements of the blow are read from the record of the one struck, not the attacker's: his own weapon
; decides. $E19D counts the blows for which the attacker's weapon keeps its magic. After the last one the low
; bits of that magic go, his values are worked out anew, and a message says that it has faded.
; WAITS: no.
; Entry: the record offsets of the one struck and of the attacker. Exit: nothing.
    %at($C050CA, $C0502E)
StatusBlowElements:
    rep #$20
    lda.w actor_weapon_against,x
    bit.w actor_resisted_elements,x
    beq .L1
    sep #$20
    lda.b #$01
    sta.b blow_element_factor
    bra .L3
.L1:
    bit.w actor_weak_elements,x
    beq .L2
    sep #$20
    lda.b #$04
    sta.b blow_element_factor
    bra .L3
.L2:
    sep #$20
    lda.b #$02
    sta.b blow_element_factor
.L3:
    lda.w actor_weapon_magic_left,y
    beq .L5
    dec a
    sta.w actor_weapon_magic_left,y
    beq .L4
    rts
.L4:
    lda.w actor_weapon_magic,y
    and.b #$F0
    sta.w actor_weapon_magic,y
    phy
    phx
    tyx
    jsl StatusActorUpdate
    jsl TextSayMagicFaded
    plx
    ply
    lda.w actor_changes,y
    ora.b #$04
    sta.w actor_changes,y
.L5:
    rts

; @routine C0:5119 StatusBlowAilments
; WHAT IT DOES: Wakes the one struck and rolls whether the weapon's ailments take hold.
; HOW: Ailment bit 4 ends with any blow. If none of the weapon's ailments is one the actor is guarded
; against, a number below 100 must be under the weapon's chance, and there must be damage. Then the ailments
; go to $039A, from where a later routine puts them into force.
; WAITS: no.
; Entry: the record offsets of the one struck and of the attacker. Exit: nothing.
    %at($C05119, $C0507D)
StatusBlowAilments:
    lda.w actor_condition_now,x
    bit.b #$10
    beq .L1
    and.b #$EF
    sta.w actor_condition_now,x
.L1:
    rep #$20
    lda.w actor_weapon_ailments,y
    bit.w actor_guarded_ailments,x
    bne .L2
    sep #$20
    lda.b #$64
    jsl StatusRandomBelowFar
    cmp.w actor_ailment_chance,y
    bcs .L2
    rep #$20
    lda.w actor_damage,x
    beq .L2
    lda.w actor_weapon_ailments,y
    sta.b blow_ailments
.L2:
    sep #$20
    rts

; @routine C0:514B StatusBlowDamage
; WHAT IT DOES: Works out the damage of a blow that hit, and who gets it.
; HOW: Attack less defence, after critical hits and the wall. If nothing is left the one struck dodges, and
; an enemy shows the number 0 if nothing else is waiting there. A weapon that drains also heals the attacker
; by as much; against the undead it works the other way round: the attacker is hurt, and by himself, and the
; undead healed.
; WAITS: no.
; Entry: the record offsets of the one struck and of the attacker. Exit: both, as the critical hit leaves
; them.
    %at($C0514B, $C050AF)
StatusBlowDamage:
    lda.w actor_wall_strength,x
    sta.b blow_wall
    lda.b rules_first_number
    sta.w actor_killer,x
    rep #$20
    lda.b blow_defence_full
    sta.b blow_defence
    sep #$20
    jsr.w StatusAttackRoll
    jsr.w StatusDefenceRoll
    jsr.w StatusCriticalRoll
    jsr.w StatusWallAgainstBlow
    rep #$20
    lda.b blow_strength
    sec
    sbc.b blow_defence
    beq .L1
    bpl .L4
.L1:
    sep #$20
    jsl StatusActDodgeFar
    lda.w actor_marks,x
    bpl .L2
    rts
.L2:
    rep #$20
    lda.w actor_damage,x
    sep #$20
    bne .L3
    lda.w actor_show_number,x
    bne .L3
    stz.w actor_number,x
    stz.w actor_number+1,x
    lda.b #$D0
    sta.w actor_show_number,x
.L3:
    rts
.L4:
    sta.b blow_strength
    lda.w actor_weapon_elements,y
    bit.w #$0040
    beq .L6
    lda.w actor_family,x
    bit.w #$0020
    bne .L5
    lda.b blow_strength
    clc
    adc.w actor_damage,x
    sta.w actor_damage,x
    lda.b blow_strength
    clc
    adc.w actor_healing,y
    sta.w actor_healing,y
    bra .L7
.L5:
    lda.b blow_strength
    clc
    adc.w actor_damage,y
    sta.w actor_damage,y
    lda.b blow_strength
    clc
    adc.w actor_healing,x
    sta.w actor_healing,x
    sep #$20
    lda.b rules_first_number
    sta.w actor_killer,y
    bra .L7
.L6:
    lda.b blow_strength
    clc
    adc.w actor_damage,x
    sta.w actor_damage,x
.L7:
    sep #$20
    rts
