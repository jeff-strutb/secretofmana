; Text and windows go to the video RAM in the vertical blank.

; @routine C0:1BF7 TextSendAll
; WHAT IT DOES: Sends what the text and its window have ready to the video RAM.
; HOW: The tiles, then the map; then the requests are taken back. Sprite text has
; no map, and its bit for clearing stays.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01BF7, $C01F56)
TextSendAll:
    php
    sep #$20
    rep #$10
    phb
    lda.b #$00
    pha
    plb
    jsr.w TextSendTiles
    jsr.w WindowSendMap
    lda.w text_mode
    cmp.b #$07
    bne .L1
    lda.b #$5A
    bra .L2
.L1:
    lda.b #$5E
.L2:
    trb.w text_status
    plb
    plp
    rtl

; @routine C0:1C1A WindowSendMap
; WHAT IT DOES: Sends the window's tile map to the video RAM when that is asked for.
; HOW: By DMA on channel 7. A request to empty the map comes first and takes the
; other one back. One bit of window_requests chooses between two maps and two places.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01C1A, $C01F79)
WindowSendMap:
    lda.w text_mode
    cmp.b #$07
    beq .L4
    lda.w window_requests
    and.b #$08
    beq .L1
    jsr.w WindowClearMap
.L1:
    lda.w text_status
    and.b #$40
    beq .L4
    ldx.w #$5820
    lda.w window_requests
    and.b #$01
    beq .L2
    ldx.w #$5800
    stx.w VMADDL
    ldx.w #$9400
    bra .L3
.L2:
    stx.w VMADDL
    ldx.w #$9C00
.L3:
    stx.w A1T7L
    ldx.w window_map_bytes
    stx.w DAS7L
    sep #$20
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    lda.b #$7E
    sta.w A1B7
    lda.w text_status
    and.b #$BD
    sta.w text_status
    lda.b #$80
    sta.w MDMAEN
.L4:
    rts

; @routine C0:1C75 WindowClearMap
; WHAT IT DOES: Empties the window's tile map in the video RAM.
; HOW: A DMA of one word of 0 with a fixed source, as long as the map is. The
; request for the map itself is taken back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01C75, $C01FD4)
WindowClearMap:
    lda.l money_window_open
    and.b #$01
    bne .L1
    lda.b #$60
    trb.w text_status
.L1:
    lda.b #$40
    trb.w text_status
    lda.b #$08
    trb.w window_requests
    rep #$20
    ldx.w #$5820
    stx.w VMADDL
    lda.w #$0000
    sta.l menu_tilemap
    lda.w #$9000
    sta.w A1T7L
    lda.w window_map_bytes
    sta.w DAS7L
    sep #$20
    lda.b #$09
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    lda.b #$7E
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine C0:1CBE TextSendTiles
; WHAT IT DOES: Sends the text's new tiles to the video RAM when that is asked for.
; HOW: Three kinds of request, one routine each; sprite text and window text look for
; themselves which of them is meant.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01CBE, $C0201D)
TextSendTiles:
    lda.w window_requests
    and.b #$04
    beq .L1
    jsr.w TextSendTwoBlocks
.L1:
    lda.w text_status
    and.b #$02
    beq .L2
    jsr.w TextSendSpriteTiles
    jsr.w TextSendWindowTiles
    lda.w text_status
    and.b #$F5
    sta.w text_status
.L2:
    rts

; @routine C0:1CDE TextSendSpriteTiles
; WHAT IT DOES: Sends a block of sprite text to the video RAM.
; HOW: Two DMAs, the upper row of tiles and the lower one, text_vram_row_step words further on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01CDE, $C0203D)
TextSendSpriteTiles:
    lda.w text_mode
    cmp.b #$07
    bne .L2
    ldy.w #$9400
    ldx.w window_tiles_vram
    lda.b #$02
.L1:
    pha
    phx
    stx.w VMADDL
    ldx.w window_tiles_bytes
    stx.w DAS7L
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    sty.w A1T7L
    lda.b #$7E
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
    rep #$20
    pla
    clc
    adc.w text_vram_row_step
    tax
    tya
    clc
    adc.w window_tiles_bytes
    tay
    sep #$20
    pla
    dec a
    bne .L1
.L2:
    rts

; @routine C0:1D24 TextSendWindowTiles
; WHAT IT DOES: Sends new tiles of a window's text to the video RAM.
; HOW: One DMA, to window_tiles_vram, of window_tiles_bytes bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01D24, $C02083)
TextSendWindowTiles:
    lda.w text_mode
    cmp.b #$07
    beq .L1
    ldx.w window_tiles_vram
    stx.w VMADDL
    ldx.w window_tiles_bytes
    stx.w DAS7L
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.w #$9400
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
.L1:
    rts

; @routine C0:1D52 TextSendTwoBlocks
; WHAT IT DOES: Sends 256 bytes of tiles to the video RAM and fills the 256 behind them.
; HOW: The second DMA has a fixed source: the word at (window_tile_buffer + 256), over and over.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01D52, $C020B1)
TextSendTwoBlocks:
    lda.l bank0(window_requests)
    and.b #$FB
    sta.l bank0(window_requests)
    ldx.w #$7440
    stx.w VMADDL
    lda.b #$01
    sta.w DMAP7
    ldx.w #$9400
    stx.w A1T7L
    jsr.w TextSendBlock
    ldx.w #$7540
    stx.w VMADDL
    lda.b #$09
    sta.w DMAP7
    ldx.w #$9500
    stx.w A1T7L

; @routine C0:1D81 TextSendBlock
; WHAT IT DOES: Starts a DMA of 256 bytes from work RAM to the video RAM.
; HOW: Channel 7; the places and the way are set already.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01D81, $C020E0)
TextSendBlock:
    ldx.w #$0100
    stx.w DAS7L
    lda.b #$18
    sta.w BBAD7
    lda.b #$7E
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
    rts
