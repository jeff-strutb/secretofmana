; What an object does by the order its script has given.

; @routine C1:D942 ObjectObeyScript
; WHAT IT DOES: Runs an object's script and does what the order that comes out of it says.
; HOW: The order is in $140 of the record, its bytes from $141 on. 1: stands still, if it was walking.
; 2: strikes. 3, 4 and 6: 4 ends the object, the other two let an enemy get ready to strike while bit 7
; of $ED is set and nothing is loaded. 5: calls another one like itself into a free record. 7: ends the
; recharging of the weapon. $40: a pose. $43: calls an actor of the kind in $141. $44: a pose and
; then the magic. $81: the object turns into the kind in $142. $C0: a sound. $C1: walks; $141 has
; the sides, $142 the animation, $143 the length, 0 for a turn on the spot. The animation is only started
; anew if it or the direction is another one. The word written to $030 then has $FF below and 0 above;
; if $FF was there already it has 1 above, the upper byte of a stack address that running the script left
; in the upper half of A. The stack of the game proper lies at $0100 to $01FF. It makes no difference: no
; direction is $FF.
; An original bug: after the sound of $C0 there is a near return though the routine is called from
; another bank, which would go astray; the C returns as was meant.
; WAITS: no.
; Entry: x the record, v handed through. Exit: x the record, y and v as the last call leaves them.
    %at($C1D942, $C1D942)
ObjectObeyScript:
    sep #$20
    phx
    stz.w object_order_done,x
    jsl ActorDoorScriptRun
    plx
    sep #$20
    lda.w object_order,x
    bne .L1
    rtl
.L1:
    bmi .L2
    bit.b #$40
    beq .L4
    cmp.b #$45
    bcs .L5
    brl .L14
.L2:
    bit.b #$40
    bne .L3
    cmp.b #$81
    bne .L5
    brl .L18
.L3:
    cmp.b #$C2
    bcs .L5
    brl .L19
.L4:
    cmp.b #$07
    bcc .L6
    bne .L5
    jml low(PartyClearCharge)
.L5:
    rtl
.L6:
    cmp.b #$01
    beq .L9
    cmp.b #$02
    beq .L8
    cmp.b #$04
    beq .L7
    cmp.b #$05
    beq .L11
    brl .L12
.L7:
    lda.b #$00
    sta.w object_state,x
    sta.w object_asleep,x
    rtl
.L8:
    lda.b #$80
    sta.w object_order_done,x
    stz.w object_charges_alone,x
    jml low(WeaponStrikeChargedFar)
.L9:
    lda.w object_walking,x
    beq .L10
    stz.w object_speed_x,x
    stz.w object_speed_y,x
    stz.w object_rise,x
    stz.w object_slant,x
    stz.w object_animation,x
    stz.w object_walking,x
    lda.b #$FF
    sta.w object_animated,x
.L10:
    rtl
.L11:
    jsl low(ObjectFindSpare)
    bcc .L10
    phx
    jsl low(ObjectCopyRecord)
    jsl low(ObjectSetPalettePlacesFar)
    jsr.w ObjectLoadColours
    sep #$20
    lda.b #$01
    sta.w object_leaves_for_good,x
    jsl low(ObjectLoadKindFar)
    plx
    rtl
.L12:
    cpx.w #$0600
    bcs .L10
    bit.b map_has_fights
    bpl .L10
    lda.w hero_charge_step,x
    ora.w hero_charge_level,x
    bne .L10
    lda.b #$80
    sta.w object_order_done,x
    sta.w object_charges_alone,x
    jml low(WeaponStrikeFar)
.L13:
    lda.w object_order_values,x
    sta.w object_animation,x
    lda.b #$40
    sta.w object_deed,x
    lda.b #$80
    sta.w object_order_done,x
    lda.b #$FF
    sta.w object_animated,x
    stz.w object_speed_x,x
    stz.w object_speed_y,x
    stz.w object_rise,x
    jsr.w MagicSpellGather
    rtl
.L14:
    cmp.b #$40
    beq .L15
    cmp.b #$41
    beq .L16
    cmp.b #$42
    beq .L16
    cmp.b #$43
    beq .L17
    bra .L13
.L15:
    lda.w object_order_values,x
    sta.w object_animation,x
    lda.b #$40
    sta.w object_deed,x
    lda.b #$80
    sta.w object_order_done,x
    lda.b #$FF
    sta.w object_animated,x
    stz.w object_speed_x,x
    stz.w object_speed_y,x
    stz.w object_rise,x
    rtl
.L16:
    rtl
.L17:
    jsl low(ObjectFindSpare)
    bcc .L16
    phx
    jsl low(ObjectCopyRecord)
    sep #$20
    lda.w object_order_values,x
    sta.w object_place_kind,x
    sta.w object_body_kind,x
    lda.b #$01
    sta.w object_leaves_for_good,x
    sta.w object_state,x
    lda.b #$00
    sta.w object_asleep,x
    jsl low(ObjectSetPalettePlacesFar)
    jsr.w ObjectCopyKindValues
    jsl low(ObjectLoadColoursAndLookFar)
    plx
    rtl
.L18:
    lda.b #$00
    sta.w object_asleep,x
    lda.w object_order_values+1,x
    sta.w object_place_kind,x
    sta.w object_body_kind,x
    lda.b #$01
    sta.w object_leaves_for_good,x
    jsr.w ObjectCopyKindValues
    jsl low(ObjectLoadColoursAndLookFar)
    sep #$20
    lda.b #$FF
    sta.w object_animated,x
    stz.w part_cycle_flags,x
    stz.w palette_cycle_flags,x
    stz.w object_body_pieces,x
    stz.w object_held_pieces,x
    stz.w object_deed,x
    stz.w object_stun,x
    stz.w object_order_done,x
    stz.w object_walk_length,x
    rtl
.L19:
    cmp.b #$C0
    bne .L20
    lda.w object_order_values,x
    sta.w sound_order
    lda.w object_order_values+1,x
    sta.w sound_order+1
    lda.w object_order_values+2,x
    sta.w sound_order+2
    phx
    jsl SoundOrderDoor
    rep #$10
    plx
    rts
.L20:
    lda.b #$80
    sta.w object_walking,x
    stz.w object_slant,x
    lda.w object_facing,x
    sta.b scratch_m
    lda.w object_animation,x
    sta.b scratch_n
    lda.w object_order_values+1,x
    sta.w object_animation,x
    lda.w object_order_values+2,x
    bne .L21
    lda.b #$80
    sta.w object_order_done,x
    lda.b #$00
.L21:
    sta.w object_walk_length,x
    jsr.w ObjectWalkFacing
    sta.w object_facing,x
    lda.w object_animated,x
    cmp.b #$FF
    rep #$20
    beq .L22
    lda.w object_facing,x
    cmp.b scratch_m
    beq .L23
    lda.w #$00FF
.L22:
    sta.w object_animated,x
    stz.w object_speed_x,x
    stz.w object_rise,x
.L23:
    rtl

; @routine C1:DB27 ObjectWalkFacing
; WHAT IT DOES: The direction an object faces for the sides its order to walk names.
; HOW: Right and left come first. If one of them goes together with up or down, $013 of the record gets
; what tells the slant: 1 for down to the right and up to the left, $80 for the other two. Without a side
; it is up.
; WAITS: no.
; Entry: x the record, $141 of it the sides: 1 right, 2 left, 4 down, 8 up. Exit: a the direction: 0 up,
; 1 down, 2 right, $82 left.
    %at($C1DB27, $C1DB27)
ObjectWalkFacing:
    lda.w object_order_values,x
    bit.b #$01
    beq .L4
    bit.b #$04
    beq .L1
    lda.b #$01
    bra .L2
.L1:
    bit.b #$08
    beq .L3
    lda.b #$80
.L2:
    sta.w object_slant,x
.L3:
    lda.b #$02
    rts
.L4:
    bit.b #$02
    beq .L8
    bit.b #$04
    beq .L5
    lda.b #$80
    bra .L6
.L5:
    bit.b #$08
    beq .L7
    lda.b #$01
.L6:
    sta.w object_slant,x
.L7:
    lda.b #$82
    rts
.L8:
    bit.b #$04
    beq .L9
    lda.b #$01
    rts
.L9:
    bit.b #$08
    beq .L10
    lda.b #$00
    rts
.L10:
    lda.b #$00
    rts
