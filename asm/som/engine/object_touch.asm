; The heroes and what they meet: distances, talking, standing in the way, pushing, and blows.

; @routine C1:CD4E ObjectMeetAll
; WHAT IT DOES: Compares the three heroes with all other objects, once a
; frame, and starts the event of one that was touched or spoken to.
; HOW: Nothing is done while the map changes ($FF) or the game stands still
; ($F1). With bit 7 of $5C another bank does the work. Else each hero is
; compared; an event found lies at $0E, with its hero at $1C and its object at
; $1E. The hero becomes the led one, and the object is turned to face him and
; stopped, unless the event belongs to the ground (bit 15).
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CD4E, $C1CD4E)
ObjectMeetAll:
    rep #$20
    lda.b map_wrap_width
    lsr a
    sta.b work_i
    lda.b map_wrap_height
    lsr a
    sta.b work_k
    stz.b scratch_o
    rep #$10
    sep #$20
    bit.b leave_state
    bmi .L1
    bvs .L1
    bit.b hold_marks
    bmi .L1
    bit.b boss_flags
    bpl .L2
    jsl ActorDoorBarHeroes
.L1:
    rtl
.L2:
    lda.w event_flags+1
    lsr a
    bcs .L1
    lda.b #$11
    sta.b strike_bit_or_brightness
    ldx.w #$0000
    jsr.w ObjectMeetHero
    ldx.w #$0200
    jsr.w ObjectMeetHero
    ldx.w #$0400
    jsr.w ObjectMeetHero
    sep #$20
    lda.b event_state
    bne .L6
    ldy.b scratch_o
    beq .L6
    cpy.w #$8000
    ldx.b work_m
    ldy.b work_o
    stx.b led_hero
    sty.b event_object
    bcs .L5
    lda.w object_facing,x
    cmp.b #$02
    bcc .L3
    eor.b #$80
    bra .L4
.L3:
    eor.b #$01
.L4:
    sta.w object_facing,y
    rep #$20
    lda.w #$0000
    sta.w object_speed_x,y
    sta.w object_rise,y
.L5:
    rep #$20
    lda.b scratch_o
    and.w #$0FFF
    jsl low(EventStartFar)
.L6:
    rtl

; @routine C1:CDCD ObjectMeetHero
; WHAT IT DOES: Compares one hero with the objects he can meet.
; HOW: Where there is no fighting (bit 7 of $ED clear), only a hero led by a
; player is compared, with all nine records behind the heroes'. Where there is,
; his weapon is first tried on the ground, then the three enemies are gone
; through. $50 and $51 hold the bit of the enemy and of the hero, one in each
; half: the marks of who has already struck whom.
; WAITS: no.
; Entry: the hero's record. Exit: nothing.
    %at($C1CDCD, $C1CDCD)
ObjectMeetHero:
    sep #$20
    lda.w object_state,x
    bne .L2
.L1:
    rts
.L2:
    bmi .L1
    lda.w object_look_flags,x
    ora.w actor_condition_now+1,x
    bmi .L1
    bit.b map_has_fights
    bmi .L6
    lda.w object_player,x
    bne .L3
    rts
.L3:
    ldy.w #$0600
.L4:
    sep #$20
    lda.w object_state,y
    beq .L5
    bmi .L5
    lda.w object_plane,x
    eor.w object_plane,y
    bmi .L5
    and.b #$03
    cmp.b #$03
    beq .L5
    jsr.w ObjectMeetPeaceful
.L5:
    rep #$20
    tya
    clc
    adc.w #$0200
    tay
    cmp.w #$1800
    bcc .L4
    rts
.L6:
    lda.b changed_field_layer
    bne .L7
    lda.w object_weapon_size,x
    beq .L7
    jsr.w MapStrikeField
.L7:
    sep #$20
    lda.b #$11
    sta.b enemy_strike_bit
    ldy.w #$0600
.L8:
    sep #$20
    lda.w object_state,y
    beq .L9
    bmi .L9
    lda.w object_plane,x
    eor.w object_plane,y
    bmi .L9
    and.b #$03
    cmp.b #$03
    beq .L9
    jsr.w ObjectMeetEnemy
.L9:
    sep #$20
    asl.b enemy_strike_bit
    rep #$20
    tya
    clc
    adc.w #$0200
    tay
    cmp.w #$0C00
    bcc .L8
    sep #$20
    asl.b strike_bit_or_brightness
    rts

; @routine C1:CE59 ObjectMeetPeaceful
; WHAT IT DOES: Compares a hero with an object where there is no fighting.
; HOW: Ten dots as the width of both bodies, then ObjectMeet.
; WAITS: no.
; Entry: the hero's record and the object's. Exit: nothing.
    %at($C1CE59, $C1CE59)
ObjectMeetPeaceful:
    rep #$20
    lda.w #$000A
    sta.b scratch_e
    bra ObjectMeet

; @routine C1:CE62 ObjectMeetEnemy
; WHAT IT DOES: Compares a hero with an enemy.
; HOW: The width of both bodies is ten dots and four more for each step of the
; enemy's size, then ObjectMeet.
; WAITS: no.
; Entry: the hero's record and the enemy's. Exit: nothing.
    %at($C1CE62, $C1CE62)
ObjectMeetEnemy:
    sep #$20
    lda.w object_shadow_size,y
    and.b #$03
    asl a
    asl a
    clc
    adc.b #$0A
    sta.b scratch_e
    stz.b scratch_f

; @routine C1:CE72 ObjectMeet
; WHAT IT DOES: Compares a hero with another object: how far apart they are,
; whether one strikes the other, whether an event starts, and whether they
; stop or push each other.
; HOW: The gaps across and down, 128 at most and the short way round the map,
; go to $08 and $09, the sides to bit 7 of $06 and $07 (set: the hero is on the
; left or above). They are kept in the object's record for each hero, for its
; own decisions. Then, where there is fighting, the blows are compared. From 24
; dots on nothing more happens. An event comes from being near, from a touch,
; or from a touch face to face, and only once until the hero has gone away; the
; marks for that are in bits 0 to 5 of the record's byte $4E. Two that touch are
; stopped where they walk into each other, and an object that can be pushed is
; set moving. Original bug: when an event is already wanted in the same
; frame, the code that stops both runs with a wide accumulator. It then either
; changes nothing, as the C does there, or, for some who walk into each other,
; runs into bytes that are not instructions and is lost.
; WAITS: no.
; Entry: the hero's record and the object's; $04 the width of both bodies, $18
; and $1A half the map's size. Exit: nothing.
    %at($C1CE72, $C1CE72)
ObjectMeet:
    rep #$20
    stz.b scratch_g
    lda.w object_x,x
    sec
    sbc.w object_x,y
    bpl .L1
    eor.w #$FFFF
    inc a
    inc.b scratch_g
.L1:
    cmp.b work_i
    bcc .L2
    eor.w #$FFFF
    sec
    adc.b map_wrap_width
    inc.b scratch_g
.L2:
    sta.b scratch_k
    cmp.b scratch_e
    bcs .L3
    lda.w #$0000
    bra .L4
.L3:
    sbc.b scratch_e
    cmp.w #$0080
    bcc .L4
    lda.w #$0080
.L4:
    sta.b scratch_i
    lda.w object_y,x
    sec
    sbc.w object_y,y
    bpl .L5
    eor.w #$FFFF
    inc a
    inc.b scratch_h
.L5:
    cmp.b work_k
    bcc .L6
    eor.w #$FFFF
    sec
    adc.b map_wrap_height
    inc.b scratch_h
.L6:
    sta.b scratch_k+1
    cmp.w #$0008
    bcs .L7
    lda.w #$0000
    bra .L8
.L7:
    sbc.w #$0008
    cmp.w #$0080
    bcc .L8
    lda.w #$0080
.L8:
    sep #$20
    sta.b scratch_i+1
    lsr.b scratch_h
    ror.b scratch_h
    lda.b scratch_g
    lsr a
    ror a
    sta.b scratch_g
    lsr a
    ora.b scratch_h
    and.b #$C0
    cpx.w #$0000
    bne .L9
    sta.w object_sides_first,y
    rep #$20
    lda.b scratch_i
    sta.w object_gaps_first,y
    bra .L11
.L9:
    cpx.w #$0200
    bne .L10
    sta.w object_sides_second,y
    rep #$20
    lda.b scratch_i
    sta.w object_gaps_second,y
    bra .L11
.L10:
    sta.w object_sides_third,y
    rep #$20
    lda.b scratch_i
    sta.w object_gaps_third,y
.L11:
    sep #$20
    lda.b scratch_i
    ora.b scratch_i+1
    bpl .L14
.L12:
    phx
    pla
    pla
    bne .L13
    lda.b #$01
.L13:
    sta.b scratch_a
    asl a
    asl a
    asl a
    ora.b scratch_a
    eor.b #$FF
    and.w object_near_marks,y
    sta.w object_near_marks,y
    rts
.L14:
    bit.b map_has_fights
    bpl .L15
    jsr.w ObjectStrike
.L15:
    sep #$20
    lda.b scratch_i
    cmp.b #$18
    bcs .L12
    lda.b scratch_i+1
    cmp.b #$18
    bcs .L12
    lda.w object_event+1,y
    sta.b scratch_c
    and.b #$70
    cmp.b #$10
    bne .L16
    lda.w object_player,x
    beq .L16
    clc
    jsr.w ObjectMarkTouch
    bne .L16
    bra .L25
.L16:
    lda.b scratch_i
    cmp.b #$08
    bcs .L17
    lda.b scratch_i+1
    cmp.b #$08
    bcc .L19
.L17:
    phx
    pla
    pla
    bne .L18
    lda.b #$01
.L18:
    asl a
    asl a
    asl a
    eor.b #$FF
    and.w object_near_marks,y
    sta.w object_near_marks,y
    rts
.L19:
    lda.w object_facing,x
    cmp.b #$02
    bcs .L20
    lda.b scratch_i
    bne .L26
    lda.b scratch_i+1
    bra .L21
.L20:
    lda.b scratch_i+1
    bne .L26
    lda.b scratch_i
.L21:
    cmp.b #$03
    bcs .L26
    lda.b scratch_c
    and.b #$70
    cmp.b #$20
    beq .L24
    cmp.b #$30
    bne .L27
    lda.w object_facing,x
    cmp.b #$02
    bcc .L22
    eor.b #$80
    bra .L23
.L22:
    eor.b #$01
.L23:
    cmp.w object_facing,y
    bne .L30
    lda.w object_player,x
    beq .L27
    jsr.w ObjectMarkTouchFacing
    bne .L27
    beq .L25
.L24:
    lda.w object_player,x
    beq .L27
    sec
    jsr.w ObjectMarkTouch
    bne .L27
.L25:
    rep #$20
    lda.b scratch_o
    bne .L30
    lda.w object_event,y
    and.w #$0FFF
    sta.b scratch_o
    sty.b work_o
    stx.b work_m
.L26:
    rts
.L27:
    sep #$20
    lda.w object_height,y
    bpl .L26
    lda.w object_lift,x
    cmp.b #$18
    bcs .L26
    lda.w object_lift,y
    cmp.b #$18
    bcs .L26
    bit.b scratch_c
    bpl .L29
    cpy.b event_object
    beq .L28
    lda.w object_effect,y
    bpl .L29
.L28:
    lda.b #$80
    trb.b scratch_c
.L29:
    lda.b scratch_i
    ora.b scratch_i+1
    beq .L30
    lda.b scratch_c
    bpl .L26
    bmi .L35
.L30:
    lda.w object_speed_x,x
    beq .L31
    eor.b scratch_g
    bpl .L31
    lda.b scratch_c
    and.b #$80
    ora.b #$01
    ora.w object_met_flags,x
    sta.w object_met_flags,x
    bit.b scratch_c
    bpl .L31
    lda.w object_speed_x,x
    and.b #$80
    ora.b #$01
    sta.w object_pushed_x,y
    lda.b #$04
    ora.w object_met_flags,y
    sta.w object_met_flags,y
.L31:
    lda.w object_speed_y,x
    beq .L32
    eor.b scratch_h
    bpl .L32
    lda.b scratch_c
    and.b #$80
    ora.b #$02
    ora.w object_met_flags,x
    sta.w object_met_flags,x
    bit.b scratch_c
    bpl .L32
    lda.w object_speed_y,x
    and.b #$80
    ora.b #$01
    sta.w object_pushed_y,y
    lda.b #$08
    ora.w object_met_flags,y
    sta.w object_met_flags,y
.L32:
    lda.w object_speed_x,y
    beq .L33
    eor.b scratch_g
    bmi .L33
    lda.b #$01
    ora.w object_met_flags,y
    sta.w object_met_flags,y
.L33:
    lda.w object_speed_y,y
    beq .L34
    eor.b scratch_h
    bmi .L34
    lda.b #$02
    ora.w object_met_flags,y
    sta.w object_met_flags,y
.L34:
    rts
.L35:
    lda.w object_speed_x,x
    beq .L36
    eor.b scratch_g
    bpl .L36
    eor.b scratch_g
    and.b #$80
    ora.b #$01
    sta.w object_pushed_x,y
    sta.w object_pushed_x,x
    lda.b #$84
    ora.w object_met_flags,x
    sta.w object_met_flags,x
    lda.b #$04
    ora.w object_met_flags,y
    sta.w object_met_flags,y
    bra .L37
.L36:
    lda.w object_speed_x,y
    beq .L37
    eor.b scratch_g
    bmi .L37
    lda.b #$01
    ora.w object_met_flags,y
    sta.w object_met_flags,y
.L37:
    lda.w object_speed_y,x
    beq .L38
    eor.b scratch_h
    bpl .L38
    eor.b scratch_h
    and.b #$80
    ora.b #$01
    sta.w object_pushed_y,y
    sta.w object_pushed_y,x
    lda.b #$88
    ora.w object_met_flags,x
    sta.w object_met_flags,x
    lda.b #$08
    ora.w object_met_flags,y
    sta.w object_met_flags,y
    bra .L39
.L38:
    lda.w object_speed_y,y
    beq .L39
    eor.b scratch_h
    bmi .L39
    lda.b #$02
    ora.w object_met_flags,y
    sta.w object_met_flags,y
.L39:
    rep #$20
    txa
    sta.w object_pusher,y
    rts

; @routine C1:D107 ObjectMarkTouchFacing
; WHAT IT DOES: Marks that a hero touches an object, if he looks at it.
; HOW: His facing (0 up, 1 down, 2 right, else left) has to agree with the side
; he stands on; then ObjectMarkTouch.
; WAITS: no.
; Entry: the hero's record and the object's; the sides in $06 and $07. Exit:
; true when he looks at it and the mark is new.
    %at($C1D107, $C1D107)
ObjectMarkTouchFacing:
    lda.w object_facing,x
    bne .L1
    bit.b scratch_h
    bmi .L4
    bpl .L5
.L1:
    cmp.b #$02
    bcs .L2
    bit.b scratch_h
    bpl .L4
    bmi .L5
.L2:
    bne .L3
    bit.b scratch_g
    bpl .L4
    bmi .L5
.L3:
    bit.b scratch_g
    bpl .L5
.L4:
    lda.b #$01
    rts
.L5:
    sec

; @routine C1:D12C ObjectMarkTouch
; WHAT IT DOES: Marks in an object's record that a hero is near it or touches
; it, and tells whether that is new.
; HOW: Bits 0 to 2 for near and 3 to 5 for touching, one for each hero. A mark
; that stands keeps the object's event from starting again.
; WAITS: no.
; Entry: the hero's record and the object's, true for touching. Exit: true when
; the mark was not there.
    %at($C1D12C, $C1D12C)
ObjectMarkTouch:
    phx
    pla
    pla
    bne .L1
    lda.b #$01
.L1:
    bcc .L2
    asl a
    asl a
    asl a
.L2:
    sta.b scratch_a
    and.w object_near_marks,y
    bne .L3
    lda.b scratch_a
    ora.w object_near_marks,y
    sta.w object_near_marks,y
    lda.b #$00
.L3:
    rts

; @routine C1:D14A ObjectStrike
; WHAT IT DOES: Finds out whether a hero's weapon hits an enemy or the enemy's hits him.
; HOW: A weapon is there when its box has a size. The hero's is compared with
; the enemy's weapon (sound $80), the enemy's first box (a hit) and its second
; box (sound $81); then the sides are changed about and the enemy's weapon is
; compared with the hero's two boxes. Each blow counts once: byte $5A of the
; striker's record marks whom he has hit in the low half and whose weapon or
; second box he has met in the high half, with the bits of $50 and $51. Who was
; hit gets a bit for the striker in byte $59.
; WAITS: no.
; Entry: the hero's record and the enemy's; the sides in $06 and $07. Exit: nothing.
    %at($C1D14A, $C1D14A)
ObjectStrike:
    rep #$20
    lda.w object_weapon_size,x
    bne .L1
    brl .L5
.L1:
    sta.b work_g
    lda.w object_held_box,x
    sta.b object_now
    sep #$20
    lda.b enemy_strike_bit
    and.b #$F0
    and.w object_strike_marks,x
    bne .L2
    rep #$20
    lda.w object_weapon_size,y
    beq .L2
    sta.b work_c
    lda.w object_held_box,y
    sta.b work_a
    jsr.w ObjectBoxesApart
    bcs .L2
    sep #$20
    lda.b #$80
    jsr.w ObjectAskSound
    lda.b enemy_strike_bit
    and.b #$F0
    ora.w object_strike_marks,x
    sta.w object_strike_marks,x
.L2:
    sep #$20
    lda.b enemy_strike_bit
    and.b #$0F
    and.w object_strike_marks,x
    bne .L4
    rep #$20
    lda.w object_box_1+2,y
    beq .L4
    sta.b work_c
    lda.w object_box_1,y
    sta.b work_a
    jsr.w ObjectBoxesApart
    bcs .L4
    sep #$20
    lda.b #$01
    cpx.w #$0000
    beq .L3
    inc a
    cpx.w #$0200
    beq .L3
    lda.b #$04
.L3:
    ora.w object_hit_by,y
    sta.w object_hit_by,y
    lda.b enemy_strike_bit
    and.b #$0F
    ora.w object_strike_marks,x
    sta.w object_strike_marks,x
.L4:
    sep #$20
    lda.b enemy_strike_bit
    and.b #$F0
    and.w object_strike_marks,x
    bne .L5
    rep #$20
    lda.w object_box_2+2,y
    beq .L5
    sta.b work_c
    lda.w object_box_2,y
    sta.b work_a
    jsr.w ObjectBoxesApart
    bcs .L5
    sep #$20
    lda.b #$81
    jsr.w ObjectAskSound
    lda.b enemy_strike_bit
    and.b #$F0
    ora.w object_strike_marks,x
    sta.w object_strike_marks,x
.L5:
    rep #$20
    lda.b scratch_g
    eor.w #$8080
    sta.b scratch_g
    lda.w object_weapon_size,y
    beq .L8
    sta.b work_g
    lda.w object_held_box,y
    sta.b object_now
    sep #$20
    lda.b strike_bit_or_brightness
    and.b #$0F
    and.w object_strike_marks,y
    bne .L7
    rep #$20
    lda.w object_box_1+2,x
    beq .L7
    sta.b work_c
    lda.w object_box_1,x
    sta.b work_a
    jsr.w ObjectBoxesApart
    bcs .L7
    sep #$20
    lda.b #$01
    cpy.w #$0600
    beq .L6
    inc a
    cpy.w #$0800
    beq .L6
    lda.b #$04
.L6:
    ora.w object_hit_by,x
    sta.w object_hit_by,x
    lda.b strike_bit_or_brightness
    and.b #$0F
    ora.w object_strike_marks,y
    sta.w object_strike_marks,y
.L7:
    sep #$20
    lda.b strike_bit_or_brightness
    and.b #$F0
    and.w object_strike_marks,y
    bne .L8
    rep #$20
    lda.w object_box_2+2,x
    beq .L8
    sta.b work_c
    lda.w object_box_2,x
    sta.b work_a
    jsr.w ObjectBoxesApart
    bcs .L8
    sep #$20
    lda.b #$81
    jsr.w ObjectAskSound
    lda.b strike_bit_or_brightness
    and.b #$F0
    ora.w object_strike_marks,y
    sta.w object_strike_marks,y
.L8:
    rep #$20
    lda.b scratch_g
    eor.w #$8080
    sta.b scratch_g
    rts
