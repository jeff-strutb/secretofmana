; The window's background pattern behind the drawn text.

; @routine C0:14EB TextFillBackground
; WHAT IT DOES: Puts the window's background pattern behind the drawn line, a step of
; the window's program.
; HOW: Upper and lower tiles in two passes. For text made of sprites window_open_step is
; counted up and down again, which changes nothing. A window of kind 1 has one
; more thing to do, and asks for it at the next blank.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A, and Y.
    %at($C014EB, $C01638)
TextFillBackground:
    lda.l bank0(text_mode)
    cmp.b #$07
    bne .L1
    jsr.w WindowFlightPause
    dec.w window_open_step
.L1:
    jsr.w WindowFindPattern
    jsr.w TextFillUpperTiles
    jsr.w TextFillLowerTiles
    inc.w text_step
    lda.w window_kind
    cmp.b #$01
    bne .L2
    jsr.w WindowLoadColours
    lda.l bank0(text_status)
    ora.b #$20
    sta.l bank0(text_status)
.L2:
    rts

; @routine C0:151A TextFillUpperTiles
; WHAT IT DOES: Fills the upper tiles of the line with the background.
; HOW: 14 pairs of columns from the first tile on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0151A, $C01667)
TextFillUpperTiles:
    ldy.w #$0000
    lda.b #$0E
    bra TextFillTiles

; @routine C0:1521 TextFillLowerTiles
; WHAT IT DOES: Fills the lower tiles of the line with the background.
; HOW: 14 pairs of columns from the second tile on.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A, and Y.
    %at($C01521, $C0166E)
TextFillLowerTiles:
    ldy.w #$0010
    lda.b #$0E

; @routine C0:1526 TextFillTiles
; WHAT IT DOES: Fills every second tile of the line with the background.
; HOW: TextFillTilePair for each pair of columns; the tiles stepped over belong to
; the other half of the line.
; WAITS: no.
; Entry: A the pairs, Y the first tile's offset. Exit: the high byte of A, and Y.
    %at($C01526, $C01673)
TextFillTiles:
    pha
    jsr.w TextFillTilePair
    rep #$20
    tya
    clc
    adc.w #$0010
    tay
    sep #$20
    pla
    dec a
    bne TextFillTiles
    rts

; @routine C0:1539 TextFillTilePair
; WHAT IT DOES: Puts the background behind two tiles that lie side by side.
; HOW: Eight rows of two planes each. A dot is free where the first of a row's two
; bytes has none, for the border has it too. The US version takes the text from
; window_tile_buffer and leaves the result at menu_tilemap; the Japanese one works in place.
; WAITS: no.
; Entry: Y the first tile's offset, the pattern's at window_pattern_from. Exit: Y behind the
; second tile.
    %at($C01539, $C01686)
TextFillTilePair:
    lda.b #$08
    sta.w menu_count_rows
    ldx.w window_pattern_from
.L1:
    lda.b #$FF
    sec
if !JP == 0
    sbc.w window_tile_buffer,y
else
    sbc.w menu_tilemap,y
endif
    pha
    and.l window_background_tiles,x
if !JP == 0
    ora.w window_tile_buffer,y
else
    ora.w menu_tilemap,y
endif
    sta.w menu_tilemap,y
    inx
    iny
    pla
    and.l window_background_tiles,x
if !JP == 0
    ora.w window_tile_buffer,y
else
    ora.w menu_tilemap,y
endif
    sta.w menu_tilemap,y
    inx
    iny
    dec.w menu_count_rows
    bne .L1
    lda.b #$08
    sta.w menu_count_rows
    rep #$20
    tya
    clc
    adc.w #$0010
    tay
    sep #$20
    ldx.w window_pattern_from
.L2:
    lda.b #$FF
    sec
if !JP == 0
    sbc.w window_tile_buffer,y
else
    sbc.w menu_tilemap,y
endif
    pha
    and.l window_background_tiles,x
if !JP == 0
    ora.w window_tile_buffer,y
else
    ora.w menu_tilemap,y
endif
    sta.w menu_tilemap,y
    iny
    inx
    pla
    and.l window_background_tiles,x
if !JP == 0
    ora.w window_tile_buffer,y
else
    ora.w menu_tilemap,y
endif
    sta.w menu_tilemap,y
    iny
    inx
    dec.w menu_count_rows
    bne .L2
    rts

; @routine C0:159E WindowFindPattern
; WHAT IT DOES: Finds the background pattern of the player whose window it is.
; HOW: The pattern's number is skin_backgrounds of the player; a pattern has 128 bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing; the offset at window_pattern_from.
    %at($C0159E, $C016EB)
WindowFindPattern:
    ldy.w #$9400
    lda.b #$00
    xba
    lda.l window_skin
    tax
    lda.l skin_backgrounds,x
    xba
    lda.b #$00
    rep #$20
    lsr a
    sta.w window_pattern_from
    sep #$20
    rts

if !JP
; @routine_jp C0:1706 TextJoinKanaFirst
; WHAT IT DOES: Lays the drawn characters of 14 dots side by side on tiles, first step:
; brings back the edge of a tile an earlier piece of text ended on.
; HOW: Only when the line does not start at a multiple of four characters and an edge
; was kept: its 32 bytes go to the front and the rest follows behind them.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A, and Y.
    %at($C01706, $C01706)
TextJoinKanaFirst:
    lda.w text_line_shown
    sta.w menu_count_outer
    and.b #$03
    beq TextJoinKana
    lda.l bank0(text_state)
    and.b #$20
    beq TextJoinKana
    ldx.w #$0000
    lda.b #$20
.J1:
    xba
    lda.w number_digits,x
    sta.w menu_tilemap,x
    inx
    xba
    dec a
    bne .J1
    stx.w menu_scratch
    lda.l bank0(text_state)
    and.b #$DF
    sta.l bank0(text_state)
endif

if !JP
; @routine_jp C0:1736 TextJoinKana
; WHAT IT DOES: Lays the next four drawn characters of 14 dots side by side on tiles.
; HOW: One routine for each of the four ways a character can lie on its tiles. The
; places read and written are kept for the next step. When text_caller is 1 and the
; window is not held back by money_window_open, two more things are asked for at the next
; blank, and one is taken back.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A, and Y.
    %at($C01736, $C01736)
TextJoinKana:
    ldy.w menu_scratch
    lda.b #$04
.J1:
    pha
    lda.b #$00
    xba
    lda.w menu_count_outer
    and.b #$03
    asl a
    tax
    jsr.w (TextJoinKanaTable,x)
    stx.w menu_dma_bytes
    pla
    inc.w menu_count_outer
    dec a
    bne .J1
    inc.w text_step
    stx.w menu_dma_bytes
    sty.w menu_scratch
    lda.l bank0(text_caller)
    cmp.b #$01
    bne .J3
    lda.w money_window_open
    bit.b #$01
    bne .J3
    phb
    lda.b #$00
    pha
    plb
    lda.b #$08
    tsb.w window_requests
    lda.b #$04
    tsb.w text_status
    lda.w text_caller
    cmp.b #$01
    bne .J2
    lda.b #$20
    trb.w text_status
.J2:
    plb
.J3:
    rts
endif

if !JP
; @routine_jp C0:1788 TextJoinKanaPlain
; WHAT IT DOES: Lays down the first character of four, which starts on a tile's edge.
; HOW: Copies its four tiles.
; WAITS: no.
; Entry: Y where to at menu_tilemap. Exit: X and Y behind the character; the high byte
; of A.
    %at($C01788, $C01788)
TextJoinKanaPlain:
    ldx.w menu_dma_bytes
    lda.b #$40
.J1:
    xba
    lda.w window_tile_buffer,x
    sta.w menu_tilemap,y
    inx
    iny
    xba
    dec a
    bne .J1
    rts
endif

if !JP
; @routine_jp C0:179B TextJoinKanaBy2
; WHAT IT DOES: Lays down the second character of four, which starts 6 dots into a tile.
; HOW: Moves its dots left by 2; what goes over comes into the tiles before.
; WAITS: no.
; Entry: Y where to at menu_tilemap. Exit: X and Y behind the character; the high byte
; of A.
    %at($C0179B, $C0179B)
TextJoinKanaBy2:
    lda.b #$02
    sta.w menu_scratch
    jsr.w TextJoinKanaShifted
    rts
endif

if !JP
; @routine_jp C0:17A4 TextJoinKanaBy4
; WHAT IT DOES: Lays down the third character of four, which starts 4 dots into a tile.
; HOW: Moves its dots left by 4; what goes over comes into the tiles before.
; WAITS: no.
; Entry: Y where to at menu_tilemap. Exit: X and Y behind the character; the high byte
; of A.
    %at($C017A4, $C017A4)
TextJoinKanaBy4:
    lda.b #$04
    sta.w menu_scratch
    jsr.w TextJoinKanaShifted
    rts
endif

if !JP
; @routine_jp C0:17AD TextJoinKanaBy6
; WHAT IT DOES: Lays down the fourth character of four, which starts 2 dots into a tile.
; HOW: Moves its dots left by 6; what goes over comes into the tiles before. Its last
; two tiles are empty then, so the next character starts on them.
; WAITS: no.
; Entry: Y where to at menu_tilemap. Exit: X behind the character, Y where the next
; goes; the high byte of A.
    %at($C017AD, $C017AD)
TextJoinKanaBy6:
    lda.b #$06
    sta.w menu_scratch
    jsr.w TextJoinKanaShifted
    rep #$20
    tya
    sec
    sbc.w #$0020
    tay
    sep #$20
    rts
endif

if !JP
; @routine_jp C0:17C0 TextJoinKanaShifted
; WHAT IT DOES: Lays down a character whose dots move left by a few places.
; HOW: 64 bytes; the dots that go over the left edge are added to the tile one column
; before, 32 bytes back.
; WAITS: no.
; Entry: Y where to at menu_tilemap, the places at menu_scratch. Exit: X and Y behind the
; character; the high byte of A.
    %at($C017C0, $C017C0)
TextJoinKanaShifted:
    ldx.w menu_dma_bytes
    lda.b #$40
    sta.w letter_bytes_left
.J1:
    lda.w window_tile_buffer,x
    xba
    lda.w menu_scratch
    jsr.w TextShiftDots
    sta.w menu_tilemap,y
    lda.w tile_before_line,y
    ora.w pad_setup_bits
    sta.w tile_before_line,y
    inx
    iny
    dec.w letter_bytes_left
    bne .J1
    rts
endif

if !JP
; @routine_jp C0:17E6 TextShiftDots
; WHAT IT DOES: Moves a byte of dots left by a number of places.
; HOW: What goes over the edge gathers in pad_setup_bits.
; WAITS: no.
; Entry: A the dots in its high byte, the places in its low one. Exit: the dots moved,
; with a high byte of 0.
    %at($C017E6, $C017E6)
TextShiftDots:
    stz.w pad_setup_bits
.J1:
    xba
    asl a
    rol.w pad_setup_bits
    xba
    dec a
    bne .J1
    xba
    rts
endif

; The jump table of TextJoinKana.
if !JP
    %at($C01D5C, $C01D5C)
TextJoinKanaTable:
    dw lo16(TextJoinKanaPlain)
    dw lo16(TextJoinKanaBy2)
    dw lo16(TextJoinKanaBy4)
    dw lo16(TextJoinKanaBy6)
endif
