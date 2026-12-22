; The ring's icons: from their packed form in ROM to video memory.

; @routine D0:C856 RingLoadTwelveIcons
; WHAT IT DOES: Sends twelve icons, given by their numbers, to video memory together with their colors.
; HOW: The numbers at $18C0 become the list of icons at $1880; then pictures and colors are sent.
; WAITS: for the vertical blank, for each icon.
; Entry: where in video memory they go; the numbers at $18C0, $FF for none. Exit: nothing.
    %at($D0C856, $D0C856)
RingLoadTwelveIcons:
    php
    phb
    phd
    jsl RingSetBanks
    rep #$30
    stx.w ring_out_of_sight
    jsr.w RingListByNumbers
    jsr.w RingSendTwelveIcons

; @routine D0:C868 RingIconsReturn
; WHAT IT DOES: The common way out of the far routines for icons.
; HOW: The original pulls the direct page, the data bank and the flags saved at the start. Nothing of that
; is left in the C.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0C868, $D0C868)
RingIconsReturn:
    pld
    plb
    plp
    rtl

; @routine D0:C86C RingListByNumbers
; WHAT IT DOES: Turns twelve numbers into the list of icons.
; HOW: The second word of the table at D8:FD60 is the place of the magic ring's icons behind that table;
; the numbers count from there. $FF becomes $FFFF, no icon.
; WAITS: no.
; Entry: the numbers at $18C0. Exit: the list at $1880.
    %at($D0C86C, $D0C86C)
RingListByNumbers:
    sep #$20
    ldy.w #$18C0
    ldx.w #$1880
    lda.b #$0C
.L1:
    pha
    phx
    lda.w at_pointer,y
    iny
    cmp.b #$FF
    bne .L2
    rep #$20
    lda.w #$FFFF
    bra .L3
.L2:
    rep #$20
    and.w #$00FF
    asl a
    clc
    adc.l ring_icon_tables+2
    tax
    lda.l ring_icon_tables,x
.L3:
    plx
    sta.b at_pointer,x
    inx
    inx
    sep #$20
    pla
    dec a
    bne .L1
    rts

; @routine D0:C8A3 RingSendTwelveIcons
; WHAT IT DOES: Sends the twelve icons of the list to video memory, then their colors.
; HOW: Behind the eighth icon the place skips the row that the lower halves have taken. The colors are
; made at $0780 and go straight to the last four sprite palettes.
; WAITS: for the vertical blank, for each icon.
; Entry: the list at $1880, the place in $180C. Exit: nothing.
    %at($D0C8A3, $D0C8A3)
RingSendTwelveIcons:
    sep #$20
    lda.b #$FB
    sta.w ring_entry_word
    ldx.w #$1880
    lda.b #$0C
.L1:
    pha
    jsr.w RingSendEntryIcon
    sep #$20
    pla
    cmp.b #$05
    bne .L2
    pha
    rep #$20
    lda.w ring_out_of_sight
    clc
    adc.w #$0100
    sta.w ring_out_of_sight
    sep #$20
    pla
.L2:
    dec a
    bne .L1
    jsl RingColorsOfTwelve
    rep #$20
    sep #$10
    ldx.b #$C0
    stx.w CGADD
    ldx.b #$00
    stx.w DMAP5
    ldx.b #$22
    stx.w BBAD5
    lda.w #$0780
    sta.w A1T5L
    ldx.b #$00
    stx.w A1B5
    lda.w #$0080
    sta.w DAS5L
    ldx.b #$20
    stx.w MDMAEN
    rts

; @routine D0:C8FB RingSendIcons
; WHAT IT DOES: Sends the icons of the ring that is being built to video memory.
; HOW: Begins with the first five colors of a palette and the head of the list.
; WAITS: for the vertical blank, for each icon.
; Entry: the list at $1880. Exit: only the high byte means anything.
    %at($D0C8FB, $D0C8FB)
RingSendIcons:
    rep #$10
    sep #$20
    lda.b #$FB
    sta.w ring_entry_word
    ldx.w #$1880
    jsr.w RingSendSpellIcons
    rtl

; @routine D0:C90B RingSendSpellIcons
; WHAT IT DOES: Sends the three spells of an element, or, when none is open, the twelve icons of a ring.
; HOW: Spells have two pictures each. Three passes, one for each spell, starting at $6E00.
; WAITS: for the vertical blank, for each icon.
; Entry: the first entry's address. Exit: only the high byte means anything.
    %at($D0C90B, $D0C90B)
RingSendSpellIcons:
    lda.w ring_pick_flags
    bpl RingSendTwelve
    rep #$20
    lda.w #$6E00
    sta.w ring_out_of_sight
    jsr.w RingSendSpellIcon
    jsr.w RingSendSpellIcon

; @routine D0:C91E RingSendSpellIcon
; WHAT IT DOES: Sends a spell's icon and, for one that blinks, its second picture.
; HOW: The high byte of the entry's word at $18A0 not being zero asks for the second picture. It is the
; next icon in ROM and goes $200 words behind the first one. Then the place is put back to the one for the
; next entry's first picture.
; WAITS: for the vertical blank, for each picture.
; Entry: the entry's address. Exit: the place, and the next entry's address.
    %at($D0C91E, $D0C91E)
RingSendSpellIcon:
    rep #$20
    jsr.w RingSendEntryIcon
    lda.w ring_out_of_sight
    pha
    clc
    adc.w #$01E0
    sta.w ring_out_of_sight
    phx
    dex
    dex
    lda.b at_pointer,x
    cmp.w #$FFFF
    beq .L1
    lda.b at_pointer+32,x
    and.w #$FF00
    beq .L1
    lda.b at_pointer,x
    inc a
    jsr.w RingSendIcon
.L1:
    plx
    pla
    sta.w ring_out_of_sight
    rts

; @routine D0:C94B RingSendTwelve
; WHAT IT DOES: Sends the twelve icons of a ring to video memory.
; HOW: Eight in a row from $6E00 on, and four from $7000 on.
; WAITS: for the vertical blank, for each icon.
; Entry: the first entry's address. Exit: only the high byte means anything.
    %at($D0C94B, $D0C94B)
RingSendTwelve:
    rep #$20
    lda.w #$6E00
    jsr.w RingSendIconTo
    jsr.w RingSendEntryIcon
    jsr.w RingSendEntryIcon
    jsr.w RingSendEntryIcon
    jsr.w RingSendEntryIcon
    jsr.w RingSendEntryIcon
    jsr.w RingSendEntryIcon
    jsr.w RingSendEntryIcon
    lda.w #$7000
    jsr.w RingSendIconTo
    jsr.w RingSendEntryIcon
    jsr.w RingSendEntryIcon
    bra RingSendEntryIcon

; @routine D0:C976 RingSendIconTo
; WHAT IT DOES: Sends one icon to a new place in video memory.
; HOW: Sets the place and goes on.
; WAITS: for the vertical blank.
; Entry: the place, the entry's address. Exit: the next entry's address.
    %at($D0C976, $D0C976)
RingSendIconTo:
    sta.w ring_out_of_sight

; @routine D0:C979 RingSendEntryIcon
; WHAT IT DOES: Sends the icon of an entry of the list to video memory.
; HOW: Goes on to the next five colors. The icon's number is the low byte of the entry; for no entry icon
; 0 is sent.
; WAITS: for the vertical blank.
; Entry: the entry's address. Exit: as RingSendIcon.
    %at($D0C979, $D0C979)
RingSendEntryIcon:
    jsr.w RingNextIconColors
    sep #$20
    lda.b at_pointer,x
    cmp.b #$FF
    bne RingSendIcon
    lda.b #$00

; @routine D0:C986 RingSendIcon
; WHAT IT DOES: Unpacks an icon and sends it to video memory.
; HOW: The four tiles are made at $1900. The upper two go to the place in $180C, the lower two one row of
; 16 tiles further. It waits for the blank only if none is going on, and not at all when the menu's result
; at $19F0 is a window menu. Then the place goes on by two tiles.
; WAITS: for the vertical blank.
; Entry: the icon's number, the entry's address. Exit: the new place, and the next entry's address.
    %at($D0C986, $D0C986)
RingSendIcon:
    phx
    jsr.w RingUnpackIcon
    sep #$20
    lda.w menu_action
    cmp.b #$C0
    beq .L2
.L1:
    lda.w HVBJOY
    bpl .L1
.L2:
    rep #$20
    sep #$10
    lda.w ring_out_of_sight
    sta.w VMADDL
    ldx.b #$01
    stx.w DMAP5
    ldx.b #$18
    stx.w BBAD5
    lda.w #$1900
    sta.w A1T5L
    ldx.b #$00
    stx.w A1B5
    lda.w #$0040
    sta.w DAS5L
    ldx.b #$20
    stx.w MDMAEN
    lda.w ring_out_of_sight
    clc
    adc.w #$0100
    sta.w VMADDL
    ldx.b #$01
    stx.w DMAP5
    ldx.b #$18
    stx.w BBAD5
    lda.w #$1940
    sta.w A1T5L
    ldx.b #$00
    stx.w A1B5
    lda.w #$0040
    sta.w DAS5L
    ldx.b #$20
    stx.w MDMAEN
    rep #$30
    lda.w ring_out_of_sight
    clc
    adc.w #$0020
    sta.w ring_out_of_sight
    plx
    inx
    inx
    rts

; @routine D0:C9FC RingNextIconColors
; WHAT IT DOES: Goes on to the five colors of a palette that the next icon uses.
; HOW: $1810 goes 0, 5, 10 and round again; three icons share a palette.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0C9FC, $D0C9FC)
RingNextIconColors:
    sep #$20
    lda.w ring_entry_word
    clc
    adc.b #$05
    cmp.b #$0F
    bcc .L1
    lda.b #$00
.L1:
    sta.w ring_entry_word
    rep #$30
    rts

; @routine D0:CA10 RingUnpackTile
; WHAT IT DOES: Unpacks a tile of three planes from bank D4 for another part of the game.
; HOW: As for the icons, with the first color given. Nothing found gets here.
; WAITS: no.
; Entry: the first color less one in the low byte, the tile's place in bank D4, where in work RAM it goes.
; Exit: nothing.
    %at($D0CA10, $D0CA10)
RingUnpackTile:
    php
    phb
    phd
    jsl RingSetBanks
    rep #$30
    sep #$20
    phx
    sta.w ring_entry_word
    sty.w ring_scratch_word
    ldy.w #$18C0
    lda.b #$08
.L1:
    pha
    lda.l held_picture_tiles,x
    sta.w at_pointer,y
    inx
    lda.l held_picture_tiles,x
    sta.w at_pointer+1,y
    inx
    lda.l held_picture_tiles,x
    sta.w at_pointer+16,y
    inx
    iny
    iny
    pla
    dec a
    bne .L1
    jsr.w RingTileToFourPlanes
    rep #$30
    ldx.w ring_scratch_word
    ldy.w #$18E0
    lda.w #$0010
.L2:
    pha
    lda.w at_pointer,y
    sta.l at_pointer,x
    inx
    inx
    iny
    iny
    pla
    dec a
    bne .L2
    txy
    pla
    clc
    adc.w #$0018
    tax
    jmp.w RingIconsReturn

; @routine D0:CA6E RingUnpackIcon
; WHAT IT DOES: Unpacks the four tiles of an icon to $1900.
; HOW: An icon takes 96 bytes at D2:8400, four tiles of 24.
; WAITS: no.
; Entry: the icon's number. Exit: nothing.
    %at($D0CA6E, $D0CA6E)
RingUnpackIcon:
    rep #$30
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    pha
    asl a
    clc
    adc.b 1,s
    tax
    pla
    ldy.w #$1900
    jsr.w RingUnpackIconTile
    jsr.w RingUnpackIconTile
    jsr.w RingUnpackIconTile

; @routine D0:CA8B RingUnpackIconTile
; WHAT IT DOES: Unpacks one tile of an icon.
; HOW: Fetched to $18C0, turned into four planes at $18E0, and copied from there.
; WAITS: no.
; Entry: the tile's place behind D2:8400, where in work RAM it goes. Exit: both places for the next tile.
    %at($D0CA8B, $D0CA8B)
RingUnpackIconTile:
    rep #$30
    phx
    sep #$20
    phy
    ldy.w #$18C0
    lda.b #$08
.L1:
    pha
    lda.l ring_icon_pictures,x
    sta.w at_pointer,y
    inx
    lda.l ring_icon_pictures,x
    sta.w at_pointer+1,y
    inx
    lda.l ring_icon_pictures,x
    sta.w at_pointer+16,y
    inx
    iny
    iny
    pla
    dec a
    bne .L1
    ply
    jsr.w RingTileToFourPlanes
    rep #$30
    ldx.w #$18E0
    lda.w #$0010
.L2:
    pha
    lda.b at_pointer,x
    sta.w at_pointer,y
    inx
    inx
    iny
    iny
    pla
    dec a
    bne .L2
    pla
    clc
    adc.w #$0018
    tax
    rts

; @routine D0:CAD6 RingTileToFourPlanes
; WHAT IT DOES: Turns a tile of three planes into one of four that uses the icon's own five colors of a
; palette.
; HOW: Dot by dot. Color 7 becomes 0, which is clear; to any other the first color in $1810 is added. The
; planes are shifted out at $18C0 and in at $18E0.
; WAITS: no.
; Entry: the tile at $18C0. Exit: the tile at $18E0.
    %at($D0CAD6, $D0CAD6)
RingTileToFourPlanes:
    sep #$20
    ldx.w #$18C0
    lda.b #$08
.L1:
    pha
    lda.b #$08
.L2:
    pha
    lda.b #$00
    clc
    rol a
    asl.b at_pointer+16,x
    rol a
    asl.b at_pointer+1,x
    rol a
    asl.b at_pointer,x
    rol a
    cmp.b #$07
    bne .L3
    lda.b #$00
    bra .L4
.L3:
    clc
    adc.w ring_entry_word
.L4:
    lsr a
    rol.b at_pointer+32,x
    lsr a
    rol.b at_pointer+33,x
    lsr a
    rol.b icon_upper_planes,x
    lsr a
    rol.b icon_upper_planes+1,x
    pla
    dec a
    bne .L2
    inx
    inx
    pla
    dec a
    bne .L1
    rts

; @routine D0:CDF9 RingSendFrameTiles
; WHAT IT DOES: Sends the pictures of the frame and the marks to video memory.
; HOW: Ten pieces of two tiles from D2:C680 on. The bytes at D0:CE53 give the tile each goes to, counted
; from the 256th sprite tile on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0CDF9, $D0CDF9)
RingSendFrameTiles:
    rep #$30
    lda.w #$00D2
    sta.w ring_scratch_word
    lda.w #$0000
    tax
.L1:
    pha
    phx
    clc
    adc.w #$C680
    pha
    lda.l ring_frame_tiles,x
    and.w #$00FF
    clc
    adc.w #$0100
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$6000
    tay
    lda.w #$0040
    plx
    sty.w VMADDL
    stx.w A1T5L
    sta.w DAS5L
    sep #$20
    lda.b #$01
    sta.w DMAP5
    lda.b #$18
    sta.w BBAD5
    lda.w ring_scratch_word
    sta.w A1B5
    lda.b #$20
    sta.w MDMAEN
    rep #$30
    plx
    pla
    inx
    clc
    adc.w #$0040
    cmp.w #$0280
    bcc .L1
    rtl
