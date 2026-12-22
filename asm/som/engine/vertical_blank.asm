; The interrupts on a map: what is sent to the screen in each vertical blank.

; @routine C0:C0A8 ScreenVerticalBlank
; WHAT IT DOES: The interrupt of the vertical blank on a map: brings the screen up
; to date.
; HOW: Switches the screen and the line effects off. The colours are sent when a
; frame is ready, when they are asked for, or always while a text window shades
; the lines; $2A chooses the second set of colours at $BE00. When the shading has
; just ended, the first seven colours are put back. Then come the sprites, and
; for a finished frame the map's edges, what C0C238 sends, the objects' tiles and
; the scrolling. At the end $EC is cleared, which lets the main loop go on.
; Nothing calls it: the jump at $0100 leads here.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0C0A8, $C0C0A8)
ScreenVerticalBlank:
    rep #$30
    pha
    phx
    phy
    phd
    phb
    lda.w #$0000
    tcd
    sep #$20
    pha
    plb
    lda.w RDNMI
    lda.b #$8F
    sta.w INIDISP
    stz.w HDMAEN
    lda.b map_screen_mode
    bit.b #$04
    beq .L1
    sta.w BGMODE
    lda.b map_main_screens
    sta.w TM
.L1:
    lda.w text_status
    bit.b #$20
    bne .L3
    lda.w door_number
    ora.w door_number+1
    beq .L2
    lda.b #$03
    trb.b line_effect_channels
    beq .L2
    jsr.w ScreenRestoreTextColours
    bra .L3
.L2:
    lda.b blank_wanted
    bit.b #$05
    beq .L5
.L3:
    lda.b #$00
    sta.w CGADD
    ldx.w #$0600
    lda.b colour_shift_mode
    beq .L4
    ldx.w #$BE00
.L4:
    stx.w A1T7L
    ldx.w #$2200
    stx.w DMAP7
    lda.b #$7E
    sta.w A1B7
    ldx.w #$0200
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
.L5:
    lda.b #$09
    bit.b blank_wanted
    beq .L6
    ldx.w #$0000
    stx.w OAMADDL
    ldx.w #$0800
    stx.w A1T7L
    ldx.w #$0400
    stx.w DMAP7
    stz.w A1B7
    ldx.w #$0220
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
.L6:
    lda.b #$01
    bit.b blank_wanted
    beq .L7
    rep #$20
    inc.b frame_counter
    jsr.w MapSendEdges
    jsr.w ScreenSendMapParts
    jsl low(ScreenSendObjectTiles)
    jsr.w ScreenSetScroll
.L7:
    jsr.w ScreenServeText
    sep #$20
    lda.b line_effect_channels
    sta.w HDMAEN
    lda.b screen_brightness
    sta.w INIDISP
    lda.b #$FF
    trb.b blank_wanted
    rep #$30
    plb
    pld
    ply
    plx
    pla
    rti

; @routine C0:C170 ScreenSetScroll
; WHAT IT DOES: Sets the scrolling of the three layers.
; HOW: The shaking in $5E (across) and $5F (down) turns bit 1 of the first layer's
; scroll round by its own bit 1; a second layer that scrolls is shaken by bit 2.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0C170, $C0C170)
ScreenSetScroll:
    sep #$20
    lda.b flight_slowness_or_shake_x
    and.b #$02
    eor.b layer_1_shown_x
    sta.w BG1HOFS
    lda.b layer_1_shown_x+1
    sta.w BG1HOFS
    lda.b flight_facing_or_shake_y
    and.b #$02
    eor.b layer_1_shown_y
    sta.w BG1VOFS
    lda.b layer_1_shown_y+1
    sta.w BG1VOFS
    lda.b layer_2_scrolls
    bne .L1
    lda.b layer_2_shown_x
    sta.w BG2HOFS
    lda.b layer_2_shown_x+1
    sta.w BG2HOFS
    lda.b layer_2_shown_y
    bra .L2
.L1:
    lda.b flight_slowness_or_shake_x
    and.b #$04
    lsr a
    eor.b layer_2_shown_x
    sta.w BG2HOFS
    lda.b layer_2_shown_x+1
    sta.w BG2HOFS
    lda.b flight_facing_or_shake_y
    and.b #$04
    lsr a
    eor.b layer_2_shown_y
.L2:
    sta.w BG2VOFS
    stz.w BG2VOFS
    lda.b text_or_ground_scroll_x
    sta.w BG3HOFS
    lda.b text_or_ground_scroll_x+1
    sta.w BG3HOFS
    lda.b text_or_ground_scroll_y
    sta.w BG3VOFS
    stz.w BG3VOFS
    rts

; @routine C0:C1CF ScreenLineInterrupt
; WHAT IT DOES: The interrupt at a line of the picture: from there on the status
; line's layer is shown with the sprites, whatever the map uses above.
; HOW: Mode 1 with the third layer in front, and only that layer and the sprites
; switched on. Nothing calls it: the jump at $0104 leads here.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0C1CF, $C0C1CF)
ScreenLineInterrupt:
    sep #$20
    phb
    pha
    lda.b #$00
    pha
    plb
    lda.w TIMEUP
    lda.b #$09
    sta.w BGMODE
    lda.b #$14
    sta.w TM
    pla
    plb
    rti

; @routine C0:C1E7 ScreenServeText
; WHAT IT DOES: Sends new tiles of a text and starts the shading of its window.
; HOW: The shading is two line effect channels: the first writes the number of a
; colour from the table at $05DB, the second the colour itself through the table
; at $05D0 and pointers into bank 7E. They are set up once, while they are not
; among the channels in $2C, and only when $010E is not 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0C1E7, $C0C1E7)
ScreenServeText:
    sep #$20
    lda.b #$04
    bit.w text_status
    beq .L1
    jsl TextDoorScreenUpdate
.L1:
    sep #$20
    lda.w text_status
    and.b #$20
    bne .L3
.L2:
    rts
.L3:
    lda.b line_effect_channels
    and.b #$03
    bne .L2
    rep #$20
    lda.w door_number
    beq .L2
    lda.w #$05D0
    sta.w A1T1L
    lda.w #$05DB
    sta.w A1T0L
    sta.w A2A0L
    lda.w #$2242
    sta.w DMAP1
    lda.w #$2100
    sta.w DMAP0
    sep #$20
    stz.w A1B0
    stz.w A1B1
    lda.b #$7E
    sta.w DASB1
    lda.b #$03
    tsb.b line_effect_channels
    rts

; @routine C0:C238 ScreenSendMapParts
; WHAT IT DOES: Sends the small things that change on a map: the heroes' status
; lines, a column of the logo, and the animated and moving tiles.
; HOW: Each status line is seven bytes from its place in $0A55 and its like, not
; shown when that is 0. The logo's column goes while $52 is not 0. Bit 7 of $90 and
; of $9A say that tiles are ready. $9A keeps the number of moving tiles, whose
; records of 16 bytes are at $7F:8200 and $7F:8300; were the number 0 with bit 7
; set, the count would run through 256.
; WAITS: no; to be called in the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C0C238, $C0C238)
ScreenSendMapParts:
    rep #$10
    sep #$20
    lda.b #$5B
    xba
    stz.w VMAIN
    lda.w status_line_place
    beq .L1
    tax
    stx.w VMADDL
    lda.w recharge_tiles+6
    sta.w VMDATAL
    lda.w recharge_tiles+7
    sta.w VMDATAL
    lda.w recharge_tiles
    sta.w VMDATAL
    lda.w recharge_tiles+1
    sta.w VMDATAL
    lda.w recharge_tiles+2
    sta.w VMDATAL
    lda.w recharge_tiles+3
    sta.w VMDATAL
    lda.w recharge_tiles+4
    sta.w VMDATAL
.L1:
    lda.w recharge_tiles+21
    beq .L2
    tax
    stx.w VMADDL
    lda.w recharge_tiles+22
    sta.w VMDATAL
    lda.w recharge_tiles+23
    sta.w VMDATAL
    lda.w recharge_tiles+16
    sta.w VMDATAL
    lda.w recharge_tiles+17
    sta.w VMDATAL
    lda.w recharge_tiles+18
    sta.w VMDATAL
    lda.w recharge_tiles+19
    sta.w VMDATAL
    lda.w recharge_tiles+20
    sta.w VMDATAL
.L2:
    lda.w recharge_tiles+37
    beq .L3
    tax
    stx.w VMADDL
    lda.w recharge_tiles+38
    sta.w VMDATAL
    lda.w recharge_tiles+39
    sta.w VMDATAL
    lda.w recharge_tiles+32
    sta.w VMDATAL
    lda.w recharge_tiles+33
    sta.w VMDATAL
    lda.w recharge_tiles+34
    sta.w VMDATAL
    lda.w recharge_tiles+35
    sta.w VMDATAL
    lda.w recharge_tiles+36
    sta.w VMDATAL
.L3:
    lda.b logo_stage
    beq .L4
    lda.b #$81
    sta.w VMAIN
    ldx.w #$1801
    stx.w DMAP7
    lda.b #$7F
    sta.w A1B7
    ldx.w #$FF00
    stx.w A1T7L
    ldx.b row_from_or_logo_column_to
    stx.w VMADDL
    lda.b #$18
    sta.w DAS7L
    lda.b #$80
    sta.w MDMAEN
.L4:
    sep #$30
    lda.b map_pictures_state_or_scale
    bpl .L5
    and.b #$7F
    sta.b map_pictures_state_or_scale
    rep #$20
    ldx.b #$80
    stx.w VMAIN
    lda.b picture_part_from
    beq .L5
    sta.w A1T7L
    ldx.b #$DC
    stx.w A1B7
    lda.b picture_part_to_or_heading
    sta.w VMADDL
    lda.w #$0080
    sta.w DAS7L
    lda.w #$1801
    sta.w DMAP7
    ldx.b #$80
    stx.w MDMAEN
.L5:
    sep #$30
    lda.b moving_tiles
    bmi .L6
    rts
.L6:
    and.b #$0F
    sta.b moving_tiles
    tay
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    lda.b #$7F
    sta.w A1B7
    lda.b #$80
    sta.w VMAIN
    ldx.b #$00
.L7:
    lda.l moving_tile_send,x
    bne .L9
.L8:
    txa
    clc
    adc.b #$10
    tax
    dey
    bne .L7
    rts
.L9:
    lda.l moving_tile_kind,x
    cmp.b #$08
    bcs .L11
    cmp.b #$02
    bcc .L10
    cmp.b #$04
    bcs .L10
    rep #$20
    lda.l moving_row_target_1,x
    sta.w VMADDL
    lda.l moving_row_word_1,x
    sta.w VMDATAL
    lda.l moving_row_target_2,x
    sta.w VMADDL
    lda.l moving_row_word_2,x
    sta.w VMDATAL
    sep #$20
    bra .L8
.L10:
    cmp.b #$04
    beq .L12
    cmp.b #$05
    beq .L12
    rep #$20
    lda.l moving_tile_target,x
    sta.w VMADDL
    lda.l moving_tile_source,x
    sta.w A1T7L
    lda.w #$0020
    sta.w DAS7L
    sep #$20
    lda.b #$80
    sta.w MDMAEN
    bra .L8
.L11:
    cmp.b #$0A
    beq .L13
    cmp.b #$0B
    beq .L13
    cmp.b #$0D
    beq .L13
.L12:
    rep #$20
    lda.l moving_tile_source,x
    sta.w A1T7L
    lda.l moving_tile_target,x
    sta.w VMADDL
    lda.w #$0040
    sta.w DAS7L
    sep #$20
    lda.b #$80
    sta.w MDMAEN
    jmp.w .L8
.L13:
    rep #$20
    lda.l moving_row_target_1,x
    sta.w VMADDL
    lda.l moving_row_word_1,x
    sta.w VMDATAL
    lda.l moving_row_target_2,x
    sta.w VMADDL
    lda.l moving_row_word_2,x
    sta.w VMDATAL
    lda.l moving_row_target_3,x
    sta.w VMADDL
    lda.l moving_row_word_3,x
    sta.w VMDATAL
    lda.l moving_row_target_4,x
    sta.w VMADDL
    lda.l moving_row_word_4,x
    sta.w VMDATAL
    sep #$20
    jmp.w .L8

; @routine C0:C42C ScreenRestoreTextColours
; WHAT IT DOES: Puts back the first seven colours after a text window has shaded
; them.
; HOW: Colours 1 to 7 from the kept set at $DE00 to the shown one at $0600.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0C42C, $C0C42C)
ScreenRestoreTextColours:
    phb
    lda.b #$7E
    pha
    plb
    ldx.w map_colours+2
    stx.w screen_palettes+2
    ldx.w map_colours+4
    stx.w screen_palettes+4
    ldx.w map_colours+6
    stx.w screen_palettes+6
    ldx.w map_colours+8
    stx.w screen_palettes+8
    ldx.w map_colours+10
    stx.w screen_palettes+10
    ldx.w map_colours+12
    stx.w screen_palettes+12
    ldx.w map_colours+14
    stx.w screen_palettes+14
    plb
    rts
