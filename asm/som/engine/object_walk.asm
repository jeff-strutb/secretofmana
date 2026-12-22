; Walking: the objects that are no heroes, and what the ground and a push do to anyone's speed.

; @routine C0:D1FE ObjectWalkOthers
; WHAT IT DOES: Moves all objects that are no heroes by their speeds.
; HOW: Nothing while a boss is in play (bit 7 of $5C). Their records of 512 bytes
; begin at $E600; there are three on a map with fights (bit 7 of $ED), else nine.
; WAITS: no.
; Entry: a is not used. Exit: nothing.
    %at($C0D1FE, $C0D1FE)
ObjectWalkOthers:
    rep #$10
    sep #$20
    bit.b boss_flags
    bpl .L1
    rts
.L1:
    ldx.w #$0600
.L2:
    phx
    jsr.w ObjectWalkOther
    rep #$30
    plx
    txa
    clc
    adc.w #$0200
    tax
    sep #$20
    bit.b map_has_fights
    bmi .L3
    cpx.w #$1800
    bcc .L2
    rts
.L3:
    cpx.w #$0C00
    bcc .L2
    rts

; @routine C0:D229 ObjectWalkOther
; WHAT IT DOES: Moves an object that is no hero by its speed.
; HOW: Nothing for one that is absent or out of play. With a pace at $36 it moves
; only when the count at $37 runs out. The speed upward at $08 changes its height
; unless bit 7 of $60 is set. Speeds, place, plane and the camera of its layer
; are laid out from $12 to $1F, with how far it reaches, from the size of its
; shadow, in $1A. The step is tried against the map, except for an enemy without
; bit 7 at $74, which just goes. The tile's low three bits, unless bit 2 of
; its first byte is set, give the object's priority in the picture.
; WAITS: no.
; Entry: x the record's offset. Exit: nothing.
    %at($C0D229, $C0D229)
ObjectWalkOther:
    sep #$20
    stx.b work_a
    lda.w object_state,x
    bne .L2
.L1:
    rts
.L2:
    bmi .L1
    lda.w object_pace,x
    beq .L4
    dec.w object_pace_count,x
    bmi .L3
    rts
.L3:
    sta.w object_pace_count,x
.L4:
    lda.w object_effect,x
    bmi .L5
    lda.w object_rise,x
    beq .L5
    jsr.w ObjectRise
.L5:
    lda.w object_speed_x,x
    sta.b work_o
    lda.w object_speed_y,x
    sta.b work_p
    ldy.b map_scroll_x
    sty.b work_g
    ldy.b map_scroll_y
    sty.b work_i
    lda.w object_shadow_size,x
    and.b #$03
    inc a
    asl a
    asl a
    clc
    adc.b #$06
    sta.b work_k
    lda.w object_plane,x
    sta.b work_l
    bpl .L6
    ldy.b map_second_scroll_x
    sty.b work_g
    ldy.b map_second_scroll_y
    sty.b work_i
.L6:
    rep #$20
    lda.w object_x,x
    sta.b work_c
    lda.w object_y,x
    sta.b object_now
    jsr.w ObjectWalkOnGround
    sep #$20
    lda.b work_p
    ora.b work_o
    bne .L7
    rts
.L7:
    ldx.b work_a
    sep #$20
    bit.b map_has_fights
    bpl .L8
    lda.w object_height,x
    asl a
    bcc .L9
.L8:
    jsr.w ObjectWalkTryGround
    bcs .L10
    sep #$20
    rep #$10
    ldx.b work_a
    lda.b scratch_a
    and.b #$04
    bne .L9
    lda.b scratch_b
    and.b #$07
    beq .L9
    sta.w object_priority,x
.L9:
    jsr.w ObjectWalkTakeStep
.L10:
    rts

; @routine C0:D2C2 ObjectRise
; WHAT IT DOES: Changes an object's height by its speed upward.
; HOW: The height stays from 0 to $7F; at either end the speed becomes 0.
; WAITS: no.
; Entry: a the speed, x the record's offset, n set when it goes down. Exit: nothing.
    %at($C0D2C2, $C0D2C2)
ObjectRise:
    bmi .L1
    clc
    adc.w object_lift,x
    bpl .L2
    stz.w object_rise,x
    lda.b #$7F
    bra .L2
.L1:
    clc
    adc.w object_lift,x
    bpl .L2
    stz.w object_rise,x
    lda.b #$00
.L2:
    sta.w object_lift,x
    rts

; @routine C0:D2E0 ObjectWalkOnGround
; WHAT IT DOES: Changes a step by what the object has run into and by the ground it
; stands on, and sets a hero's animation.
; HOW: Another object may have stopped or pushed it ($29 of the record). One whose
; recharging or charging at $1A and $1B goes on creeps at speed 1. Then
; the high digit of the tile's byte at $48 says what the ground does. 2, stairs:
; for four frames of eight an object stands, a led hero with a sound, and in the
; others, where the stairs go across, it goes up or down by every second step
; across. 3, the ground carries it along: bits 0 and 1 the direction (up, down,
; left, right), bits 2 and 3 the speed less 1; the animation is chosen before
; that. 4, a sound with the low digit in its number. $D, for an object with bit 7
; at $71 while no event runs: it stops there and the event whose number is
; in the tile begins, with the hero who pushed it as the led one. During an event
; the led hero and the event's own object are left alone.
; WAITS: no.
; Entry: the step laid out from $10 to $1F. Exit: the step in $1E and $1F.
    %at($C0D2E0, $C0D2E0)
ObjectWalkOnGround:
    sep #$20
    rep #$10
    ldx.b work_a
    lda.w object_met_flags,x
    beq .L5
    bit.b #$01
    beq .L1
    and.b #$8A
    stz.b work_o
.L1:
    bit.b #$02
    beq .L2
    and.b #$85
    stz.b work_p
.L2:
    bit.b #$04
    beq .L3
    xba
    lda.w object_pushed_x,x
    sta.b work_o
    xba
.L3:
    bit.b #$08
    beq .L4
    xba
    lda.w object_pushed_y,x
    sta.b work_p
    xba
.L4:
    and.b #$80
    sta.w object_met_flags,x
.L5:
    sep #$20
    lda.w object_effect,x
    bne .L12
    lda.w object_deed,x
    bne .L12
    lda.b hold_marks
    bmi .L12
    lda.b event_state
    beq .L7
    cpx.w #$0600
    bcc .L6
    cpx.b event_object
    beq .L12
    bne .L10
.L6:
    cpx.b led_hero
    beq .L12
.L7:
    lda.w hero_charge_level,x
    bne .L8
    lda.w hero_charge_step,x
    cmp.b #$02
    bcc .L10
.L8:
    lda.b work_o
    beq .L9
    asl a
    lda.b #$02
    ror a
    sta.b work_o
.L9:
    lda.b work_p
    beq .L10
    asl a
    lda.b #$02
    ror a
    sta.b work_p
.L10:
    lda.w object_ground,x
    sta.b scratch_a
    and.b #$F0
    beq .L12
    cmp.b #$D0
    bne .L11
    bit.w object_body_traits,x
    bpl .L12
    lda.b event_state
    bne .L12
    brl .L32
.L11:
    cmp.b #$20
    beq .L13
    cmp.b #$30
    beq .L20
    cmp.b #$40
    bne .L12
    lda.b scratch_a
    and.b #$0F
    ora.b #$70
    cmp.b object_sound
    beq .L12
    ora.b #$80
    jsl low(ObjectAskSoundFar)
.L12:
    brl ObjectWalkAnimation
.L13:
    lda.b frame_counter
    and.b #$04
    beq .L16
    lda.b #$02
    and.b scratch_a
    beq .L15
    lda.b frame_counter
    lsr a
    bcs .L15
    lsr.b scratch_a
    lda.b work_o
    beq .L15
    bcs .L14
    eor.b #$80
.L14:
    sta.b work_p
.L15:
    brl ObjectWalkAnimation
.L16:
    lda.b scratch_a
    and.b #$02
    beq .L19
    lda.b work_o
    beq .L18
.L17:
    stz.b work_o
    stz.b work_p
    bit.b object_sound
    bmi .L18
    lda.w object_player,x
    beq .L18
    lda.b frame_counter
    and.b #$07
    bne .L18
    lda.b #$EF
    jsr.w ObjectAskSoundAtPlace
.L18:
    brl ObjectWalkAnimation
.L19:
    lda.b work_p
    bne .L17
    brl ObjectWalkAnimation
.L20:
    lda.b scratch_a
    pha
    jsr.w ObjectWalkAnimation
    sep #$20
    pla
    and.b #$0F
    pha
    lsr a
    lsr a
    inc a
    sta.b scratch_a
    pla
    and.b #$03
    beq .L29
    dec a
    beq .L26
    dec a
    beq .L23
    lda.b work_o
    bpl .L21
    eor.b #$7F
    inc a
.L21:
    clc
    adc.b scratch_a
    bpl .L22
    eor.b #$7F
    inc a
    ora.b #$80
.L22:
    sta.b work_o
    rts
.L23:
    lda.b work_o
    bpl .L24
    eor.b #$7F
    inc a
.L24:
    sec
    sbc.b scratch_a
    bpl .L25
    eor.b #$7F
    inc a
    ora.b #$80
.L25:
    sta.b work_o
    rts
.L26:
    lda.b work_p
    bpl .L27
    eor.b #$7F
    inc a
.L27:
    clc
    adc.b scratch_a
    bpl .L28
    eor.b #$7F
    inc a
    ora.b #$80
.L28:
    sta.b work_p
    rts
.L29:
    lda.b work_p
    bpl .L30
    eor.b #$7F
    inc a
.L30:
    sec
    sbc.b scratch_a
    bpl .L31
    eor.b #$7F
    inc a
    ora.b #$80
.L31:
    sta.b work_p
    rts
.L32:
    lda.w object_deed,x
    ora.w object_lift,x
    bne .L33
    rep #$20
    lda.w object_pusher,x
    sta.b led_hero
    stx.b event_object
    stz.b work_o
    stz.w object_speed_x,x
    lda.w object_ground,x
    stz.w object_ground,x
    pha
    and.w #$000F
    sta.b scratch_a
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$0FF0
    ora.b scratch_a
    jsl low(EventStartFar)
.L33:
    rts

; @routine C0:D47A ObjectForgetMeeting
; WHAT IT DOES: Forgets that the object has met another.
; HOW: Clears $29 of the record.
; WAITS: no.
; Entry: x the record's offset. Exit: nothing.
    %at($C0D47A, $C0D47A)
ObjectForgetMeeting:
    sep #$20
    lda.b #$00
    sta.w object_met_flags,x
    rts

; @routine C0:D482 ObjectWalkAnimation
; WHAT IT DOES: Turns a hero to where he goes and chooses his animation, and slows
; down one with certain ailments.
; HOW: An object that is no hero, and a hero who is busy, walks by a script or has
; one of the ailments $4160, only has his meeting forgotten. An animation at $2F
; goes before all others. With ailment bit 15 the speed is held to 2, with
; bit 2 or 10 to 1, not while $FF is set; the first then has animation 0 or 1, bit
; 10 always 4, and bit 2 has 4 while he moves. Without ailments a hero
; who has met something keeps on pushing (8); else he stands (0, and 3 with the
; weapon ready where there are fights), walks (1), runs from speed 3 on (2), or
; moves while his weapon recharges or is charged (4). Bits 4 and 5 at $1D keep him
; from turning once.
; WAITS: no.
; Entry: the step laid out from $10 to $1F. Exit: the speeds in $1E and $1F.
    %at($C0D482, $C0D482)
ObjectWalkAnimation:
    sep #$20
    rep #$10
    ldx.b work_a
    cpx.w #$0600
    bcs ObjectForgetMeeting
    lda.w object_deed,x
    ora.w object_effect,x
    bne ObjectForgetMeeting
    lda.w object_set_animation,x
    bne .L8
    lda.w object_walking,x
    bne ObjectForgetMeeting
    rep #$20
    lda.w actor_condition_now,x
    bit.w #$4160
    bne ObjectForgetMeeting
    bit.w #$8404
    sep #$20
    beq .L1
    brl .L15
.L1:
    lda.w hero_buttons,x
    bit.b #$30
    beq .L2
    and.b #$80
    sta.w hero_buttons,x
    bra .L7
.L2:
    lda.w object_speed_x,x
    beq .L4
    bmi .L3
    lda.b #$02
    bra .L6
.L3:
    lda.b #$82
    bra .L6
.L4:
    lda.w object_speed_y,x
    beq .L7
    bmi .L5
    lda.b #$01
    bra .L6
.L5:
    lda.b #$00
.L6:
    sta.w object_facing,x
.L7:
    lda.b work_o
    bne .L10
    lda.b work_p
    bne .L10
    lda.w object_met_flags,x
    bmi .L14
    bit.b map_has_fights
    bpl .L9
    lda.w object_recharge,x
    bne .L9
    lda.b #$03
.L8:
    bra .L13
.L9:
    lda.b #$00
    bra .L13
.L10:
    xba
    lda.w object_met_flags,x
    bpl .L11
    stz.w object_met_flags,x
    lda.b #$08
    bne .L13
.L11:
    bit.b map_has_fights
    bpl .L12
    lda.w hero_charge_step,x
    ora.w hero_charge_level,x
    beq .L12
    lda.b #$04
    bra .L13
.L12:
    xba
    and.b #$7F
    cmp.b #$03
    lda.b #$01
    bcc .L13
    lda.b #$02
.L13:
    sta.w object_animation,x
    rts
.L14:
    stz.w object_met_flags,x
    lda.b #$08
    bne .L13
.L15:
    lda.b leave_state
    bne .L19
    lda.w actor_condition_now+1,x
    bpl .L17
    lda.b work_o
    asl a
    cmp.b #$06
    bcc .L16
    lda.b #$04
    asl.b work_o
    ror a
    sta.b work_o
.L16:
    lda.b work_p
    asl a
    cmp.b #$06
    bcc .L17
    lda.b #$04
    asl.b work_p
    ror a
    sta.b work_p
.L17:
    lda.w actor_condition_now,x
    ora.w actor_condition_now+1,x
    bit.b #$04
    beq .L19
    lda.b work_o
    asl a
    cmp.b #$04
    bcc .L18
    lda.b #$02
    asl.b work_o
    ror a
    sta.b work_o
.L18:
    lda.b work_p
    asl a
    cmp.b #$04
    bcc .L19
    lda.b #$02
    asl.b work_p
    ror a
    sta.b work_p
.L19:
    lda.w object_speed_x,x
    beq .L21
    bmi .L20
    lda.b #$02
    bra .L23
.L20:
    lda.b #$82
    bra .L23
.L21:
    lda.w object_speed_y,x
    beq .L24
    bmi .L22
    lda.b #$01
    bra .L23
.L22:
    lda.b #$00
.L23:
    sta.w object_facing,x
.L24:
    lda.w actor_condition_now+1,x
    bpl .L25
    lda.b work_o
    ora.b work_p
    cmp.b #$01
    lda.b #$00
    rol a
    brl .L13
.L25:
    bit.b #$04
    beq .L26
    lda.b #$04
    brl .L13
.L26:
    lda.b work_o
    ora.b work_p
    beq .L27
    lda.b #$04
.L27:
    brl .L13
