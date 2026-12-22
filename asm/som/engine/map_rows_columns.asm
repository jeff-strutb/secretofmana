; The map's picture, a row or a column of fields at a time, made ready for video memory.

; @routine C0:C7C3 MapRowPrepare
; WHAT IT DOES: Makes the rows of fields ready that the next vertical blank is
; to send.
; HOW: When $2E asks for none, a field that was changed gets its turn. From $C0
; on both layers' rows are ready already.
; WAITS: no.
; Entry: y is only handed on. Exit: y the low byte of the last field's offset, or
; as it came when nothing was made.
    %at($C0C7C3, $C0C7C3)
MapRowPrepare:
    sep #$30
    lda.b map_rows_wanted
    beq MapRowPrepareIfChanged
    cmp.b #$C0
    bcc MapRowPrepareLayers

; @routine C0:C7CD MapRowPrepareNothing
; WHAT IT DOES: The end shared by the routines around it when no row is to be made.
; HOW: A return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0C7CD, $C0C7CD)
MapRowPrepareNothing:
    rts

; @routine C0:C7CE MapRowPrepareIfChanged
; WHAT IT DOES: Makes a row ready when a field in the picture was changed.
; HOW: $82 is not 0 then.
; WAITS: no.
; Entry: y is only handed on. Exit: y as the row leaves it, or as it came.
    %at($C0C7CE, $C0C7CE)
MapRowPrepareIfChanged:
    lda.b changed_field_layer
    beq MapRowPrepareNothing
    brl MapRowPrepareChanged

; @routine C0:C7D5 MapRowPrepareLayers
; WHAT IT DOES: Makes the wanted rows ready with the data bank at $7F.
; HOW: Sets the bank for the routine that does it, and puts it back.
; WAITS: no.
; Entry: a what $2E holds, y handed on. Exit: y as the last row leaves it.
    %at($C0C7D5, $C0C7D5)
MapRowPrepareLayers:
    tax
    phb
    lda.b #$7F
    pha
    plb
    txa
    jsr.w MapRowPrepareWanted
    sep #$20
    plb
    rts

; @routine C0:C7E3 MapRowPrepareWanted
; WHAT IT DOES: Makes a new row ready for each layer that wants one.
; HOW: 1 is the row 240 dots down, 2 or 3 the one at the upper edge. $2E then
; says which are ready.
; WAITS: no.
; Entry: a what $2E holds, y handed on. Exit: y the low byte of the last field's
; offset, or as it came.
    %at($C0C7E3, $C0C7E3)
MapRowPrepareWanted:
    and.b #$03
    beq .L2
    cmp.b #$02
    rep #$20
    lda.w #$0000
    bcs .L1
    lda.w #$00F0
.L1:
    sta.b scratch_a
    jsr.w MapRowLayOutFirst
    sep #$20
    lda.b #$80
    tsb.b map_rows_wanted
.L2:
    sep #$30
    lda.b map_rows_wanted
    lsr a
    lsr a
    and.b #$03
    beq MapRowPrepareNothing
    cmp.b #$02
    rep #$20
    lda.w #$0000
    bcs .L3
    lda.w #$00F0
.L3:
    sta.b scratch_a
    jsr.w MapRowLayOutSecond
    sep #$20
    lda.b #$40
    tsb.b map_rows_wanted
    rts

; @routine C0:C820 MapRowPrepareChanged
; WHAT IT DOES: Makes the row of a changed field ready, so that the change is seen.
; HOW: $83 is the row's line in the picture; it goes 16 dots up for the next
; time. Bit 6 of $82 means that the row above is to be done too: it is cleared
; then, and the second time all of $82 is. Bit 7 chooses the second layer.
; WAITS: no.
; Entry: nothing. Exit: y the low byte of the last field's offset.
    %at($C0C820, $C0C820)
MapRowPrepareChanged:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.b changed_field_line
    and.w #$00FF
    sta.b scratch_a
    sep #$20
    sec
    sbc.b #$10
    sta.b changed_field_line
    bit.b changed_field_layer
    lda.b changed_field_layer
    bvc .L1
    eor.b #$40
    sta.b changed_field_layer
    bra .L2
.L1:
    stz.b changed_field_layer
.L2:
    bmi .L3
    lda.b #$80
    sta.b map_rows_wanted
    jsr.w MapRowLayOutFirst
    bra .L4
.L3:
    lda.b #$40
    sta.b map_rows_wanted
    jsr.w MapRowLayOutSecond
.L4:
    sep #$20
    plb
    rts

; @routine C0:C859 MapRowLayOutFirst
; WHAT IT DOES: Lays out a row of fields of the first layer for video memory.
; HOW: From the picture's place and the line given, both going round at the map's
; edges, come the fields; each gives four tiles from $7F:C000. The 17 fields are
; two lines of tiles at $D000 and $D044. $76 is their place in video memory, $6C
; the bytes that fit before the right edge of the two tile maps and $6D the rest.
; WAITS: no.
; Entry: $00 the row's line in the picture. Exit: y the low byte of the last
; field's offset in the table of tiles.
    %at($C0C859, $C0C859)
MapRowLayOutFirst:
    sep #$10
    rep #$20
    lda.b map_scroll_y
    clc
    adc.b scratch_a
    cmp.b map_wrap_height
    bcc .L1
    sbc.b map_wrap_height
.L1:
    and.w #$07F0
    asl a
    asl a
    asl a
    adc.b layer_1_fields
    sta.b work_a
    lda.b map_scroll_x
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.b scratch_e
    rep #$20
    lda.b scratch_a
    clc
    adc.b layer_1_shown_y
    and.w #$00F0
    asl a
    asl a
    ora.w #$5000
    sta.b map_row_to
    lda.b layer_1_shown_x
    sep #$30
    lsr a
    lsr a
    lsr a
    and.b #$1E
    pha
    ora.b map_row_to
    sta.b map_row_to
    pla
    asl a
    adc.b #$04
    sta.b map_row_rest
    sec
    sbc.b #$04
    eor.b #$3F
    inc a
    sta.b map_row_first_part
    xba
    beq .L2
    lda.b #$04
    tsb.b map_row_to+1
.L2:
    ldx.b #$00
.L3:
    sep #$30
    ldy.b scratch_e
    tya
    inc a
    sta.b scratch_e
    cmp.b layer_1_tiles_x
    bcc .L4
    sbc.b layer_1_tiles_x
    sta.b scratch_e
.L4:
    lda.b (work_a),y
    rep #$30
    and.w #$00FF
    asl a
    asl a
    asl a
    tay
    lda.w map_tile_pictures,y
    sta.w map_row_upper,x
    lda.w map_tile_pictures+4,y
    sta.w map_row_lower,x
    inx
    inx
    lda.w map_tile_pictures+2,y
    sta.w map_row_upper,x
    lda.w map_tile_pictures+6,y
    sta.w map_row_lower,x
    inx
    inx
    cpx.w #$0044
    bcc .L3
    rts

; @routine C0:C8EF MapColumnPrepare
; WHAT IT DOES: Makes the columns of fields ready that the next vertical blank is
; to send.
; HOW: Nothing when $2F asks for none, or when both layers' are ready already.
; WAITS: no.
; Entry: y is only handed on. Exit: a what $2F held or as the last column leaves
; it, y the low byte of the last field's offset or as it came.
    %at($C0C8EF, $C0C8EF)
MapColumnPrepare:
    sep #$30
    lda.b map_columns_wanted
    beq MapColumnPrepareNothing
    cmp.b #$C0
    bcc MapColumnPrepareLayers

; @routine C0:C8F9 MapColumnPrepareNothing
; WHAT IT DOES: The end shared by the routines around it when no column is to be
; made.
; HOW: A return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0C8F9, $C0C8F9)
MapColumnPrepareNothing:
    rts

; @routine C0:C8FA MapColumnPrepareLayers
; WHAT IT DOES: Makes the wanted columns ready with the data bank at $7F.
; HOW: Sets the bank for the routine that does it, and puts it back.
; WAITS: no.
; Entry: a what $2F holds, y handed on. Exit: a and y as that routine leaves them.
    %at($C0C8FA, $C0C8FA)
MapColumnPrepareLayers:
    tax
    phb
    lda.b #$7F
    pha
    plb
    txa
    jsr.w MapColumnPrepareWanted
    sep #$20
    plb
    rts

; @routine C0:C908 MapColumnPrepareWanted
; WHAT IT DOES: Makes a new column ready for each layer that wants one.
; HOW: 1 is the column 256 dots to the right, 2 or 3 the one at the left edge.
; $2F then says which are ready.
; WAITS: no.
; Entry: a what $2F holds, y handed on. Exit: a $40 when the second layer's was
; made, else 0; y the low byte of the last field's offset, or as it came.
    %at($C0C908, $C0C908)
MapColumnPrepareWanted:
    and.b #$03
    beq .L2
    cmp.b #$02
    rep #$20
    lda.w #$0000
    bcs .L1
    lda.w #$0100
.L1:
    sta.b scratch_a
    jsr.w MapColumnLayOutFirst
    sep #$20
    lda.b #$80
    tsb.b map_columns_wanted
.L2:
    sep #$30
    lda.b map_columns_wanted
    lsr a
    lsr a
    and.b #$03
    beq MapColumnPrepareNothing
    cmp.b #$02
    rep #$20
    lda.w #$0000
    bcs .L3
    lda.w #$0100
.L3:
    sta.b scratch_a
    jsr.w MapColumnLayOutSecond
    sep #$20
    lda.b #$40
    tsb.b map_columns_wanted
    rts

; @routine C0:C945 MapColumnLayOutFirst
; WHAT IT DOES: Lays out a column of fields of the first layer for video memory.
; HOW: 16 fields from the picture's upper edge down. The count of rows left to
; the lower edge of the map brings the place back to its first row. The tiles
; become two columns at $7F:D200 and $D240, begun at the line where the tile map
; has the picture's upper edge and going round after 32 tiles. $78 is their
; place in video memory.
; WAITS: no.
; Entry: $00 the column's place in the picture. Exit: y the low byte of the last
; field's offset in the table of tiles.
    %at($C0C945, $C0C945)
MapColumnLayOutFirst:
    sep #$30
    rep #$20
    lda.b map_scroll_y
    and.w #$07F0
    sta.b scratch_e
    asl a
    asl a
    asl a
    adc.b layer_1_fields
    sta.b work_a
    lda.b map_wrap_height
    sec
    sbc.b scratch_e
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_e
    lda.b map_scroll_x
    clc
    adc.b scratch_a
    cmp.b map_wrap_width
    bcc .L1
    sbc.b map_wrap_width
.L1:
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b work_k
    sep #$20
    ora.b work_a
    sta.b work_a
    rep #$20
    lda.b layer_1_shown_x
    clc
    adc.b scratch_a
    sep #$20
    lsr a
    lsr a
    lsr a
    and.b #$1E
    sta.b map_column_to
    xba
    lsr a
    lda.b #$50
    bcc .L2
    lda.b #$54
.L2:
    sta.b map_column_to+1
    lda.b #$10
    sta.b scratch_a
    stz.b scratch_b
    lda.b layer_1_shown_y
    lsr a
    lsr a
    and.b #$FC
    tax
    rep #$30
.L3:
    lda.b (work_a)
    and.w #$00FF
    asl a
    asl a
    asl a
    tay
    lda.b work_a
    clc
    adc.w #$0080
    sta.b work_a
    dec.b scratch_e
    bne .L4
    lda.b layer_1_fields
    ora.b work_k
    sta.b work_a
.L4:
    lda.w map_tile_pictures,y
    sta.w map_column_left,x
    lda.w map_tile_pictures+2,y
    sta.w map_column_right,x
    inx
    inx
    lda.w map_tile_pictures+4,y
    sta.w map_column_left,x
    lda.w map_tile_pictures+6,y
    sta.w map_column_right,x
    inx
    inx
    cpx.w #$0040
    bcc .L5
    ldx.w #$0000
.L5:
    dec.b scratch_a
    bne .L3
    rts

; @routine C0:D0C2 MapRowLayOutSecond
; WHAT IT DOES: Lays out a row of fields of the second layer for video memory.
; HOW: As for the first layer, with the tiles from $7F:C800 to $D100 and $D144,
; the place in $A4 and the two lengths in $6E and $6F.
; WAITS: no.
; Entry: $00 the row's line in the picture. Exit: y the low byte of the last
; field's offset in the table of tiles.
    %at($C0D0C2, $C0D0C2)
MapRowLayOutSecond:
    sep #$10
    rep #$20
    lda.b map_second_scroll_y
    clc
    adc.b scratch_a
    cmp.b second_wrap_or_hover_drift
    bcc .L1
    sbc.b second_wrap_or_hover_drift
.L1:
    and.w #$07F0
    asl a
    asl a
    asl a
    adc.b layer_2_fields
    sta.b work_a
    lda.b map_second_scroll_x
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.b scratch_e
    rep #$20
    lda.b scratch_a
    clc
    adc.b layer_2_shown_y
    and.w #$00F0
    asl a
    asl a
    ora.w #$3800
    sta.b second_row_or_film_to
    lda.b layer_2_shown_x
    sep #$30
    lsr a
    lsr a
    lsr a
    and.b #$1E
    pha
    ora.b second_row_or_film_to
    sta.b second_row_or_film_to
    pla
    asl a
    adc.b #$04
    sta.b map_second_row_rest
    sec
    sbc.b #$04
    eor.b #$3F
    inc a
    sta.b map_second_row_first_part
    xba
    beq .L2
    lda.b #$04
    tsb.b second_row_or_film_to+1
.L2:
    ldx.b #$00
.L3:
    sep #$30
    ldy.b scratch_e
    tya
    inc a
    sta.b scratch_e
    cmp.b layer_2_tiles_x
    bcc .L4
    sbc.b layer_2_tiles_x
    sta.b scratch_e
.L4:
    lda.b (work_a),y
    rep #$30
    and.w #$00FF
    asl a
    asl a
    asl a
    tay
    lda.w map_second_tile_pictures,y
    sta.w map_second_row_upper,x
    lda.w map_second_tile_pictures+4,y
    sta.w map_second_row_lower,x
    inx
    inx
    lda.w map_second_tile_pictures+2,y
    sta.w map_second_row_upper,x
    lda.w map_second_tile_pictures+6,y
    sta.w map_second_row_lower,x
    inx
    inx
    cpx.w #$0044
    bcc .L3
    rts

; @routine C0:D158 MapColumnLayOutSecond
; WHAT IT DOES: Lays out a column of fields of the second layer for video memory.
; HOW: As for the first layer, with the tiles from $7F:C800 to $D280 and $D2C0 and
; the place in $A6.
; WAITS: no.
; Entry: $00 the column's place in the picture. Exit: y the low byte of the last
; field's offset in the table of tiles.
    %at($C0D158, $C0D158)
MapColumnLayOutSecond:
    sep #$30
    rep #$20
    lda.b map_second_scroll_y
    and.w #$07F0
    sta.b scratch_e
    asl a
    asl a
    asl a
    adc.b layer_2_fields
    sta.b work_a
    lda.b second_wrap_or_hover_drift
    sec
    sbc.b scratch_e
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_e
    lda.b map_second_scroll_x
    clc
    adc.b scratch_a
    cmp.b map_second_wrap_width
    bcc .L1
    sbc.b map_second_wrap_width
.L1:
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b work_k
    sep #$20
    ora.b work_a
    sta.b work_a
    rep #$20
    lda.b layer_2_shown_x
    clc
    adc.b scratch_a
    sep #$20
    lsr a
    lsr a
    lsr a
    and.b #$1E
    sta.b map_second_column_to
    xba
    lsr a
    lda.b #$38
    bcc .L2
    lda.b #$3C
.L2:
    sta.b map_second_column_to+1
    lda.b #$10
    sta.b scratch_a
    stz.b scratch_b
    lda.b layer_2_shown_y
    lsr a
    lsr a
    and.b #$FC
    tax
    rep #$30
.L3:
    lda.b (work_a)
    and.w #$00FF
    asl a
    asl a
    asl a
    tay
    lda.b work_a
    clc
    adc.w #$0080
    sta.b work_a
    dec.b scratch_e
    bne .L4
    lda.b layer_2_fields
    ora.b work_k
    sta.b work_a
.L4:
    lda.w map_second_tile_pictures,y
    sta.w map_second_column_left,x
    lda.w map_second_tile_pictures+2,y
    sta.w map_second_column_right,x
    inx
    inx
    lda.w map_second_tile_pictures+4,y
    sta.w map_second_column_left,x
    lda.w map_second_tile_pictures+6,y
    sta.w map_second_column_right,x
    inx
    inx
    cpx.w #$0040
    bcc .L5
    ldx.w #$0000
.L5:
    dec.b scratch_a
    bne .L3
    rts
