; Opening a window, a step a frame: a small square, its growth to the sides, then up and down.

; @routine C0:0229 TextOrderOpenWindow
; WHAT IT DOES: Text order $50: opens the window, one step a frame.
; HOW: The step in $A15C picks the routine. In the flight there is no layer for the text, so another table
; of steps draws the window as sprites; there the window is always one of the two that are not the talk
; window. The original also reads the byte behind the order and makes no use of it.
; WAITS: no.
; Entry: Y the text pointer. Exit: A (its high byte) and Y as the step leaves them.
    %at($C00229, $C00229)
TextOrderOpenWindow:
    tyx
    inx
    lda.l bank0(text_bank)
    phb
    pha
    plb
    lda.w at_pointer,x
    plb
    lda.b #$00
    xba
    lda.w window_open_step
    asl a
    tax
    lda.l bank0(text_mode)
    cmp.b #$07
    beq .L1
    jsr.w (WindowOpenStepTable,x)
    bra .L3
.L1:
    lda.w window_kind
    bne .L2
    lda.b #$01
    sta.w window_kind
.L2:
    stz.w window_clears_inside
    jsr.w (WindowOpenFlightStepTable,x)
    lda.b #$20
    jsr.w TextAskScreenUpdate
.L3:
    rts

; @routine C0:090F WindowOpenStart
; WHAT IT DOES: First step of opening a window: its tiles, its colours and the flags.
; HOW: Clears the tile buffer, loads the frame and background tiles, and the colours unless it is the
; message window, which gets them later. With the flag $CFF8 (nothing sets it) the background would become
; pattern 4 for as long as the window is open and the drawing of the frame would be left out.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte) and Y, as the last loading leaves it.
    %at($C0090F, $C0090F)
WindowOpenStart:
    lda.b #$02
    sta.w status_level_shown
    ldx.w #$9C00
    stx.w staff_roll_put_at
    stz.w window_tile_buffer
    rep #$20
    lda.w #$06FF
    ldx.w #$9400
    ldy.w #$9401
    mvn $7E,$7E
    sep #$20
    jsr.w WindowLoadTiles
    lda.w window_kind
    cmp.b #$01
    beq .L1
    jsr.w WindowLoadColours
.L1:
    lda.b #$0F
    sta.l bank0(text_status)
    inc.w window_open_step
    lda.w frameless_window_flag
    beq .L2
    lda.b #$00
    xba
    lda.w window_skin
    tax
    lda.w skin_backgrounds,x
    sta.w nmi_jump_kept
    lda.b #$04
    sta.w skin_backgrounds,x
    lda.b #$05
    sta.w window_open_step
    jsr.w WindowLoadPlace
.L2:
    lda.b #$20
    jsr.w TextAskScreenUpdate
    rts

; @routine C0:0968 WindowLoadColours
; WHAT IT DOES: Loads the colours of the window for the current skin.
; HOW: The frame's palette, the background's, and the frame's once more for the letters, whose last colour
; is then made violet.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte), and Y the end of the palette read last.
    %at($C00968, $C00968)
WindowLoadColours:
    lda.b #$00
    xba
    lda.w window_skin
    tax
    lda.l skin_frame_palette,x
    rep #$20
    asl a
    sta.w menu_scratch
    asl a
    clc
    adc.w menu_scratch
    tay
    sep #$20
    ldx.w #$0000
    phy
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
    ldx.w #$0008
    sep #$20
    jsr.w WindowLoadPalette
    ply
    ldx.w #$0010
    jsr.w WindowLoadPalette
    rep #$20
    lda.w #$7C1F
    sta.l bank0(screen_palettes)+22
    sep #$20
    rts

; @routine C0:09BA WindowLoadTiles
; WHAT IT DOES: Puts the tiles of the window in the buffer: eight for the frame, eight for the background
; and a tile with one filled row.
; HOW: The skin gives the frame, $80 bytes a skin; the pattern chosen for that skin gives the background.
; Then the place in video memory and the length of the transfer are set.
; WAITS: no.
; Entry: nothing. Exit: Y, the low byte of the end of the tiles.
    %at($C009BA, $C009BA)
WindowLoadTiles:
    ldy.w #$0000
    sty.w text_draw_step
    ldy.w #$9400
    rep #$20
    lda.w window_skin
    and.w #$00FF
    xba
    lsr a
    clc
    adc.w #$D080
    tax
    lda.w #$0008
    sta.w menu_scratch
.L1:
    lda.w #$000F
    mvn $7E,$D2
    tya
    clc
    adc.w text_draw_step
    tay
    lda.w menu_scratch
    dec a
    sta.w menu_scratch
    bne .L1
    sep #$20
    lda.b #$00
    xba
    lda.w window_skin
    tax
    lda.w skin_backgrounds,x
    rep #$20
    xba
    lsr a
    clc
    adc.w #$D480
    tax
    lda.w #$0008
    sta.w menu_scratch
.L2:
    lda.w #$000F
    mvn $7E,$D2
    tya
    clc
    adc.w text_draw_step
    tay
    lda.w menu_scratch
    dec a
    sta.w menu_scratch
    bne .L2
    tyx
    lda.w #$00FF
    sta.w at_pointer+14,x
    lda.w #$4880
    sta.l bank0(window_tiles_vram)
    lda.w #$0110
    jsr.w TextSetSendSize
    sep #$20
    rts

; @routine C0:0A34 WindowOpenSquare
; WHAT IT DOES: Second step of opening a window: a square of four corners in the middle.
; HOW: The place comes from the tables; the edges to the left, right, top and bottom are kept for the next
; steps. The message window skips the growing and gets its frame at once.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte), and Y as the tables gave it.
    %at($C00A34, $C00A34)
WindowOpenSquare:
    jsr.w WindowLoadPlace
    sta.w window_put_column
    sta.w window_left
    inc a
    sta.w window_right
    xba
    sta.w window_put_row
    sta.w window_top
    inc a
    sta.w window_bottom
    ldx.w #$0120
    jsr.w WindowPutTile
    inc.w window_put_row
    ldx.w #$8120
    jsr.w WindowPutTile
    dec.w window_put_row
    inc.w window_put_column
    ldx.w #$4120
    jsr.w WindowPutTile
    inc.w window_put_row
    ldx.w #$C120
    jsr.w WindowPutTile
    inc.w window_open_step
    lda.w window_kind
    cmp.b #$01
    bne .L1
    lda.b #$03
    sta.w window_open_step
    lda.w text_top_row
    sta.w window_top
    lda.w text_left_column
    dec a
    sta.w window_left
.L1:
    rts

; @routine C0:0A8D WindowOpenGrowSides
; WHAT IT DOES: Third step of opening a window: the frame grows two columns to the left and two to the
; right each frame.
; HOW: The first column of a side is drawn from the top down, the second from the bottom up. As soon as the
; count of columns runs out the next step's turn has come.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
    %at($C00A8D, $C00A8D)
WindowOpenGrowSides:
    lda.w window_top
    sta.w window_put_row
    lda.w window_left
    sta.w window_put_column
    ldx.w #$0120
    jsr.w WindowPutTile
    inc.w window_put_row
    ldx.w #$8120
    jsr.w WindowPutTile
    dec.w window_put_column
    lda.w window_put_column
    sta.w window_left
    dec.w window_columns_left
    beq .L1
    ldx.w #$8120
    jsr.w WindowPutTile
    dec.w window_put_row
    ldx.w #$0120
    jsr.w WindowPutTile
    dec.w window_put_column
    lda.w window_put_column
    sta.w window_left
    dec.w window_columns_left
    beq .L1
    lda.w window_top
    sta.w window_put_row
    lda.w window_right
    sta.w window_put_column
    ldx.w #$0120
    jsr.w WindowPutTile
    inc.w window_put_row
    ldx.w #$8120
    jsr.w WindowPutTile
    inc.w window_put_column
    lda.w window_put_column
    sta.w window_right
    dec.w window_columns_left
    beq .L1
    ldx.w #$8120
    jsr.w WindowPutTile
    dec.w window_put_row
    ldx.w #$0120
    jsr.w WindowPutTile
    inc.w window_put_column
    lda.w window_put_column
    sta.w window_right
    dec.w window_columns_left
    bne .L2
.L1:
    inc.w window_open_step
.L2:
    rts

; @routine C0:0B4F WindowOpenFrameRows
; WHAT IT DOES: Fourth step of opening a window: the top and bottom rows get the ornaments of the skin.
; HOW: The skin has a list of tiles for the left half of a row, 30 bytes a skin. The right half is the same
; list backwards and mirrored, the bottom row the top one upside down.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte), and Y the place in the list where the drawing ended.
    %at($C00B4F, $C00B4F)
WindowOpenFrameRows:
    lda.w window_left
    sta.w window_put_column
    lda.w window_top
    sta.w window_put_row
    lda.w window_columns
    inc a
    inc a
    lsr a
    bcc .L1
    inc a
.L1:
    sta.w window_columns_left
    lda.b #$00
    xba
    lda.w window_skin
    rep #$20
    asl a
    sta.w menu_scratch
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.w menu_scratch
    tax
    sep #$20
    phx
.L2:
    lda.l skin_frame_row,x
    xba
    inx
    lda.l skin_frame_row,x
    inx
    xba
    txy
    tax
    jsr.w WindowPutTile
    tyx
    inc.w window_put_column
    dec.w window_columns_left
    bne .L2
    lda.w window_columns
    inc a
    inc a
    lsr a
    sta.w window_columns_left
    bcc .L3
    dex
    dex
.L3:
    dex
.L4:
    lda.l skin_frame_row,x
    eor.b #$40
    xba
    dex
    lda.l skin_frame_row,x
    dex
    txy
    tax
    jsr.w WindowPutTile
    tyx
    inc.w window_put_column
    dec.w window_columns_left
    bne .L4
    lda.w window_columns
    inc a
    inc a
    lsr a
    bcc .L5
    inc a
.L5:
    sta.w window_columns_left
    inc.w window_put_row
    ldx.w #$0000
    lda.w window_left
    sta.w window_put_column
    plx
.L6:
    lda.l skin_frame_row,x
    xba
    inx
    lda.l skin_frame_row,x
    inx
    eor.b #$80
    txy
    xba
    tax
    jsr.w WindowPutTile
    tyx
    inc.w window_put_column
    dec.w window_columns_left
    bne .L6
    lda.w window_columns
    inc a
    inc a
    lsr a
    sta.w window_columns_left
    bcc .L7
    dex
    dex
.L7:
    dex
.L8:
    lda.l skin_frame_row,x
    eor.b #$C0
    xba
    dex
    lda.l skin_frame_row,x
    dex
    txy
    tax
    jsr.w WindowPutTile
    tyx
    inc.w window_put_column
    dec.w window_columns_left
    bne .L8
    stz.w menu_count_inner
    stz.w menu_count_inner+1
    inc.w window_open_step
    rts

; @routine C0:0C2A WindowOpenGrowRows
; WHAT IT DOES: Fifth step of opening a window: the top row moves one tile up and the bottom row one tile
; down each frame, with the inside of the window between them.
; HOW: Each new tile takes the place of a tile of the frame, which is drawn again one row further out. The
; side tiles come from the skin's list, one more each frame, and the lower half uses them upside down.
; When no row is left the next step's turn has come. An odd number of rows would run out after the top
; row; the original then leaves a word on the stack and returns to a wrong address, but every window has
; an even number.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
    %at($C00C2A, $C00C2A)
WindowOpenGrowRows:
    lda.w window_columns
    lsr a
    bcc .L1
    inc a
.L1:
    sta.w window_columns_left
    lda.w window_left
    sta.w window_put_column
    lda.w window_top
    sta.w window_put_row
    lda.b #$00
    xba
    lda.w window_skin
    rep #$20
    asl a
    asl a
    asl a
    clc
    adc.w menu_count_inner
    tax
    sep #$20
    lda.l skin_frame_side,x
    inx
    xba
    lda.l skin_frame_side,x
    xba
    tax
    phx
    jsr.w WindowPutTile
    dec.w window_put_row
    jsr.w WindowPutTile
    inc.w window_put_column
    inc.w window_put_row
.L2:
    ldx.w #$0118
    jsr.w WindowPutTile
    dec.w window_put_row
    jsr.w WindowPutTile
    lda.w window_columns_left
    cmp.b #$01
    bne .L3
    lda.w window_columns
    lsr a
    bcs .L4
.L3:
    inc.w window_put_column
    inc.w window_put_row
    ldx.w #$0118
    jsr.w WindowPutTile
    dec.w window_put_row
    jsr.w WindowPutTile
.L4:
    inc.w window_put_column
    inc.w window_put_row
    dec.w window_columns_left
    bne .L2
    rep #$20
    pla
    pha
    eor.w #$4000
    tax
    sep #$20
    jsr.w WindowPutTile
    dec.w window_put_row
    jsr.w WindowPutTile
    lda.w window_put_row
    sta.w window_top
    dec.w window_rows_left
    bne .L5
    brl .L10
.L5:
    lda.w window_columns
    lsr a
    bcc .L6
    inc a
.L6:
    sta.w window_columns_left
    lda.w window_bottom
    sta.w window_put_row
    lda.w window_left
    sta.w window_put_column
    rep #$20
    pla
    eor.w #$8000
    tax
    phx
    sep #$20
    jsr.w WindowPutTile
    inc.w window_put_row
    jsr.w WindowPutTile
    inc.w window_put_column
    dec.w window_put_row
.L7:
    ldx.w #$0118
    jsr.w WindowPutTile
    inc.w window_put_row
    jsr.w WindowPutTile
    inc.w window_put_column
    dec.w window_put_row
    lda.w window_columns_left
    cmp.b #$01
    bne .L8
    lda.w window_columns
    lsr a
    bcs .L9
.L8:
    ldx.w #$0118
    jsr.w WindowPutTile
    inc.w window_put_row
    jsr.w WindowPutTile
    inc.w window_put_column
    dec.w window_put_row
.L9:
    dec.w window_columns_left
    bne .L7
    rep #$20
    pla
    eor.w #$4000
    tax
    sep #$20
    jsr.w WindowPutTile
    inc.w window_put_row
    jsr.w WindowPutTile
    lda.w window_put_row
    sta.w window_bottom
    dec.w window_rows_left
    bne .L11
.L10:
    inc.w window_open_step
.L11:
    inc.w menu_count_inner
    inc.w menu_count_inner
    rts

; @routine C0:0D51 WindowOpenEnd
; WHAT IT DOES: Last step of opening a window: the text goes on behind the order.
; HOW: The writing starts at the top left, the flags of the opening are taken back, the text pointer moves
; on by one and, if this was the money window, the turn goes back to the window of the text.
; WAITS: no.
; Entry: Y, handed through. Exit: A (its high byte) and Y.
    %at($C00D51, $C00D51)
WindowOpenEnd:
    stz.w window_open_step
    jsr.w TextStartPage
    stz.w text_command
    lda.l bank0(text_state)
    and.b #$FA
    sta.l bank0(text_state)
    lda.l bank0(message_text_flags)
    and.b #$FC
    sta.l bank0(message_text_flags)
    rep #$20
    lda.l bank0(text_pointer)
    inc a
    sta.l bank0(text_pointer)
    sep #$20
    jsr.w TextGoBackToPlace
    rts

; @routine C0:0DFC WindowLoadPalette
; WHAT IT DOES: Puts one palette of three colours in the copy of the colour memory.
; HOW: Six bytes behind the first colour, which stays. Then the skin's main colour goes over the second
; colour of the frame and of the letters.
; WAITS: no.
; Entry: X the place among the colours, Y the place in the palette table. Exit: Y the end of the palette.
    %at($C00DFC, $C00DFC)
WindowLoadPalette:
    phb
    lda.b #$D2
    pha
    plb
    lda.b #$06
.L1:
    xba
    lda.w window_palettes,y
    sta.l bank0(staff_roll_palette),x
    xba
    inx
    iny
    dec a
    bne .L1
    plb
    rep #$20
    lda.w window_skin
    and.w #$00FF
    asl a
    tax
    lda.w skin_main_colour,x
    sta.l bank0(staff_roll_palette)+2
    sta.l bank0(screen_palettes)+20
    sep #$20
    rts

; The jump table of TextOrderOpenWindow.
    %at($C010A8, $C010A8)
WindowOpenFlightStepTable:
    dw lo16(WindowFlightStart)
    dw lo16(WindowFlightFrameRow)
    dw lo16(WindowFlightInside)
    dw lo16(WindowFlightInside)
    dw lo16(WindowFlightFrameRow)
    dw lo16(WindowFlightFrameRow)
    dw lo16(WindowFlightInside)
    dw lo16(WindowFlightInside)
    dw lo16(WindowFlightFrameRow)
    dw lo16(WindowFlightPause)
    dw lo16(WindowOpenEnd)

; The jump table of TextOrderOpenWindow.
    %at($C010C4, $C010C4)
WindowOpenStepTable:
    dw lo16(WindowOpenStart)
    dw lo16(WindowOpenSquare)
    dw lo16(WindowOpenGrowSides)
    dw lo16(WindowOpenFrameRows)
    dw lo16(WindowOpenGrowRows)
    dw lo16(WindowOpenEnd)
