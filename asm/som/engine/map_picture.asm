; Drawing the whole picture of a map: on entering it, and again after it has changed.

; @routine C0:C9E6 MapPictureDrawFar
; WHAT IT DOES: Door for other banks to drawing the whole picture.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0C9E6, $C0C9E6)
MapPictureDrawFar:
    jsr.w MapPictureDraw
    rtl

; @routine C0:C9EA MapEnter
; WHAT IT DOES: Puts a map together, sets the picture to where the heroes come
; in, and draws it.
; HOW: The pieces of the map are unpacked and the fields that can change get tiles
; of their own. With bit 7 of $E8 the picture's place is the one noted when the map
; was left; else it comes from the column in $DE and the row in $DF, so that they
; are in the middle. Bit 0 of $DF goes to bit 7 of $BF. A second layer gets the
; same place, less its own size as often as needed.
; WAITS: no.
; Entry: the map's number in $DC. Exit: nothing.
    %at($C0C9EA, $C0C9EA)
MapEnter:
    sep #$20
    stz.b layer_1_tiles_x
    stz.b layer_2_tiles_x
    stz.b layer_2_scrolls
    jsr.w MapPiecesLay
    jsr.w MapTilesOwn
    rep #$20
    sep #$10
    lda.w #$0000
    sta.b layer_1_fields
    lda.w #$4000
    sta.b layer_2_fields
    ldx.b map_arrival_kind
    bpl .L1
    jsl low(MapScrollAsNoted)
    bra MapPictureDraw
.L1:
    lda.b map_next_x
    and.w #$007F
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.w #$0078
    bpl .L2
    adc.b map_wrap_width
.L2:
    sta.b map_scroll_x
    pha
    and.w #$FFF0
    sta.b map_x_tile_or_show_way_y
    pla
    ldx.b layer_2_scrolls
    beq .L5
.L3:
    cmp.b map_second_wrap_width
    bcc .L4
    sbc.b map_second_wrap_width
    bra .L3
.L4:
    sta.b map_second_scroll_x
    and.w #$FFF0
    sta.b second_x_tile_or_flight_show
.L5:
    sep #$20
    lda.b map_next_y
    lsr a
    ror.b arrival_plane_or_entering
    rep #$20
    and.w #$007F
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.w #$0068
    bpl .L6
    adc.b map_wrap_height
.L6:
    sta.b map_scroll_y
    pha
    and.w #$FFF0
    sta.b map_y_tile_or_show_part_y
    pla
    ldx.b layer_2_scrolls
    beq MapPictureDraw
.L7:
    cmp.b second_wrap_or_hover_drift
    bcc .L8
    sbc.b second_wrap_or_hover_drift
    bra .L7
.L8:
    sta.b map_second_scroll_y
    and.w #$FFF0
    sta.b second_y_tile_or_show_frames

; @routine C0:CA71 MapPictureDraw
; WHAT IT DOES: Draws the whole picture of the map while the screen is off.
; HOW: The scroll in the tile maps is set to the part of a field. Then the upper
; row is laid out and sent 16 times, with the places down going on by a field each
; time; at the end they get back what they had.
; WAITS: no.
; Entry: the places of the layers in $A8 to $AF. Exit: nothing.
    %at($C0CA71, $C0CA71)
MapPictureDraw:
    rep #$20
    sep #$10
    lda.b map_scroll_x
    and.w #$000F
    sta.b layer_1_shown_x
    lda.b map_second_scroll_x
    and.w #$000F
    sta.b layer_2_shown_x
    lda.b map_scroll_y
    pha
    and.w #$000F
    sta.b layer_1_shown_y
    pha
    lda.b map_second_scroll_y
    pha
    and.w #$000F
    sta.b layer_2_shown_y
    pha
    ldx.b #$10
.L1:
    phx
    ldx.b #$02
    ldy.b layer_2_scrolls
    beq .L2
    ldx.b #$0A
.L2:
    stx.b map_rows_wanted
    ldx.b #$00
    stx.b map_columns_wanted
    jsr.w MapRowPrepare
    jsr.w MapSendEdges
    jsr.w MapPictureRowDown
    sep #$10
    plx
    dex
    bne .L1
    rep #$20
    sep #$10
    pla
    sta.b layer_2_shown_y
    pla
    sta.b map_second_scroll_y
    pla
    sta.b layer_1_shown_y
    pla
    sta.b map_scroll_y
    rts

; @routine C0:CAC6 MapPictureRowDown
; WHAT IT DOES: Moves the place of the picture down by a field.
; HOW: The places on the map go round at its lower edge, those in the tile maps
; just count up. The second layer only when the map has one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0CAC6, $C0CAC6)
MapPictureRowDown:
    sep #$10
    rep #$20
    lda.b map_scroll_y
    clc
    adc.w #$0010
    cmp.b map_wrap_height
    bcc .L1
    sbc.b map_wrap_height
.L1:
    sta.b map_scroll_y
    lda.b layer_1_shown_y
    clc
    adc.w #$0010
    sta.b layer_1_shown_y
    sep #$20
    lda.b layer_2_scrolls
    beq .L3
    rep #$20
    lda.b map_second_scroll_y
    clc
    adc.w #$0010
    cmp.b second_wrap_or_hover_drift
    bcc .L2
    sbc.b second_wrap_or_hover_drift
.L2:
    sta.b map_second_scroll_y
    lda.b layer_2_shown_y
    clc
    adc.w #$0010
    sta.b layer_2_shown_y
.L3:
    rts

; @routine C0:CB43 MapPictureRedraw
; WHAT IT DOES: Draws the whole picture anew while the map is shown.
; HOW: As when a map is entered, a row in each frame, from the upper edge down.
; The scroll stays as it is.
; WAITS: for the vertical blank, which clears bit 1 of $EC; 16 times.
; Entry: the places of the layers. Exit: nothing.
    %at($C0CB43, $C0CB43)
MapPictureRedraw:
    sep #$10
    rep #$20
    lda.b map_scroll_y
    pha
    lda.b layer_1_shown_y
    pha
    lda.b map_second_scroll_y
    pha
    lda.b layer_2_shown_y
    pha
    ldx.b #$10
.L1:
    phx
    ldx.b #$02
    ldy.b layer_2_scrolls
    beq .L2
    ldx.b #$0A
.L2:
    stx.b map_rows_wanted
    ldx.b #$00
    stx.b map_columns_wanted
    jsr.w MapRowPrepare
    sep #$20
    lda.b #$02
    tsb.b blank_wanted
.L3:
    bit.b blank_wanted
    bne .L3
    jsr.w MapSendEdges
    jsr.w MapPictureRowDown
    sep #$10
    plx
    dex
    bne .L1
    rep #$20
    pla
    sta.b layer_2_shown_y
    pla
    sta.b map_second_scroll_y
    pla
    sta.b layer_1_shown_y
    pla
    sta.b map_scroll_y
    rts

; @routine C0:CB8C MapPictureRedrawFar
; WHAT IT DOES: Door for other banks to drawing the picture anew.
; HOW: A near call and a far return.
; WAITS: as the drawing does.
; Entry: nothing. Exit: nothing.
    %at($C0CB8C, $C0CB8C)
MapPictureRedrawFar:
    jsr.w MapPictureRedraw
    rtl

; @routine C0:D1F9 MapScrollFirstLeadsDoor
; WHAT IT DOES: Scrolls the first layer by $84 and $86 and lets the second follow.
; HOW: Sets the register widths and goes on in the routine that does it.
; WAITS: no.
; Entry: the steps in $84 and $86; only the high byte of a is handed on. Exit: a as
; that routine leaves it.
    %at($C0D1F9, $C0D1F9)
MapScrollFirstLeadsDoor:
    sep #$30
    jmp.w MapScrollFirstLeads
