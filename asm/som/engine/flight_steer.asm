; The flight: turning, climbing and flying on by the pad, and the place in the world.

; @routine C0:83C8 FlightScrollGround
; WHAT IT DOES: Works out the scroll of the ground from the place in the world.
; HOW: The place, less half a screen, so that it stands in the middle at dot $80
; and line $70. The scroll across of the frame before is kept at $3A.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C083C8, $C083C8)
FlightScrollGround:
    rep #$20
    sep #$10
    lda.b text_or_ground_scroll_x
    sta.b event_object
    lda.b world_x
    and.w #$03FF
    sec
    sbc.w #$0080
    sta.b text_or_ground_scroll_x
    lda.b world_y
    and.w #$03FF
    sec
    sbc.w #$0070
    sta.b text_or_ground_scroll_y
    rts

; @routine C0:83E7 FlightTurnByPad
; WHAT IT DOES: Turns the flight with left and right, and lets the turn run out for a while
; after the button is let go.
; HOW: 4 steps of 1024 a frame, 2 while the flight goes backwards. The last
; direction stays at $3C. After the button is let go a count in its upper
; bits rises by 8 a frame; whenever it meets the bit at $3D that bit moves up
; and the turn goes on by 2 steps, so the turns come further and further
; apart until the bit falls out. Seen from above nothing runs out.
; The way of the turn at $7A is $80 to the left, 1 to the right, 0 for none.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C083E7, $C083E7)
FlightTurnByPad:
    sep #$30
    lda.b pads_held+1
    and.b #$03
    beq .L5
    sta.b flight_turn_last
    ldy.b #$04
    ldx.b flight_facing_or_shake_y
    cpx.b #$04
    bne .L1
    ldy.b #$02
.L1:
    ldx.b flight_turn_wait
    bne .L2
    ldx.b #$08
    stx.b flight_turn_wait
.L2:
    and.b #$01
    rep #$20
    bne .L3
    tya
    clc
    adc.b flight_heading
    and.w #$03FF
    sta.b flight_heading
    ldx.b #$00
    jsr.w FlightTurnHorizon
    ldx.b #$80
    stx.b flight_turn
    bra .L4
.L3:
    tya
    eor.w #$FFFF
    sec
    adc.b flight_heading
    and.w #$03FF
    sta.b flight_heading
    sty.b scratch_b
    ldx.b #$20
    jsr.w FlightTurnHorizon
    ldx.b #$01
    stx.b flight_turn
.L4:
    rts
.L5:
    lda.b #$00
    sta.b flight_turn
    lda.b flight_turn_wait
    beq .L6
    lda.b flight_turn_last
    clc
    adc.b #$08
    sta.b flight_turn_last
    and.b flight_turn_wait
    beq .L6
    asl.b flight_turn_wait
    bit.b flight_view
    bmi .L6
    lda.b flight_turn_last
    ldy.b #$02
    bra .L2
.L6:
    rts

; @routine C0:8598 FlightClimbOrSink
; WHAT IT DOES: Makes the flight climb while A is held and sink while B is held, and glide on a
; little afterwards. Low enough, it changes to the view from above; lower still, it lands.
; HOW: The height at $F8 changes by 2 a frame, by 1 below $30. Below $20 it only
; goes on in some of the frames, unless it climbs. The glide counts at $6A and $6B as the
; run out of a turn does. A height of $E0 is too high: the climb turns into sinking at
; once. Below $2B the slanted view fades to the one from above, and there
; below $10 a landing is tried. Bit 4 of $9E remembers that this fade was
; begun by sinking; climbing past $32 then makes up a press of R, which
; brings the slanted view back.
; WAITS: no.
; Entry: a whose high byte only is handed on. Exit: nothing.
    %at($C08598, $C08598)
FlightClimbOrSink:
    sep #$30
    ldy.b #$02
    bit.b pads_held
    bpl .L1
    lda.b flight_height
    cmp.b #$30
    bcs .L2
    dey
    bra .L2
.L1:
    lda.b flight_height
    cmp.b #$30
    bcs .L2
    dey
    cmp.b #$20
    bcs .L2
    lsr a
    lsr a
    and.b #$03
    eor.b #$03
    ora.b #$01
    and.b frame_counter
    beq .L2
    rts
.L2:
    bit.b pads_held
    bmi .L5
    bit.b pads_held+1
    bmi .L7
    lda.b flight_climb_wait
    beq .L4
    lda.b flight_climb_last
    clc
    adc.b #$04
    sta.b flight_climb_last
    and.b flight_climb_wait
    beq .L4
    asl.b flight_climb_wait
    dey
    bpl .L3
    ldy.b #$00
.L3:
    lda.b #$01
    bit.b flight_climb_last
    bne .L6
    beq .L8
.L4:
    rts
.L5:
    lda.b #$04
    sta.b flight_climb_wait
    lda.b #$01
    sta.b flight_climb_last
.L6:
    tya
    clc
    adc.b flight_height
    sta.b flight_height
    cmp.b #$32
    bcc .L10
    cmp.b #$E0
    bcc .L14
.L7:
    lda.b #$04
    sta.b flight_climb_wait
    lda.b #$02
    sta.b flight_climb_last
.L8:
    tya
    eor.b #$FF
    inc a
    clc
    adc.b flight_height
    cmp.b #$2B
    bcs .L9
    bit.b flight_view
    bpl .L12
    cmp.b #$10
    bcc .L11
.L9:
    sta.b flight_height
.L10:
    rts
.L11:
    jmp.w FlightTryToLand
.L12:
    lda.b #$03
    bit.b flight_view
    beq .L13
    rts
.L13:
    lda.b #$10
    tsb.b layer_1_corner_x
    jmp.w FlightDarkenView
.L14:
    lda.b #$10
    trb.b layer_1_corner_x
    beq .L15
    ora.b pads_pressed
    sta.b pads_pressed
.L15:
    rts

; @routine C0:8638 FlightMove
; WHAT IT DOES: Moves the flight over the world, forwards or backwards.
; HOW: Works out the speed, then adds or takes off its two parts.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08638, $C08638)
FlightMove:
    jsr.w FlightSetSpeed
    sep #$30
    ldx.b #$00
    txy
    lda.b flight_facing_or_shake_y
    and.b #$04
    rep #$20
    beq FlightMoveForwards

; @routine C0:8648 FlightMoveBackwards
; WHAT IT DOES: Adds the speed's two parts to the place in the world.
; HOW: Down ($68 to $FC) before across ($66 to $FA).
; WAITS: no.
; Entry: x and y the ways the ground is said to go when it does not move. Exit:
; nothing.
    %at($C08648, $C08648)
FlightMoveBackwards:
    lda.b world_y
    clc
    adc.b flight_step_y
    sta.b world_y
    lda.b world_x
    clc
    adc.b flight_step_x
    sta.b world_x
    bra FlightNoteNewTiles

; @routine C0:8658 FlightMoveForwards
; WHAT IT DOES: Takes the speed's two parts off the place in the world.
; HOW: Down before across.
; WAITS: no.
; Entry: x and y the ways the ground is said to go when it does not move. Exit:
; nothing.
    %at($C08658, $C08658)
FlightMoveForwards:
    lda.b world_y
    sec
    sbc.b flight_step_y
    sta.b world_y
    lda.b world_x
    sec
    sbc.b flight_step_x
    sta.b world_x

; @routine C0:8666 FlightNoteNewTiles
; WHAT IT DOES: Notes which way new columns and rows of the world map must be fetched.
; HOW: Compares the place in steps of 8 dots with that of the last time, at $70
; and $72. The ways, 1 on and 2 back, go to $2F across and $2E down.
; WAITS: no.
; Entry: x and y what is noted across and down when nothing new is needed.
; Exit: nothing.
    %at($C08666, $C08666)
FlightNoteNewTiles:
    lda.b world_x
    and.w #$FFF8
    cmp.b flight_tile_x
    beq .L2
    sta.b flight_tile_x
    bmi .L1
    ldx.b #$01
    bcs .L2
    cmp.w #$0000
    beq .L2
.L1:
    ldx.b #$02
.L2:
    lda.b world_y
    and.w #$FFF8
    cmp.b flight_tile_y
    beq .L4
    sta.b flight_tile_y
    bmi .L3
    ldy.b #$01
    bcs .L4
    cmp.w #$0000
    beq .L4
.L3:
    ldy.b #$02
.L4:
    stx.b map_columns_wanted
    sty.b map_rows_wanted
    rts

; @routine C0:869B FlightSetSpeed
; WHAT IT DOES: Makes the flight faster while up or down is held and slower when it is let go.
; HOW: The divisor at $5E goes down by 3 a frame to the best for the direction ($5C
; forwards, $5D backwards), and up by 4 a frame to $FF, where the flight
; stands. With the other direction held it brakes by 8 a frame and the
; direction at $5F changes only when it stands; the flyer's parts then go
; to other places.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0869B, $C0869B)
FlightSetSpeed:
    sep #$30
    lda.b pads_held+1
    and.b #$0C
    bne .L4
    lda.b flight_slowness_or_shake_x
    cmp.b #$FF
    bne .L2
.L1:
    lda.b #$00
    sta.b flight_step_x
    sta.b flight_step_x+1
    sta.b flight_step_y
    sta.b flight_step_y+1
    rts
.L2:
    clc
    adc.b #$04
    bcc .L3
    lda.b #$FF
    sta.b flight_slowness_or_shake_x
    bra .L1
.L3:
    sta.b flight_slowness_or_shake_x
    bra FlightSplitSpeed
.L4:
    cmp.b flight_facing_or_shake_y
    beq .L7
    ldx.b flight_slowness_or_shake_x
    cpx.b #$FF
    beq .L6
    lda.b flight_slowness_or_shake_x
    clc
    adc.b #$08
    bcc .L5
    lda.b #$FF
.L5:
    sta.b flight_slowness_or_shake_x
    bra FlightSplitSpeed
.L6:
    sta.b flight_facing_or_shake_y
    pha
    jsr.w FlightAimParts
    pla
.L7:
    sep #$30
    ldx.b flight_best_backwards
    and.b #$04
    bne .L8
    ldx.b boss_flags
.L8:
    stx.b scratch_a
    lda.b flight_slowness_or_shake_x
    cmp.b scratch_a
    beq FlightSplitSpeed
    lda.b flight_slowness_or_shake_x
    sec
    sbc.b #$03
    cmp.b scratch_a
    bcs .L9
    lda.b scratch_a
.L9:
    sta.b flight_slowness_or_shake_x

; @routine C0:8700 FlightSplitSpeed
; WHAT IT DOES: Works out how far the flight goes in this frame, across and down.
; HOW: The heading's sines at $30 and $32 are divided by the divisor at $5E. What
; is left over goes into the next frame's division, at $62 and $64, so nothing
; is lost. The quarter of the circle, bits 8 and 9 of the heading, gives the
; signs. The step down is read from the divider as one byte only.
; WAITS: no.
; Entry: nothing. Exit: the steps at $66 across and $68 down.
    %at($C08700, $C08700)
FlightSplitSpeed:
    rep #$20
    lda.b flight_step_rest_y
    clc
    adc.b flight_cosine
    sta.w WRDIVL
    ldx.b flight_slowness_or_shake_x
    stx.w WRDIVB
    nop
    nop
    lda.b flight_step_rest_x
    clc
    adc.b flight_sine
    pha
    ldy.w RDDIVL
    lda.w RDMPYL
    sta.b flight_step_rest_y
    pla
    sta.w WRDIVL
    ldx.b flight_slowness_or_shake_x
    stx.w WRDIVB
    rep #$10
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    ldx.w RDDIVL
    lda.w RDMPYL
    sta.b flight_step_rest_x
    lda.w #$0200
    bit.b flight_heading
    beq .L1
    lda.w #$0100
    bit.b flight_heading
    beq .L3
    bne .L4
.L1:
    lda.w #$0100
    bit.b flight_heading
    bne .L2
    sty.b flight_step_y
    stx.b flight_step_x
    rts
.L2:
    tya
    eor.w #$FFFF
    inc a
    sta.b flight_step_y
    stx.b flight_step_x
    rts
.L3:
    tya
    eor.w #$FFFF
    inc a
    sta.b flight_step_y
    txa
    eor.w #$FFFF
    inc a
    sta.b flight_step_x
    rts
.L4:
    sty.b flight_step_y
    txa
    eor.w #$FFFF
    inc a
    sta.b flight_step_x
    rts
