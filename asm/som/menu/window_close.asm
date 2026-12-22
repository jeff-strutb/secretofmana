; Closing a window, a step a frame, and clearing the text in it.

; @routine C0:0611 TextOrderCloseWindow
; WHAT IT DOES: Text order $51: closes the window, one step a frame.
; HOW: The step in $A15E picks the routine. In the flight the window is made of sprites and closing it takes
; two steps, which have a table of their own.
; WAITS: no.
; Entry: Y the text pointer. Exit: A (its high byte) and Y as the step leaves them.
    %at($C00611, $C00611)
TextOrderCloseWindow:
    lda.b #$00
    xba
    lda.w window_close_step
    asl a
    tax
    lda.l bank0(text_mode)
    cmp.b #$07
    beq .L1
    jsr.w (WindowCloseStepTable,x)
    bra .L2
.L1:
    jsr.w (WindowCloseFlightStepTable,x)
.L2:
    rts

; @routine C0:062A WindowClearUpperHalf
; WHAT IT DOES: First step of clearing the text: the upper half of the window's rows.
; HOW: Sets the place to the start of the text and runs on into the clearing.
; WAITS: no.
; Entry: Y. Exit: A (its high byte) and Y as the clearing leaves them.
    %at($C0062A, $C0062A)
WindowClearUpperHalf:
    lda.w text_left_column
    sta.w window_put_column
    lda.w text_top_row
    sta.w window_put_row
    bra WindowClearRows

; @routine C0:0638 WindowClearLowerHalf
; WHAT IT DOES: Second step of clearing the text: the lower half of the window's rows.
; HOW: Goes on at the place where the first step ended.
; WAITS: no.
; Entry: Y. Exit: A (its high byte) and Y as the clearing leaves them.
    %at($C00638, $C00638)
WindowClearLowerHalf:
    lda.w text_column
    sta.w window_put_column
    lda.w text_row
    sta.w window_put_row

; @routine C0:0644 WindowClearRows
; WHAT IT DOES: Fills half of the window's rows with empty tiles.
; HOW: Two tiles at a time, row after row; an odd width has a single one at the end. The place where it
; ends is kept for the other half.
; WAITS: no.
; Entry: Y. Exit: A (its high byte), and Y, which counts the pairs of tiles.
    %at($C00644, $C00644)
WindowClearRows:
    lda.w window_rows
    lsr a
    sta.w window_rows_left
.L1:
    lda.w window_columns
    lsr a
    bcc .L2
    inc a
.L2:
    sta.w window_columns_left
.L3:
    ldx.w #$0118
    lda.w frameless_window_flag
    beq .L4
    ldx.w #$0000
.L4:
    jsr.w WindowPutTile
    inc.w window_put_column
    lda.w window_columns_left
    cmp.b #$01
    bne .L5
    lda.w window_columns
    lsr a
    bcs .L7
.L5:
    ldx.w #$0118
    lda.w frameless_window_flag
    beq .L6
    ldx.w #$0000
.L6:
    jsr.w WindowPutTile
.L7:
    iny
    inc.w window_put_column
    dec.w window_columns_left
    bne .L3
    lda.w text_left_column
    sta.w window_put_column
    inc.w window_put_row
    dec.w window_rows_left
    bne .L1
    lda.w window_put_column
    sta.w text_column
    lda.w window_put_row
    sta.w text_row
    inc.w window_clear_step
    rts

; @routine C0:06A8 WindowClearEnd
; WHAT IT DOES: Last step of clearing the text: writing starts again at the top left and the text goes on.
; HOW: The text pointer moves on behind the order, unless bit 4 of the flags at $1D00 says that no order
; stands there. The step counters go back to zero.
; WAITS: no.
; Entry: A (its high byte). Exit: A (its high byte), that of the text pointer if it moved.
    %at($C006A8, $C006A8)
WindowClearEnd:
    jsr.w TextStartPage
    stz.w window_clear_step
    lda.b #$00
    stz.w text_command
    lda.l bank0(text_state)
    and.b #$10
    pha
    bne .L1
    rep #$20
    lda.l bank0(text_pointer)
    inc a
    sta.l bank0(text_pointer)
    sep #$20
.L1:
    pla
    and.b #$EE
    sta.l bank0(text_state)
    stz.w window_clear_step
    stz.w window_open_step
    stz.w window_clears_inside
    rts

; @routine C0:06DA WindowCloseFlight
; WHAT IT DOES: First step of closing a window in the flight: switches off the actor that shows it.
; HOW: The first byte of the actor's record, whose address was kept, becomes 0.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte), that of the record's address.
    %at($C006DA, $C006DA)
WindowCloseFlight:
    rep #$20
    lda.l bank0(text_owner_flag)
    tax
    sep #$20
    stz.w at_pointer,x
    inc.w window_close_step
    rts

; @routine C0:06EA WindowCloseShrinkRows
; WHAT IT DOES: First step of closing a window: each frame the top row moves one tile down and the bottom
; row one up, until the two meet.
; HOW: The first time it takes the place and size from the tables, works out the four edges, and asks for
; the message window to be sent, which else is only sent at the fighting code's word. At the end two
; tiles, empty but for one row, are made to be sent and the next step is prepared. The original also reads
; the byte behind the order and makes no use of it.
; WAITS: no.
; Entry: Y the text pointer. Exit: A (its high byte), and Y as the last work leaves it.
    %at($C006EA, $C006EA)
WindowCloseShrinkRows:
    lda.w window_work_byte
    bne .L2
    lda.w window_kind
    cmp.b #$01
    bne .L1
    lda.l bank0(window_requests)
    ora.b #$08
    sta.l bank0(window_requests)
    lda.l bank0(text_status)
    ora.b #$05
    sta.l bank0(text_status)
    lda.l bank0(text_send_wanted)
    and.b #$DF
    sta.l bank0(text_send_wanted)
.L1:
    lda.l bank0(text_bank)
    iny
    phb
    pha
    plb
    lda.w at_pointer,y
    plb
    sep #$20
    jsr.w WindowLoadPlace
    pha
    lda.b #$01
    sta.w window_work_byte
    pla
    sta.w window_left
    clc
    adc.w window_columns_left
    sta.w window_right
    xba
    sta.w window_top
    clc
    adc.w window_rows_left
    inc a
    sta.w window_bottom
    inc.w window_columns
    inc.w window_columns
.L2:
    lda.w window_columns
    sta.w window_columns_left
    lda.w window_left
    sta.w window_put_column
    lda.w window_top
    sta.w window_put_row
.L3:
    jsr.w WindowPutEmptyTile
    inc.w window_put_row
    jsr.w WindowPutTile
    dec.w window_put_row
    inc.w window_put_column
    dec.w window_columns_left
    bne .L3
    lda.w window_columns
    sta.w window_columns_left
    dec.w window_rows_left
    beq .L5
    lda.w window_left
    sta.w window_put_column
    lda.w window_bottom
    sta.w window_put_row
.L4:
    jsr.w WindowPutEmptyTile
    dec.w window_put_row
    jsr.w WindowPutTile
    inc.w window_put_row
    inc.w window_put_column
    dec.w window_columns_left
    bne .L4
    inc.w window_top
    dec.w window_bottom
    dec.w window_rows_left
    bne .L6
.L5:
    stz.w window_tile_buffer
    ldx.w #$9400
    ldy.w #$9401
    rep #$20
    lda.w #$001F
    mvn $7E,$7E
    lda.w #$00FF
    sta.w window_tile_buffer+14
    ldx.w #$4900
    txa
    sta.l bank0(window_tiles_vram)
    lda.w #$0020
    sta.l bank0(window_tiles_bytes)
    sep #$20
    lda.b #$07
    jsr.w TextAskScreenUpdate
    inc.w window_close_step
    lda.w window_columns
    dec a
    dec a
    sta.w window_columns_left
    inc.w window_right
.L6:
    rts

; @routine C0:07E0 WindowCloseFlatten
; WHAT IT DOES: Second step of closing a window: the two rows left become plain, without the ornaments.
; HOW: The upper row with one tile, the lower with the same upside down. A window without a frame (the flag
; $CFF8, which nothing sets) would take its old background pattern back and go to the last step.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
    %at($C007E0, $C007E0)
WindowCloseFlatten:
    lda.w frameless_window_flag
    beq .L1
    lda.b #$04
    sta.w window_close_step
    lda.b #$00
    xba
    lda.w window_skin
    tax
    lda.w nmi_jump_kept
    sta.w skin_backgrounds,x
    bra .L4
.L1:
    lda.w window_left
    sta.w window_put_column
    pha
    lda.w window_top
    sta.w window_put_row
    lda.w window_columns
    sta.w window_columns_left
    pha
.L2:
    ldx.w #$0120
    phx
    jsr.w WindowPutTile
    plx
    inc.w window_put_column
    dec.w window_columns_left
    bne .L2
    pla
    sta.w window_columns_left
    pla
    sta.w window_put_column
    inc.w window_put_row
.L3:
    ldx.w #$8120
    phx
    jsr.w WindowPutTile
    plx
    inc.w window_put_column
    dec.w window_columns_left
    bne .L3
    inc.w window_close_step
    lda.w window_columns
    dec a
    dec a
    sta.w window_columns_left
.L4:
    rts

; @routine C0:0844 WindowCloseShrinkSides
; WHAT IT DOES: Third step of closing a window: each frame two columns go on the left and two on the right.
; HOW: Left, right, left, right; as soon as the count of columns runs out the next step's turn has come.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
    %at($C00844, $C00844)
WindowCloseShrinkSides:
    lda.w window_left
    sta.w window_put_column
    lda.w window_top
    sta.w window_put_row
    jsr.w WindowPullLeftColumn
    inc.w window_left
    dec.w window_columns_left
    beq .L1
    lda.w window_right
    sta.w window_put_column
    dec.w window_put_row
    jsr.w WindowPullRightColumn
    dec.w window_right
    dec.w window_columns_left
    beq .L1
    lda.w window_left
    sta.w window_put_column
    lda.w window_top
    sta.w window_put_row
    jsr.w WindowPullLeftColumn
    inc.w window_left
    dec.w window_columns_left
    beq .L1
    lda.w window_right
    sta.w window_put_column
    dec.w window_put_row
    jsr.w WindowPullRightColumn
    dec.w window_right
    dec.w window_columns_left
    bne .L2
.L1:
    inc.w window_close_step
.L2:
    rts

; @routine C0:089E WindowCloseSquare
; WHAT IT DOES: Fourth step of closing a window: takes away the last square of four tiles.
; HOW: Four empty tiles, round the square.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
    %at($C0089E, $C0089E)
WindowCloseSquare:
    lda.w window_left
    sta.w window_put_column
    lda.w window_top
    sta.w window_put_row
    jsr.w WindowPutEmptyTile
    inc.w window_put_row
    jsr.w WindowPutEmptyTile
    inc.w window_put_column
    jsr.w WindowPutEmptyTile
    dec.w window_put_row
    jsr.w WindowPutEmptyTile
    inc.w window_close_step
    rts

; @routine C0:08C3 WindowCloseEnd
; WHAT IT DOES: Last step of closing a window: the text goes on behind the order, with no window.
; HOW: The top of the window map is cleared, unless it was the money window. The text pointer moves on
; unless it was put aside, the text is marked as closed, and if this was the money window it counts as
; gone and the turn goes back to the window of the text.
; WAITS: no.
; Entry: A (its high byte) and Y. Exit: A (its high byte) and Y, 0 if the map was cleared.
    %at($C008C3, $C008C3)
WindowCloseEnd:
    lda.w window_kind
    cmp.b #$02
    beq .L2
    ldy.w #$002C
    ldx.w #$0000
.L1:
    stz.w window_map,x
    inx
    dey
    bne .L1
.L2:
    stz.w window_close_step
    stz.w window_work_byte
    stz.w text_command
    lda.l bank0(text_status)
    bit.b #$80
    bne .L3
    rep #$20
    lda.l bank0(text_pointer)
    inc a
    sta.l bank0(text_pointer)
    sep #$20
.L3:
    lda.l bank0(text_state)
    ora.b #$80
    sta.l bank0(text_state)
    lda.w window_kind
    cmp.b #$02
    bne .L4
    lda.b #$01
    trb.w money_window_open
.L4:
    jsr.w TextGoBackToPlace
    rts

; @routine C0:0B1D WindowPullRightColumn
; WHAT IT DOES: Takes away the last column of a closing window: its two tiles move one column to the left.
; HOW: The old place gets an empty tile and hands back the one that stood there.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
    %at($C00B1D, $C00B1D)
WindowPullRightColumn:
    jsr.w WindowPutEmptyTile
    dec.w window_put_column
    jsr.w WindowPutTile
    inc.w window_put_column
    inc.w window_put_row
    jsr.w WindowPutEmptyTile
    dec.w window_put_column
    jsr.w WindowPutTile
    rts

; @routine C0:0B36 WindowPullLeftColumn
; WHAT IT DOES: Takes away the first column of a closing window: its two tiles move one column to the right.
; HOW: As for the last column, the other way.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
    %at($C00B36, $C00B36)
WindowPullLeftColumn:
    jsr.w WindowPutEmptyTile
    inc.w window_put_column
    jsr.w WindowPutTile
    dec.w window_put_column
    inc.w window_put_row
    jsr.w WindowPutEmptyTile
    inc.w window_put_column
    jsr.w WindowPutTile
    rts

; The jump table of TextOrderCloseWindow.
    %at($C010A4, $C010A4)
WindowCloseFlightStepTable:
    dw lo16(WindowCloseFlight)
    dw lo16(WindowCloseEnd)

; The jump table of TextOrderCloseWindow.
    %at($C010D0, $C010D0)
WindowCloseStepTable:
    dw lo16(WindowCloseShrinkRows)
    dw lo16(WindowCloseFlatten)
    dw lo16(WindowCloseShrinkSides)
    dw lo16(WindowCloseSquare)
    dw lo16(WindowCloseEnd)
