; The text window during the flight, where there is no layer for text: it is made of sprite tiles.

; @routine C0:0261 WindowFlightStart
; WHAT IT DOES: First step of drawing the window in the flight, and of clearing its inside.
; HOW: Sets the place in video memory and the length of the letters' transfer, works out where the skin's
; list of frame tiles (30 bytes a skin) and its background tiles (128 bytes a pattern) begin, and loads
; the colours.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte), and Y as the loading of the colours leaves it.
    %at($C00261, $C00261)
WindowFlightStart:
    jsr.w WindowLoadPlace
    lda.b #$04
    sta.w status_level_shown
    rep #$20
    lda.w #$0100
    sta.w text_vram_words
    ldx.w #$6480
    lda.w window_clears_inside
    and.w #$00FF
    beq .L1
    ldx.w #$6580
.L1:
    stx.w text_vram_next
    lda.w window_skin
    and.w #$00FF
    asl a
    sta.w menu_scratch
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.w menu_scratch
    sta.w menu_third_work_word
    lda.w window_skin
    and.w #$00FF
    tax
    lda.w skin_backgrounds,x
    and.w #$00FF
    xba
    lsr a
    sta.w menu_work_word
    sep #$20
    jsr.w WindowFlightLoadColours
    lda.b #$49
    jsr.w TextAskScreenUpdate
    stz.w window_strip_turn
    stz.w window_work_byte
    inc.w window_open_step
    rts

; @routine C0:02BD WindowFlightFrameRow
; WHAT IT DOES: Draws one half of the frame's top or bottom row in the flight.
; HOW: The skin's list of tiles is read forwards for the left half and backwards, mirrored, for the right;
; the bottom row is upside down. The message window has an empty tile at its outer end. After the last
; strip of the left half the list is turned round.
; WAITS: no.
; Entry: nothing. Exit: Y, the low byte of the end of the tiles.
    %at($C002BD, $C002BD)
WindowFlightFrameRow:
    lda.w window_columns
    lsr a
    adc.b #$00
    inc a
    sta.w window_columns_left
    ldx.w menu_third_work_word
    stx.w menu_second_work_word
    ldx.w #$0000
    ldy.w #$0000
    lda.w window_kind
    cmp.b #$01
    bne .L1
    lda.w window_open_step
    cmp.b #$05
    bcs .L1
    jsr.w WindowFlightEmptyTile
.L1:
    lda.b #$00
    xba
    lda.w window_open_step
    cmp.b #$01
    beq .L2
    cmp.b #$05
    beq .L2
    lda.b #$02
    xba
.L2:
    xba
    tsb.w window_strip_turn
    lda.b #$FF
    sta.w menu_count_inner
    jsr.w WindowFlightFrameTiles
    lda.w window_open_step
    cmp.b #$05
    bcc .L3
    tyx
    jsr.w WindowFlightEmptyTile
.L3:
    jsr.w WindowSetStripLength
    rep #$20
    lda.w #$0180
    sta.l bank0(text_vram_row_step)
    lda.w window_open_step
    and.w #$00FF
    dec a
    asl a
    tax
    lda.l flight_strip_vram,x
    sta.l bank0(window_tiles_vram)
    sep #$20
    lda.b #$07
    jsr.w TextAskScreenUpdate
    lda.w window_open_step
    cmp.b #$04
    bne .L4
    ldx.w menu_second_work_word
    dex
    dex
    stx.w menu_third_work_word
    lda.b #$01
    sta.w window_strip_turn
.L4:
    inc.w window_open_step
    rts

; @routine C0:0348 WindowFlightInside
; WHAT IT DOES: Draws one half of two rows of the window's inside in the flight, with the side of the frame.
; HOW: The left half is an empty tile (only for the message window), the side tile and the background; the
; right half is the background, the side tile and an empty tile. The place in the list of frame tiles is
; put aside meanwhile. When the inside is only being cleared the strips are counted differently and go to
; other places in video memory.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte), and Y the low byte of the end of the tiles.
    %at($C00348, $C00348)
WindowFlightInside:
    ldx.w #$0000
    ldy.w #$0000
    lda.w window_kind
    cmp.b #$01
    bne .L3
    lda.w window_clears_inside
    beq .L1
    lda.w window_open_step
    cmp.b #$03
    bcs .L3
    bra .L2
.L1:
    lda.w window_open_step
    cmp.b #$05
    bcs .L3
.L2:
    jsr.w WindowFlightEmptyTile
.L3:
    ldx.w menu_second_work_word
    phx
    lda.w window_clears_inside
    beq .L4
    lda.w window_open_step
    cmp.b #$03
    bcs .L6
    bra .L5
.L4:
    lda.w window_open_step
    cmp.b #$05
    bcs .L6
.L5:
    jsr.w WindowFlightSideTile
.L6:
    lda.w window_columns
    lsr a
    adc.b #$00
    sta.w window_columns_left
    ldx.w window_pattern_from
    stx.w menu_second_work_word
    stz.w window_work_byte
    stz.w menu_count_inner
    jsr.w WindowFlightBackground
    lda.w window_clears_inside
    beq .L7
    lda.w window_open_step
    cmp.b #$03
    bcc .L9
    bra .L8
.L7:
    lda.w window_open_step
    cmp.b #$05
    bcc .L9
.L8:
    jsr.w WindowFlightSideTile
    tyx
    jsr.w WindowFlightEmptyTile
.L9:
    plx
    stx.w menu_second_work_word
    jsr.w WindowSetStripLength
    rep #$20
    lda.w window_open_step
    and.w #$00FF
    dec a
    asl a
    tax
    lda.l flight_strip_vram,x
    sta.l bank0(window_tiles_vram)
    sep #$20
    lda.w window_clears_inside
    beq .L11
    lda.w window_open_step
    cmp.b #$02
    bne .L10
    lda.b #$01
    tsb.w window_strip_turn
.L10:
    rep #$20
    lda.w window_open_step
    and.w #$00FF
    dec a
    asl a
    tax
    lda.l flight_clear_vram,x
    sta.l bank0(window_tiles_vram)
    lda.w #$0180
    sta.l bank0(text_vram_row_step)
.L11:
    sep #$20
    lda.b #$07
    jsr.w TextAskScreenUpdate
    inc.w window_open_step
    rts

; @routine C0:040F WindowFlightPause
; WHAT IT DOES: A step of the window in the flight that only lets a frame go by.
; HOW: Goes on to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0040F, $C0040F)
WindowFlightPause:
    inc.w window_open_step
    rts

; @routine C0:0413 WindowFlightSideTile
; WHAT IT DOES: Makes the picture of one tile of the frame's side.
; HOW: The side tiles stand behind the lists of the eight skins, eight bytes a skin; the first one is used.
; WAITS: no.
; Entry: Y the place in the tile buffer. Exit: Y the place behind the tile.
    %at($C00413, $C00413)
WindowFlightSideTile:
    rep #$20
    lda.w window_skin
    and.w #$00FF
    asl a
    asl a
    asl a
    clc
    adc.w #$00F0
    sta.w menu_second_work_word
    sep #$20
    lda.b #$FF
    sta.w menu_count_inner
    lda.b #$01
    sta.w window_columns_left
    jsr.w WindowFlightFrameTiles
    rts

; @routine C0:0435 WindowFlightEmptyTile
; WHAT IT DOES: Puts an empty tile in the buffer.
; HOW: 32 bytes of zero, or three tiles' worth if the window's number were 3, which it never is.
; WAITS: no.
; Entry: X the place in the tile buffer. Exit: Y the place behind the tile.
    %at($C00435, $C00435)
WindowFlightEmptyTile:
    lda.b #$20
    xba
    lda.w window_kind
    cmp.b #$03
    bne .L1
    lda.b #$60
    xba
.L1:
    xba
.L2:
    stz.w window_tile_buffer,x
    inx
    dec a
    bne .L2
    txy
    rts

; @routine C0:044C WindowFlightBackground
; WHAT IT DOES: Makes the pictures of a run of background tiles.
; HOW: The first tile of the pattern that belongs to the skin, over and over, $A164 times.
; WAITS: no.
; Entry: Y the place in the tile buffer. Exit: Y the place behind the tiles.
    %at($C0044C, $C0044C)
WindowFlightBackground:
    rep #$20
    lda.w #$0400
    clc
    adc.w menu_work_word
    tax
    sep #$20
    jsr.w WindowFlightTile
    lda.b #$00
    xba
    dec.w window_columns_left
    beq .L1
    rep #$20
    lda.w #$0400
    clc
    adc.w menu_work_word
    tax
    sep #$20
    jsr.w WindowFlightTile
    dec.w window_columns_left
    bne WindowFlightBackground
.L1:
    rts

; @routine C0:0478 WindowFlightFrameTiles
; WHAT IT DOES: Makes the pictures of a run of frame tiles from the skin's list.
; HOW: Each entry is a tile of the window map. Its two flip bits, turned over by those of the strip, say
; how the picture is turned; its number less $10 is the tile among the skin's eight. The left half goes
; forwards through the list, the right half backwards.
; WAITS: no.
; Entry: Y the place in the tile buffer. Exit: Y the place behind the tiles.
    %at($C00478, $C00478)
WindowFlightFrameTiles:
    lda.w window_strip_turn
    sta.w window_work_byte
    ldx.w menu_second_work_word
    lda.l skin_frame_row+1,x
    clc
    rol a
    rol a
    rol a
    and.b #$03
    eor.w window_work_byte
    sta.w window_work_byte
    lda.b #$00
    xba
    lda.l skin_frame_row,x
    pha
    lda.w window_open_step
    cmp.b #$05
    bcs .L1
    inx
    inx
    bra .L2
.L1:
    dex
    dex
.L2:
    stx.w menu_second_work_word
    pla
    rep #$20
    sec
    sbc.w #$0010
    sta.w menu_scratch
    lda.w window_skin
    and.w #$00FF
    asl a
    asl a
    asl a
    clc
    adc.w menu_scratch
    asl a
    asl a
    asl a
    asl a
    tax
    sep #$20
    jsr.w WindowFlightTile
    dec.w window_columns_left
    bne WindowFlightFrameTiles
    rts

; @routine C0:04D0 WindowFlightTile
; WHAT IT DOES: Makes the picture of one tile, turned as $A16D says.
; HOW: Four routines in a table: as it is, mirrored, upside down, and both.
; WAITS: no.
; Entry: X the place among the skins' tiles, Y the place in the tile buffer. Exit: Y the place behind it.
    %at($C004D0, $C004D0)
WindowFlightTile:
    lda.b #$00
    xba
    lda.w window_work_byte
    asl a
    rep #$20
    phx
    tax
    pla
    sep #$20
    jsr.w (WindowFlightTileFlipTable,x)
    rts

; @routine C0:04E2 WindowFlightTilePlain
; WHAT IT DOES: Turns one tile of two bit planes into a sprite tile of four, as it is.
; HOW: The first two planes are copied. The third has every dot that is not empty; for the background
; ($A171 is 0) the second plane does not count. The fourth is empty.
; WAITS: no.
; Entry: A the place among the skins' tiles, Y the place in the tile buffer. Exit: Y the place behind it.
    %at($C004E2, $C004E2)
WindowFlightTilePlain:
    tax
    lda.b #$08
.L1:
    xba
    lda.l skin_frame_tiles,x
    sta.w window_tile_buffer,y
    lda.l skin_frame_tiles+1,x
    sta.w window_tile_buffer+1,y
    and.w menu_count_inner
    ora.w window_tile_buffer,y
    sta.w window_tile_buffer+16,y
    lda.b #$00
    sta.w window_tile_buffer+17,y
    inx
    inx
    iny
    iny
    xba
    dec a
    bne .L1
    clc
    rep #$20
    tya
    adc.w #$0010
    tay
    sep #$20
    rts

; @routine C0:0515 WindowFlightTileUpsideDown
; WHAT IT DOES: The same with the tile upside down.
; HOW: From the last row up. The second plane always counts.
; WAITS: no.
; Entry: A the place among the skins' tiles, Y the place in the tile buffer. Exit: Y the place behind it.
    %at($C00515, $C00515)
WindowFlightTileUpsideDown:
    rep #$20
    clc
    adc.w #$000E
    tax
    sep #$20
    lda.b #$08
.L1:
    xba
    lda.l skin_frame_tiles,x
    sta.w window_tile_buffer,y
    lda.l skin_frame_tiles+1,x
    sta.w window_tile_buffer+1,y
    ora.w window_tile_buffer,y
    sta.w window_tile_buffer+16,y
    lda.b #$00
    sta.w window_tile_buffer+17,y
    dex
    dex
    iny
    iny
    xba
    dec a
    bne .L1
    clc
    rep #$20
    tya
    adc.w #$0010
    tay
    sep #$20
    rts

; @routine C0:054D WindowFlightTileMirrored
; WHAT IT DOES: The same with the tile mirrored left to right.
; HOW: Each byte has its bits turned round. The second plane always counts.
; WAITS: no.
; Entry: A the place among the skins' tiles, Y the place in the tile buffer. Exit: Y the place behind it.
    %at($C0054D, $C0054D)
WindowFlightTileMirrored:
    tax
    lda.b #$08
.L1:
    xba
    lda.l skin_frame_tiles,x
    jsr.w WindowMirrorByte
    sta.w window_tile_buffer,y
    lda.l skin_frame_tiles+1,x
    jsr.w WindowMirrorByte
    sta.w window_tile_buffer+1,y
    ora.w window_tile_buffer,y
    sta.w window_tile_buffer+16,y
    lda.b #$00
    sta.w window_tile_buffer+17,y
    inx
    inx
    iny
    iny
    xba
    dec a
    bne .L1
    clc
    rep #$20
    tya
    adc.w #$0010
    tay
    sep #$20
    rts

; @routine C0:0583 WindowFlightTileTurned
; WHAT IT DOES: The same with the tile mirrored and upside down.
; HOW: From the last row up, each byte with its bits turned round.
; WAITS: no.
; Entry: A the place among the skins' tiles, Y the place in the tile buffer. Exit: Y the place behind it.
    %at($C00583, $C00583)
WindowFlightTileTurned:
    tax
    rep #$20
    txa
    clc
    adc.w #$000E
    tax
    sep #$20
    lda.b #$08
.L1:
    xba
    lda.l skin_frame_tiles,x
    jsr.w WindowMirrorByte
    sta.w window_tile_buffer,y
    lda.l skin_frame_tiles+1,x
    jsr.w WindowMirrorByte
    sta.w window_tile_buffer+1,y
    ora.w window_tile_buffer,y
    sta.w window_tile_buffer+16,y
    lda.b #$00
    sta.w window_tile_buffer+17,y
    dex
    dex
    iny
    iny
    xba
    dec a
    bne .L1
    clc
    rep #$20
    tya
    adc.w #$0010
    tay
    sep #$20
    rts

; @routine C0:05C3 WindowFlightLoadColours
; WHAT IT DOES: Loads the colours of the window for the flight, in the last of the sprite palettes.
; HOW: The skin's frame palette and behind it the background's, then the skin's main colour once more over
; the second colour.
; WAITS: no.
; Entry: nothing. Exit: Y, the low byte of the end of the palette read last.
    %at($C005C3, $C005C3)
WindowFlightLoadColours:
    lda.b #$00
    xba
    lda.w window_skin
    tax
    phx
    lda.l skin_frame_palette,x
    rep #$20
    asl a
    sta.w menu_scratch
    asl a
    clc
    adc.w menu_scratch
    tay
    ldx.w #$01E0
    sep #$20
    jsr.w WindowLoadPalette
    lda.b #$00
    xba
    lda.w window_skin
    tax
    lda.l skin_background_palette,x
    rep #$20
    asl a
    sta.w menu_scratch
    asl a
    clc
    adc.w menu_scratch
    tay
    ldx.w #$01E8
    sep #$20
    jsr.w WindowLoadPalette
    rep #$20
    pla
    asl a
    tax
    lda.w skin_main_colour,x
    sta.l bank0(sprite_palettes)+228
    sep #$20
    rts

; @routine C0:0D7F WindowSetStripLength
; WHAT IT DOES: Sets the length of the next transfer to video memory to $100 bytes, eight sprite tiles.
; HOW: One word.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00D7F, $C00D7F)
WindowSetStripLength:
    rep #$20
    lda.w #$0100
    sta.l bank0(window_tiles_bytes)
    sep #$20
    rts

; @routine C0:0E2A WindowMirrorByte
; WHAT IT DOES: Turns the bits of a byte round, so that a row of a tile is mirrored.
; HOW: The bits leave the byte at the top and enter the result from the top, one at a time.
; WAITS: no.
; Entry: A the byte; the high byte is kept. Exit: A the same with the byte turned round.
    %at($C00E2A, $C00E2A)
WindowMirrorByte:
    xba
    pha
    stz.w piece_attributes
    lda.b #$08
.L1:
    xba
    asl a
    ror.w piece_attributes
    xba
    dec a
    bne .L1
    pla
    xba
    lda.w piece_attributes
    rts

; The jump table of WindowFlightTile.
    %at($C010FA, $C010FA)
WindowFlightTileFlipTable:
    dw lo16(WindowFlightTilePlain)
    dw lo16(WindowFlightTileMirrored)
    dw lo16(WindowFlightTileUpsideDown)
    dw lo16(WindowFlightTileTurned)
