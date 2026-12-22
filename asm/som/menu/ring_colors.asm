; The ring's colors: those of the icons, how they glow, and the darkened screen behind the menu.

; @routine D0:CB11 RingColorsOfTwelve
; WHAT IT DOES: Makes the colors of twelve icons that are shown outside a ring.
; HOW: Twelve entries without a mark; the colors go to the second half of the sprite palettes.
; WAITS: no.
; Entry: the list at $1880. Exit: nothing.
    %at($D0CB11, $D0CB11)
RingColorsOfTwelve:
    sep #$20
    lda.b #$0C
    sta.w ring_count
    jsr.w RingClearMarks
    rep #$30
    bra RingColorsSecondHalf

; @routine D0:CB1F RingColors
; WHAT IT DOES: Makes the colors of the ring's icons in the half of the sprite palettes that belongs to
; them.
; HOW: The second half when player one opened the ring, else the first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0CB1F, $D0CB1F)
RingColors:
    rep #$30
    ldx.w #$0702
    lda.w ring_flags
    and.w #$0001
    beq RingColorsAt

; @routine D0:CB2C RingColorsSecondHalf
; WHAT IT DOES: Makes the icons' colors in the second half of the sprite palettes.
; HOW: Behind the first, clear color.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0CB2C, $D0CB2C)
RingColorsSecondHalf:
    ldx.w #$0782

; @routine D0:CB2F RingColorsAt
; WHAT IT DOES: Puts the five colors of every icon of the list into the sprite palettes.
; HOW: The high byte of an entry is the number of its colors, five words each, at D2:C900. Before the
; fourth, seventh and tenth icon a palette is full, and the next one's clear color is passed with a 0. An
; entry with bit 14 in its word at $18A0 gets the greys at D0:CBCC instead. An empty entry takes colors
; from behind the table by its own address, which nobody sees.
; WAITS: no.
; Entry: where the first color goes. Exit: nothing.
    %at($D0CB2F, $D0CB2F)
RingColorsAt:
    txa
    sta.w ring_scratch
    ldy.w #$0000
    lda.w ring_count
    and.w #$00FF
.L1:
    pha
    tya
    asl a
    clc
    adc.w #$1880
    tax
    clc
    adc.w #$0020
    sta.w ring_scratch_word
    lda.b at_pointer,x
    cmp.w #$FFFF
    beq .L3
    xba
    and.w #$00FF
    pha
    asl a
    asl a
    clc
    adc.b 1,s
    asl a
    tax
    pla
    rep #$20
    cpy.w #$0003
    beq .L2
    cpy.w #$0006
    beq .L2
    cpy.w #$0009
    bne .L3
.L2:
    lda.w #$0000
    jsr.w RingPutColor
.L3:
    phx
    ldx.w ring_scratch_word
    lda.b at_pointer,x
    and.w #$4000
    beq .L4
    lda.w #$0000
    sta.b 1,s
.L4:
    plx
    jsr.w RingCopyColor
    jsr.w RingCopyColor
    jsr.w RingCopyColor
    jsr.w RingCopyColor
    jsr.w RingCopyColor
    iny
    pla
    dec a
    bne .L1
    jsr.w RingColorsChanged
    jsr.w RingKeepColors
    rtl

; @routine D0:CBA2 RingCopyColor
; WHAT IT DOES: Puts one color of an icon into the palettes, or a grey for an entry that cannot be chosen.
; HOW: From D2:C900, or from D0:CBCC when the entry's word has bit 14 set.
; WAITS: no.
; Entry: the color's place in the table; the address of the entry's word in $1820. Exit: the next place.
    %at($D0CBA2, $D0CBA2)
RingCopyColor:
    lda.l ring_icon_colors,x
    phx
    pha
    ldx.w ring_scratch_word
    lda.b at_pointer,x
    and.w #$4000
    beq .L1
    lda.b 3,s
    tax
    lda.l ring_grey_colors,x
    sta.b 1,s
.L1:
    pla
    plx
    inx
    inx

; @routine D0:CBBF RingPutColor
; WHAT IT DOES: Puts a color into the palettes and goes on by one.
; HOW: The place is kept in $1822.
; WAITS: no.
; Entry: the color. Exit: nothing.
    %at($D0CBBF, $D0CBBF)
RingPutColor:
    phx
    ldx.w ring_scratch
    sta.b at_pointer,x
    inx
    inx
    stx.w ring_scratch
    plx
    rts

; @routine D0:CBD6 RingKeepColors
; WHAT IT DOES: Keeps a copy of the icons' colors, from which their glow is made.
; HOW: The four palettes go to $7E:8100; the counts of the glow start at 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0CBD6, $D0CBD6)
RingKeepColors:
    rep #$20
    stz.w ring_entry_word
    stz.w ring_scratch_word
    jsr.w RingPalettes
    tay
    ldx.w #$0000
.L1:
    lda.w at_pointer,y
    sta.l ring_colors_kept,x
    inx
    inx
    iny
    iny
    cpx.w #$0080
    bcc .L1
    rts

; @routine D0:CBF6 RingGlow
; WHAT IT DOES: Lets the icons of the magic ring glow; called every frame.
; HOW: The elements glow one way, the spells of an open element another. No other ring glows.
; WAITS: no.
; Entry: two values that are handed back when nothing is done. Exit: the high byte of a word, and what the
; copying left or those two values.
    %at($D0CBF6, $D0CBF6)
RingGlow:
    rep #$30
    lda.w ring_kind
    and.w #$00FF
    dec a
    bne .L2
    lda.w ring_pick_flags
    and.w #$0080
    beq .L1
    jsr.w RingGlowSpells
    rtl
.L1:
    jsr.w RingGlowElements
.L2:
    rtl

; @routine D0:CC11 RingGlowElements
; WHAT IT DOES: Makes the first color of every element's icon go from dark to white and back.
; HOW: Every third frame the next of the ten colors at D9:FEF4 is put in as color 1, 6 and 11 of three
; palettes, and all four are shown.
; WAITS: no.
; Entry: only the high byte of the word means anything; two values that are handed back on the frames
; between. Exit: the same, or what the copying left.
    %at($D0CC11, $D0CC11)
RingGlowElements:
    sep #$20
    lda.w ring_glow_frames
    inc a
    cmp.b #$03
    bcc .L1
    lda.b #$00
.L1:
    sta.w ring_glow_frames
    rep #$20
    bne RingGlowReturn
    lda.w ring_scratch_word
    inc a
    cmp.w #$000A
    bcc .L2
    lda.w #$0000
.L2:
    sta.w ring_scratch_word
    asl a
    tax
    lda.l element_glow_colors,x
    sta.w ring_entry_word
    ldx.w #$8100
    lda.w #$0003
.L3:
    pha
    inx
    inx
    lda.w ring_entry_word
    sta.l at_pointer,x
    sta.l at_pointer+10,x
    sta.l at_pointer+20,x
    txa
    clc
    adc.w #$001E
    tax
    pla
    dec a
    bne .L3
    jsr.w RingPalettes
    tay
    ldx.w #$0000
.L4:
    lda.l ring_colors_kept,x
    sta.w at_pointer,y
    inx
    inx
    iny
    iny
    cpx.w #$0080
    bcc .L4
    jsr.w RingColorsChanged

; @routine D0:CC78 RingGlowReturn
; WHAT IT DOES: Nothing.
; HOW: The return that the two kinds of glow share.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0CC78, $D0CC78)
RingGlowReturn:
    rts

; @routine D0:CC79 RingGlowSpells
; WHAT IT DOES: Moves the three spells of an open element: the colors of each go round, and those with two
; pictures change between them.
; HOW: Every twelfth frame $1822, which is added to the tiles, changes between 0 and $20. Every sixth
; frame the five colors of each icon go round by one, and their palette is shown.
; WAITS: no.
; Entry: only the high byte of the word means anything; two values that are handed back on the frames
; between. Exit: the same, or what the copying left.
    %at($D0CC79, $D0CC79)
RingGlowSpells:
    sep #$20
    lda.w ring_picture_frames
    inc a
    cmp.b #$0C
    bcc .L2
    rep #$20
    ldx.w #$0000
    lda.w ring_scratch
    bne .L1
    ldx.w #$0020
.L1:
    stx.w ring_scratch
    sep #$20
    lda.b #$00
.L2:
    sta.w ring_picture_frames
    lda.w ring_glow_frames
    inc a
    cmp.b #$06
    bcc .L3
    lda.b #$00
.L3:
    sta.w ring_glow_frames
    rep #$20
    bne RingGlowReturn
    lda.w #$0000
    ldx.w #$8102
    jsr.w RingTurnSpellColors
    jsr.w RingTurnSpellColors
    jsr.w RingTurnSpellColors
    jsr.w RingPalettes
    rep #$20
    tay
    ldx.w #$0000
.L4:
    lda.l ring_colors_kept,x
    sta.w at_pointer,y
    inx
    inx
    iny
    iny
    cpx.w #$0020
    bcc .L4
    jmp.w RingColorsChanged

; @routine D0:CCD6 RingTurnSpellColors
; WHAT IT DOES: Turns the five colors of a spell's icon round by one.
; HOW: The first goes behind the last. A spell that blinks (bit 15 of its word at $18A0) keeps its colors.
; WAITS: no.
; Entry: twice the spell's number, the address of its colors. Exit: both for the next spell.
    %at($D0CCD6, $D0CCD6)
RingTurnSpellColors:
    pha
    phx
    phx
    tax
    lda.w ring_entry_marks+1,x
    plx
    and.w #$0080
    bne .L1
    lda.l at_pointer,x
    pha
    lda.l at_pointer+2,x
    sta.l at_pointer,x
    lda.l at_pointer+4,x
    sta.l at_pointer+2,x
    lda.l at_pointer+6,x
    sta.l at_pointer+4,x
    lda.l at_pointer+8,x
    sta.l at_pointer+6,x
    pla
    sta.l at_pointer+8,x
.L1:
    plx
    txa
    clc
    adc.w #$000A
    tax
    pla
    inc a
    inc a
    rts

; @routine D0:CD18 RingPalettes
; WHAT IT DOES: Tells where the four palettes of the icons are.
; HOW: The second half of the sprite palettes when player one opened the ring, else the first.
; WAITS: no.
; Entry: nothing. Exit: $0700 or $0780.
    %at($D0CD18, $D0CD18)
RingPalettes:
    rep #$20
    lda.w ring_flags
    xba
    and.w #$0100
    lsr a
    clc
    adc.w #$0700
    rts

; @routine D0:CD27 RingShopkeeperAndDarken
; WHAT IT DOES: Gets the colors ready for a ring menu: the sprite palettes, then the darkened screen.
; HOW: The first routine hands on a register that nobody uses afterwards; a 0 stands for it.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: only the high byte means anything.
    %at($D0CD27, $D0CD27)
RingShopkeeperAndDarken:
    jsr.w RingSpriteColors

; @routine D0:CD2A RingDarkenScreen
; WHAT IT DOES: Darkens the screen, keeping its colors, and waits a frame.
; HOW: The colors are asked to be sent; the next vertical blank does it.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: only the high byte means anything.
    %at($D0CD2A, $D0CD2A)
RingDarkenScreen:
    jsr.w RingKeepAndDarken
    jsr.w RingColorsChanged
    jsl RingWaitFrameFar
    rtl

; @routine D0:CD35 RingKeepAndDarken
; WHAT IT DOES: Saves the colors of the background and halves them.
; HOW: All eight palettes when bit 0 of $1803 is set. Else the first palette, which the text's window
; uses, stays as it is but for its first color, and is only saved.
; WAITS: no.
; Entry: nothing. Exit: only the high byte means anything: the last color, darkened.
    %at($D0CD35, $D0CD35)
RingKeepAndDarken:
    rep #$30
    ldx.w #$0000
    lda.w #$0001
    bit.w ring_pick_flags
    bne .L2
    jsr.w RingDarkenColor
.L1:
    lda.w screen_palettes,x
    sta.l screen_colors_kept,x
    inx
    inx
    cpx.w #$0020
    bcc .L1
.L2:
    jsr.w RingDarkenColor
    cpx.w #$0100
    bcc .L2
    rts

; @routine D0:CD5C RingDarkenColor
; WHAT IT DOES: Saves a color of the background and halves it.
; HOW: Shifted right by one, with the bits that fall into the next of the three parts cleared. Saved at
; $7E:8000.
; WAITS: no.
; Entry: the color's place. Exit: the dark color, the next place.
    %at($D0CD5C, $D0CD5C)
RingDarkenColor:
    lda.w screen_palettes,x
    sta.l screen_colors_kept,x
    lsr a
    and.w #$3DEF
    sta.w screen_palettes,x
    inx
    inx
    rts

; @routine D0:CD6D RingLightenScreen
; WHAT IT DOES: Gives the background its saved colors back.
; HOW: The first color and palettes 1 to 7. The rest of palette 0 is left as it is.
; WAITS: no.
; Entry: nothing. Exit: only the high byte means anything: the last color's.
    %at($D0CD6D, $D0CD6D)
RingLightenScreen:
    rep #$30
    ldx.w #$0000
    lda.l screen_colors_kept,x
    sta.w screen_palettes,x
    ldx.w #$0020
.L1:
    lda.l screen_colors_kept,x
    sta.w screen_palettes,x
    inx
    inx
    cpx.w #$0100
    bcc .L1
    jsr.w RingColorsChanged
    rtl

; @routine D0:CD8E RingSpriteColors
; WHAT IT DOES: Puts the colors for the ring's own sprites into the first sprite palette; in a shop the
; shopkeeper's.
; HOW: Fifteen colors from C8:1E6A to the palette's second color on.
; WAITS: no.
; Entry: a value that is handed back outside a shop. Exit: that, or what the shopkeeper's colors left.
    %at($D0CD8E, $D0CD8E)
RingSpriteColors:
    rep #$30
    lda.w ring_menu_kind
    and.w #$00FF
    bne ShopRingKeeperColors
    ldx.w #$0000
.L1:
    lda.l ring_sprite_colors,x
    sta.w sprite_palettes+2,x
    inx
    inx
    cpx.w #$001E
    bcc .L1

; @routine D0:CDA9 RingColorsChanged
; WHAT IT DOES: Asks for the colors to be sent to the screen.
; HOW: Bit 2 of $EC tells the vertical blank to do it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0CDA9, $D0CDA9)
RingColorsChanged:
    sep #$20
    lda.b #$04
    tsb.b blank_wanted
    rep #$20
    rts

; @routine D0:CDB2 ShopRingKeeperColors
; WHAT IT DOES: Puts the shopkeeper's colors into the sprite palettes.
; HOW: The first byte of the second part of the keeper's record is his kind; it is kept in $185B. The
; screen chip multiplies it by 30, the size of his colors at C8:1000. Sixteen words are copied, one more
; than there are colors.
; Original bug: the palette's number is multiplied by 512, not by 32. For palette 0 that is no matter; for
; palette 4, when another than player one asked, the colors go to $0F02 and are never seen.
; WAITS: no.
; Entry: the keeper's record in $183E. Exit: $20, the low byte of where the copying ended.
    %at($D0CDB2, $D0CDB2)
ShopRingKeeperColors:
    rep #$30
    ldx.w ring_owner_record
    sep #$20
    lda.l member_kind,x
    sta.w shop_price_code
    sta.w M7A
    stz.w M7A
    lda.b #$1E
    sta.w M7B
    ldx.w MPYL
    sta.w M7B
    rep #$20
    lda.w #$0000
    jsl RingPaletteFar
    rep #$20
    and.w #$00FF
    xba
    asl a
    tay
    lda.w #$0010
.L1:
    pha
    lda.l object_colour_sets,x
    phx
    tyx
    sta.w sprite_palettes+2,x
    plx
    inx
    inx
    iny
    iny
    pla
    dec a
    bne .L1
    rts
