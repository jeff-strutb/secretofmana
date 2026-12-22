; Where the scenery's picture goes: its tilemap, and its tiles one at a time as they are unpacked.

; @routine E0:BE5B TitleSceneryLayTilemap
; WHAT IT DOES: Gets the scenery's tiles and tilemap ready, before the picture is unpacked.
; HOW: The tiles are numbered in the order in which they will come: block by block from left to right,
; lines of blocks from the bottom up, and in a block down on the left, then up on the right. The part under
; the picture is filled from a table, and the tilemap is sent.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: nothing. Exit: nothing.
    %title_at($E0BE5B, $E0BE5B)
TitleSceneryLayTilemap:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$000A
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.w #$0043
    ldx.w #ver($0180,$01A0)
    jsr.w TitleTilesOpen
    stx.b fp+5
    lda.w #$0010
    jsr.w TitleTilemapOpen
    stx.w title_scenery_tilemap
    clc
    txa
    adc.w #ver($0600,$0680)
    tax
    lda.w #ver($000C,$000D)
    sta.b fp+3
    lda.w #$0000
    sta.b fp+7
.L1:
    lda.w #$0010
    sta.b fp+1
    sec
    txa
    sbc.w #$0080
    tax
    stx.b fp+9
    lda.b fp+7
.L2:
    sta.w title_record_head,x
    inc a
    sta.w title_text_numbers_transfer,x
    inc a
    sta.w title_text_colors_1,x
    inc a
    sta.w title_record_head+2,x
    inc a
    inx
    inx
    inx
    inx
    dec.b fp+1
    bne .L2
    sta.b fp+7
    ldx.b fp+9
    dec.b fp+3
    bne .L1
    lda.w title_scenery_tilemap
    clc
    adc.w #ver($0600,$0680)
    tax
    jsr.w TitleSceneryTilemapTail
    ldx.w title_scenery_tilemap
    jsr.w TitleTilemapSend
    plb
    tsc
    clc
    adc.w #$000A
    tcs
    plp
    pld
    rts

; @routine E0:BEDD TitleSceneryRenewTiles
; WHAT IT DOES: Makes the scenery's set of tiles anew, twice as large, with some tiles already taken.
; HOW: Gives the old set back, makes the new one and takes tiles from it one by one, throwing their places
; away. A count of 0 stands for 65536.
; WAITS: no.
; Entry: how many tiles are to count as taken. Exit: nothing.
    %title_at($E0BEDD, $E0BEDD)
TitleSceneryRenewTiles:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    stx.b fp+1
    lda.w #$0043
    jsr.w TitleTilesClose
    lda.w #$0043
    ldx.w #ver($0300,$0340)
    jsr.w TitleTilesOpen
.L1:
    lda.w #$0043
    jsr.w TitleTileTake
    dec.b fp+1
    bne .L1
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:BF10 TitleSceneryFreeTilemap
; WHAT IT DOES: Gives back the scenery's tilemap and its tiles.
; HOW: One call for each.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0BF10, $E0BF10)
TitleSceneryFreeTilemap:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_scenery_tilemap
    jsr.w TitleTilemapClose
    lda.b #$43
    jsr.w TitleTilesClose
    plb
    plp
    pld
    rts

; @routine E0:BF2A TitleSceneryAddTile
; WHAT IT DOES: Puts the scenery's next tile into video memory.
; HOW: Copies its 64 bytes into memory taken for it, takes the next place in the set of tiles and asks for
; the transfer, which gives the memory back once the tile is sent.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: the bank of the tile in the low byte of A, its address. Exit: X as the asking for the transfer
; leaves it.
    %title_at($E0BF2A, $E0BF2A)
TitleSceneryAddTile:
    phd
    php
    rep #$30
    pha
    tsc
    tcd
    pla
    phx
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    ldy.w #$0040
    phy
    pha
    phx
    tyx
    jsr.w TitleMemoryTake
    stx.b fp+1
    lda.b #$7F
    pha
    phx
    jsr.w TitleMemoryCopyFar
    rep #$20
    tsc
    clc
    adc.w #$0008
    tcs
    sep #$20
    lda.b #$43
    jsr.w TitleTileTake
    lda.b #$FF
    xba
    lda.b #$7F
    ldy.b fp+1
    jsr.w TitleTileSend
    plb
    pla
    pla
    plp
    pld
    rts
