; New rows and columns of the map while it scrolls: finding out which are wanted, and sending them.

; @routine C0:C59F MapScrollFindEdges
; WHAT IT DOES: Finds the rows and columns that scrolling has brought to the edge,
; and has their tiles made ready.
; HOW: Each scroll value, rounded down to 16 dots, is compared with the one noted.
; A step on gives 1, a step back 2; the second layer's marks stand two bits
; higher. $2F is for columns, $2E for rows. A second layer is looked at only when
; $B9 is set. With bit 2 of the screen mode in $29 nothing at all is wanted.
; WAITS: no.
; Entry: nothing. Exit: a and y as the making of the columns leaves them, or the
; screen mode and the last row mark.
    %at($C0C59F, $C0C59F)
MapScrollFindEdges:
    sep #$10
    rep #$20
    ldx.b #$00
    txy
    lda.b map_x_tile_or_show_way_y
    bne .L1
    lda.b map_scroll_x
    and.w #$FFF0
    beq .L5
    sta.b map_x_tile_or_show_way_y
    cmp.w #$0010
    beq .L4
    bne .L3
.L1:
    lda.b map_scroll_x
    and.w #$FFF0
    bne .L2
    lda.b map_x_tile_or_show_way_y
    stz.b map_x_tile_or_show_way_y
    cmp.w #$0010
    beq .L3
    bne .L4
.L2:
    cmp.b map_x_tile_or_show_way_y
    beq .L5
    sta.b map_x_tile_or_show_way_y
    bpl .L4
.L3:
    inx
.L4:
    inx
.L5:
    lda.b map_y_tile_or_show_part_y
    bne .L6
    lda.b map_scroll_y
    and.w #$FFF0
    beq .L10
    sta.b map_y_tile_or_show_part_y
    cmp.w #$0010
    beq .L9
    bne .L8
.L6:
    lda.b map_scroll_y
    and.w #$FFF0
    bne .L7
    lda.b map_y_tile_or_show_part_y
    stz.b map_y_tile_or_show_part_y
    cmp.w #$0010
    beq .L8
    bne .L9
.L7:
    cmp.b map_y_tile_or_show_part_y
    beq .L10
    sta.b map_y_tile_or_show_part_y
    bpl .L9
.L8:
    iny
.L9:
    iny
.L10:
    stx.b map_columns_wanted
    sty.b map_rows_wanted
    ldx.b layer_2_scrolls
    beq .L22
    ldx.b #$00
    txy
    lda.b second_x_tile_or_flight_show
    bne .L11
    lda.b map_second_scroll_x
    and.w #$FFF0
    beq .L15
    sta.b second_x_tile_or_flight_show
    cmp.w #$0010
    beq .L14
    bne .L13
.L11:
    lda.b map_second_scroll_x
    and.w #$FFF0
    bne .L12
    lda.b second_x_tile_or_flight_show
    stz.b second_x_tile_or_flight_show
    cmp.w #$0010
    beq .L13
    bne .L14
.L12:
    cmp.b second_x_tile_or_flight_show
    beq .L15
    sta.b second_x_tile_or_flight_show
    bpl .L14
.L13:
    inx
.L14:
    inx
.L15:
    lda.b second_y_tile_or_show_frames
    bne .L16
    lda.b map_second_scroll_y
    and.w #$FFF0
    beq .L20
    sta.b second_y_tile_or_show_frames
    cmp.w #$0010
    beq .L19
    bne .L18
.L16:
    lda.b map_second_scroll_y
    and.w #$FFF0
    bne .L17
    lda.b second_y_tile_or_show_frames
    stz.b second_y_tile_or_show_frames
    cmp.w #$0010
    beq .L18
    bne .L19
.L17:
    cmp.b second_y_tile_or_show_frames
    beq .L20
    sta.b second_y_tile_or_show_frames
    bpl .L19
.L18:
    iny
.L19:
    iny
.L20:
    sep #$20
    lda.b map_screen_mode
    bit.b #$04
    beq .L21
    stz.b map_columns_wanted
    stz.b map_rows_wanted
    rts
.L21:
    txa
    asl a
    asl a
    ora.b map_columns_wanted
    sta.b map_columns_wanted
    tya
    asl a
    asl a
    ora.b map_rows_wanted
    sta.b map_rows_wanted
.L22:
    jsr.w MapRowPrepare
    jmp.w MapColumnPrepare

; @routine C0:C692 MapSendEdges
; WHAT IT DOES: Sends the new columns and rows of both layers to video memory.
; HOW: Bit 7 of $2F and $2E is for the first layer, bit 6 for the second. The tiles
; lie in bank 7F: rows at $D000 and $D100, columns at $D200 and $D280. Both marks
; are cleared.
; WAITS: no; to be called in the vertical blank or with the screen off.
; Entry: nothing. Exit: nothing.
    %at($C0C692, $C0C692)
MapSendEdges:
    sep #$20
    rep #$10
    stz.w DAS7H
    lda.b #$7F
    sta.w A1B7
    ldx.w #$1801
    stx.w DMAP7
    lda.b #$81
    sta.w VMAIN
    lda.b map_columns_wanted
    bpl .L1
    ldx.w #$D200
    stx.w A1T7L
    ldx.b map_column_to
    stx.w VMADDL
    lda.b #$40
    sta.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.b map_column_to
    inx
    stx.w VMADDL
    lda.b #$40
    sta.w DAS7L
    lda.b #$80
    sta.w MDMAEN
.L1:
    bit.b map_columns_wanted
    bvc .L2
    ldx.w #$D280
    stx.w A1T7L
    ldx.b map_second_column_to
    stx.w VMADDL
    lda.b #$40
    sta.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.b map_second_column_to
    inx
    stx.w VMADDL
    lda.b #$40
    sta.w DAS7L
    lda.b #$80
    sta.w MDMAEN
.L2:
    stz.b map_columns_wanted
    lda.b #$80
    sta.w VMAIN
    lda.b map_rows_wanted
    bpl .L3
    ldx.w #$D000
    stx.w A1T7L
    ldx.b map_row_to
    stx.w VMADDL
    lda.b map_row_first_part
    sta.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rep #$20
    lda.b map_row_to
    ora.w #$0020
    sta.b map_row_to
    eor.w #$0420
    and.w #$FFE0
    sta.w VMADDL
    sep #$20
    lda.b map_row_rest
    sta.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.b map_row_to
    stx.w VMADDL
    lda.b map_row_first_part
    sta.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    lda.b map_row_rest
    sta.w DAS7L
    rep #$20
    lda.b map_row_to
    eor.w #$0400
    and.w #$FFE0
    sta.w VMADDL
    sep #$20
    lda.b #$80
    sta.w MDMAEN
.L3:
    bit.b map_rows_wanted
    bvc .L4
    ldx.w #$D100
    stx.w A1T7L
    ldx.b second_row_or_film_to
    stx.w VMADDL
    lda.b map_second_row_first_part
    sta.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rep #$20
    lda.b second_row_or_film_to
    ora.w #$0020
    sta.b second_row_or_film_to
    eor.w #$0420
    and.w #$FFE0
    sta.w VMADDL
    sep #$20
    lda.b map_second_row_rest
    sta.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.b second_row_or_film_to
    stx.w VMADDL
    lda.b map_second_row_first_part
    sta.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    lda.b map_second_row_rest
    sta.w DAS7L
    rep #$20
    lda.b second_row_or_film_to
    eor.w #$0400
    and.w #$FFE0
    sta.w VMADDL
    sep #$20
    lda.b #$80
    sta.w MDMAEN
.L4:
    stz.b map_rows_wanted
    rts
