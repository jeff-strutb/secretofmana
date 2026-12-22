; The flight over the world: its start, its loop, and what each frame does besides steering.

; @routine C0:8038 FlightStartFromMap
; WHAT IT DOES: Takes off from a map: begins the flight over the world.
; HOW: Moves the place in the world kept at $128 and $12A to somewhere near the
; heroes, by a number that changes each time, and starts the flight.
; WAITS: as the flight does.
; Entry: c a carry that is added to that number. Exit: does not return.
    %at($C08038, $C08038)
FlightStartFromMap:
    jsl low(FlightHoverPlace)

; @routine C0:803C FlightRun
; WHAT IT DOES: The flight's main loop: sets everything up, then one pass a frame until a
; landing goes elsewhere.
; HOW: The stack starts afresh. After two whole frames the vertical blank, the
; line interrupt and the pads are switched on. A pass does the fades, steers,
; lays out the ground, draws the flyer and the other sprites and reads the
; pads. Then $81 at $EC tells the vertical blank that a frame is ready.
; WAITS: for two vertical blanks at the start, then in each pass until the
; vertical blank has shown the frame (bit 0 of $EC).
; Entry: nothing. Exit: does not return.
    %at($C0803C, $C0803C)
FlightRun:
    rep #$10
    ldx.w #$01FF
    txs
    jsr.w ScreenSwitchOff
    jsr.w FlightSetUp
    sep #$30
    lda.b #$07
    sta.w BGMODE
    ldx.b #$02
.L1:
    bit.w RDNMI
    bpl .L1
.L2:
    bit.w RDNMI
    bmi .L2
    dex
    bne .L1
    ldx.b #$B1
    stx.w NMITIMEN
    cli
.L3:
    sep #$20
    jsr.w ScreenEffectsStep
    jsr.w FlightSteer
    jsr.w FlightMapFetch
    jsr.w FlightMakeGround
    jsr.w FlightShadowDraw
    jsr.w FlightDrawFlyer
    jsl low(FlightCompassDraw)
    jsr.w FlightReadPads
    jsr.w FlightFadeView
    jsr.w FlightEachFrame
    sep #$20
    lda.b #$81
    sta.b blank_wanted
    lda.b #$01
.L4:
    bit.b blank_wanted
    bne .L4
    bra .L3

; @routine C0:8093 FlightEachFrame
; WHAT IT DOES: Goes on with the moving pictures of the ground, with the spin of a landing
; or a take-off, and starts a sound that belongs to the flight.
; HOW: The next $80 bytes of the four moving pictures are chosen for the vertical
; blank ($A2 from, $A4 to), and in two of the flight's shows also $40 bytes of the
; ground that comes out of the mist ($92, $94). At $FE bit 7 is a landing and
; bit 6 the way back up, with a count of 64 frames below them; the view turns by
; 16 a frame, one way or the other. A landing that is over enters the map; the
; way up ends with a press of L made up, which asks for the other view. With bit
; 6 of $E3 sound $16 starts in the first frame of every 512.
; WAITS: no.
; Entry: nothing. Exit: a the last word worked with, of which only the high byte
; goes on into the next pass.
    %at($C08093, $C08093)
FlightEachFrame:
    rep #$20
    lda.b film_from_or_corner_x
    clc
    adc.w #$0080
    ora.w #$F000
    sta.b film_from_or_corner_x
    and.w #$03FF
    clc
    adc.w #$2C00
    sta.b second_row_or_film_to
    sep #$20
    lda.b flight_kind
    and.b #$06
    beq .L1
    rep #$20
    lda.b picture_part_from
    clc
    adc.w #$0040
    and.w #$03FF
    ora.w #$EC00
    sta.b picture_part_from
    and.w #$03FF
    clc
    adc.w #$2800
    sta.b flight_mist_to
.L1:
    sep #$30
    bit.b flight_spin
    bmi .L3
    bvs .L5
    bit.b flight_kind
    bvc .L2
    lda.b frame_counter+1
    bit.b #$01
    bne .L2
    lda.b frame_counter
    bne .L2
    lda.b #$16
    bra .L7
.L2:
    rts
.L3:
    rep #$20
    lda.b flight_heading
    clc
    adc.w #$0010
    and.w #$03FF
    sta.b flight_heading
    sep #$20
    lda.b flight_spin
    inc a
    sta.b flight_spin
    and.b #$3F
    beq .L4
    rts
.L4:
    lda.b #$00
    sta.b flight_spin
    lda.b #$00
    sta.b flight_window_state
    lda.b #$44
    sta.b flight_height
    rep #$10
    lda.b #$00
    sta.b screen_effects
    jmp.w FlightEnterMap
.L5:
    rep #$20
    lda.b flight_heading
    sec
    sbc.w #$0010
    and.w #$03FF
    sta.b flight_heading
    sep #$20
    lda.b flight_spin
    dec a
    sta.b flight_spin
    and.b #$3F
    beq .L6
    rts
.L6:
    lda.b #$00
    sta.b flight_spin
    lda.b #$20
    tsb.b pads_pressed
    rep #$20
    lda.b flight_heading
    sec
    sbc.w #$0010
    and.w #$03FF
    sta.b flight_heading
    rts
.L7:
    sep #$20
    sta.w sound_order+1
    lda.b #$02
    sta.w sound_order
    stz.w sound_order+2
    lda.b frame_counter+1
    sta.w sound_order+3
    jsl SoundOrderDoor
    rts

; @routine C0:8272 FlightFadeView
; WHAT IT DOES: Fades between the slanted view of the ground and the one from above, and
; keeps a line effect's list in step with the height.
; HOW: The brightness is at $51. It falls by 2 a frame; below 0 the view is
; exchanged, the brightening begins and the flyer's parts are put to
; their places at once. It rises by 1 a frame, and at 16 the fade is over
; and the mosaic is switched off. Without a fade the height at $F8 gives a
; number of lines in the list at $0F00: an eighth of what it lacks to $E0,
; half as much again, plus 8.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08272, $C08272)
FlightFadeView:
    sep #$30
    lda.b #$03
    and.b flight_view
    bne .L1
    lda.b #$1F
    clc
    adc.b flight_height
    eor.b #$FF
    lsr a
    lsr a
    lsr a
    sta.b scratch_a
    lsr a
    clc
    adc.b scratch_a
    adc.b #$08
    sta.w enemy_tiles_6_or_haze_head+4
    rts
.L1:
    lsr a
    bcs .L3
    lda.b strike_bit_or_brightness
    clc
    adc.b #$01
    cmp.b #$10
    bcc .L2
    lda.b #$02
    eor.b flight_view
    sta.b flight_view
    lda.b #$00
    sta.w MOSAIC
    rts
.L2:
    sta.b strike_bit_or_brightness
    rts
.L3:
    lda.b strike_bit_or_brightness
    sec
    sbc.b #$02
    bcs .L2
    lda.b #$83
    eor.b flight_view
    sta.b flight_view
    and.b hero_change_turn
    bpl .L4
    lda.b #$80
    trb.b hero_change_turn
.L4:
    jsr.w FlightPlaceParts
    rts

; @routine C0:82C4 FlightSetUp
; WHAT IT DOES: Puts everything in order for a flight: the direct page, the screen
; registers, the ground, the creature, the pictures, the music and the fade in.
; HOW: Clears $02 to $CF, so that $D0 and up carry over what the map and the
; flight share, and sets the start of each part. The line interrupt is asked for at
; line $60, dot $84.
; WAITS: no, except for what the sound program does.
; Entry: nothing. Exit: a as setting up the creature left it; only its high byte
; is kept.
    %at($C082C4, $C082C4)
FlightSetUp:
    jsl low(FlightCompassLoad)
    sep #$10
    rep #$20
    ldx.b #$CE
    lda.w #$0000
.L1:
    sta.b scratch_a,x
    dex
    dex
    bne .L1
    lda.w #$2000
    sta.b map_wrap_height
    ldx.b #$44
    stx.w BG12NBA
    ldx.b #$51
    stx.w BG1SC
    ldx.b #$59
    stx.w BG2SC
    lda.w #$8024
    sta.b boss_flags
    ldx.b #$FF
    stx.b flight_slowness_or_shake_x
    lda.b frame_counter+1
    ora.w #$0001
    sta.b frame_counter+1
    lda.w #$2C00
    sta.b second_row_or_film_to
    lda.w #$F000
    sta.b film_from_or_corner_x
    lda.w #$EC00
    sta.b picture_part_from
    lda.w #$2800
    sta.b flight_mist_to
    ldx.b #$84
    stx.w HTIMEL
    ldx.b #$00
    stx.w HTIMEH
    ldx.b #$60
    stx.w VTIMEL
    ldx.b #$00
    stx.w VTIMEH
    jsr.w FlightBeginShow
    jsr.w FlightPlaceHorizon
    jsr.w FlightSetUpGround
    jsl low(FlightHazeSetUp)
    jsl low(FlightLoadPictures)
    jsr.w FlightMapFillPicture
    jsr.w FlightCreatureSetUp
    jsr.w FlightSetInterrupts
    jsr.w FlightShadowSetUp
    rep #$10
    ldx.w #$0F00
    ldy.w #$0401
    jsr.w ScreenFadeFromTo
    jsl low(FlightMusicStart)
    rts

; @routine C0:8350 FlightSetInterrupts
; WHAT IT DOES: Makes the flight's own routines the ones for the vertical blank and for
; the line interrupt.
; HOW: Copies two far jumps of 4 bytes to $0100 and $0104, where the processor's
; vectors lead.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08350, $C08350)
FlightSetInterrupts:
    sep #$30
    ldx.b #$07
.L1:
    lda.w flight_interrupt_jumps,x
    sta.w vertical_blank_jump,x
    dex
    bpl .L1
    rts

; @routine C0:8366 FlightSetUpGround
; WHAT IT DOES: Sets up the ground's scrolling, the mixing of colours for the haze, and the
; tables that change registers from line to line.
; HOW: Notes which column ($70) and row ($72) of the map are in the middle. The
; first entries of the matrix tables get a scale of 0, or $7F00 for the ones
; at $1000 and $1400.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08366, $C08366)
FlightSetUpGround:
    sep #$10
    rep #$20
    lda.b world_x
    and.w #$FFF8
    sta.b flight_tile_x
    lda.b world_y
    and.w #$FFF8
    sta.b flight_tile_y
    jsr.w FlightScrollGround
    ldx.b #$02
    stx.w CGWSEL
    ldx.b #$21
    stx.w CGADSUB
    stx.b colour_shift_mode
    ldx.b #$E0
    stx.w COLDATA
    ldx.b #$02
    stx.w TS
    jsl low(FlightLineTablesSetUp)
    lda.w #$0000
    sta.w ground_sines
    sta.w ground_sines_negated
    lda.w #$7F00
    sta.w ground_cosines
    sta.w ground_cosines_second
    rts

; @routine C0:83A8 FlightSteer
; WHAT IT DOES: Moves the flight on by one frame, by the pad or by a show that plays.
; HOW: With $8C set a show has the view. Otherwise, unless a landing or a way up
; is under way or $BF forbids it, the height, the heading and the place change
; by the pad and the buttons with a special meaning are looked at.
; WAITS: no, except where a show ends or the map of the world is opened.
; Entry: a whose high byte only is handed on. Exit: nothing.
    %at($C083A8, $C083A8)
FlightSteer:
    sep #$30
    lda.b second_x_tile_or_flight_show
    beq .L1
    jsr.w FlightShowStep
    bra FlightScrollGround
.L1:
    lda.b #$C0
    and.b flight_spin
    ora.b arrival_plane_or_entering
    beq .L2
    rts
.L2:
    jsr.w FlightClimbOrSink
    jsr.w FlightTurnByPad
    jsr.w FlightMove
    jsr.w FlightTakePresses

; @routine C0:8779 FlightTakePresses
; WHAT IT DOES: Does what L, R and Start ask for in flight.
; HOW: L or R ask for the other view, unless bit 7 of $BE forbids it. Select is
; only forgotten. Start opens the map of the world; after it the flight starts
; from its beginning.
; WAITS: as the map of the world does.
; Entry: nothing. Exit: nothing.
    %at($C08779, $C08779)
FlightTakePresses:
    sep #$30
    lda.b #$10
    ora.b #$20
    trb.b pads_pressed
    beq .L1
    bit.b hero_change_turn
    bmi .L1
    jsr.w FlightAskOtherView
.L1:
    lda.b #$02
    trb.b pads_pressed
    beq .L2
.L2:
    lda.b #$01
    trb.b pads_pressed
    beq .L3
    jsr.w MapGlobeShow
    jsl low(FlightHoverPushAway)
    jmp.w FlightRun
    %at($C087A1, $C087A1)
.L3:
    rts

; @routine C0:87A2 FlightAskOtherView
; WHAT IT DOES: Changes between the slanted view and the one from above, if that can be done
; now.
; HOW: From above and below height $20 it is refused. While a fade still runs
; the press is put back, to be looked at again in the next frame.
; WAITS: no.
; Entry: a not used. Exit: nothing.
    %at($C087A2, $C087A2)
FlightAskOtherView:
    bit.b flight_view
    bpl .L1
    lda.b flight_height
    cmp.b #$20
    bcc .L2
.L1:
    lda.b #$03
    bit.b flight_view
    beq FlightDarkenView
    lda.b #$10
    tsb.b pads_pressed
.L2:
    rts

; @routine C0:87B7 FlightDarkenView
; WHAT IT DOES: Begins the fade to the other view of the ground.
; HOW: Sets the bit for darkening and a brightness of 14.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C087B7, $C087B7)
FlightDarkenView:
    sep #$30
    lda.b flight_view
    ora.b #$01
    sta.b flight_view
    lda.b #$0E
    sta.b strike_bit_or_brightness
    rts
