; The menu's windows and fixed pictures, laid out from a list in ROM.

; @routine C0:2443 WindowDrawList
; WHAT IT DOES: Draws everything on a screen's window list.
; HOW: The second word of the screen's record points at it. Each entry begins with a
; byte: bits 0 to 4 what it is, 1 a window and 2 to 9 a fixed picture; bit 7 a window
; whose inside is left alone; bit 6 one the cursor can stand on. Zero ends the list.
; WAITS: no.
; Entry: nothing. Exit: the end of the list.
    %at($C02443, $C02780)
WindowDrawList:
    ldx.w menu_record
    inx
    inx
    phb
    lda.b #$C7
    pha
    plb
    ldy.w window_data_bank,x
.L1:
    lda.b #$F7
    and.l menu_flags
    sta.l menu_flags
    lda.b #$00
    xba
    lda.w window_data_bank,y
    beq .L4
    iny
    pha
    and.b #$80
    beq .L2
    lda.b #$18
    ora.l menu_flags
    sta.l menu_flags
.L2:
    pla
    bit.b #$40
    beq .L3
    pha
    lda.b #$20
    ora.l menu_flags
    sta.l menu_flags
    pla
.L3:
    and.b #$1F
    dec a
    asl a
    tax
    jsr.w (WindowPieceTable,x)
    bra .L1
.L4:
    plb
    rts

; @routine C0:248F WindowDraw
; WHAT IT DOES: Draws one window, frame and inside.
; HOW: The entry gives its place in the tile map, then its height in rows and its width
; in cells without the frame. One the cursor can stand on is noted at $A1E0, four bytes
; each: place and size.
; WAITS: no.
; Entry: where in bank C7 the entry goes on. Exit: the place after it.
    %at($C0248F, $C027CC)
WindowDraw:
    ldx.w window_data_bank,y
    iny
    iny
    rep #$20
    lda.w window_data_bank,y
    iny
    iny
    sep #$20
    phy
    tay
    phb
    lda.b #$7E
    pha
    plb
    sty.w window_rows_left
    sty.w window_rows
    lda.w menu_flags
    bit.b #$20
    beq .L1
    rep #$20
    lda.w menu_choice_count
    and.w #$00FF
    asl a
    asl a
    tay
    txa
    sta.w choice_windows,y
    lda.w window_rows
    sta.w choice_windows+2,y
    sep #$20
    inc.w menu_choice_count
    lda.b #$20
    trb.w menu_flags
.L1:
    phx
    jsr.w WindowDrawTop
    jsr.w WindowDrawInside
    jsr.w WindowDrawBottom
    lda.b #$40
    trb.w menu_flags
    plx
    plb
    ply
    rts

; @routine C0:24E3 WindowDrawInside
; WHAT IT DOES: Draws a window's rows between its top and its bottom edge.
; HOW: Two rows at a time, a line of text: left edge, the inside filled with the next
; text tiles or passed over, right edge mirrored. After a row that was passed over the
; original is still working with 16-bit numbers when it sets the width again, so that
; the byte after the counter gets the byte after the width.
; WAITS: no.
; Entry: the place of the first row in the tile map. Exit: the place of the bottom edge.
    %at($C024E3, $C02820)
WindowDrawInside:
    phx
    rep #$20
    lda.w #$2022
    sta.w menu_tilemap,x
    sta.w menu_tilemap+64,x
    inx
    inx
    lda.w menu_flags
    and.w #$0008
    bne .L1
    jsr.w WindowFillInside
    bra .L2
.L1:
    jsr.w WindowSkipInside
.L2:
    lda.w window_columns
    sta.w window_columns_left
    rep #$20
    lda.w #$6022
    sta.w menu_tilemap,x
    sta.w menu_tilemap+64,x
    pla
    clc
    adc.w #$0080
    tax
    sep #$20
    dec.w window_rows_left
    dec.w window_rows_left
    bne WindowDrawInside
    rts

; @routine C0:2523 WindowSkipInside
; WHAT IT DOES: Goes past the inside of a window's row without touching it.
; HOW: Two bytes a cell, as many cells as the window is wide.
; WAITS: no.
; Entry: the place of the first cell. Exit: the place after the last.
    %at($C02523, $C02860)
WindowSkipInside:
    lda.w window_columns
    and.w #$00FF
    asl a
    stx.w menu_scratch
    clc
    adc.w menu_scratch
    tax
    rts

if !JP
; @routine_jp C0:2870 WindowFillLetterGrid
; WHAT IT DOES: Would fill a window's row with letters in groups of five, for the name
; screen. Nothing calls it.
; HOW: Seven cells fewer than the window is wide; a gap of one cell after the fifth,
; fifteenth and twentieth letter and of two after the tenth. On the fourth row from the
; end the windows after it get their text back.
; WAITS: no.
; Entry: the place of the first cell. Exit: nothing.
    %at($C02870, $C02870)
WindowFillLetterGrid:
    sep #$20
    lda.w window_columns_left
    sec
    sbc.b #$07
    sta.w window_columns_left
    stz.w status_level_shown
    rep #$20
    inx
    inx
    lda.w menu_next_tile
.J1:
    rep #$20
    sta.w menu_tilemap,x
    inc a
    inc a
    sta.w menu_tilemap+64,x
    inc a
    inc a
    inx
    inx
    sep #$20
    pha
    inc.w status_level_shown
    lda.w status_level_shown
    cmp.b #$0A
    bne .J2
    inx
    inx
    bra .J3
.J2:
    cmp.b #$05
    beq .J3
    cmp.b #$0F
    beq .J3
    cmp.b #$14
    bne .J4
.J3:
    inx
    inx
.J4:
    pla
    dec.w window_columns_left
    bne .J1
    rep #$20
    ora.w #$2000
    sta.w menu_next_tile
    sep #$20
    lda.w window_rows_left
    cmp.b #$04
    bne .J5
    lda.b #$08
    trb.w menu_flags
.J5:
    inx
    inx
    rts
endif

; @routine C0:2533 WindowFillInside
; WHAT IT DOES: Fills a line of a window's inside with the next text tiles.
; HOW: The tiles were made in order, upper and lower one of each cell, so the map only
; counts on from $A1C7.
; WAITS: no.
; Entry: the place of the first cell; the width is counted down in $A164.
; Exit: the place after the last.
    %at($C02533, $C028D1)
WindowFillInside:
    lda.w menu_next_tile
.L1:
    rep #$20
    sta.w menu_tilemap,x
    inc a
    inc a
    sta.w menu_tilemap+64,x
    inc a
    inc a
    inx
    inx
    sep #$20
    dec.w window_columns_left
    bne .L1
    rep #$20
    ora.w #$2000
    sta.w menu_next_tile
    sep #$20
    rts

; @routine C0:2556 WindowDrawTop
; WHAT IT DOES: Draws a window's top edge.
; HOW: Corner, edge, the corner mirrored.
; WAITS: no.
; Entry: the window's place in the tile map. Exit: the place of the next row.
    %at($C02556, $C028F4)
WindowDrawTop:
    rep #$20
    phx
    lda.w #$2020
    sta.w menu_tilemap,x
    inx
    inx
    lda.w #$2024
    jsr.w WindowDrawEdge
    lda.w #$6020
    sta.w menu_tilemap,x
    pla
    clc
    adc.w #$0040
    tax
    sep #$20
    rts

; @routine C0:2576 WindowDrawBottom
; WHAT IT DOES: Draws a window's bottom edge.
; HOW: The top edge's tiles upside down.
; WAITS: no.
; Entry: the place of the edge in the tile map. Exit: nothing.
    %at($C02576, $C02914)
WindowDrawBottom:
    rep #$20
    phx
    lda.w #$A020
    sta.w menu_tilemap,x
    inx
    inx
    lda.w #$A024
    jsr.w WindowDrawEdge
    lda.w #$E020
    sta.w menu_tilemap,x
    pla
    clc
    adc.w #$0040
    tax
    sep #$20
    rts

; @routine C0:2596 WindowDrawEdge
; WHAT IT DOES: Repeats a tile along a window's top or bottom edge.
; HOW: Counts the width down in $A164 and sets it again after.
; WAITS: no.
; Entry: A the tile map entry, X the first cell's place. Exit: the place after the last.
    %at($C02596, $C02934)
WindowDrawEdge:
    rep #$20
    sta.w menu_tilemap,x
    inx
    inx
    sep #$20
    dec.w window_columns_left
    bne WindowDrawEdge
    lda.w window_columns
    sta.w window_columns_left
    rep #$20
    rts

; @routine C0:2626 WindowPieceTinted
; WHAT IT DOES: Draws picture 2 of a window list, two by two tiles, with attributes from the list.
; HOW: The byte after its place is put over every tile's attributes: a palette.
; WAITS: no.
; Entry: where in bank C7 the entry goes on. Exit: the place after it.
    %at($C02626, $C029C4)
WindowPieceTinted:
    ldx.w window_data_bank,y
    iny
    iny
    lda.w window_data_bank,y
    iny
    phy
    ldy.w #ver($77C7,$7706)
    sta.l piece_attributes
    jsr.w WindowDrawPiece
    lda.b #$00
    sta.l piece_attributes
    ply
    rts

; @routine C0:2642 WindowPiecePad
; WHAT IT DOES: Draws picture 3, the buttons of the controller, eight by six tiles.
; HOW: There are two, turned round against each other. The character's number plus one
; is looked for in the three members' bytes at $D9; bits 0 and 1 of the byte with the
; same place at $EE choose. When it is not there the byte after the three is taken.
; WAITS: no.
; Entry: where in bank C7 the entry goes on. Exit: the place after it.
    %at($C02642, $C029E0)
WindowPiecePad:
    ldx.w window_data_bank,y
    iny
    iny
    phy
    ldy.w #ver($7703,$7642)
    phx
    lda.l bank0(menu_character)
    inc a
    ldx.w #$FFFF
.L1:
    inx
    cpx.w #$0003
    beq .L2
    cmp.b player_hero_bits,x
    bne .L1
.L2:
    lda.b pad_layouts,x
    and.b #$03
    beq .L3
    ldy.w #ver($7765,$76A4)
.L3:
    plx
    jsr.w WindowDrawPiece
    ply
    rts

; @routine C0:266D WindowPieceFour
; WHAT IT DOES: Draws picture 4 of a window list, four by four tiles.
; HOW: Reads its place and draws it with the general routine.
; WAITS: no.
; Entry: where in bank C7 the entry goes on. Exit: the place after it.
    %at($C0266D, $C02A0B)
WindowPieceFour:
    ldx.w window_data_bank,y
    iny
    iny
    phy
    ldy.w #ver($76AF,$75EE)
    jsr.w WindowDrawPiece
    ply
    rts

; @routine C0:267B WindowPieceFive
; WHAT IT DOES: Draws picture 5 of a window list, four by two tiles.
; HOW: Reads its place and draws it with the general routine.
; WAITS: no.
; Entry: where in bank C7 the entry goes on. Exit: the place after it.
    %at($C0267B, $C02A19)
WindowPieceFive:
    ldx.w window_data_bank,y
    iny
    iny
    phy
    ldy.w #ver($76E3,$7622)
    jsr.w WindowDrawPiece
    ply
    rts

; @routine C0:2689 WindowPieceSix
; WHAT IT DOES: Draws picture 6 of a window list, four by two tiles, the same as picture 5.
; HOW: Reads its place and draws it with the general routine.
; WAITS: no.
; Entry: where in bank C7 the entry goes on. Exit: the place after it.
    %at($C02689, $C02A27)
WindowPieceSix:
    ldx.w window_data_bank,y
    iny
    iny
    phy
    ldy.w #ver($76D1,$7610)
    jsr.w WindowDrawPiece
    ply
    rts

; @routine C0:2697 WindowPieceSeven
; WHAT IT DOES: Draws picture 7 of a window list, three by two tiles.
; HOW: Reads its place and draws it with the general routine.
; WAITS: no.
; Entry: where in bank C7 the entry goes on. Exit: the place after it.
    %at($C02697, $C02A35)
WindowPieceSeven:
    ldx.w window_data_bank,y
    iny
    iny
    phy
    ldy.w #ver($76F5,$7634)
    jsr.w WindowDrawPiece
    ply
    rts

; @routine C0:26A5 WindowPieceGauge
; WHAT IT DOES: Draws picture 8 of a window list, the empty gauge of nine tiles in a row.
; HOW: Reads its place and draws it with the general routine.
; WAITS: no.
; Entry: where in bank C7 the entry goes on. Exit: the place after it.
    %at($C026A5, $C02A43)
WindowPieceGauge:
    ldx.w window_data_bank,y
    iny
    iny
    phy
    ldy.w #ver($77D1,$7710)
    jsr.w WindowDrawPiece
    ply
    rts

; @routine C0:26B3 WindowPieceBoard
; WHAT IT DOES: Draws picture 9 of a window list, a board of four by four squares in two colors.
; HOW: Each square is four by four cells. The attributes change at every square and once
; more at the end of a row, so that neighbors differ both ways.
; WAITS: no.
; Entry: where in bank C7 the entry goes on. Exit: the place after it.
    %at($C026B3, $C02A51)
WindowPieceBoard:
    ldx.w window_data_bank,y
    iny
    iny
    phb
    lda.b #$7E
    pha
    plb
    phy
    ldy.w #$0038
    lda.b #$04
    sta.w menu_work_word
.L1:
    phx
    lda.b #$04
    sta.w menu_count_inner
.L2:
    phx
    tya
    phy
    jsr.w WindowBoardSquare
    ply
    rep #$20
    pla
    clc
    adc.w #$0008
    tax
    sep #$20
    tya
    eor.b #$04
    tay
    dec.w menu_count_inner
    bne .L2
    rep #$20
    pla
    clc
    adc.w #$0100
    tax
    sep #$20
    tya
    eor.b #$04
    tay
    dec.w menu_work_word
    bne .L1
    ply
    plb
    rts

; @routine C0:26FC WindowBoardSquare
; WHAT IT DOES: Fills one square of the board.
; HOW: Four rows of four cells, all tile $26.
; WAITS: no.
; Entry: A the attributes, X the square's place in the tile map. Exit: nothing.
    %at($C026FC, $C02A9A)
WindowBoardSquare:
    xba
    lda.b #$04
    sta.w menu_count_rows
.L1:
    phx
    lda.b #$04
    sta.w menu_count_outer
    lda.b #$26
.L2:
    sta.w menu_tilemap,x
    inx
    xba
    sta.w menu_tilemap,x
    xba
    inx
    dec.w menu_count_outer
    bne .L2
    rep #$20
    tay
    pla
    clc
    adc.w #$0040
    tax
    tya
    sep #$20
    dec.w menu_count_rows
    bne .L1
    rts

; @routine C0:272B WindowDrawPiece
; WHAT IT DOES: Draws a fixed picture from bank C7 into the tile map.
; HOW: Its first bytes are width and height, then follow the map entries row by row.
; $A198 is put over the attributes.
; WAITS: no.
; Entry: X the place in the tile map, Y the picture in bank C7. Exit: nothing.
    %at($C0272B, $C02AC9)
WindowDrawPiece:
    lda.w window_data_bank+1,y
    sta.l menu_scratch+1
    lda.w window_data_bank,y
    sta.l menu_scratch
    lda.l menu_scratch+1
    sta.l menu_count_outer
.L1:
    phx
    lda.l menu_scratch
    sta.l menu_count_inner
.L2:
    lda.w window_data_bank+2,y
    sta.l menu_tilemap,x
    lda.w window_data_bank+3,y
    ora.l piece_attributes
    sta.l menu_tilemap+1,x
    inx
    inx
    iny
    iny
    lda.l menu_count_inner
    dec a
    sta.l menu_count_inner
    bne .L2
    rep #$20
    pla
    clc
    adc.w #$0040
    tax
    sep #$20
    lda.l menu_count_outer
    dec a
    sta.l menu_count_outer
    bne .L1
    rts

; The jump table of WindowDrawList.
    %at($C02A68, $C02E04)
WindowPieceTable:
    dw lo16(WindowDraw)
    dw lo16(WindowPieceTinted)
    dw lo16(WindowPiecePad)
    dw lo16(WindowPieceFour)
    dw lo16(WindowPieceFive)
    dw lo16(WindowPieceSix)
    dw lo16(WindowPieceSeven)
    dw lo16(WindowPieceGauge)
    dw lo16(WindowPieceBoard)
