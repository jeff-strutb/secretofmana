; The way back to a map: where the screen and the objects stood when it was left.

; @routine C1:CBCB MapNoteReturnFar
; WHAT IT DOES: Notes how the map stands now, for another bank.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: nothing. Exit: what MapNoteReturn leaves.
    %at($C1CBCB, $C1CBCB)
MapNoteReturnFar:
    jsr.w MapNoteReturn
    rtl

; @routine C1:CBCF MapNoteReturnAndKeep
; WHAT IT DOES: Notes how the map stands now and keeps a second copy, for a way back later.
; HOW: 256 bytes from $7E:CD00 to $7E:CE00, from the end.
; WAITS: no.
; Entry: nothing. Exit: Y and overflow from MapNoteReturn.
    %at($C1CBCF, $C1CBCF)
MapNoteReturnAndKeep:
    jsr.w MapNoteReturn
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$30
    ldx.w #$00FE
.L1:
    lda.w return_scroll_x,x
    sta.w kept_return,x
    dex
    dex
    bpl .L1
    plb
    rtl

; @routine C1:CBEA MapNoteReturn
; WHAT IT DOES: Notes how the map stands now: the scrolling, its number, the
; hero's plane and the objects' places.
; HOW: The scroll values are those that would bring the led hero to 128, 112 on
; the screen, wrapped at the layers' sizes. A layer whose movement in one
; direction is 0 stays as it is. Then 48 entries of the object list are
; brought up to date where an object stands behind them, and three bytes of
; each are kept.
; WAITS: no.
; Entry: nothing. Exit: A and Y as the last loop leaves them ($0300 and $0090),
; no overflow.
    %at($C1CBEA, $C1CBEA)
MapNoteReturn:
    sep #$20
    rep #$10
    phb
    lda.b #$7E
    pha
    plb
    ldx.b led_hero
    rep #$20
    lda.w object_screen_x,x
    sec
    sbc.w #$0080
    sta.b scratch_a
    sta.b scratch_e
    lda.w object_screen_y,x
    sec
    sbc.w #$0070
    sta.b scratch_c
    sta.b scratch_g
    lda.w layer_follow_way
    and.w #$000F
    bne .L1
    stz.b scratch_a
.L1:
    lda.w layer_1_follow_way_y
    and.w #$000F
    bne .L2
    stz.b scratch_c
.L2:
    lda.w layer_2_follow_way_x
    and.w #$000F
    bne .L3
    stz.b scratch_e
.L3:
    lda.w layer_2_follow_way_y
    and.w #$000F
    bne .L4
    stz.b scratch_g
.L4:
    lda.b map_scroll_x
    clc
    adc.b scratch_a
    bpl .L5
    clc
    adc.b map_wrap_width
.L5:
    cmp.b map_wrap_width
    bcc .L6
    sbc.b map_wrap_width
.L6:
    sta.w return_scroll_x
    lda.b map_scroll_y
    clc
    adc.b scratch_c
    bpl .L7
    clc
    adc.b map_wrap_height
.L7:
    cmp.b map_wrap_height
    bcc .L8
    sbc.b map_wrap_height
.L8:
    sta.w return_scroll_y
    lda.b map_second_scroll_x
    clc
    adc.b scratch_e
    bpl .L9
    clc
    adc.b map_second_wrap_width
.L9:
    cmp.b map_second_wrap_width
    bcc .L10
    sbc.b map_second_wrap_width
.L10:
    sta.w return_second_scroll_x
    lda.b map_second_scroll_y
    clc
    adc.b scratch_g
    bpl .L11
    clc
    adc.b second_wrap_or_hover_drift
.L11:
    cmp.b second_wrap_or_hover_drift
    bcc .L12
    sbc.b second_wrap_or_hover_drift
.L12:
    sta.w return_second_scroll_y
    lda.b map_number
    sta.w return_map_number
    sep #$20
    lda.w object_plane,x
    sta.w return_plane
    ldx.w #$0000
    txy
.L13:
    sep #$20
    lda.w place_table,x
    bpl .L14
    jsr.w MapNoteObjectPlace
.L14:
    lda.w place_looks,x
    sta.w return_places+2,y
    rep #$20
    lda.w place_table+10,x
    sta.w return_places,y
    txa
    clc
    adc.w #$0010
    tax
    iny
    iny
    iny
    cpy.w #$0090
    bcc .L13
    plb
    rts

; @routine C1:CCBA MapNoteObjectPlace
; WHAT IT DOES: Writes where an object stands now into its entry of the map's object list.
; HOW: Its place in units of 16 dots, seven bits across and seven down, and its
; plane as bit 3 of the entry's flags.
; WAITS: no.
; Entry: the entry's offset in the list. Exit: nothing.
    %at($C1CCBA, $C1CCBA)
MapNoteObjectPlace:
    phy
    ldy.w place_record,x
    rep #$20
    lda.w object_x,y
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$007F
    sta.b scratch_a
    lda.w object_y,y
    lsr a
    lsr a
    lsr a
    lsr a
    xba
    and.w #$7F00
    ora.b scratch_a
    sta.w place_table+10,x
    sep #$20
    lda.w object_plane,y
    and.b #$80
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_a
    lda.w place_looks,x
    and.b #$F7
    ora.b scratch_a
    sta.w place_looks,x
    ply
    rts

; @routine C1:CCF5 MapRecallReturn
; WHAT IT DOES: Takes the kept way back as the map to go to.
; HOW: Copies the 256 bytes back from $7E:CE00 and takes the map's number from
; them; the place given with a map is 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CCF5, $C1CCF5)
MapRecallReturn:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$30
    ldx.w #$00FE
.L1:
    lda.w kept_return,x
    sta.w return_scroll_x,x
    dex
    dex
    bpl .L1
    lda.w return_map_number
    sta.b map_number
    lda.w #$0000
    sta.b map_next_y
    plb
    rtl

; @routine C1:CD17 MapScrollAsNoted
; WHAT IT DOES: Sets both layers of a map to the scroll values noted when it was left.
; HOW: Four values, each also rounded down to 16 dots.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CD17, $C1CD17)
MapScrollAsNoted:
    sep #$20
    rep #$10
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w return_scroll_x
    sta.b map_scroll_x
    and.w #$FFF0
    sta.b map_x_tile_or_show_way_y
    lda.w return_scroll_y
    sta.b map_scroll_y
    and.w #$FFF0
    sta.b map_y_tile_or_show_part_y
    lda.w return_second_scroll_x
    sta.b map_second_scroll_x
    and.w #$FFF0
    sta.b second_x_tile_or_flight_show
    lda.w return_second_scroll_y
    sta.b map_second_scroll_y
    and.w #$FFF0
    sta.b second_y_tile_or_show_frames
    sep #$20
    plb
    rtl
