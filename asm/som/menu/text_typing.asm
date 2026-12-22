; The text appears character by character: tiles for the video RAM, and the
; tile map of the window behind them.

if !JP
; @routine_jp C0:13A0 TextShowNextKana
; WHAT IT DOES: Shows the character just sent to the video RAM.
; HOW: Four characters of 14 dots take seven tiles across: the first three of each
; four need two more columns in the window, the fourth one.
; WAITS: no.
; Entry: Y is handed on. Exit: the high byte of A, and Y.
    %at($C013A0, $C013A0)
TextShowNextKana:
    lda.w text_line_shown
    and.b #$03
    cmp.b #$03
    beq TextShowNextChar
    jsr.w TextPutTwoColumns
    bra TextCountChar
endif

; @routine C0:13A0 TextShowNextChar
; WHAT IT DOES: Shows the next column of the text and counts the character.
; HOW: One pair of tiles into the window's map, then TextCountChar.
; WAITS: no.
; Entry: Y is handed on. Exit: the high byte of A, and Y.
    %at($C013A0, $C013AE)
TextShowNextChar:
if !JP == 0
    jsr.w TextPutTiles
else
    jsr.w TextPutTileColumn
endif

; @routine C0:13A3 TextCountChar
; WHAT IT DOES: Counts a character shown, and sees whether the line is done.
; HOW: The line is done when it is as long as the window, or when all of its
; characters are shown and the text ended there. When they are all shown and the
; text did not end, the window's program goes one step on to read more; the
; Japanese version keeps the edge of the last tile for that.
; WAITS: no.
; Entry: Y is handed on. Exit: the high byte of A, and Y.
    %at($C013A3, $C013B1)
TextCountChar:
    inc.w text_line_shown
    inc.w text_shown_count
    lda.w window_line_chars
    cmp.w text_line_shown
    beq TextNextLine
    lda.w text_line_count
    bit.b #$80
    beq .L1
    and.b #$7F
    cmp.w text_shown_count
    beq TextNextLine
    bra TextCountDone
.L1:
    and.b #$7F
    cmp.w text_shown_count
    bne TextCountDone
    inc.w text_step
if !JP
    jsr.w TextPutTiles
endif
    bra TextCountDone

; @routine C0:13CD TextNextLine
; WHAT IT DOES: Goes to the start of the next line of the window.
; HOW: Back to the first column, two rows down; the place in the video RAM is that
; of the next free tile. The window's program goes one step on.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A.
    %at($C013CD, $C013DE)
TextNextLine:
    lda.l bank0(text_state)
    ora.b #$01
    sta.l bank0(text_state)
    lda.w text_left_column
    sta.w text_column
    lda.w text_row
    inc a
    inc a
    sta.w text_row
    inc.w text_step
    rep #$20
    lda.w text_free_tile
    asl a
    asl a
    asl a
    clc
    adc.w #$4000
    sta.w text_vram_next
    sep #$20
    jsr.w TextStartLine

; @routine C0:13FC TextCountDone
; WHAT IT DOES: Nothing: the common end of TextCountChar and TextNextLine.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C013FC, $C0140D)
TextCountDone:
    rts

; @routine C0:13FD TextPutTiles
; WHAT IT DOES: US: puts the next two tiles of the text into the window's map. JP:
; keeps the part of the last tile that a character already covers.
; HOW: US: one tile above the other, at the text's place in the window, which moves
; one column on. JP: a character of 14 dots ends inside a tile, except each
; fourth; the 32 bytes at the reading place, cut to its 6, 4 or 2 dots, go to
; number_digits, where the drawing of the next piece of text finds them.
; WAITS: no.
; Entry: A and Y are handed on. Exit: the high byte of A, and Y.
    %at($C013FD, $C0140E)
TextPutTiles:
if !JP == 0
    lda.w text_column
else
    lda.w text_line_shown
endif
if !JP == 0
    sta.w window_put_column
    lda.w text_row
    sta.w window_put_row
    ldx.w text_free_tile
    phx
    jsr.w WindowPutTile
    plx
    inx
    inc.w window_put_row
    phx
    jsr.w WindowPutTile
    plx
    dec.w window_put_row
    inc.w window_put_column
    inx
    stx.w text_free_tile
    lda.w window_put_column
    sta.w text_column
    lda.w window_put_row
    sta.w text_row
    rts
else
    and.b #$03
    beq .J5
    cmp.b #$01
    bne .J1
    lda.b #$FC
.J1:
    cmp.b #$02
    bne .J2
    lda.b #$F0
.J2:
    cmp.b #$03
    bne .J3
    lda.b #$C0
.J3:
    sta.w pad_setup_bits
    ldx.w text_dots_from
    lda.b #$20
    ldy.w #$0000
.J4:
    xba
    lda.w at_pointer,x
    and.w pad_setup_bits
    sta.w number_digits,y
    inx
    iny
    xba
    dec a
    bne .J4
    lda.l bank0(text_state)
    ora.b #$20
    sta.l bank0(text_state)
.J5:
    rts
endif

if !JP
; @routine_jp C0:144D TextTakeKana
; WHAT IT DOES: Cuts one character of 14 dots out of the drawn line for the video RAM.
; HOW: One routine for each of the four ways a character can lie on its tiles. Two
; columns less are left of the window's width.
; WAITS: no.
; Entry: Y is handed on. Exit: Y.
    %at($C0144D, $C0144D)
TextTakeKana:
    lda.b #$00
    xba
    lda.w text_line_shown
    and.b #$03
    asl a
    tax
    jsr.w (TextTakeKanaTable,x)
    dec.w text_columns_left
    dec.w text_columns_left
    rts
endif

if !JP
; @routine_jp C0:1461 TextTakeKanaFirst
; WHAT IT DOES: Takes the first of four characters: it starts on a tile's edge and
; ends 6 dots into the second tile.
; HOW: Four tiles go out, but the reading place moves on by one pair only, so the
; shared pair goes out again with the next character.
; WAITS: no.
; Entry: nothing. Exit: Y.
    %at($C01461, $C01461)
TextTakeKanaFirst:
    lda.b #$FC
    sta.w text_dot_mask
    ldx.w #$0020
    jsr.w TextCutColumn
    ldy.w #$0020
    lda.b #$03
    sta.w text_dot_mask
    jsr.w TextFillUpperTile
    jsr.w TextFillLowerTile
    rep #$20
    lda.w text_dots_from
    clc
    adc.w #$0020
    sta.w text_dots_from
    sep #$20
    lda.b #$10
    sta.w text_vram_words
    lda.b #$00
    xba
    lda.b #$40
    jsr.w TextSetSendSize
    rts
endif

if !JP
; @routine_jp C0:1496 TextTakeKanaSecond
; WHAT IT DOES: Takes the second of four characters: it ends 4 dots into a tile.
; HOW: Six tiles go out; the reading place moves on by two pairs.
; WAITS: no.
; Entry: nothing. Exit: Y.
    %at($C01496, $C01496)
TextTakeKanaSecond:
    lda.b #$F0
    sta.w text_dot_mask
    ldx.w #$0040
    jsr.w TextCutColumn
    lda.b #$0F
    sta.w text_dot_mask
    ldy.w #$0040
    jsr.w TextFillUpperTile
    jsr.w TextFillLowerTile
    jsr.w TextReadOnTwoPairs
    lda.b #$20
    sta.w text_vram_words
    lda.b #$00
    xba
    lda.b #$60
    jsr.w TextSetSendSize
    rts
endif

if !JP
; @routine_jp C0:14C0 TextTakeKanaThird
; WHAT IT DOES: Takes the third of four characters: it ends 2 dots into a tile.
; HOW: Six tiles go out; the reading place moves on by two pairs.
; WAITS: no.
; Entry: nothing. Exit: Y.
    %at($C014C0, $C014C0)
TextTakeKanaThird:
    lda.b #$C0
    sta.w text_dot_mask
    ldx.w #$0040
    jsr.w TextCutColumn
    lda.b #$3F
    sta.w text_dot_mask
    ldy.w #$0040
    jsr.w TextFillUpperTile
    jsr.w TextFillLowerTile
    jsr.w TextReadOnTwoPairs
    lda.b #$20
    sta.w text_vram_words
    lda.b #$00
    xba
    lda.b #$60
    jsr.w TextSetSendSize
    rts
endif

if !JP
; @routine_jp C0:14EA TextTakeKanaFourth
; WHAT IT DOES: Takes the fourth of four characters, which ends on a tile's edge.
; HOW: Four tiles go out as they are. The odd or even flag of the groups of four
; changes, and one column is given back of the two counted for a character.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C014EA, $C014EA)
TextTakeKanaFourth:
    jsr.w TextReadOnTwoPairs
    lda.b #$20
    sta.w text_vram_words
    lda.b #$01
    eor.w window_strip_turn
    sta.w window_strip_turn
    lda.b #$00
    xba
    lda.b #$40
    jsr.w TextSetSendSize
    inc.w text_columns_left
    rts
endif

if !JP
; @routine_jp C0:1506 TextPutTwoColumns
; WHAT IT DOES: Puts the next two columns of the text into the window's map.
; HOW: TextPutTileColumn twice.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A.
    %at($C01506, $C01506)
TextPutTwoColumns:
    jsr.w TextPutTileColumn
endif

if !JP
; @routine_jp C0:1509 TextPutTileColumn
; WHAT IT DOES: Puts the next two tiles of the text into the window's map.
; HOW: One above the other, at the text's place in the window, which moves one
; column on.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A.
    %at($C01509, $C01509)
TextPutTileColumn:
    lda.w text_column
    sta.w window_put_column
    lda.w text_row
    sta.w window_put_row
    ldx.w text_free_tile
    phx
    jsr.w WindowPutTile
    plx
    inx
    inc.w window_put_row
    phx
    jsr.w WindowPutTile
    plx
    dec.w window_put_row
    inc.w window_put_column
    inx
    stx.w text_free_tile
    lda.w window_put_column
    sta.w text_column
    lda.w window_put_row
    sta.w text_row
    rts
endif

if !JP
; @routine_jp C0:153D TextReadOnTwoPairs
; WHAT IT DOES: Moves the reading place in the drawn line on by two columns.
; HOW: Adds 64 bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0153D, $C0153D)
TextReadOnTwoPairs:
    rep #$20
    lda.w text_dots_from
    clc
    adc.w #$0040
    sta.w text_dots_from
    sep #$20
    rts
endif

if !JP
; @routine_jp C0:154C TextCutColumn
; WHAT IT DOES: Leaves only some of the dots of a column of two tiles.
; HOW: Masks its 32 bytes at window_tile_buffer with text_dot_mask.
; WAITS: no.
; Entry: X the column's offset. Exit: nothing.
    %at($C0154C, $C0154C)
TextCutColumn:
    lda.b #$20
.J1:
    xba
    lda.w text_dot_mask
    and.w window_tile_buffer,x
    sta.w window_tile_buffer,x
    inx
    xba
    dec a
    bne .J1
    rts
endif

if !JP
; @routine_jp C0:155E TextFillUpperTile
; WHAT IT DOES: Fills the free dots of a column's upper tile with the window's background.
; HOW: 16 bytes of the pattern at window_pattern_from, masked with text_dot_mask, which is loaded
; twice each time.
; WAITS: no.
; Entry: Y the tile's offset at window_tile_buffer. Exit: Y behind it.
    %at($C0155E, $C0155E)
TextFillUpperTile:
    ldx.w window_pattern_from
    lda.b #$10
.J1:
    xba
    lda.l text_dot_mask
    lda.w text_dot_mask
    and.l window_background_tiles,x
    ora.w window_tile_buffer,y
    sta.w window_tile_buffer,y
    inx
    iny
    xba
    dec a
    bne .J1
    rts
endif

if !JP
; @routine_jp C0:157C TextFillLowerTile
; WHAT IT DOES: Fills the free dots of a column's lower tile with the window's background.
; HOW: 16 bytes of the pattern at window_pattern_from, masked with text_dot_mask.
; WAITS: no.
; Entry: Y the tile's offset at window_tile_buffer. Exit: Y behind it.
    %at($C0157C, $C0157C)
TextFillLowerTile:
    ldx.w window_pattern_from
    lda.b #$10
.J1:
    xba
    lda.w text_dot_mask
    and.l window_background_tiles,x
    ora.w window_tile_buffer,y
    sta.w window_tile_buffer,y
    inx
    iny
    xba
    dec a
    bne .J1
    rts
endif

; @routine C0:1431 TextPrepareChar
; WHAT IT DOES: Makes the next character's tiles ready for the video RAM.
; HOW: Copies them out of the drawn line, notes where they go, and moves that
; place on by the words the character takes.
; WAITS: no.
; Entry: nothing. Exit: Y.
    %at($C01431, $C01596)
TextPrepareChar:
if !JP == 0
    jsr.w TextCopyChar
else
    jsr.w TextCopyKana
endif
if !JP == 0
    jsr.w TextSizeChar
else
    jsr.w TextTakeKana
endif
    rep #$20
    lda.w text_vram_next
    sta.l bank0(window_tiles_vram)
    lda.w text_vram_words
    and.w #$00FF
    clc
    adc.w text_vram_next
    sta.w text_vram_next
    sep #$20
    rts

if !JP
; @routine_jp C0:15B5 TextCopyKana
; WHAT IT DOES: Copies the part of the drawn line with the next character to where
; it is sent from.
; HOW: 28 tiles, of which only the first few go out.
; WAITS: no.
; Entry: nothing. Exit: Y.
    %at($C015B5, $C015B5)
TextCopyKana:
    lda.b #$1C
    bra .J1
.J1:
    sta.w menu_count_inner
    ldy.w text_dots_from
    ldx.w #$9400
    jsr.w TextCopyTiles
    rts
endif

if !JP == 0
; @routine C0:1450 TextSizeChar
; WHAT IT DOES: Moves the reading place in the drawn line on by one character and
; says how much of it goes to the video RAM.
; HOW: A character is a column of two tiles, 32 bytes, 16 words.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01450, $C01450)
TextSizeChar:
    rep #$20
    lda.w text_dots_from
    clc
    adc.w #$0020
    sta.w text_dots_from
    lda.w #$0020
    sep #$20
    jsr.w TextSetSendSize
    lda.b #$10
    sta.w text_vram_words
    rts
endif

if !JP == 0
; @routine C0:146A TextCopyChar
; WHAT IT DOES: Copies the next character of the drawn line to where it is sent from.
; HOW: Two tiles.
; WAITS: no.
; Entry: nothing. Exit: Y.
    %at($C0146A, $C0146A)
TextCopyChar:
    lda.b #$02
    sta.w menu_count_inner
    ldy.w text_dots_from
    ldx.w #$9400
    jsr.w TextCopyTiles
    rts
endif

; @routine C0:1479 TextPrepareLine
; WHAT IT DOES: Makes a whole line's tiles ready for the video RAM at once.
; HOW: 56 tiles. A window of kind 2, the one with the money, has its own place in
; the video RAM and is shorter.
; WAITS: no.
; Entry: nothing. Exit: Y.
    %at($C01479, $C015C6)
TextPrepareLine:
    lda.b #$38
    sta.w menu_count_inner
    ldy.w #$9000
    ldx.w #$9400
    jsr.w TextCopyTiles
    rep #$20
    lda.w #$4910
    sta.l bank0(window_tiles_vram)
    clc
    adc.w #$01C0
    sta.w text_vram_next
    lda.w #$0000
    sta.w text_vram_words
    lda.w #$0380
    jsr.w TextSetSendSize
    lda.w #$9000
    sta.w text_dots_from
    lda.w window_kind
    and.w #$00FF
    cmp.w #$0002
    bne .L1
    ldx.w #$4F00
    stx.w window_tiles_vram
    lda.w #$0200
    jsr.w TextSetSendSize
.L1:
    sep #$20
    stz.w text_line_shown
    rts

; @routine C0:14C6 TextCopyTiles
; WHAT IT DOES: Copies tiles of 16 bytes in work RAM.
; HOW: menu_count_inner has their number and is counted down.
; WAITS: no.
; Entry: X where to, Y where from. Exit: Y behind the last.
    %at($C014C6, $C01613)
TextCopyTiles:
    lda.b #$10
.L1:
    xba
    lda.w at_pointer,y
    sta.w at_pointer,x
    inx
    iny
    xba
    dec a
    bne .L1
    dec.w menu_count_inner
    bne TextCopyTiles
    rts

; @routine C0:14DB TextClearTile
; WHAT IT DOES: Clears one tile of 16 bytes in work RAM.
; HOW: Eight words.
; WAITS: no.
; Entry: X the tile. Exit: X behind it.
    %at($C014DB, $C01628)
TextClearTile:
    rep #$20
    lda.w #$0008
.L1:
    stz.w at_pointer,x
    inx
    inx
    dec a
    bne .L1
    sep #$20
    rts

; @routine C0:1936 TextSetSendSize
; WHAT IT DOES: Says how many bytes of text go to the video RAM at the next blank.
; HOW: Stores them at window_tiles_bytes as a word, whatever the caller's width.
; WAITS: no.
; Entry: A the bytes. Exit: nothing.
    %at($C01936, $C01C5A)
TextSetSendSize:
    php
    rep #$20
    sta.l bank0(window_tiles_bytes)
    plp
    rts

; @routine C0:1BBD WindowPutEmptyTile
; WHAT IT DOES: Puts the empty tile into the window's map.
; HOW: Tile 0 for WindowPutTile.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A; X what lay there.
    %at($C01BBD, $C01F1C)
WindowPutEmptyTile:
    ldx.w #$0000

; @routine C0:1BC0 WindowPutTile
; WHAT IT DOES: Puts a tile into the window's map at a row and column and asks for
; the map to go to the screen.
; HOW: The map has 32 words a row; rows count from 1. The tile's bit $2000, in
; front of the sprites, is turned round, and is cleared in what is handed back.
; WAITS: no.
; Entry: X the tile's word; window_put_row the row, window_put_column the column. Exit: the high
; byte of A; X what lay there.
    %at($C01BC0, $C01F1F)
WindowPutTile:
    phb
    phy
    lda.b #$7E
    pha
    plb
    lda.b #$00
    xba
    lda.w window_put_row
    dec a
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    adc.w window_put_column
    asl a
    clc
    adc.w #$9C00
    tay
    lda.w at_pointer,y
    pha
    txa
    eor.w #$2000
    sta.w at_pointer,y
    pla
    and.w #$DFFF
    tax
    sep #$20
    ply
    plb
    lda.b #$44
    jsr.w TextAskScreenUpdate
    rts

; The jump table of TextTakeKana.
if !JP
    %at($C01D54, $C01D54)
TextTakeKanaTable:
    dw lo16(TextTakeKanaFirst)
    dw lo16(TextTakeKanaSecond)
    dw lo16(TextTakeKanaThird)
    dw lo16(TextTakeKanaFourth)
endif
