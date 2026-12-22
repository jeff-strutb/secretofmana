; The orders between the steps of an object's animation: speed, sounds, colours, effects.

; @routine C1:D48D ObjectOrderLong
; WHAT IT DOES: Orders of four bytes in an animation: $F8 sets the speed across and down and the third
; speed, $F9 plays a sound from the side where the object is. $FA and more do nothing but are passed.
; HOW: The bytes behind the order go to $0C to $0E and $00 is moved past them. The speed across is
; turned round for an object that looks to the other side. $F9 has only two bytes behind it, so $00 goes
; back by one.
; WAITS: no.
; Entry: a the order, x the record, $00 the 24-bit pointer to the order. Exit: a the last byte worked on,
; its high byte that of the moved pointer, y 2, v from the sum of the pointer.
    %at($C1D48D, $C1D48D)
ObjectOrderLong:
    pha
    rep #$20
    ldy.w #$0001
    lda.b [scratch_a],y
    sta.b scratch_m
    iny
    lda.b [scratch_a],y
    sta.b scratch_n
    lda.b scratch_a
    clc
    adc.w #$0004
    sta.b scratch_a
    sep #$20
    pla
    cmp.b #$F8
    bne .L5
    lda.b scratch_o
    sta.w object_rise,x
    lda.w object_facing,x
    and.b #$80
    sta.b scratch_p
    lda.b scratch_n
    bpl .L1
    eor.b #$7F
    inc a
    ora.b #$80
.L1:
    eor.b scratch_p
    cmp.b #$80
    bne .L2
    lda.b #$00
.L2:
    sta.w object_speed_x,x
    lda.b scratch_m
    bpl .L3
    eor.b #$FF
    inc a
    ora.b #$80
.L3:
    cmp.b #$80
    bne .L4
    lda.b #$00
.L4:
    sta.w object_speed_y,x
    rtl
.L5:
    cmp.b #$F9
    bne .L6
    lda.b #$02
    sta.w sound_order
    lda.b scratch_m
    sta.w sound_order+1
    lda.b scratch_n
    sta.w sound_order+2
    jsr.w ObjectSoundSide
    sta.w sound_order+3
    rep #$20
    dec.b scratch_a
    sep #$20
    jsl SoundOrderDoor
    rtl
.L6:
    rtl

; @routine C1:D503 ObjectSoundSide
; WHAT IT DOES: The side from which an object's sound is heard, for an order in its animation.
; HOW: Two digits, both the object's place across the screen in sixteenths. For the second digit
; the record of the object's partner ($10C) is fetched, but then the own record is read again, so both
; ways come to the same.
; WAITS: no.
; Entry: x the record, z the loudness was 0. Exit: a the side, also in $119.
    %at($C1D503, $C1D503)
ObjectSoundSide:
    beq ObjectSoundSideOwn
    lda.w object_screen_x,x
    and.b #$F0
    sta.w object_sound_digit
    phy
    ldy.w object_spell_caster,x
    lda.w object_screen_x,x
    ply
    bra ObjectSoundSideJoin

; @routine C1:D517 ObjectSoundSideOwn
; WHAT IT DOES: The side from which an object's sound is heard.
; HOW: The high digit of its place across the screen goes to $118, and again as the low digit.
; WAITS: no.
; Entry: x the record. Exit: a the side, also in $119.
    %at($C1D517, $C1D517)
ObjectSoundSideOwn:
    lda.w object_screen_x,x
    and.b #$F0
    sta.w object_sound_digit

; @routine C1:D51F ObjectSoundSideJoin
; WHAT IT DOES: Puts the two digits of a sound's side together.
; HOW: The high digit of what is given becomes the low one beside the high digit in $118.
; WAITS: no.
; Entry: a a place across the screen, $118 the other digit. Exit: a the side, also in $119.
    %at($C1D51F, $C1D51F)
ObjectSoundSideJoin:
    lsr a
    lsr a
    lsr a
    lsr a
    ora.w object_sound_digit
    sta.w object_sound_side
    rts

; @routine C1:D52A ObjectOrderMiddle
; WHAT IT DOES: Orders of three bytes in an animation: $F0 sets three speeds, $F1 goes through steps
; somewhere else and comes back, $F2 to $F7 colour the screen for a while.
; HOW: The word behind the order goes to $0C and $00 is moved past it. $F0 has a speed in each of three
; digits. $F1 counts $05D up, keeps the pointer in $05E and takes the word for the new one. The others
; give the picture a fixed colour: the first byte is the colour, bit 7 of the second takes it away
; instead of adding, the rest of it is the length in $105A.
; WAITS: no.
; Entry: a the order, x the record, $00 the 24-bit pointer to the order. Exit: a the last byte worked on,
; its high byte that of the moved pointer; after $F1 the new pointer. y 1.
    %at($C1D52A, $C1D52A)
ObjectOrderMiddle:
    pha
    rep #$20
    ldy.w #$0001
    lda.b [scratch_a],y
    sta.b scratch_m
    lda.b scratch_a
    inc a
    inc a
    inc a
    sta.b scratch_a
    sep #$20
    pla
    cmp.b #$F0
    bne .L6
    lda.b scratch_n
    and.b #$0F
    cmp.b #$08
    bcc .L1
    eor.b #$F7
    inc a
.L1:
    sta.w object_rise,x
    lda.w object_facing,x
    and.b #$80
    sta.b scratch_p
    lda.b scratch_m
    and.b #$0F
    cmp.b #$08
    bcc .L2
    eor.b #$87
    inc a
    and.b #$87
.L2:
    eor.b scratch_p
    cmp.b #$80
    bne .L3
    lda.b #$00
.L3:
    sta.w object_speed_x,x
    lda.b scratch_m
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$08
    bcc .L4
    eor.b #$87
    inc a
    and.b #$87
.L4:
    cmp.b #$80
    bne .L5
    lda.b #$00
.L5:
    sta.w object_speed_y,x
    rtl
.L6:
    cmp.b #$F1
    bne .L7
    inc.w object_steps_away,x
    rep #$20
    lda.b scratch_a
    sta.w object_target,x
    lda.b scratch_m
    sta.b scratch_a
    rtl
.L7:
    lda.b map_sub_screens
    and.b #$F8
    sta.l TS
    lda.b scratch_n
    and.b #$80
    ora.b #$23
    sta.l CGADSUB
    lda.b scratch_m
    sta.l COLDATA
    lda.b scratch_n
    and.b #$7F
    inc a
    sta.w colour_end_count
    lda.b #$10
    tsb.b screen_effects
    rtl

; @routine C1:D5C0 ObjectOrderShort
; WHAT IT DOES: Orders of one byte in an animation.
; HOW: Moves $00 past the order and has it carried out.
; WAITS: no.
; Entry: a the order, below $B0, x the record, y and v handed through, $00 the pointer to the order.
; Exit: a, y, c and v as the order leaves them.
    %at($C1D5C0, $C1D5C0)
ObjectOrderShort:
    pha
    rep #$20
    lda.b scratch_a
    inc a
    sta.b scratch_a
    sep #$20
    pla

; @routine C1:D5CB ObjectDoShortOrder
; WHAT IT DOES: Carries out an order below $B0.
; HOW: $80 puts the object's own colours back; for a record past the heroes, while bit 7 of $5C is set,
; it only notes the order in $100. Below that and $81: the few colours of the weapon. $82, $83: the
; colours in $069. $84 to $87 light bit 1, 0, 6 or 5 of $00E, $88 puts out its upper four bits. $89 ends
; the object. $8A to $8C stop the shaking of the screen or start it down or across. $8D lets the object's
; colours glow, as order $C0 with them. $8E does nothing. $8F to $AA set the speeds from the list at
; $C700; on a slanted walk the speed across counts down as well. From $AB on the number of the order
; goes to $036 and $037.
; WAITS: no.
; Entry: a the order in the low byte, x the record, y and v handed through. Exit: a, y, c and v as the
; order leaves them.
    %at($C1D5CB, $C1D5CB)
ObjectDoShortOrder:
    cmp.b #$8F
    bcc .L1
    brl .L16
.L1:
    cmp.b #$88
    bcs .L9
    cmp.b #$84
    bcs .L5
    cmp.b #$82
    bcs .L4
    cmp.b #$80
    bne .L2
    bit.b boss_flags
    bpl .L3
    cpx.w #$0600
    bcc .L3
    sta.w palette_cycle_flags,x
    rtl
.L2:
    phx
    rep #$20
    lda.w actor_weapon_in_hand,x
    and.w #$00FF
    asl a
    asl a
    sta.b scratch_m
    asl a
    asl a
    sec
    sbc.b scratch_m
    tax
    sep #$20
    lda.l weapon_colours,x
    plx
    sta.w object_colours,x
    stz.w part_cycle_flags,x
    jsr.w EffectColoursLoad
    rtl
.L3:
    jsr.w ObjectRestoreColours
    rtl
.L4:
    stz.w part_cycle_flags,x
    lda.w object_colours,x
    jsr.w EffectColoursLoad
    rtl
.L5:
    cmp.b #$86
    bcs .L6
    sec
    sbc.b #$83
    eor.b #$03
    ora.w object_look_flags,x
    sta.w object_look_flags,x
    lda.b #$10
    sta.w object_tremble_time,x
    rtl
.L6:
    bne .L8
    lda.b #$40
.L7:
    ora.w object_look_flags,x
    sta.w object_look_flags,x
    rtl
.L8:
    lda.b #$20
    bra .L7
.L9:
    bne .L10
    lda.w object_look_flags,x
    and.b #$0F
    sta.w object_look_flags,x
    rtl
.L10:
    cmp.b #$8D
    bcs .L14
    cmp.b #$8A
    bcs .L11
    stz.w object_state,x
    stz.w object_asleep,x
    rtl
.L11:
    bne .L12
    stz.b screen_shake
    rtl
.L12:
    cmp.b #$8B
    bne .L13
    lda.b #$E0
    sta.b screen_shake
    rtl
.L13:
    lda.b #$60
    sta.b screen_shake
    rtl
.L14:
    bne .L15
    stz.w object_colour_pace,x
    lda.w object_colours,x
    sta.b scratch_m
    lda.b #$C0
    brl ObjectDoPairOrder
.L15:
    rtl
.L16:
    cmp.b #$AB
    bcs .L22
    sec
    sbc.b #$8F
    rep #$20
    and.w #$00FF
    asl a
    asl a
    tay
    sep #$20
    lda.w object_facing,x
    and.b #$80
    sta.b scratch_p
    lda.w ready_speeds,y
    cmp.b #$80
    beq .L19
    eor.b scratch_p
    cmp.b #$80
    bne .L17
    lda.b #$00
.L17:
    sta.w object_speed_x,x
    xba
    lda.w object_slant,x
    beq .L19
    asl a
    xba
    beq .L18
    bcc .L18
    eor.b #$80
.L18:
    sta.w object_speed_y,x
.L19:
    lda.w ready_speeds+1,y
    cmp.b #$80
    beq .L20
    sta.w object_speed_y,x
.L20:
    lda.w ready_speeds+2,y
    cmp.b #$80
    beq .L21
    sta.w object_rise,x
.L21:
    rtl
.L22:
    sec
    sbc.b #$AB
    sta.w object_pace,x
    sta.w object_pace_count,x
    rtl

; @routine C1:D6DC ObjectOrderPair
; WHAT IT DOES: Orders of two bytes in an animation.
; HOW: The byte behind the order goes to $0C, $00 is moved past it and the order is carried out.
; WAITS: no.
; Entry: a the order, $B0 to $EF, x the record, v handed through, $00 the 24-bit pointer to the order.
; Exit: a, y and v as the order leaves them; y is 1 where the order does not use it.
    %at($C1D6DC, $C1D6DC)
ObjectOrderPair:
    pha
    ldy.w #$0001
    lda.b [scratch_a],y
    sta.b scratch_m
    rep #$20
    lda.b scratch_a
    inc a
    inc a
    sta.b scratch_a
    sep #$20
    pla

; @routine C1:D6EF ObjectDoPairOrder
; WHAT IT DOES: Carries out an order from $B0 on, with the byte behind it in $0C.
; HOW: $B0 gives the whole object the colour set of that number, $B1 a few of its colours and keeps the
; number, $B2 and $B3 do so without keeping it. $B4 lets all its colours move from the set in the high
; digit to that in the low one, $BA the few. $B5 starts a flicker of the screen, $B6 and $B7 ask for a
; change of colours at the vertical blank. $B9 sets the pace of moving colours, $BC the shaking of the
; screen. $C0 to $C7 let the few colours move between the set and the next, $C8 to $CF all of them, at
; the phase in bits 0 and 1 and the way in bit 2. $D0 sets the speeds across and down from two digits,
; $D1 the one down, $D2 the one across, $D3 the third. $D4 puts the object's partner ($05E) where the
; object is and starts the animation of that number for him, unless he is busy. The rest does nothing.
; For a record past the heroes, while bit 7 of $5C is set, $B0, $B4 and $C8 to $CF only note order and
; number in the record. An oversight: where the first set is not below the last one, $B4 and $BA take
; its number for the flags.
; WAITS: no.
; Entry: a the order in the low byte, x the record, y and v handed through, $0C the byte behind the order.
; Exit: a, y, c and v as the order leaves them.
    %at($C1D6EF, $C1D6EF)
ObjectDoPairOrder:
    cmp.b #$C0
    bcc .L3
    cmp.b #$D0
    bcs .L1
    brl .L22
.L1:
    cmp.b #$E0
    bcs .L2
    brl .L25
.L2:
    brl .L39
.L3:
    cmp.b #$B8
    bcc .L4
    brl .L15
.L4:
    cmp.b #$B4
    bcs .L8
    cmp.b #$B2
    bcs .L7
    cmp.b #$B0
    bne .L5
    bit.b boss_flags
    bpl .L6
    cpx.w #$0600
    bcc .L6
    sta.w palette_cycle_flags,x
    sta.w palette_cycle_last,x
    lda.b scratch_m
    sta.w palette_cycle_first,x
    sta.w palette_cycle_now,x
    rtl
.L5:
    lda.b scratch_m
    sta.w object_colours,x
    stz.w part_cycle_flags,x
    jsr.w EffectColoursLoad
    rtl
.L6:
    stz.w palette_cycle_flags,x
    jsr.w ObjectShowColourSet
    rtl
.L7:
    stz.w part_cycle_flags,x
    lda.b scratch_m
    jsr.w EffectColoursLoad
    rtl
.L8:
    beq .L9
    cmp.b #$B6
    bcs .L12
    lda.b scratch_m
    sta.w flicker_step
    lda.b screen_brightness
    sta.w ground_cosines+88
    lda.b #$04
    tsb.b screen_effects
    rtl
.L9:
    bit.b boss_flags
    bpl .L10
    cpx.w #$0600
    bcc .L10
    lda.b scratch_m
    sta.w palette_cycle_first,x
    lda.b #$B4
    bra .L11
.L10:
    lda.b scratch_m
    pha
    and.b #$0F
    sta.w palette_cycle_now,x
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w palette_cycle_first,x
    cmp.w palette_cycle_now,x
    bcs .L11
    lda.b #$A0
.L11:
    sta.w palette_cycle_flags,x
    rtl
.L12:
    bne .L13
    lda.b #$00
    beq .L14
.L13:
    lda.b #$0F
.L14:
    sta.b fade_goal
    lda.b scratch_m
    sta.b fade_count
    sta.b fade_pace
    lda.b #$01
    tsb.b screen_effects
    rtl
.L15:
    cmp.b #$B8
    bne .L16
    rtl
.L16:
    cmp.b #$BC
    bcs .L20
    cmp.b #$BA
    bcs .L17
    lda.b scratch_m
    asl a
    asl a
    asl a
    asl a
    sta.w object_colour_pace,x
    rtl
.L17:
    bne .L19
    lda.b scratch_m
    pha
    and.b #$0F
    dec a
    sta.w part_cycle_now,x
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w part_cycle_first,x
    cmp.w part_cycle_now,x
    bcs .L18
    lda.b #$A0
.L18:
    sta.w part_cycle_flags,x
.L19:
    rtl
.L20:
    bne .L21
    lda.b scratch_m
    sta.b screen_shake
    rtl
.L21:
    rtl
.L22:
    cmp.b #$C8
    bcs .L23
    pha
    and.b #$03
    inc a
    clc
    adc.b scratch_m
    sta.w part_cycle_last,x
    lda.b scratch_m
    sta.w part_cycle_first,x
    inc a
    sta.w part_cycle_now,x
    pla
    and.b #$04
    lsr a
    lsr a
    ora.b #$80
    sta.w part_cycle_flags,x
    stz.w object_colour_pace,x
    lda.b scratch_m
    jsr.w EffectColoursLoad
    rtl
.L23:
    bit.b boss_flags
    bpl .L24
    cpx.w #$0600
    bcc .L24
    sta.w palette_cycle_flags,x
    lda.b scratch_m
    sta.w palette_cycle_first,x
    rtl
.L24:
    pha
    and.b #$03
    inc a
    clc
    adc.b scratch_m
    sta.w palette_cycle_last,x
    lda.b scratch_m
    sta.w palette_cycle_first,x
    inc a
    sta.w palette_cycle_now,x
    pla
    and.b #$04
    lsr a
    lsr a
    ora.b #$80
    sta.w palette_cycle_flags,x
    jsr.w ObjectShowColourSet
    rtl
.L25:
    cmp.b #$D0
    bne .L30
    lda.w object_facing,x
    and.b #$80
    sta.b scratch_p
    lda.b scratch_m
    and.b #$0F
    cmp.b #$08
    bcc .L26
    eor.b #$87
    inc a
    and.b #$87
.L26:
    eor.b scratch_p
    cmp.b #$80
    bne .L27
    lda.b #$00
.L27:
    sta.w object_speed_x,x
    lda.b scratch_m
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$08
    bcc .L28
    eor.b #$87
    inc a
    and.b #$87
.L28:
    cmp.b #$80
    bne .L29
    lda.b #$00
.L29:
    sta.w object_speed_y,x
    rtl
.L30:
    cmp.b #$D4
    bcs .L36
    cmp.b #$D3
    beq .L35
    xba
    xba
    bit.b scratch_m
    bpl .L32
    xba
    lda.b scratch_m
    eor.b #$FF
    inc a
    ora.b #$80
    cmp.b #$80
    bne .L31
    lda.b #$00
.L31:
    sta.b scratch_m
    xba
.L32:
    cmp.b #$D1
    bne .L33
    lda.b scratch_m
    sta.w object_speed_y,x
    rtl
.L33:
    lda.w object_facing,x
    and.b #$80
    eor.b scratch_m
    cmp.b #$80
    bne .L34
    lda.b #$00
.L34:
    sta.w object_speed_x,x
    rtl
.L35:
    lda.b scratch_m
    sta.w object_rise,x
    rtl
.L36:
    bne .L38
    ldy.w object_target,x
    lda.w object_effect,y
    beq .L37
    cmp.b #$40
    bne .L38
.L37:
    rep #$20
    lda.w object_x,x
    sta.w object_x,y
    lda.w object_y,x
    sta.w object_y,y
    lda.w #$0000
    sta.w object_speed_x,y
    sep #$20
    lda.b scratch_m
    sta.w object_animation,y
    lda.b #$40
    sta.w object_deed,y
    lda.b #$80
    sta.w object_order_done,y
    lda.b #$FF
    sta.w object_animated,y
    rtl
.L38:
    rtl
.L39:
    rtl

; @routine C1:D8F3 ObjectRestoreColours
; WHAT IT DOES: Puts back all 15 colours of an object as they were loaded and stops their movement.
; HOW: The plain colours are kept at $DF00 at the same offset, $0F8 of the record, as those shown.
; WAITS: no.
; Entry: x the record. Exit: a the last colour, y the offset past it.
    %at($C1D8F3, $C1D8F3)
ObjectRestoreColours:
    rep #$20
    lda.w #$000F
    sta.b scratch_k
    stz.w palette_cycle_flags,x
    ldy.w object_colours_at,x
.L1:
    lda.w sprite_palettes_plain,y
    sta.w sprite_palettes,y
    iny
    iny
    dec.b scratch_k
    bne .L1
    rts

; @routine C1:D90D ObjectShowColourSet
; WHAT IT DOES: Gives an object all 15 colours of another set.
; HOW: The sets have 30 bytes each from C8:1000 on. The plain colours kept at $DF00 stay as they are.
; WAITS: no.
; Entry: x the record, $0C the number of the set. Exit: a the last colour, y the offset past it, c and v
; clear, as no set's address runs over.
    %at($C1D90D, $C1D90D)
ObjectShowColourSet:
    lda.b scratch_m
    sta.l WRMPYA
    lda.b #$1E
    sta.l WRMPYB
    lda.b #$0F
    sta.b scratch_k
    stz.b scratch_k+1
    ldy.w object_colours_at,x
    lda.b #$C8
    sta.b scratch_p
    rep #$20
    lda.w #$1000
    clc
    adc.l RDMPYL
    sta.b scratch_n
.L1:
    lda.b [scratch_n]
    sta.w sprite_palettes,y
    inc.b scratch_n
    inc.b scratch_n
    iny
    iny
    dec.b scratch_k
    bne .L1
    rts
