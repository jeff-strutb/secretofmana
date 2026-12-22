; The flights that go by themselves: to a goal on the world map, and the ones that end in a scene.

; @routine C0:8266 FlightBeginShow
; WHAT IT DOES: Begins a flight that goes by itself, if one was asked for.
; HOW: Bit 7 of $FE asks for it and is taken back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08266, $C08266)
FlightBeginShow:
    sep #$20
    lda.b flight_spin
    bpl .L1
    stz.b flight_spin
    jmp.w FlightShowSetUp
.L1:
    rts

; @routine C0:8C78 FlightShowStep
; WHAT IT DOES: One frame of a flight that goes by itself.
; HOW: The frames that are left are counted at $8E. There are three shows. In circles
; (bits 1 and 2 of $E3): the view turns by one step a frame round a place that
; comes nearer; at the end a tune is chosen, bits 6 and 7 of $E3 are set anew and
; kept at $7E:CF02, and the flight goes on by the pad. To a goal (bit 0): the height
; falls with the frames left and the course swings to both sides by half a sine; at
; the end the heroes land. With none of the bits the heroes fly without the
; creature: the view spins, the height goes up and down as a sine, they drift for
; the first half of the time only and land at the end. The last $40 frames of the
; latter two fade out.
; WAITS: no, but a landing does not come back.
; Entry: nothing. Exit: nothing.
    %at($C08C78, $C08C78)
FlightShowStep:
    sep #$20
    lda.b second_x_tile_or_flight_show
    bne .L1
    rts
.L1:
    lda.b flight_kind
    bit.b #$06
    beq .L8
    bit.b #$04
    beq .L2
    lda.b #$0C
    sta.b fade_goal
.L2:
    rep #$20
    lda.b flight_heading
    inc a
    and.w #$03FF
    sta.b flight_heading
    lda.b frame_counter
    lsr a
    bcs .L3
    sep #$10
    ldx.b #$00
    ldy.b #$02
    jsr.w FlightTurnHorizon
.L3:
    sep #$10
    lda.b second_y_tile_or_show_frames
    dec a
    sta.b second_y_tile_or_show_frames
    sep #$20
    bne .L7
    lda.b #$0D
    stz.w sound_order+2
    lda.b flight_kind
    stz.b flight_kind
    and.b #$02
    cmp.b #$02
    bcs .L4
    lda.b #$03
.L4:
    sta.w sound_order+1
    ror.b flight_kind
    bmi .L5
    lda.b #$0B
    sta.w sound_order+2
    lda.b #$40
    tsb.b flight_kind
.L5:
    stz.b second_x_tile_or_flight_show
    lda.b flight_kind
    asl a
    rol a
    rol a
    and.b #$03
    sta.l event_flags+2
    lda.b #$01
    sta.w sound_order
    lda.b #$0F
    sta.w sound_order+3
    stz.w NMITIMEN
    bit.b flight_kind
    bvc .L6
    jsl low(FlightLoadColoursFar)
.L6:
    jsl SoundOrderDoor
    sep #$20
    lda.b #$B1
    sta.w NMITIMEN
    rts
.L7:
    jmp.w FlightShowCircle
.L8:
    lsr a
    bcs .L9
    brl .L16
.L9:
    rep #$20
    lda.b second_y_tile_or_show_frames
    dec a
    sta.b second_y_tile_or_show_frames
    sep #$20
    bne .L10
    lda.b #$80
    sta.b flight_view
    jmp.w FlightLandByItself
.L10:
    lda.b second_y_tile_or_show_frames+1
    lsr a
    lda.b second_y_tile_or_show_frames
    bcs .L11
    cmp.b #$40
    bcs .L11
    lsr a
    lsr a
    sta.w INIDISP
.L11:
    lda.b second_y_tile_or_show_frames+1
    lsr a
    lda.b second_y_tile_or_show_frames
    ror a
    sta.w WRMPYA
    lda.b #$D0
    sta.w WRMPYB
    lda.b #$10
    clc
    nop
    nop
    adc.w RDMPYH
    sta.b flight_height
    rep #$30
    lda.b second_y_tile_or_show_frames
    stz.b scratch_a
    bit.w #$0100
    beq .L12
    dec.b scratch_a
.L12:
    bit.w #$0080
    beq .L13
    eor.w #$007F
.L13:
    and.w #$007F
    asl a
    asl a
    tax
    lda.w quarter_sine,x
    lsr a
    bit.b scratch_a
    bpl .L14
    eor.w #$FFFF
.L14:
    clc
    adc.b picture_part_to_or_heading
    and.w #$03FF
    sta.b flight_heading
    jsr.w FlightShowDrift
    sep #$30
    lda.b second_y_tile_or_show_frames+1
    lsr a
    ror a
    eor.b second_y_tile_or_show_frames
    eor.b #$80
    lsr a
    lsr a
    and.b #$20
    tax
    ldy.b #$02
    lda.b frame_counter
    bit.b #$01
    beq .L15
    rts
.L15:
    jmp.w FlightTurnHorizon
.L16:
    rep #$20
    sep #$10
    lda.b flight_heading
    sec
    sbc.w #$0004
    sta.b flight_heading
    lda.b second_y_tile_or_show_frames
    sec
    sbc.w #$0001
    sta.b second_y_tile_or_show_frames
    bcs .L18
    ldx.b #$00
    stx.b second_x_tile_or_flight_show
    jmp.w FlightLandByItself
.L17:
    rts
.L18:
    sta.b second_y_tile_or_show_frames
    cmp.w #$0100
    sep #$20
    bcc .L19
    eor.b #$FF
    bra .L20
.L19:
    cmp.b #$40
    bcs .L20
    pha
    lsr a
    lsr a
    sta.w INIDISP
    pla
.L20:
    rep #$30
    and.w #$00FF
    asl a
    tax
    lda.w quarter_sine,x
    cmp.w #$0100
    sep #$30
    bne .L21
    lda.b #$FF
.L21:
    sta.w WRMPYA
    lda.b #$F8
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYH
    ora.b #$01
    sta.b map_pictures_state_or_scale
    lda.b second_y_tile_or_show_frames+1
    beq .L17

; @routine C0:8DEE FlightShowDrift
; WHAT IT DOES: Moves a flight that goes by itself one frame nearer to its goal.
; HOW: The way for a frame is at $84 across and $88 down, in 256ths of a dot. The
; fractions are carried on at $86 and $8A, one byte each; the whole dots,
; at most 15, get the sign from bits 7 and 6 of $8D. The sum across takes the
; high byte beside the fraction along.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08DEE, $C08DEE)
FlightShowDrift:
    rep #$30
    lda.b scroll_step_x
    clc
    adc.b scroll_step_y
    tax
    lda.b map_x_tile_or_show_way_y
    clc
    adc.b map_y_tile_or_show_part_y
    sep #$20
    sta.b map_y_tile_or_show_part_y
    xba
    sta.b scratch_a
    rep #$20
    txa
    sep #$30
    sta.b scroll_step_y
    lda.b #$00
    xba
    and.b #$0F
    bit.b flight_goal_back
    rep #$20
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b flight_step_x
    lda.w #$0000
    sep #$20
    lda.b scratch_a
    and.b #$0F
    bit.b flight_goal_back
    rep #$20
    bvc .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b flight_step_y
    sep #$10
    rep #$20
    lda.w #$0000
    tax
    tay
    jmp.w FlightMoveBackwards

; @routine C0:8E3B FlightShowSetUp
; WHAT IT DOES: Sets up a flight that goes by itself.
; HOW: In circles: 1023 frames at height $E0, the slanted view, the place at $84 and $88
; as the middle and $80 at $86 as the width of the circle. To a goal: the way
; and the 511 frames for it, the slanted view, and the heading to the goal from
; the quarter it lies in. Without the creature: the same way, but twice as
; far for each frame, as only half of the frames move.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08E3B, $C08E3B)
FlightShowSetUp:
    sep #$20
    lda.b #$01
    sta.b second_x_tile_or_flight_show
    stz.b flight_goal_back
    lda.b flight_kind
    bit.b #$06
    beq .L1
    lda.b #$03
    sta.b second_y_tile_or_show_frames+1
    lda.b #$FF
    sta.b second_y_tile_or_show_frames
    lda.b #$E0
    sta.b flight_height
    stz.b flight_view
    lda.b #$80
    sta.b scroll_step_y
    rep #$20
    lda.b world_x
    sta.b scroll_step_x
    lda.b world_y
    sta.b map_x_tile_or_show_way_y
    stz.b map_y_tile_or_show_part_y
    rts
.L1:
    lsr a
    bcc .L8
    jsr.w FlightShowFindWay
    sep #$20
    stz.b flight_view
    bit.b flight_goal_back
    bmi .L2
    bvc .L4
    bvs .L3
.L2:
    bvc .L5
    bvs .L6
.L3:
    lda.b #$03
    bra .L7
.L4:
    lda.b #$02
    bra .L7
.L5:
    lda.b #$01
    bra .L7
.L6:
    lda.b #$00
.L7:
    sta.b flight_heading+1
    jmp.w FlightHeadToGoal
    %at($C08E92, $C08E92)
.L8:
    jsr.w FlightShowFindWay
    lda.b scratch_a
    sta.b scroll_step_x
    lda.b scratch_c
    sta.b map_x_tile_or_show_way_y
    rts

; @routine C0:8E9E FlightShowFindWay
; WHAT IT DOES: Works out the way from the place of the flight to its goal.
; HOW: The goal is at $0110 across and $0111 down, in steps of 16 dots. The world comes
; round after 4096 dots, so the way is never longer than half of that. The
; distance in dots, halved, is the way for one of 512 frames in 256ths.
; WAITS: no.
; Entry: nothing. Exit: the whole distances at $00 and $02, the ways for a frame at $84
; and $88, the directions in $8D, 511 frames at $8E; a is $FF.
    %at($C08E9E, $C08E9E)
FlightShowFindWay:
    rep #$20
    lda.w flight_goal_x
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b scratch_e
    lda.w flight_goal_y
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b scratch_g
    lda.b world_x
    sec
    sbc.b scratch_e
    bcs .L1
    eor.w #$FFFF
    inc a
    cmp.w #$0800
    bcc .L2
    eor.w #$0FFF
    inc a
    bra .L3
.L1:
    cmp.w #$0800
    bcc .L3
    eor.w #$0FFF
    inc a
.L2:
    sta.b scratch_a
    bra .L4
.L3:
    sta.b scratch_a
    lda.b flight_goal_back
    eor.w #$0080
    sta.b flight_goal_back
.L4:
    lda.b world_y
    sec
    sbc.b scratch_g
    bcs .L5
    eor.w #$FFFF
    inc a
    cmp.w #$0800
    bcc .L6
    eor.w #$0FFF
    inc a
    bra .L7
.L5:
    cmp.w #$0800
    bcc .L7
    eor.w #$0FFF
    inc a
.L6:
    sta.b scratch_c
    bra .L8
.L7:
    sta.b scratch_c
    lda.b flight_goal_back
    eor.w #$0040
    sta.b flight_goal_back
.L8:
    lda.b scratch_a
    lsr a
    sta.b scroll_step_x
    lda.b scratch_c
    lsr a
    sta.b map_x_tile_or_show_way_y
    stz.b scroll_step_y
    stz.b map_y_tile_or_show_part_y
    lda.w #$01FF
    sta.b second_y_tile_or_show_frames
    rts

; @routine C0:8F24 FlightShowCircle
; WHAT IT DOES: Puts the flight on its circle, one frame of the show in circles.
; HOW: The heading's sine and cosine from the table, times the width at $86, are added
; to the middle at $84 and $88 with the signs of the quarter. Every eighth frame the
; height falls by one and the circle becomes narrower by one; at a width of 16
; the fade to the view from above begins. One more byte of the ground comes
; out of the mist each time.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08F24, $C08F24)
FlightShowCircle:
    rep #$30
    lda.b flight_heading
    and.w #$00FF
    asl a
    tax
    eor.w #$01FE
    inc a
    inc a
    tay
    lda.b flight_heading
    bit.w #$0100
    beq .L1
    phy
    phx
    ply
    plx
.L1:
    lda.w quarter_sine,x
    sta.b scratch_a
    lda.w quarter_sine,y
    sta.b scratch_c
    sep #$20
    lda.b second_y_tile_or_show_frames
    and.b #$07
    bne .L2
    dec.b flight_height
.L2:
    lda.b second_y_tile_or_show_frames
    and.b #$07
    bne .L3
    lda.b scroll_step_y
    beq .L3
    dec a
    sta.b scroll_step_y
    cmp.b #$10
    bne .L3
    lda.b #$01
    sta.b flight_view
    lda.b #$0E
    sta.b strike_bit_or_brightness
.L3:
    lda.b scroll_step_y
    sta.w WRMPYA
    lda.b scratch_b
    beq .L4
    lda.b scroll_step_y
    bra .L5
.L4:
    lda.b scratch_a
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYH
.L5:
    sta.b scratch_a
    lda.b scratch_d
    beq .L6
    lda.b scroll_step_y
    bra .L7
.L6:
    lda.b scratch_c
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYH
.L7:
    sta.b scratch_c
    stz.b scratch_b
    stz.b scratch_d
    rep #$20
    lda.b flight_heading
    and.w #$0300
    beq .L10
    cmp.w #$0100
    bne .L8
    lda.b scratch_c
    eor.w #$FFFF
    inc a
    sta.b scratch_c
    bra .L10
.L8:
    cmp.w #$0300
    bne .L9
    lda.b scratch_a
    eor.w #$FFFF
    inc a
    sta.b scratch_a
    bra .L10
.L9:
    lda.b scratch_c
    eor.w #$FFFF
    inc a
    sta.b scratch_c
    lda.b scratch_a
    eor.w #$FFFF
    inc a
    sta.b scratch_a
.L10:
    lda.b scroll_step_x
    clc
    adc.b scratch_a
    sta.b world_x
    lda.b map_x_tile_or_show_way_y
    clc
    adc.b scratch_c
    sta.b world_y
    sep #$20
    rep #$10
    phb
    lda.b #$7E
    pha
    plb
    jsr.w FlightUncoverByte
    plb
    rts
