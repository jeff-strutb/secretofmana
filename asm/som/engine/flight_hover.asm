; The flight: the big thing that hovers in the sky once bit 6 of $E3 is set. Its place in the world, its
; picture, how it looks from where the flight is, and flying into it.

; @routine C2:B091 FlightHoverPushAway
; WHAT IT DOES: Sees to it that the hovering thing is not too near when the flight begins again.
; HOW: Only the distance across counts. If it is less than 128 dots the thing is set 128 dots away from the
; flight, on the side where it is.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B091, $C2B091)
FlightHoverPushAway:
    rep #$20
    lda.b world_x
    and.w #$0FFF
    sec
    sbc.w flight_hover_x
    bpl .L3
    cmp.w #$F801
    bcc .L1
    cmp.w #$FF80
    bcc .L6
    bra .L2
.L1:
    adc.w #$1000
    cmp.w #$0080
    bcs .L6
.L2:
    lda.b world_x
    clc
    adc.w #$0080
    bra .L5
.L3:
    cmp.w #$0800
    bcc .L4
    sbc.w #$1000
    eor.w #$FFFF
.L4:
    cmp.w #$0080
    bcs .L6
    lda.b world_x
    sec
    sbc.w #$0080
.L5:
    and.w #$0FFF
    sta.w flight_hover_x
.L6:
    rtl

; @routine C2:B0D7 FlightHoverPlace
; WHAT IT DOES: Gives the hovering thing a new place in the world, some way from the flight.
; HOW: The word at $0126 goes on by $37 each time and its low byte makes the distance: 0 to 127 dots
; forward or 1 to 128 back across, 256 to 383 dots back down. The carry of each sum goes on into the next
; one, which moves the place by a dot now and then.
; WAITS: no.
; Entry: the carry flag. Exit: nothing.
    %at($C2B0D7, $C2B0D7)
FlightHoverPlace:
    rep #$20
    lda.w flight_hover_mix
    adc.w #$0037
    sta.w flight_hover_mix
    and.w #$00FF
    cmp.w #$0080
    bcc .L1
    eor.w #$FF7F
.L1:
    adc.b world_x
    and.w #$0FFF
    sta.w flight_hover_x
    lda.w flight_hover_mix
    and.w #$007F
    ora.w #$0100
    eor.w #$FFFF
    adc.b world_y
    and.w #$0FFF
    sta.w flight_hover_y
    rtl

; @routine C2:B10A FlightHoverUpdate
; WHAT IT DOES: Moves and draws the hovering thing, and lets the flight enter it.
; HOW: Out of sight, the count at $CF runs back and $BE and $BF are cleared. In sight, the distance picks
; one of eight pictures. While the flight is at it, $CF counts up; from $5B on $BF counts instead, and
; when that has gone round, the game goes on in the square of the world the thing leads to. As long as
; $BF is not zero a second picture is drawn above the first, that moves away as $BF grows; from
; $80 on the screen goes dark too. Select counts as pressed at once if bit 7 of $F2 is set.
; WAITS: as the main loop of the map does, when the thing is entered.
; Entry: where in the table of sprites to go on. Exit: the same, behind the sprites added.
    %at($C2B10A, $C2B10A)
FlightHoverUpdate:
    rep #$10
    sep #$20
    lda.b second_x_tile_or_flight_show
    bne .L1
    lda.b flight_kind
    bit.b #$40
    bne .L2
.L1:
    rtl
.L2:
    lda.b frame_counter
    and.b #$FF
    bne .L3
    lda.b frame_counter+1
    lsr a
    bcs .L3
    lda.b flight_creature_lift
    bne .L3
    lda.b flight_hover_drift_way
    clc
    adc.b #$4B
    sta.b flight_hover_drift_way
    and.b #$3F
    sta.b second_wrap_or_hover_drift
.L3:
    lda.b second_wrap_or_hover_drift
    beq .L8
    dec.b second_wrap_or_hover_drift
    rep #$20
    lda.w flight_hover_x
    bit.b second_wrap_or_hover_drift
    bvc .L4
    clc
    adc.w #$0006
    bra .L5
.L4:
    sec
    sbc.w #$0006
.L5:
    and.w #$0FFF
    sta.w flight_hover_x
    lda.w flight_hover_y
    bit.b second_wrap_or_hover_drift
    bmi .L6
    clc
    adc.w #$0006
    bra .L7
.L6:
    sec
    sbc.w #$0006
.L7:
    and.w #$0FFF
    sta.w flight_hover_y
    sep #$20
.L8:
    phy
    lda.b #$D0
    sta.b scratch_k+1
    rep #$20
    lda.w flight_hover_x
    sta.b scratch_m
    lda.w flight_hover_y
    sta.b scratch_o
    jsr.w FlightHoverProject
    ply
    bcc .L10
    sep #$20
    stz.b hero_change_turn
    stz.b arrival_plane_or_entering
    lda.b flight_creature_lift
    beq .L9
    dec.b flight_creature_lift
.L9:
    rtl
.L10:
    rep #$20
    and.w #$0007
    asl a
    tax
    lda.l mirror(flight_hover_pictures,2),x
    tax
    lda.b scratch_m
    bpl .L11
    eor.w #$FFFF
.L11:
    cmp.w #$0040
    bcs .L14
    lda.b scratch_o
    bpl .L12
    eor.w #$FFFF
.L12:
    cmp.w #$0040
    bcs .L14
    sep #$20
    lda.b flight_height
    cmp.b #$B8
    bcc .L14
    lda.b flight_creature_lift
    inc a
    cmp.b #$5C
    bcc .L13
    lda.b arrival_plane_or_entering
    adc.b #$00
    sta.b arrival_plane_or_entering
    bne .L15
    lda.b #$01
    sta.b map_arrival_kind
    lda.b #$80
    tsb.b flight_view
    ldx.w #$01FF
    txs
    rep #$30
    lda.w #$000A
    jml low(FlightEnterSquare)
.L13:
    inc.b flight_creature_lift
    bra .L15
.L14:
    sep #$20
    lda.b flight_creature_lift
    beq .L15
    dec.b flight_creature_lift
.L15:
    lda.b #$80
    tsb.b hero_change_turn
    bit.b flight_view
    bpl .L16
    lda.b #$10
    tsb.b pads_pressed
.L16:
    sep #$20
    lda.l hover_pictures_bank,x
    inx
    sta.b scratch_c
    sta.b scratch_e
    stz.b scratch_d
    jsr.w FlightHoverPieces
    sep #$20
    lda.b arrival_plane_or_entering
    beq .L18
    bpl .L17
    lsr a
    lsr a
    lsr a
    and.b #$0F
    eor.b #$0F
    sta.b screen_brightness
    lda.b #$7F
.L17:
    asl a
    sta.w WRMPYA
    lda.b scratch_i+1
    adc.b #$20
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYH
    adc.b #$E4
    sta.b scratch_i+1
    rep #$20
    lda.b frame_counter
    lsr a
    and.w #$0006
    tax
    lda.l mirror(flight_hover_blinks,2),x
    tax
    lda.w #$0002
    sta.b scratch_c
    jsr.w FlightHoverPieces
.L18:
    rtl

; @routine C2:B247 FlightHoverPieces
; WHAT IT DOES: Puts the pieces of a picture into the table of sprites.
; HOW: Four bytes a piece: a signed shift down and one across, then the tile with its attributes. The middle
; is at $08 across and $09 down. Pieces that would leave the screen are left out. After a piece that is
; drawn the count is taken down as a word, $02 and $03, after one left out as a byte: $03 must be 0, or the
; loop goes on past the last piece.
; WAITS: no.
; Entry: the address of the first piece in bank C2, the place in the table of sprites, the number of pieces
; in $02 with 0 in $03. Exit: the place behind the last sprite.
    %at($C2B247, $C2B247)
FlightHoverPieces:
    sep #$20
    lda.l hover_pictures_bank,x
    bpl .L1
    clc
    adc.b scratch_i+1
    bcc .L5
    bcs .L2
.L1:
    clc
    adc.b scratch_i+1
    bcs .L5
.L2:
    xba
    lda.l hover_pictures_bank+1,x
    bpl .L3
    clc
    adc.b scratch_i
    bcc .L5
    bcs .L4
.L3:
    clc
    adc.b scratch_i
    bcs .L5
.L4:
    rep #$20
    sta.w sprite_table,y
    lda.l hover_pictures_bank+2,x
    sta.w sprite_table+2,y
    iny
    iny
    iny
    iny
.L5:
    inx
    inx
    inx
    inx
    dec.b scratch_c
    bne FlightHoverPieces
    rts

; @routine C2:B287 FlightHoverProject
; WHAT IT DOES: Finds where on the screen a thing in the world appears to the flight, and how far it is.
; HOW: The distance, taken the shorter way round the world, is turned by the heading at $F6: the table at
; $C0:FD22 has the sines of a quarter circle, bits 0 and 1 of $F7 tell the quarter. A sine of a whole 1
; needs no product. In the turned distance $02 is to the side and $04 ahead, negative in front. Only what
; is 8 to 511 dots ahead and less than 336 to the side can be seen. Then side by depth, and the
; difference of the heights by depth, give the place on the screen.
; WAITS: no.
; Entry: the place in $0C and $0E, the height in $0B. Exit: carry set if it cannot be seen; otherwise the
; size of the picture, 0 far to 7 near, the place on the screen in $08 and $09, and the distances in $0C
; and $0E.
    %at($C2B287, $C2B287)
FlightHoverProject:
    rep #$30
    lda.b world_x
    and.w #$0FFF
    sta.b scratch_a
    lda.b world_y
    and.w #$0FFF
    sta.b scratch_c
    lda.b scratch_m
    sec
    sbc.b scratch_a
    bpl .L1
    cmp.w #$F801
    bcs .L2
    adc.w #$1000
    bra .L2
.L1:
    cmp.w #$0800
    bcc .L2
    sbc.w #$1000
.L2:
    sta.b scratch_m
    lda.b scratch_o
    sec
    sbc.b scratch_c
    bpl .L3
    cmp.w #$F801
    bcs .L4
    adc.w #$1000
    bra .L4
.L3:
    cmp.w #$0800
    bcc .L4
    sbc.w #$1000
.L4:
    sta.b scratch_o
    lda.b flight_heading
    and.w #$00FF
    asl a
    tay
    eor.w #$01FE
    inc a
    inc a
    tax
    lda.w #$0100
    bit.b flight_heading
    beq .L5
    phy
    phx
    ply
    plx
.L5:
    lda.w quarter_sine,y
    sta.b scratch_c
    lda.w quarter_sine,x
    sta.b scratch_e
    sep #$20
    lda.b scratch_d
    beq .L6
    lda.b scratch_e
    sta.w WRMPYA
    jsr.w FlightHoverTimesCosine
    ldx.b scratch_m
    stx.b scratch_a
    ldx.b scratch_o
    stx.b scratch_e
    bra .L8
.L6:
    lda.b scratch_f
    beq .L7
    lda.b scratch_c
    sta.w WRMPYA
    jsr.w FlightHoverTimesSine
    ldx.b scratch_m
    stx.b scratch_c
    ldx.b scratch_o
    stx.b scratch_g
    bra .L8
.L7:
    lda.b scratch_e
    sta.w WRMPYA
    ldy.b scratch_c
    jsr.w FlightHoverTimesCosine
    tya
    sta.w WRMPYA
    jsr.w FlightHoverTimesSine
.L8:
    rep #$20
    lda.b flight_heading+1
    lsr a
    bcc .L10
    lsr a
    bcs .L9
    lda.b scratch_c
    clc
    adc.b scratch_e
    eor.w #$FFFF
    inc a
    sta.b scratch_c
    lda.b scratch_a
    sec
    sbc.b scratch_g
    bra .L12
.L9:
    lda.b scratch_c
    clc
    adc.b scratch_e
    sta.b scratch_c
    lda.b scratch_g
    sec
    sbc.b scratch_a
    bra .L12
.L10:
    lsr a
    bcc .L11
    lda.b scratch_e
    sec
    sbc.b scratch_c
    sta.b scratch_c
    lda.b scratch_g
    clc
    adc.b scratch_a
    eor.w #$FFFF
    inc a
    bra .L12
.L11:
    lda.b scratch_c
    sec
    sbc.b scratch_e
    sta.b scratch_c
    lda.b scratch_g
    clc
    adc.b scratch_a
.L12:
    sta.b scratch_e
    bmi .L14
.L13:
    sec
    rts
.L14:
    eor.w #$FFFF
    inc a
    cmp.w #$0200
    bcs .L13
    cmp.w #$0008
    bcc .L13
    lsr a
    sta.b scratch_i+1
    lda.b scratch_c
    bpl .L15
    eor.w #$FFFF
    inc a
.L15:
    cmp.w #$0150
    bcs .L13
    lsr a
    sta.b scratch_a
    lsr a
    lsr a
    eor.w #$FFFF
    sec
    adc.b scratch_a
    xba
    sta.w WRDIVL
    sep #$20
    lda.b scratch_i+1
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    adc.b scratch_i+1
    sta.w WRDIVB
    rep #$20
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
    cmp.w #$0080
    bcs .L13
    sep #$20
    clc
    bit.b scratch_d
    bpl .L16
    eor.b #$FF
.L16:
    adc.b #$80
    sta.b scratch_i
    stz.b scratch_k
    lda.b flight_height
    sec
    sbc.b scratch_k+1
    bcs .L17
    eor.b #$FF
    inc a
    dec.b scratch_k
.L17:
    stz.w WRDIVL
    lsr a
    lsr a
    lsr a
    sta.w WRDIVH
    lda.b scratch_i+1
    sta.w WRDIVB
    rep #$20
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
    cmp.w #$0080
    bcc .L19
.L18:
    sec
    rts
.L19:
    sep #$20
    bit.b scratch_k
    bpl .L20
    eor.b #$FF
    clc
    adc.w ground_line_tables
    bmi .L18
    bra .L21
.L20:
    clc
    adc.w ground_line_tables
    bcs .L18
.L21:
    sec
    sbc.b #$20
    bcc .L18
    xba
    lda.b scratch_i+1
    xba
    sta.b scratch_i+1
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    eor.b #$07
    clc
    rts

; @routine C2:B435 FlightHoverTimesSine
; WHAT IT DOES: Multiplies both distances with the first factor of the turn.
; HOW: The factor is in the hardware already. $0E goes to $04, $0C to $00.
; WAITS: no.
; Entry: the factor in WRMPYA, the distances in $0C and $0E. Exit: the products in $04 and $00.
    %at($C2B435, $C2B435)
FlightHoverTimesSine:
    ldx.b scratch_o
    jsr.w FlightHoverTimes
    stx.b scratch_e
    ldx.b scratch_m
    jsr.w FlightHoverTimes
    stx.b scratch_a
    rts

; @routine C2:B444 FlightHoverTimesCosine
; WHAT IT DOES: Multiplies both distances with the second factor of the turn.
; HOW: The factor is in the hardware already. $0C goes to $02, $0E to $06.
; WAITS: no.
; Entry: the factor in WRMPYA, the distances in $0C and $0E. Exit: the products in $02 and $06.
    %at($C2B444, $C2B444)
FlightHoverTimesCosine:
    ldx.b scratch_m
    jsr.w FlightHoverTimes
    stx.b scratch_c
    ldx.b scratch_o
    jsr.w FlightHoverTimes
    stx.b scratch_g
    rts

; @routine C2:B453 FlightHoverTimes
; WHAT IT DOES: Multiplies a signed distance with a factor in 256ths.
; HOW: The size is multiplied a byte at a time; of the low byte's product only the high byte counts. The sign
; is put back at the end.
; WAITS: no.
; Entry: the distance, whether it is negative, the factor in WRMPYA. Exit: the product.
    %at($C2B453, $C2B453)
FlightHoverTimes:
    bpl .L1
    txa
    eor.b #$FF
    clc
    adc.b #$01
    sta.w WRMPYB
    phx
    pla
    stz.b scratch_b
    lda.w RDMPYH
    sta.b scratch_a
    pla
    eor.b #$FF
    adc.b #$00
    sta.w WRMPYB
    clc
    rep #$20
    lda.b scratch_a
    adc.w RDMPYL
    eor.w #$FFFF
    inc a
    tax
    sep #$20
    rts
.L1:
    txa
    sta.w WRMPYB
    phx
    pla
    stz.b scratch_b
    lda.w RDMPYH
    sta.b scratch_a
    pla
    sta.w WRMPYB
    clc
    rep #$20
    lda.b scratch_a
    adc.w RDMPYL
    tax
    sep #$20
    rts

; @routine C2:B75E FlightHoverLoad
; WHAT IT DOES: Loads the tiles and the colours of the hovering thing.
; HOW: 16 tiles go by DMA to $7800 of the video memory, 16 colours into the last row of sprite colours in
; work RAM. During the flights that go by themselves only the ones in circles need them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B75E, $C2B75E)
FlightHoverLoad:
    sep #$20
    lda.b second_x_tile_or_flight_show
    beq .L1
    lda.b flight_kind
    and.b #$06
    beq .L3
.L1:
    rep #$10
    lda.b #$80
    sta.w VMAIN
    ldx.w #$7800
    stx.w VMADDL
    ldx.w #$1801
    stx.w DMAP7
    ldx.w #$B8D6
    stx.w A1T7L
    lda.b #$C2
    sta.w A1B7
    ldx.w #$0200
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #$001E
    rep #$20
.L2:
    lda.l mirror(flight_hover_colours,2),x
    sta.w sprite_palettes+226,x
    dex
    dex
    bpl .L2
.L3:
    rtl
