; Starting a flight: its first values, its music, and the tables the screen reads line by line.

; @routine C2:A914 FlightMusicStart
; WHAT IT DOES: Starts the music of a flight.
; HOW: Bits 7 and 6 of $E3 choose one of three pieces. Nothing is done if $8C is not 0.
; WAITS: as the sound code does.
; Entry: nothing. Exit: nothing.
    %at($C2A914, $C2A914)
FlightMusicStart:
    sep #$20
    lda.b second_x_tile_or_flight_show
    bne .L4
    rep #$10
    bit.b flight_kind
    bmi .L2
    bvs .L1
    ldx.w #$0101
    ldy.w #$FF09
    bra .L3
.L1:
    ldx.w #$0301
    ldy.w #$FF0B
    bra .L3
.L2:
    ldx.w #$0201
    ldy.w #$FF0D
.L3:
    stx.w sound_order
    sty.w sound_order+2
    jsl SoundOrderDoor
.L4:
    rtl

; @routine C2:AA17 FlightFirstValues
; WHAT IT DOES: Sets the values a flight starts with.
; HOW: Clears the marks from $D0 on, sets the height, the view and the place over the
; world, and takes the kind of flight from the two low bits of $CF02 into the top of $E3.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AA17, $C2AA17)
FlightFirstValues:
    sep #$10
    rep #$20
    stz.b event_state
    stz.b event_pointer+1
    stz.b led_hero
    stz.b event_return_pointer
    stz.b event_return_pointer+1
    stz.b leave_way_and_facing
    stz.b screen_effects
    stz.b fade_count
    stz.b screen_brightness
    stz.b map_arrival_kind
    stz.b pads_held_before+1
    stz.b hold_marks
    stz.b flight_spin
    lda.w #$0000
    sta.b flight_heading
    lda.w #$0044
    sta.b flight_height
    lda.w #$0080
    sta.b flight_view
    lda.w #$0200
    sta.b world_x
    lda.w #$0208
    sta.b world_y
    sep #$20
    lda.l event_flags+2
    lsr a
    ror a
    ror a
    and.b #$C0
    sta.b flight_kind
    rtl

; @routine C2:ADAA FlightLineTablesSetUp
; WHAT IT DOES: Sets six channels to change the screen on every line of a flight.
; HOW: Copies four tables of ten bytes to $0FD8; they say where the values for the lines
; lie. Channels 0 to 3 then serve the four numbers that turn and stretch the ground,
; channel 4 the scroll of the first layer, channel 5 the colour that is added.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2ADAA, $C2ADAA)
FlightLineTablesSetUp:
    phb
    ldx.b #$02
    phx
    plb
    ldx.b #$26
.L1:
    lda.l mirror(ground_line_table_heads,2),x
    sta.w ground_line_tables,x
    dex
    dex
    bpl .L1
    ldx.b #$06
.L2:
    lda.l mirror(flight_channels,2),x
    sta.w DMAP0,x
    lda.l mirror(flight_channels+8,2),x
    sta.w DMAP1,x
    lda.l mirror(flight_channels+16,2),x
    sta.w DMAP2,x
    lda.l mirror(flight_channels+24,2),x
    sta.w DMAP3,x
    lda.l mirror(flight_channels+32,2),x
    sta.w DMAP4,x
    lda.l mirror(flight_channels+40,2),x
    sta.w DMAP5,x
    dex
    dex
    bpl .L2
    plb
    rtl

; @routine C2:AF7D FlightHazeSetUp
; WHAT IT DOES: Makes the haze of a flight, brightest at the horizon.
; HOW: The table's head of eight bytes is copied. Then for 64 lines the colour that is
; added is the square of the lines left, divided by 144, for red, green and blue alike;
; the lines after them get none.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AF7D, $C2AF7D)
FlightHazeSetUp:
    sep #$30
    ldx.b #$07
.L1:
    lda.l mirror(haze_table_start,2),x
    sta.w enemy_tiles_6_or_haze_head,x
    dex
    bpl .L1
    ldx.b #$00
.L2:
    txa
    eor.b #$3F
    inc a
    jsr.w FlightHazeStrength
    ora.b #$E0
    sta.w haze_lines,x
    inx
    cpx.b #$40
    bcc .L2
    lda.b #$E0
.L3:
    sta.w haze_lines,x
    inx
    cpx.b #$98
    bcc .L3
    rtl
