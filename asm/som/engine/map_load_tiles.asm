; Loading a map's tiles and colours, and the small tiles every map shares.

; @routine C1:F403 MapLoadTilesAndColours
; WHAT IT DOES: Loads the colours and all the tiles a map needs.
; HOW: The moving tiles, the colours, the status line's tiles, the shadows, and last the map's own set.
; WAITS: no.
; Entry: the set of colours in $1B, the set of tiles in $1C. Exit: a from the last step.
    %at($C1F403, $C1F403)
MapLoadTilesAndColours:
    jsr.w MapLoadMovingTiles
    jsr.w MapLoadTileColours
    jsr.w MapLoadLineTiles
    jsr.w MapLoadShadows
    jsr.w MapLoadTileSet
    rtl

; @routine C1:F413 MapLoadTileSet
; WHAT IT DOES: Puts the map's set of tiles together in video memory.
; HOW: A set is a list of runs in bank CC, from where the table at CC:E27E says up to where the next set
; begins. A run has three bytes: a word with the first tile and its kind, and the number of tiles. They
; follow each other from $0000 of video memory on.
; WAITS: no.
; Entry: the set in the low six bits of $1C. Exit: a from the last run.
    %at($C1F413, $C1F413)
MapLoadTileSet:
    sep #$30
    lda.b #$80
    sta.w VMAIN
    lda.b #$CC
    sta.b work_c
    lda.b work_m
    and.b #$3F
    asl a
    tax
    rep #$20
    lda.l tile_sets,x
    sta.b work_a
    lda.l tile_sets+2,x
    sec
    sbc.b work_a
    sta.b object_now
    lda.w #$0000
    ldy.b #$00
    sta.w VMADDL
    lda.w #$1801
    sta.w DMAP7
.L1:
    rep #$30
    lda.b [work_a],y
    iny
    iny
    phy
    jsr.w MapLoadTileRun
    rep #$30
    ply
    iny
    cpy.b object_now
    bcc .L1
    rts

; @routine C1:F456 MapLoadTileRun
; WHAT IT DOES: Sends one run of tiles to video memory, whatever way they are kept in ROM.
; HOW: The top three bits of the word are the kind. Below $80: two planes a tile, with bits 6 and 5 for
; what fills the third and the fourth. $80 and $A0: three planes, with bit 5 for the fourth. $C0: whole
; tiles, by DMA. $E0: whole tiles in pairs, with number and count doubled. Where each kind starts is in
; the table at CC:E270. A bank's end inside a run is seen to. For tiles of two planes the carry out of
; adding the start is lost, so a run of them must not begin behind the end of its first bank.
; WAITS: no.
; Entry: a the run's word, y where in the list its count stands, the list's pointer in $10.
; Exit: a: only its high byte is made use of.
    %at($C1F456, $C1F456)
MapLoadTileRun:
    pha
    sep #$20
    lda.b [work_a],y
    stz.b scratch_i+1
    inc a
    sta.b scratch_i
    bne .L1
    inc.b scratch_i+1
.L1:
    stz.b scratch_e
    xba
    and.b #$E0
    ldx.w #$0000
    cmp.b #$80
    bcs .L4
    pha
    and.b #$40
    beq .L2
    lda.b #$FF
.L2:
    sta.b scratch_a
    pla
    and.b #$20
    beq .L3
    lda.b #$FF
.L3:
    sta.b scratch_b
    bra .L8
.L4:
    cmp.b #$C0
    bcs .L6
    and.b #$20
    beq .L5
    lda.b #$FF
.L5:
    sta.b scratch_a
    ldx.w #$0003
    bra .L8
.L6:
    bne .L7
    ldx.w #$0006
    bra .L8
.L7:
    ldx.w #$0009
.L8:
    rep #$20
    pla
    and.w #$1FFF
    cpx.w #$0009
    bne .L11
    stz.b scratch_d
    lsr a
    ror.b scratch_d
    lsr a
    ror.b scratch_d
    sta.b scratch_f
    lda.b scratch_i
    asl a
.L9:
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.w DAS7L
    lda.l tile_kind_starts,x
    clc
    adc.b scratch_e
    sta.w A1T7L
    sep #$20
    lda.l tile_kind_starts+2,x
    ora.b #$C0
    adc.b scratch_g
    sta.w A1B7
    rep #$20
    lda.w A1T7L
    clc
    adc.w DAS7L
    bcc .L10
    beq .L10
    pha
    sep #$20
    lda.w A1B7
    pha
    rep #$20
    lda.w A1T7L
    eor.w #$FFFF
    inc a
    sta.w DAS7L
    sep #$20
    lda.b #$80
    sta.w MDMAEN
    pla
    inc a
    sta.w A1B7
    rep #$20
    pla
    sta.w DAS7L
.L10:
    sep #$20
    lda.b #$80
    sta.w MDMAEN
    rts
.L11:
    cpx.w #$0006
    bne .L12
    stz.b scratch_d
    lsr a
    ror.b scratch_d
    lsr a
    ror.b scratch_d
    lsr a
    ror.b scratch_d
    sta.b scratch_f
    lda.b scratch_i
    bra .L9
.L12:
    cpx.w #$0000
    bne .L18
    asl a
    asl a
    asl a
    asl a
    php
    clc
    adc.l tile_kind_starts,x
    stz.b scratch_e
    tay
    plp
    sep #$20
    lda.l tile_kind_starts+2,x
    ora.b #$C0
    adc.b #$00
    sta.b scratch_g
    rep #$30
.L13:
    ldx.w #$0008
.L14:
    lda.b [scratch_e],y
    sta.w VMDATAL
    iny
    bne .L15
    inc.b scratch_g
.L15:
    iny
    bne .L16
    inc.b scratch_g
.L16:
    dex
    bne .L14
    ldx.w #$0008
    lda.b scratch_a
.L17:
    sta.w VMDATAL
    dex
    bne .L17
    dec.b scratch_i
    bne .L13
    rts
.L18:
    asl a
    asl a
    asl a
    sta.b scratch_e
    asl a
    pha
    sep #$20
    lda.b #$00
    adc.b #$00
    sta.b scratch_g
    rep #$20
    pla
    clc
    adc.b scratch_e
    bcc .L19
    inc.b scratch_g
    clc
.L19:
    adc.l tile_kind_starts,x
    stz.b scratch_e
    tay
    sep #$20
    lda.l tile_kind_starts+2,x
    ora.b #$C0
    adc.b scratch_g
    sta.b scratch_g
    rep #$30
.L20:
    ldx.w #$0008
.L21:
    lda.b [scratch_e],y
    sta.w VMDATAL
    iny
    bne .L22
    inc.b scratch_g
.L22:
    iny
    bne .L23
    inc.b scratch_g
.L23:
    dex
    bne .L21
    ldx.w #$0008
    sep #$20
    lda.b scratch_a
    xba
.L24:
    sep #$20
    lda.b [scratch_e],y
    rep #$20
    sta.w VMDATAL
    iny
    bne .L25
    inc.b scratch_g
.L25:
    dex
    bne .L24
    dec.b scratch_i
    bne .L20
    rts

; @routine C1:F5CE MapLoadMovingTiles
; WHAT IT DOES: Loads the first picture of the map's eight moving pieces of ground, four tiles each.
; HOW: The table at C8:0400 gives each set of tiles a row in the list at C8:0441; its eight numbers
; are pieces of $200 bytes in the upper half of bank DC. The first $80 bytes of each go to $3600 on in
; video memory.
; WAITS: no.
; Entry: the set of tiles in $1C. Exit: nothing.
    %at($C1F5CE, $C1F5CE)
MapLoadMovingTiles:
    sep #$30
    ldx.b work_m
    lda.l map_picture_sets,x
    rep #$30
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.b #$00
    sta.b scratch_a
.L1:
    lda.l map_picture_list,x
    and.b #$3F
    asl a
    ora.b #$80
    xba
    lda.b #$80
    sta.w VMAIN
    lda.b #$DC
    sta.w A1B7
    lda.b #$00
    rep #$20
    sta.w A1T7L
    lda.w #$1801
    sta.w DMAP7
    lda.w #$0080
    sta.w DAS7L
    lda.b scratch_a
    and.w #$0007
    xba
    lsr a
    lsr a
    clc
    adc.w #$3600
    ora.w #$0000
    sta.w VMADDL
    sep #$20
    lda.b #$80
    sta.w MDMAEN
    inx
    inc.b scratch_a
    lda.b scratch_a
    cmp.b #$08
    bcc .L1
    rts

; @routine C1:F62D MapLoadTileColours
; WHAT IT DOES: Sets up the eight rows of background colours in work RAM for a map.
; HOW: The first row is emptied. A set of colours is 210 bytes from CC:8000 on: 15 colours for each of
; the other seven rows. While the logo is up (bit 0 of $E8) its colours fill the first row; else, once a
; door has been used, the two colours of the recharge figures are put into it.
; WAITS: no.
; Entry: the set in the low seven bits of $1B. Exit: nothing.
    %at($C1F62D, $C1F62D)
MapLoadTileColours:
    sep #$30
    lda.b work_l
    and.b #$7F
    sta.w WRMPYA
    lda.b #$D2
    sta.w WRMPYB
    rep #$20
    lda.w #$0000
    tax
.L1:
    sta.w screen_palettes,x
    inx
    inx
    cpx.b #$20
    bcc .L1
    rep #$10
    ldy.w #$0022
    lda.w #$000F
    sta.b scratch_a
    ldx.w RDMPYL
.L2:
    lda.l map_colour_sets,x
    sta.w screen_palettes,y
    inx
    inx
    iny
    iny
    dec.b scratch_a
    bne .L2
    lda.w #$000F
    sta.b scratch_a
    iny
    iny
    cpy.w #$0100
    bcc .L2
    lda.b map_arrival_kind
    lsr a
    bcc .L4
    ldx.w #$001E
.L3:
    lda.l logo_colours,x
    sta.w screen_palettes,x
    dex
    dex
    bne .L3
    rts
.L4:
    lda.w door_number
    beq .L6
    ldx.w #$0002
.L5:
    lda.l recharge_colours,x
    sta.w screen_palettes+4,x
    dex
    dex
    bpl .L5
    rts
.L6:
    rts

; @routine C1:F69B MapLoadLineTiles
; WHAT IT DOES: Empties the third layer and loads the tiles it is made of, with the logo's if it is up.
; HOW: $1000 zeros go to $5800 of video memory, the maps of the layer. The status line's tiles follow,
; and while bit 0 of $E8 is set $800 bytes from C6:6C00 to $4900.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F69B, $C1F69B)
MapLoadLineTiles:
    sep #$30
    rep #$20
    lda.w #$0000
    sta.b scratch_a
    lda.w #$0000
    sta.w A1T7L
    ldx.b #$00
    stx.w A1B7
    lda.w #$1809
    sta.w DMAP7
    lda.w #$1000
    sta.w DAS7L
    ldx.b #$80
    stx.w VMAIN
    lda.w #$5800
    sta.w VMADDL
    ldx.b #$80
    stx.w MDMAEN
    jsr.w MapLoadStatusTiles
    sep #$20
    lda.b map_arrival_kind
    lsr a
    bcs .L1
    rts
.L1:
    sep #$10
    rep #$20
    lda.w #$6C00
    sta.w A1T7L
    lda.w #$1801
    sta.w DMAP7
    lda.w #$0800
    sta.w DAS7L
    ldx.b #$C6
    stx.w A1B7
    ldx.b #$80
    stx.w VMAIN
    lda.w #$4900
    sta.w VMADDL
    ldx.b #$80
    stx.w MDMAEN
    rts

; @routine C1:F702 MapLoadShadows
; WHAT IT DOES: Loads the ten tiles that the shadows under the objects are made of.
; HOW: Only the upper halves are kept, at D1:F5B0, eight bytes a tile in one plane. They go to $6000 of
; video memory, and once more upside down to $6100, one row of tiles further down, as the lower
; halves.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F702, $C1F702)
MapLoadShadows:
    sep #$30
    lda.b #$80
    sta.w VMAIN
    rep #$20
    lda.w #$6000
    sta.b scratch_c
    sep #$10
    ldx.b #$00
    txy
.L1:
    lda.b scratch_c
    sta.w VMADDL
    ldy.b #$08
.L2:
    lda.l shadow_tiles,x
    and.w #$00FF
    sta.w VMDATAL
    inx
    dey
    bne .L2
    dex
    ldy.b #$08
.L3:
    stz.w VMDATAL
    dey
    bne .L3
    lda.b scratch_c
    clc
    adc.w #$0100
    sta.w VMADDL
    ldy.b #$08
.L4:
    lda.l shadow_tiles,x
    and.w #$00FF
    sta.w VMDATAL
    dex
    dey
    bne .L4
    ldy.b #$08
.L5:
    stz.w VMDATAL
    dey
    bne .L5
    txa
    clc
    adc.w #$0009
    tax
    lda.b scratch_c
    clc
    adc.w #$0010
    sta.b scratch_c
    cpx.b #$50
    bcc .L1
    rts

; @routine C1:F767 MapLoadStatusTiles
; WHAT IT DOES: Loads the tiles of the third layer: the fixed ones, and eight small shapes in every
; place they can have between two tiles.
; HOW: $80 bytes at $4000 of video memory are emptied with what the channel was set to before (the same
; zero again and again), so this only works right after the caller's own DMA. $300 bytes follow from
; D2:7F00. Then each of the eight shapes at D2:7E70, 16 bytes, each a little wider than the last, is
; put at $7F:FF10 and made into nine tiles.
; WAITS: no.
; Entry: DMA channel 7 set to send one byte of zero. Exit: nothing.
    %at($C1F767, $C1F767)
MapLoadStatusTiles:
    sep #$10
    rep #$20
    lda.w #$0080
    sta.w DAS7L
    lda.w #$4000
    sta.w VMADDL
    ldx.b #$80
    stx.w MDMAEN
    lda.w #$7F00
    sta.w A1T7L
    lda.w #$1801
    sta.w DMAP7
    ldx.b #$D2
    stx.w A1B7
    ldx.b #$80
    stx.w VMAIN
    lda.w #$0300
    sta.w DAS7L
    ldx.b #$80
    stx.w MDMAEN
    lda.w #$FF00
    sta.w A1T7L
    ldx.b #$7F
    stx.w A1B7
    phb
    phx
    plb
    ldy.b #$08
    sty.b scratch_c
    ldx.b #$00
.L1:
    rep #$20
    ldy.b #$00
.L2:
    lda.l status_shapes,x
    sta.w map_work_area+16,y
    inx
    inx
    iny
    iny
    cpy.b #$10
    bcc .L2
    phx
    jsr.w MapLoadShiftedShape
    plx
    dec.b scratch_c
    bne .L1
    plb
    rts

; @routine C1:F7CF MapLoadShiftedShape
; WHAT IT DOES: Makes nine tiles out of a shape, each one dot further right, and sends them.
; HOW: The shape itself is the second tile at $7F:FF00. The first is made from it by a shift to the left,
; the third to the ninth each from the one before by a shift to the right. $90 bytes go to video memory
; behind what was sent last; only the low bytes of address and count are written, the high ones are
; still right.
; WAITS: no.
; Entry: the shape at $7F:FF10. Exit: nothing.
    %at($C1F7CF, $C1F7CF)
MapLoadShiftedShape:
    sep #$20
    ldx.b #$10
    ldy.b #$00
    jsr.w MapShiftShapeLeft
    ldx.b #$10
    ldy.b #$20
    jsr.w MapShiftShapeRight
    jsr.w MapShiftShapeRight
    jsr.w MapShiftShapeRight
    jsr.w MapShiftShapeRight
    jsr.w MapShiftShapeRight
    jsr.w MapShiftShapeRight
    jsr.w MapShiftShapeRight
    lda.b #$00
    sta.l A1T7L
    lda.b #$90
    sta.l DAS7L
    lda.b #$80
    sta.l MDMAEN
    rts

; @routine C1:F804 MapShiftShapeLeft
; WHAT IT DOES: Copies a tile of 16 bytes one dot further left.
; HOW: The dot at the right edge is doubled, so the shape goes on over the edge.
; WAITS: no.
; Entry: x where the tile is in $7F:FF00, y where the copy goes. Exit: nothing.
    %at($C1F804, $C1F804)
MapShiftShapeLeft:
    lda.w map_work_area,x
    sta.b scratch_a
    lsr.b scratch_a
    rol a
    sta.w map_work_area,y
    inx
    iny
    tya
    and.b #$0F
    bne MapShiftShapeLeft
    rts

; @routine C1:F817 MapShiftShapeRight
; WHAT IT DOES: Copies a tile of 16 bytes one dot further right.
; HOW: The dot at the left edge is doubled, so the shape goes on over the edge.
; WAITS: no.
; Entry: x where the tile is in $7F:FF00, y where the copy goes. Exit: x and y behind both.
    %at($C1F817, $C1F817)
MapShiftShapeRight:
    lda.w map_work_area,x
    cmp.b #$80
    ror a
    sta.w map_work_area,y
    inx
    iny
    tya
    and.b #$0F
    bne MapShiftShapeRight
    rts
