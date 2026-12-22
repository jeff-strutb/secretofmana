; The three heroes' turn in each frame: counters, colours, then their steps.

; @routine C0:EB06 ObjectUpdateParty
; WHAT IT DOES: Gives the three heroes their turn, lets the two that are not
; led follow, and goes on to the other objects.
; HOW: Three calls with work RAM as the data bank.
; WAITS: no.
; Entry: y is only handed on. Exit: a (its high byte is wanted) and y as the
; last call leaves them.
    %at($C0EB06, $C0EB06)
ObjectUpdateParty:
    sep #$30
    phb
    lda.b #$7E
    pha
    plb
    jsr.w ObjectUpdateHeroes
    jsr.w ObjectFollowLeader
    jsr.w ObjectUpdateOthers
    plb
    rts

; @routine C0:EB18 ObjectUpdateHeroes
; WHAT IT DOES: Runs the counters of all three heroes, after looking whether
; the party has come together if it is doing so.
; HOW: $4E is not zero while the heroes walk onto one spot.
; WAITS: no.
; Entry: y is only handed on. Exit: y as the last hero's turn leaves it.
    %at($C0EB18, $C0EB18)
ObjectUpdateHeroes:
    rep #$10
    sep #$20
    lda.b party_gathering
    beq .L1
    jsr.w ObjectGatherParty
.L1:
    ldx.w #$0000
    jsr.w ObjectUpdateHero
    ldx.w #$0200
    jsr.w ObjectUpdateHero
    ldx.w #$0400
    jsr.w ObjectUpdateHero

; @routine C0:EB35 ObjectUpdateHeroNothing
; WHAT IT DOES: Nothing: the way out shared by the two routines around it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0EB35, $C0EB35)
ObjectUpdateHeroNothing:
    rts

; @routine C0:EB36 ObjectUpdateHero
; WHAT IT DOES: Runs one hero's counters: the weapon's recharging, the moving
; colours, the stun after a blow and the pause after it.
; HOW: Left out when the hero is hidden, absent or has bit 7 in his state. The
; recharging stands still while bits 5 or 7 of $1C are set. A hero in a special
; state ($60) is handled elsewhere. When the counter at $0A runs out, his
; action, its blocking and his speeds are cleared; without it the pause at $62
; goes down, unless bit 7 of $64 is set. Bit 6 of $F1 stops both.
; WAITS: no.
; Entry: x the record's offset, y only handed on. Exit: y as the last call
; leaves it.
    %at($C0EB36, $C0EB36)
ObjectUpdateHero:
    sep #$20
    lda.w object_hidden,x
    bne ObjectUpdateHeroNothing
    lda.w object_state,x
    beq ObjectUpdateHeroNothing
    bmi ObjectUpdateHeroNothing
    lda.w object_missiles_fly,x
    beq .L1
    jsl low(WeaponMissilesStep)
.L1:
    sep #$20
    lda.w object_recharge,x
    beq .L2
    sta.b scratch_a
    lda.w object_deed,x
    bit.b #$A0
    bne .L2
    lda.b scratch_a
    dec a
    sta.w object_recharge,x
    jsr.w StatusRechargeStep
    sep #$20
.L2:
    lda.w palette_cycle_flags,x
    bpl .L3
    jsr.w EffectCyclePalette
.L3:
    lda.w part_cycle_flags,x
    bpl .L4
    jsr.w EffectCyclePart
.L4:
    lda.w object_effect,x
    beq .L5
    jsl low(ObjectEffectMove)
    rts
.L5:
    bit.b hold_marks
    bvs .L6
    lda.w object_stun,x
    beq .L7
    dec a
    sta.w object_stun,x
    bne .L6
    sta.w object_animation,x
    sta.w object_event_waits,x
    sta.w object_speed_x,x
    sta.w object_speed_y,x
    sta.w object_rise,x
    sta.w object_order_done,x
    sta.w object_walk_length,x
.L6:
    rts
.L7:
    lda.w object_order_done,x
    bmi .L8
    lda.w object_walk_length,x
    beq .L8
    dec a
    sta.w object_walk_length,x
.L8:
    rts
