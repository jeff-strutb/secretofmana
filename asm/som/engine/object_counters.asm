; What runs in every frame for the objects other than the heroes: counters, moving colours, going away.

; @routine C0:FB8F ObjectUpdateOthers
; WHAT IT DOES: Runs the counters of all objects but the heroes.
; HOW: From the last record down to the first behind the heroes: three of them on a map
; with fights, nine on any other.
; WAITS: no.
; Entry: a is not used, y only handed on. Exit: a (its high byte is wanted) the offset below
; the last record looked at, y as the last call leaves it.
    %at($C0FB8F, $C0FB8F)
ObjectUpdateOthers:
    rep #$10
    sep #$20
    ldx.w #$0A00
    bit.b map_has_fights
    bmi .L1
    ldx.w #$1600
.L1:
    phx
    jsr.w ObjectUpdateOther
    rep #$30
    plx
    txa
    sec
    sbc.w #$0200
    tax
    cpx.w #$0600
    bcs .L1

; @routine C0:FBAF ObjectUpdateOtherNothing
; WHAT IT DOES: Nothing: the way out shared by the two routines around it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0FBAF, $C0FBAF)
ObjectUpdateOtherNothing:
    rts

; @routine C0:FBB0 ObjectUpdateOther
; WHAT IT DOES: Runs the counters of one object: its shots, the recharging, the moving
; colours, the effect it is under, the stun and the pause after an order.
; HOW: Nothing for a record that is not in use or has bit 7 in its state. The first four
; only on a map with fights, and of these the first three not beside a boss. An object
; under an effect has the rest left out. The rest stands still while bit 6 of $F1 is set
; or a boss is there: the look whether the object is off the screen, then the stun; when
; it ends the object is brought to rest. Without a stun the counter at $62 runs down
; unless bit 7 of $64 is set.
; WAITS: no.
; Entry: x the record's offset, y only handed on. Exit: y as the calls leave it.
    %at($C0FBB0, $C0FBB0)
ObjectUpdateOther:
    sep #$20
    lda.w object_state,x
    bmi ObjectUpdateOtherNothing
    beq ObjectUpdateOtherNothing
    bit.b map_has_fights
    bpl .L5
    bit.b boss_flags
    bmi .L3
    lda.w object_missiles_fly,x
    beq .L1
    jsl low(WeaponMissilesStep)
.L1:
    sep #$20
    lda.w object_recharge,x
    beq .L2
    dec a
    sta.w object_recharge,x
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
    sep #$20
    bit.b hold_marks
    bvs .L6
    bit.b boss_flags
    bmi .L6
    jsr.w ObjectLeaveScreen
    sep #$20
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

; @routine C0:FC2E ObjectLeaveScreen
; WHAT IT DOES: Puts an object to sleep that is far off the screen, or takes it away.
; HOW: Only where the map has more objects than records: 4 or more on a map with fights,
; 10 or more on others. Not for one with bit 6 of $44, not while an event runs, not for
; the one at $3A. Far off is 64 dots beyond the left or upper edge, or from 320 across and
; 288 down. Such an object gets 1 in $43, so that its record may be filled with another; one
; with $32 set goes away for good.
; WAITS: no.
; Entry: x the record's offset. Exit: nothing.
    %at($C0FC2E, $C0FC2E)
ObjectLeaveScreen:
    sep #$20
    lda.w object_place_flags,x
    and.b #$40
    bne .L2
    lda.b event_state
    bne .L2
    cpx.b event_object
    beq .L2
    lda.b place_count
    bit.b map_has_fights
    bpl .L1
    cmp.b #$04
    bcs .L3
    rts
.L1:
    cmp.b #$0A
    bcs .L3
.L2:
    rts
.L3:
    stz.w object_asleep,x
    rep #$20
    lda.w object_screen_x,x
    bmi .L5
    cmp.w #$0140
    bcc .L6
.L4:
    brl .L9
.L5:
    cmp.w #$FFC0
    bcc .L4
.L6:
    lda.w object_screen_y,x
    bmi .L7
    cmp.w #$0120
    bcc .L8
    bcs .L4
.L7:
    cmp.w #$FFC0
    bcc .L4
.L8:
    rts
.L9:
    sep #$20
    lda.w object_leaves_for_good,x
    beq .L10
    stz.w object_state,x
    stz.w object_leaves_for_good,x
    rts
.L10:
    lda.b #$01
    sta.w object_asleep,x
    rts
