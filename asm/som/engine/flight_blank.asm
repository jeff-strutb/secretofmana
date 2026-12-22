; The flight: what happens in the vertical blank and at the horizon's line.

; @routine C0:882B FlightSendPictures
; WHAT IT DOES: Sends the flight's sprites and changed pictures to the screen hardware.
; HOW: The sprite table; then $80 bytes of the moving pictures of the ground
; and, in two of the flight's shows, $40 bytes of the ground that comes out of
; the mist. These go to the upper bytes of video memory, where the ground's
; dots are. The new columns of the horizon come last.
; WAITS: no.
; Entry: nothing. Exit: as from sending the horizon.
    %at($C0882B, $C0882B)
FlightSendPictures:
    sep #$10
    rep #$20
    lda.w #$0000
    sta.w OAMADDL
    lda.w #$0800
    sta.w A1T7L
    lda.w #$0400
    sta.w DMAP7
    ldx.b #$00
    stx.w A1B7
    lda.w #$0220
    sta.w DAS7L
    ldx.b #$80
    stx.w MDMAEN
    stx.w VMAIN
    lda.w #$1900
    sta.w DMAP7
    lda.b film_from_or_corner_x
    sta.w A1T7L
    ldx.b #$7E
    stx.w A1B7
    lda.b second_row_or_film_to
    sta.w VMADDL
    lda.w #$0080
    sta.w DAS7L
    ldx.b #$80
    stx.w MDMAEN
    lda.b flight_kind
    and.w #$0006
    beq FlightSendHorizon
    lda.b picture_part_from
    sta.w A1T7L
    lda.b flight_mist_to
    sta.w VMADDL
    lda.w #$0040
    sta.w DAS7L
    ldx.b #$80
    stx.w MDMAEN

; @routine C0:8890 FlightSendHorizon
; WHAT IT DOES: Sends the new columns of the two layers above the horizon.
; HOW: 16 tile numbers each, straight down, from bank C6; an address of 0 means
; that nothing new is there.
; WAITS: no.
; Entry: nothing. Exit: a the low byte of the last number used, 16 or 0.
    %at($C08890, $C08890)
FlightSendHorizon:
    ldx.b #$01
    stx.w VMAIN
    ldx.b #$C6
    stx.w A1B7
    lda.w #$1800
    sta.w DMAP7
    lda.b layer_2_shown_x
    beq .L1
    sta.w A1T7L
    lda.b layer_2_shown_y
    sta.w VMADDL
    lda.w #$0010
    sta.w DAS7L
    ldx.b #$80
    stx.w MDMAEN
.L1:
    lda.b map_header_marks
    beq .L2
    sta.w A1T7L
    lda.b leader_record
    sta.w VMADDL
    lda.w #$0010
    sta.w DAS7L
    ldx.b #$80
    stx.w MDMAEN
.L2:
    rts

; @routine C0:88CF FlightVerticalBlank
; WHAT IT DOES: The vertical blank's interrupt while flying.
; HOW: Sets the brightness, counts the frame at $F4 and sends pictures, new parts of
; the ground and colours each time. Only when the main loop has finished a
; frame (bit 0 of $EC) the ground is moved. It is reached through the
; far jump at $0100. All registers are saved.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C088CF, $C088CF)
FlightVerticalBlank:
    rep #$30
    pha
    phx
    phy
    phd
    phb
    sep #$10
    ldx.b #$00
    phx
    plb
    ldx.w RDNMI
    lda.w #$0000
    tcd
    lda.w #$0000
    sta.w TMW
    ldx.b screen_brightness
    stx.w INIDISP
    inc.b frame_counter
    jsr.w FlightSendPictures
    jsr.w FlightMapSend
    jsr.w FlightSendColours
    sep #$20
    lda.b blank_wanted
    lsr a
    bcc .L1
    jsr.w FlightShowGround
.L1:
    rep #$30
    plb
    pld
    ply
    plx
    pla
    rti

; @routine C0:890B FlightShowGround
; WHAT IT DOES: Shows the frame the main loop has made ready: how the ground lies, and
; the hills above it.
; HOW: Only if a set of ground tables is ready (bit 7 of $60). While the view
; fades the brightness is $51; while the view spins it goes by the count at $FE.
; From above one matrix and one scroll are written; the fourth number of the matrix
; is the third one negated. Slanted, the pages of the new set of tables go into
; the lists the line effects work through, and the height decides at which
; line the ground begins. Then the middle of the ground is written and
; the frame is marked as shown. If no tables are ready the frame stays unmarked and
; the main loop goes on waiting.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0890B, $C0890B)
FlightShowGround:
    sep #$20
    lda.b #$13
    sta.w TM
    lda.b #$80
    trb.b flight_ground_ready
    bne .L1
    rts
.L1:
    sep #$20
    lda.b #$03
    bit.b flight_view
    beq .L2
    lda.b strike_bit_or_brightness
    sta.w INIDISP
    bra .L3
.L2:
    lda.b flight_spin
    beq .L3
    lsr a
    lsr a
    and.b #$0F
    eor.b #$0F
    sta.w INIDISP
.L3:
    stz.w M7SEL
    bit.b flight_view
    bpl .L4
    lda.b line_effect_channels
    and.b #$C0
    sta.w HDMAEN
    lda.b flight_matrix_cosine
    sta.w M7A
    lda.b flight_matrix_cosine+1
    sta.w M7A
    lda.b flight_matrix_cosine
    sta.w M7D
    lda.b flight_matrix_cosine+1
    sta.w M7D
    lda.b flight_matrix_sine
    sta.w M7B
    lda.b flight_matrix_sine+1
    sta.w M7B
    lda.b flight_matrix_sine
    eor.b #$FF
    clc
    adc.b #$01
    sta.w M7C
    lda.b flight_matrix_sine+1
    eor.b #$FF
    adc.b #$00
    sta.w M7C
    lda.b text_or_ground_scroll_x
    sta.w BG1HOFS
    lda.b text_or_ground_scroll_x+1
    sta.w BG1HOFS
    lda.b text_or_ground_scroll_y
    sta.w BG1VOFS
    lda.b text_or_ground_scroll_y+1
    sta.w BG1VOFS
    lda.b #$07
    sta.w BGMODE
    jmp.w .L5
.L4:
    lda.b flight_ground_ready
    lsr a
    lsr a
    ora.b #$0C
    sta.w ground_line_tables+8
    sta.w ground_line_tables+18
    sta.w ground_line_tables+18
    sta.w ground_line_tables+38
    and.b #$C0
    lda.b flight_ground_ready
    ora.b #$10
    sta.w ground_line_tables+2
    sta.w ground_line_tables+5
    inc a
    sta.w ground_line_tables+12
    sta.w ground_line_tables+15
    inc a
    sta.w ground_line_tables+22
    sta.w ground_line_tables+25
    inc a
    sta.w ground_line_tables+32
    sta.w ground_line_tables+35
    lda.b flight_height
    lsr a
    lsr a
    lsr a
    sta.b enemy_strike_bit
    eor.b #$1F
    clc
    adc.b #$4C
    sta.w ground_line_tables
    sta.w ground_line_tables+10
    sta.w ground_line_tables+20
    sta.w ground_line_tables+30
    inc a
    sta.w VTIMEL
    lda.w ground_line_tables
    and.b #$7F
    sta.w enemy_tiles_6_or_haze_head
    lda.b line_effect_channels
    ora.b #$3F
    sta.w HDMAEN
    lda.b #$01
    sta.w BGMODE
    rep #$20
    lda.b map_scroll_x+1
    tax
    stx.w BG1HOFS
    xba
    tax
    stx.w BG1HOFS
    lda.b map_second_scroll_x+1
    sep #$20
    sta.w BG2HOFS
    xba
    sta.w BG2HOFS
    lda.b enemy_strike_bit
    eor.b #$1F
    sta.w ground_rows
    sta.w ground_rows_second
    lda.b #$00
    sta.w ground_rows+1
    sta.w ground_rows_second+1
    lda.b enemy_strike_bit
    lsr a
    clc
    adc.b enemy_strike_bit
    dec a
    sta.b enemy_strike_bit
    sta.w BG2VOFS
    lda.b #$00
    sta.w BG2VOFS
.L5:
    lda.b world_x
    sta.w M7X
    lda.b world_x+1
    and.b #$03
    sta.w M7X
    lda.b world_y
    sta.w M7Y
    lda.b world_y+1
    and.b #$03
    sta.w M7Y
    lda.b #$01
    trb.b blank_wanted
    rts

; @routine C0:8A4B FlightHorizonInterrupt
; WHAT IT DOES: The line interrupt while flying: from here down the screen is ground.
; HOW: Seen from above the whole screen is ground and nothing is done. Otherwise
; the screen's mode changes to the turned layer, with the scroll across kept at
; $3A from the frame before. Reached through the far jump at $0104.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08A4B, $C08A4B)
FlightHorizonInterrupt:
    sep #$20
    pha
    phb
    lda.b #$00
    pha
    plb
    lda.w TIMEUP
    lda.w flight_view
    bmi .L1
    rep #$10
    phx
    phy
    sep #$10
    lda.b #$07
    ldx.w event_object
    ldy.w event_object+1
    sta.w BGMODE
    stx.w BG1HOFS
    sty.w BG1HOFS
    rep #$10
    ply
    plx
.L1:
    plb
    pla
    rti

; @routine C0:8A79 FlightSendColours
; WHAT IT DOES: Makes the flight flash from time to time, and switches the window for the
; shadow on when its table is ready.
; HOW: With bit 6 of $E3, in the first half of every 512 frames, the colours are
; sent again each frame: from $7E:DE00, or from $0600 whenever bit 1 or 5 of the
; frame count is set. At $2D an odd number says that the window's table is
; ready: channel 7 is set up from eight bytes in ROM to change the window from
; line to line, and the number goes up by one. If no new table has come by the
; next time the window is switched off.
; WAITS: no.
; Entry: a not used. Exit: nothing.
    %at($C08A79, $C08A79)
FlightSendColours:
    sep #$30
    bit.b flight_kind
    bvc .L3
    lda.b frame_counter+1
    bit.b #$01
    bne .L3
    lda.b frame_counter
    bmi .L3
    bit.b #$22
    bne .L1
    rep #$20
    ldx.b #$7E
    stx.w A1B7
    lda.w #$DE00
    sta.w A1T7L
    bra .L2
.L1:
    rep #$20
    ldx.b #$00
    stx.w A1B7
    lda.w #$0600
    sta.w A1T7L
.L2:
    ldx.b #$00
    stx.w CGADD
    lda.w #$2200
    sta.w DMAP7
    lda.w #$0200
    sta.w DAS7L
    ldx.b #$80
    stx.w MDMAEN
    sep #$20
.L3:
    lda.b flight_window_state
    beq .L6
    lsr a
    bcs .L4
    lda.b #$00
    sta.b flight_window_state
    sta.w W12SEL
    bra .L6
.L4:
    lda.b #$02
    sta.w W12SEL
    lda.b #$01
    sta.w TMW
    inc.b flight_window_state
    lda.b line_effect_channels
    ora.b #$80
    sta.b line_effect_channels
    ldx.b #$00
.L5:
    lda.w flight_window_channel,x
    sta.w DMAP7,x
    inx
    cpx.b #$08
    bcc .L5
    rts
.L6:
    lda.b line_effect_channels
    and.b #$7F
    sta.b line_effect_channels
    rts
