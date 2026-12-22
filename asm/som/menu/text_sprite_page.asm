; Text without a window, made of sprites, and the steps by which any page of text goes on.

; @routine C0:11B6 TextSpritesNextBlock
; WHAT IT DOES: Makes the next block of a line of sprite text ready for the video RAM.
; HOW: Clears the flag its owner waits on, copies the block, and asks for it to be
; sent at the next blank.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A, and Y.
    %at($C011B6, $C011B6)
TextSpritesNextBlock:
    rep #$20
    lda.l bank0(text_owner_flag)
    tax
    sep #$20
    stz.w at_pointer,x
    jsr.w TextSpritesCutBlock
    lda.b #$57
    jsr.w TextAskScreenUpdate

; @routine C0:11CA TextStepDone
; WHAT IT DOES: Nothing: the common end of the steps that show text.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C011CA, $C011CA)
TextStepDone:
    rts

; @routine C0:11CB TextSpritesCutBlock
; WHAT IT DOES: Copies one of the four blocks of a line of sprite text to where it is
; sent from, and says where it goes.
; HOW: The upper tiles, then the lower ones. The outer blocks are 6 tiles wide, the
; two between them 8. After the fourth the window's program goes two steps on.
; WAITS: no.
; Entry: nothing. Exit: Y.
    %at($C011CB, $C011CB)
TextSpritesCutBlock:
    lda.b #$06
    xba
    lda.w text_line_shown
    beq .L1
    cmp.b #$03
    beq .L1
    lda.b #$08
    xba
.L1:
    xba
    sta.w menu_count_rows
    pha
    ldy.w text_dots_from
    ldx.w #$9400
    jsr.w TextSpritesCopyTiles
    rep #$20
    lda.w text_dots_from
    clc
    adc.w #$0010
    tay
    sep #$20
    pla
    sta.w menu_count_rows
    jsr.w TextSpritesCopyTiles
    jsr.w TextSpritesReadOn
    rep #$20
    lda.w text_line_shown
    and.w #$00FF
    asl a
    tax
    lda.l text_sprite_vram,x
    sta.l bank0(window_tiles_vram)
    lda.l text_sprite_bytes,x
    sta.l bank0(window_tiles_bytes)
    lda.w #$0100
    sta.l bank0(text_vram_row_step)
    sep #$20
    inc.w text_line_shown
    lda.b #$04
    cmp.w text_line_shown
    bne .L2
    stz.w text_line_shown
    inc.w text_step
    inc.w text_step
.L2:
    rts

; @routine C0:1235 TextSpritesCopyTiles
; WHAT IT DOES: Copies every second tile of the drawn line and makes sprite tiles of them.
; HOW: The text has two planes, a sprite four: 16 bytes are copied and 16 cleared
; behind them. menu_count_rows has the number of tiles and is counted down.
; WAITS: no.
; Entry: X where to, Y where from. Exit: X behind the last tile, and Y.
    %at($C01235, $C01235)
TextSpritesCopyTiles:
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
    jsr.w TextClearTile
    rep #$20
    tya
    clc
    adc.w #$0010
    tay
    sep #$20
    dec.w menu_count_rows
    bne TextSpritesCopyTiles
    rts

; @routine C0:1257 TextSpritesReadOn
; WHAT IT DOES: Moves the reading place in the drawn line behind the block just copied.
; HOW: A block's size in the line, two tiles of two planes a column, is the same
; number as its bytes for one row of sprite tiles.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01257, $C01257)
TextSpritesReadOn:
    rep #$20
    lda.w text_line_shown
    and.w #$00FF
    asl a
    tax
    lda.l text_sprite_bytes,x
    clc
    adc.w text_dots_from
    sta.w text_dots_from
    sep #$20
    rts

; @routine C0:126F TextNextStep
; WHAT IT DOES: Decides, when a line is shown, whether another one follows or the page is over.
; HOW: A stopped text goes to the page's end. A full line counts up the lines, and the
; last line of the window goes to the end too. Else the program starts again
; with the next line. Sprite text has one line a page: it goes to the end and
; then reads on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0126F, $C0126F)
TextNextStep:
    stz.w text_step
    stz.w window_work_byte
    ldx.w #$9000
    stx.w text_dots_from
    lda.l bank0(text_state)
    bit.b #$80
if !JP == 0
    bne .L1
else
    bne .J1
endif
    and.b #$01
    beq .L3
    lda.l bank0(text_state)
    and.b #$FE
    sta.l bank0(text_state)
    lda.w window_rows
    lsr a
    dec a
    cmp.w text_line
    bne .L2
    sta.w text_line
if !JP == 0
.L1:
    lda.b #$09
else
.J1:
    lda.b #$0D
endif
    sta.w text_step
    bra .L4
.L2:
    inc.w text_line
.L3:
    stz.w text_command
    lda.l bank0(text_mode)
    cmp.b #$07
    bne .L4
if !JP == 0
    lda.b #$09
else
    lda.b #$0D
endif
    sta.w text_step
    lda.b #$53
    sta.w text_command
.L4:
    rts

; @routine C0:12BE TextPageDone
; WHAT IT DOES: Ends a page of text.
; HOW: Where the text stopped for choices, the next thing done is the choosing; else
; the window's program reads its next command from the text. Sprite text tells
; its owner that it is there.
; WAITS: no.
; Entry: A and Y are handed on. Exit: the high byte of A, and Y.
    %at($C012BE, $C012BE)
TextPageDone:
    stz.w window_clear_step
    stz.w window_close_step
    lda.l bank0(text_state)
    ora.b #$50
    sta.l bank0(text_state)
    lda.l bank0(text_state)
    and.b #$80
    beq .L1
    lda.l bank0(text_state)
    and.b #$3F
    sta.l bank0(text_state)
    lda.b #$5A
    sta.w text_command
    stz.w choice_step
    bra .L2
.L1:
    stz.w text_command
    jsr.w TextGoBackToPlace
.L2:
    lda.l bank0(text_mode)
    cmp.b #$07
    bne .L3
    jsr.w TextSpritesReport
.L3:
    stz.w text_step
    rts

; @routine C0:12FF TextPageTurn
; WHAT IT DOES: Runs the next step of clearing the page for new text.
; HOW: Windows and sprite text have a table of steps each; sprite text notes in
; window_clears_inside that this is why its steps run.
; WAITS: no.
; Entry: Y is handed on. Exit: the high byte of A, and Y.
    %at($C012FF, $C012FF)
TextPageTurn:
    lda.b #$00
    xba
    lda.l bank0(text_mode)
    cmp.b #$07
    beq .L1
    lda.w window_clear_step
    asl a
    tax
    jsr.w (TextPageTurnStepTable,x)
    bra .L2
.L1:
    lda.b #$01
    sta.w window_clears_inside
    lda.w window_open_step
    asl a
    tax
    jsr.w (TextPageTurnFlightStepTable,x)
.L2:
    rts

; @routine C0:1322 TextSpritesReport
; WHAT IT DOES: Shows the finished sprite text, or tells its owner that it is ready.
; HOW: With text_caller set only the owner's flag is set; else the sprites are placed.
; WAITS: no.
; Entry: Y is handed on. Exit: the high byte of A, and Y.
    %at($C01322, $C01322)
TextSpritesReport:
    lda.l bank0(text_caller)
    beq .L1
    rep #$20
    lda.l bank0(text_owner_flag)
    tax
    sep #$20
    lda.b #$01
    sta.w at_pointer,x
    bra .L2
.L1:
    jsr.w TextSpritesPlace
.L2:
    rts

; @routine C0:133C TextSpritesPlace
; WHAT IT DOES: Places the eight sprites a line of sprite text is made of.
; HOW: Only while the owner's flag is clear. The sprites' four bytes come from the list
; at text_owner_sprites, from the byte behind its first on, and go to sprites 10 down to
; 3 with 152 dots taken off the place across. All eight are made large.
; WAITS: no.
; Entry: Y is handed on. Exit: the high byte of A, and Y.
    %at($C0133C, $C0133C)
TextSpritesPlace:
    rep #$20
    lda.l bank0(text_owner_flag)
    tax
    lda.w at_pointer,x
    and.w #$00FF
    bne .L2
    lda.l bank0(text_owner_sprites)
    tay
    sep #$20
    ldx.w #$0028
    lda.b #$08
.L1:
    xba
    lda.w at_pointer+1,y
    sec
    sbc.b #$98
    sta.l bank0(sprite_table),x
    lda.w at_pointer+2,y
    sta.l bank0(sprite_table)+1,x
    lda.w at_pointer+3,y
    sta.l bank0(sprite_table)+2,x
    lda.w at_pointer+4,y
    sta.l bank0(sprite_table)+3,x
    iny
    iny
    iny
    iny
    dex
    dex
    dex
    dex
    xba
    dec a
    bne .L1
    lda.l bank0(sprite_high_table)
    ora.b #$80
    sta.l bank0(sprite_high_table)
    lda.b #$AA
    sta.l bank0(sprite_high_table)+1
    lda.l bank0(sprite_high_table)+2
    ora.b #$2A
    sta.l bank0(sprite_high_table)+2
.L2:
    sep #$20
    rts

; @routine C0:193F TextStartPage
; WHAT IT DOES: Starts a page: the text goes on in the first line of an empty window.
; HOW: Chooses where the tiles go in the video RAM and the first tile's number by the
; kind of text and of window, then sets row and column to the window's first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0193F, $C01C63)
TextStartPage:
    ldx.w #$4910
    lda.l bank0(text_mode)
    cmp.b #$07
    bne .L1
    ldx.w #$65A0
    lda.w window_kind
    cmp.b #$01
    beq .L1
    ldx.w #$6590
.L1:
    stx.w text_vram_next
    ldx.w #$0122
    lda.w window_kind
    cmp.b #$02
    bne .L2
    ldx.w #$01E0
.L2:
    stx.w text_free_tile
    lda.w text_left_column
    sta.w text_column
    lda.w text_top_row
    sta.w text_row
    stz.w text_line
    stz.w text_step

; @routine C0:197C TextStartLine
; WHAT IT DOES: Starts a line: no character of it is shown yet.
; HOW: Sets the reading place to the front of the drawn line, the columns left to the
; window's width, and two counters to their start values.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0197C, $C01CA0)
TextStartLine:
    stz.w text_line_shown
    stz.w window_strip_turn
    ldx.w #$9000
    stx.w text_dots_from
    lda.w window_columns
    sta.w text_columns_left
    lda.b #$68
    sta.w skill_icon_sprite
    lda.b #$48
    sta.w cursor_blink_wait
    rts

; The jump table of TextPageTurn.
    %at($C01098, $C01098)
TextPageTurnFlightStepTable:
    dw lo16(WindowFlightStart)
    dw lo16(WindowFlightInside)
    dw lo16(WindowFlightInside)
    dw lo16(WindowFlightInside)
    dw lo16(WindowFlightInside)
    dw lo16(WindowClearEnd)

; The jump table of TextPageTurn.
    %at($C010BE, $C010BE)
TextPageTurnStepTable:
    dw lo16(WindowClearUpperHalf)
    dw lo16(WindowClearLowerHalf)
    dw lo16(WindowClearEnd)
