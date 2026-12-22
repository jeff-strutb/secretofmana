; The menu's pictures and colors on their way to the picture chip.

; @routine C0:1F5B MenuSendSprites
; WHAT IT DOES: Copies the menu's sprite list to the picture chip.
; HOW: Channel 7, all $220 bytes from $7E:9C00.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01F5B, $C022B8)
MenuSendSprites:
    phb
    lda.b #$00
    pha
    plb
    ldx.w #$0000
    stx.w OAMADDL
    lda.b #$00
    sta.w DMAP7
    lda.b #$04
    sta.w BBAD7
    ldx.w #$9C00
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$0220
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    plb
    rts

; @routine C0:1F97 MenuSendBackground
; WHAT IT DOES: Sends the pattern behind the windows: its tiles, colors and tile map.
; HOW: Tiles from C7:FC00 to VRAM $4000, 16 colors from C7:FBE0 to entry 32. The
; map is one block of four by four cells repeated eight times across and eight
; down, built at $7E:9000 and sent to VRAM $4800.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01F97, $C022F4)
MenuSendBackground:
    rep #$20
    lda.w #$4000
    sta.l VMADDL
    lda.w #$0400
    sta.w menu_dma_bytes
    lda.w #$FC00
    sta.w menu_dma_source
    sep #$20
    jsr.w MenuSendVramFromC7
    lda.b #$20
    sta.l CGADD
    ldx.w #$FBE0
    stx.w menu_dma_source
    ldx.w #$0020
    stx.w menu_dma_bytes
    jsr.w MenuSendColorsFromC7
    ldy.w #$0000
    lda.b #$08
    sta.w menu_count_outer
.L1:
    lda.b #$08
    sta.w menu_count_inner
.L2:
    phy
    jsr.w MenuBackgroundBlock
    rep #$20
    pla
    clc
    adc.w #$0008
    tay
    sep #$20
    dec.w menu_count_inner
    bne .L2
    rep #$20
    tya
    clc
    adc.w #$00C0
    tay
    sep #$20
    dec.w menu_count_outer
    bne .L1
    rep #$20
    lda.w #$4800
    sta.l VMADDL
    lda.w #$0800
    sta.w menu_dma_bytes
    lda.w #$9000
    sta.w menu_dma_source
    sep #$20
    jsr.w MenuSendVram
    rts

; @routine C0:2010 MenuSendCursorTiles
; WHAT IT DOES: Sends two small tiles for sprites and three colors for them.
; HOW: The ROM has two bit planes a tile; the other two are sent as zeros. The
; colors go to entry 129 on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02010, $C0236D)
MenuSendCursorTiles:
    phb
    lda.b #$00
    pha
    plb
    ldx.w #$4200
    stx.w VMADDL
    rep #$20
    ldx.w #$0000
    ldy.w #$0002
.L1:
    phy
    ldy.w #$0008
.L2:
    lda.l small_cursor_tiles,x
    sta.w VMDATAL
    inx
    inx
    dey
    bne .L2
    ldy.w #$0008
.L3:
    stz.w VMDATAL
    dey
    bne .L3
    ply
    dey
    bne .L1
    sep #$20
    lda.b #$81
    sta.w CGADD
    ldy.w #$0006
    ldx.w #$0030
.L4:
    lda.l menu_colors,x
    sta.w CGDATA
    inx
    dey
    bne .L4
    plb
    rts

; @routine C0:205A MenuBackgroundBlock
; WHAT IT DOES: Puts one block of the background's pattern into the tile map being built.
; HOW: Four rows of four cells, eight bytes each, 64 bytes from row to row.
; WAITS: no.
; Entry: the block's offset in the map. Exit: nothing.
    %at($C0205A, $C023B7)
MenuBackgroundBlock:
    ldx.w #$0000
    lda.b #$04
    sta.w menu_count_rows
.L1:
    lda.b #$08
.L2:
    xba
    lda.l background_block,x
    sta.w menu_tilemap,y
    inx
    iny
    xba
    dec a
    bne .L2
    rep #$20
    tya
    clc
    adc.w #$0038
    tay
    sep #$20
    dec.w menu_count_rows
    bne .L1
    rts

; @routine C0:2082 MenuSendGaugeTiles
; WHAT IT DOES: Sends the tiles made for the window edit screen and the eight colors
; being mixed there.
; HOW: $120 bytes from $7E:9400 to VRAM $61F0; the colors from $7E:A1A4 to entry 24 on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02082, $C023DF)
MenuSendGaugeTiles:
    ldx.w #$0120
    stx.w menu_dma_bytes
    ldx.w #$61F0
    stx.w text_vram_next
    jsr.w TextSendMenuLine
    lda.b #$18
    sta.l CGADD
    ldx.w #$A1A4
    stx.w menu_dma_source
    ldx.w #$0010
    stx.w menu_dma_bytes
    jsr.w MenuSendColorsFromRam
    rts

if !JP == 0
; @routine C0:20E4 MenuSendColorsFor
; WHAT IT DOES: Sends the menu's colors for the way the menu was opened.
; HOW: Hands the number on; in the original it goes over the stack.
; WAITS: no.
; Entry: the number the menu was opened with. Exit: nothing.
    %at($C020E4, $C020E4)
MenuSendColorsFor:
    pha
endif

; @routine C0:20E5 MenuSendColors
; WHAT IT DOES: Builds and sends the menu's first 32 colors.
; HOW: Entry 0 is the background's own first color. Then ten palettes of four
; colors are laid out with three each from D2:DBC0; the first of the four is left
; as the buffer has it. Only the first eight are sent. The American version then
; exchanges some of them for two ways of opening the menu.
; WAITS: no.
; Entry: the number the menu was opened with; the Japanese version ignores it.
; Exit: nothing.
    %at($C020E5, $C02441)
MenuSendColors:
    lda.l background_colors
    sta.w menu_tilemap
    lda.l background_colors+1
    sta.w menu_tilemap+1
    ldx.w #$0000
    ldy.w #$0002
    lda.b #$0A
    sta.w menu_count_inner
.L1:
    lda.b #$06
.L2:
    xba
    lda.l menu_colors,x
    sta.w menu_tilemap,y
    inx
    iny
    xba
    dec a
    bne .L2
    iny
    iny
    dec.w menu_count_inner
    bne .L1
if !JP == 0
    pla
    jsr.w MenuColorsExchange
endif
    lda.b #$00
    sta.l CGADD
    ldx.w #$9000
    stx.w menu_dma_source
    ldx.w #$0040
    stx.w menu_dma_bytes
    jsr.w MenuSendColorsFromRam
if !JP == 0
    rts
else
    rts
endif

if !JP == 0
; @routine C0:212F MenuColorsExchange
; WHAT IT DOES: Gives four palettes other colors when the menu was opened as number 4 or 5.
; HOW: Palettes 3 and 5 get the third set of D2:DBC0, palettes 2 and 4 the seventh.
; WAITS: no.
; Entry: the number the menu was opened with. Exit: nothing.
    %at($C0212F, $C0212F)
MenuColorsExchange:
    cmp.b #$04
    beq .L1
    cmp.b #$05
    bne .L4
.L1:
    ldx.w #$000C
    ldy.w #$0002
    lda.b #$06
    phy
.L2:
    xba
    lda.l menu_colors,x
    sta.w menu_tilemap+24,y
    sta.w menu_tilemap+40,y
    inx
    iny
    xba
    dec a
    bne .L2
    ply
    ldx.w #$0024
    lda.b #$06
.L3:
    xba
    lda.l menu_colors,x
    sta.w menu_tilemap+16,y
    sta.w menu_tilemap+32,y
    inx
    iny
    xba
    dec a
    bne .L3
.L4:
    rts
endif

; @routine C0:23BA TextSendMenuLine
; WHAT IT DOES: Sends the tiles of the line of text that was just made.
; HOW: From $7E:9400 to the VRAM address in $A18C, as many bytes as $A191 says.
; WAITS: no.
; Entry: nothing. Exit: A as the transfer leaves it.
    %at($C023BA, $C026F7)
TextSendMenuLine:
    rep #$20
    lda.w text_vram_next
    sta.l VMADDL
    lda.w #$9400
    sta.w menu_dma_source
    sep #$20
    jsr.w MenuSendVram
    rts

; @routine C0:25AD MenuSendTileMap
; WHAT IT DOES: Sends the whole tile map of windows and text.
; HOW: $800 bytes from $7E:9000 to VRAM $5800.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C025AD, $C0294B)
MenuSendTileMap:
    rep #$20
    lda.w #$5800
    sta.l VMADDL
    lda.w #$0800
    sta.w menu_dma_bytes
    lda.w #$9000
    sta.w menu_dma_source
    sep #$20
    jsr.w MenuSendVram
    rts

; @routine C0:25C8 MenuSendVramFromC7
; WHAT IT DOES: Sends data from bank C7 to VRAM.
; HOW: The general routine with that bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C025C8, $C02966)
MenuSendVramFromC7:
    lda.b #$C7
    bra MenuSendVramFromBank

; @routine C0:25CC MenuSendVram
; WHAT IT DOES: Sends data from work RAM to VRAM.
; HOW: The general routine with bank 7E.
; WAITS: no.
; Entry: nothing. Exit: A as the transfer leaves it.
    %at($C025CC, $C0296A)
MenuSendVram:
    lda.b #$7E

; @routine C0:25CE MenuSendVramFromBank
; WHAT IT DOES: Sends data to VRAM, where the address register already points.
; HOW: Channel 7, two bytes a word; offset in $A194, size in $A191.
; WAITS: no.
; Entry: the source's bank. Exit: A, whose high byte is the source offset's; the
; text routine called after it takes that along.
    %at($C025CE, $C0296C)
MenuSendVramFromBank:
    sta.l A1B7
    rep #$20
    lda.w menu_dma_bytes
    sta.l DAS7L
    lda.w menu_dma_source
    sta.l A1T7L
    sep #$20
    lda.b #$01
    sta.l DMAP7
    lda.b #$18
    sta.l BBAD7
    lda.b #$80
    sta.l MDMAEN
    rts

; @routine C0:25F7 MenuSendColorsFromC7
; WHAT IT DOES: Sends colors from bank C7.
; HOW: The general routine with that bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C025F7, $C02995)
MenuSendColorsFromC7:
    lda.b #$C7
    bra MenuSendColorsFromBank

; @routine C0:25FB MenuSendColorsFromRam
; WHAT IT DOES: Sends colors from work RAM.
; HOW: The general routine with bank 7E.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C025FB, $C02999)
MenuSendColorsFromRam:
    lda.b #$7E

; @routine C0:25FD MenuSendColorsFromBank
; WHAT IT DOES: Sends colors to the picture chip, from the entry already chosen on.
; HOW: Channel 7; offset in $A194, size in $A191.
; WAITS: no.
; Entry: the source's bank. Exit: nothing.
    %at($C025FD, $C0299B)
MenuSendColorsFromBank:
    sta.l A1B7
    rep #$20
    lda.w menu_dma_source
    sta.l A1T7L
    lda.w menu_dma_bytes
    sta.l DAS7L
    sep #$20
    lda.b #$00
    sta.l DMAP7
    lda.b #$22
    sta.l BBAD7
    lda.b #$80
    sta.l MDMAEN
    rts

; @routine C0:279E MenuSendEditedRows
; WHAT IT DOES: On the window edit screen, sends the four rows of the tile map that show
; the window pattern.
; HOW: From $7E:9182 to VRAM $58C1; $78 bytes each time, so that a transfer runs on into
; the row the next one sends again.
; WAITS: no.
; Entry: nothing. Exit: Y, always $9182.
    %at($C0279E, $C02B3C)
MenuSendEditedRows:
    lda.b #$04
    sta.w menu_count_rows
    ldy.w #$58C1
    sty.w menu_scratch
    ldy.w #$9182
    sty.w menu_dma_source
.L1:
    rep #$20
    lda.w menu_scratch
    pha
    sta.l VMADDL
    lda.w #$0078
    sta.w menu_dma_bytes
    sep #$20
    jsr.w MenuSendVram
    rep #$20
    pla
    clc
    adc.w #$0020
    sta.w menu_scratch
    lda.w menu_dma_source
    clc
    adc.w #$0040
    sta.w menu_dma_source
    sep #$20
    dec.w menu_count_rows
    bne .L1
    rts
