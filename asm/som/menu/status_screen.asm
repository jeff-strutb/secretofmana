; The status screen: its set-up, its tile map, the Mana Seeds, and the numbers with their gauges.

; @routine C7:633C MenuSetupStatus
; WHAT IT DOES: Sets up the status screen.
; HOW: Sends the gauges' tiles, draws the screen, loads the figures, lays the text's tiles into the map,
; then writes the numbers and the lines. Last come the sprites: the character and the Mana Seeds.
; WAITS: in the sending of the tiles.
; Entry: nothing. Exit: Y as the sprites' routines leave it.
    %at($C7633C, $C763E5)
MenuSetupStatus:
    lda.b #$08
    sta.w help_text
    jsr.w StatusMakeGaugeTiles
    jsl MenuDrawScreenFar
    jsr.w MenuLoadSpriteGraphics
    jsr.w StatusLayText
    jsr.w StatusDrawNumbers
    jsr.w StatusDrawLines
    jsl MenuSpritesHideAllFar
    jsr.w StatusShowFigure
    jsr.w StatusShowSeeds
    jsl MenuSendSpritesFar
    jsl MenuFinishOpenFar
    rtl

; @routine C7:6367 StatusShowSeeds
; WHAT IT DOES: Shows the Mana Seeds as sprites, twelve dots apart.
; HOW: Only for a character without ailments, whose names would be in the way. State 1 and state 2 of a
; seed have different tiles; any other shows nothing.
; WAITS: no.
; Entry: Y, handed through. Exit: Y: 8, or as it came.
    %at($C76367, $C76410)
StatusShowSeeds:
    rep #$20
    jsr.w StatusGetAilments
    bne .L4
    sep #$20
    ldy.w #$0000
    lda.b #$90
    sta.w menu_sprite_y
    lda.b #$10
    sta.w menu_sprite_x
    ldx.w #$0100
.L1:
    lda.w mana_seeds,y
    beq .L3
    dec a
    bne .L2
    stz.w text_free_tile
    jsr.w StatusPutSeed
    bra .L3
.L2:
    dec a
    bne .L3
    lda.b #$08
    sta.w text_free_tile
    jsr.w StatusPutSeed
.L3:
    lda.b #$0C
    clc
    adc.w menu_sprite_x
    sta.w menu_sprite_x
    iny
    cpy.w #$0008
    bne .L1
.L4:
    sep #$20
    rts

; @routine C7:63AD StatusPutSeed
; WHAT IT DOES: Chooses the tiles and colors for one Mana Seed and makes its sprites.
; HOW: Two seeds share a palette, whose number is in the attributes; the odd one of the two has its tiles
; four further on.
; WAITS: no.
; Entry: the place in the sprite list, the seed's number. Exit: the place for the next one.
    %at($C763AD, $C76456)
StatusPutSeed:
    tya
    and.b #$0E
    sta.w text_free_tile+1
    tya
    and.b #$01
    beq .L1
    lda.b #$04
.L1:
    clc
    adc.w text_free_tile
    sta.w text_free_tile
    jsr.w StatusPutSeedSprites
    rts

; @routine C7:63C5 StatusPutSeedSprites
; WHAT IT DOES: Makes the four sprites of one Mana Seed, a square of 16 by 16 dots.
; HOW: Four tiles in a row from the one at $7E:A17E, at the place in $A159; upper two, then lower two.
; The list is filled from its back: the next seed's sprites go 16 bytes before these.
; WAITS: no.
; Entry: the place in the sprite list. Exit: the place for the next one.
    %at($C763C5, $C7646E)
StatusPutSeedSprites:
    rep #$20
    lda.w text_free_tile
    clc
    adc.w #$1848
    sta.w window_map+2,x
    inc a
    sta.w window_map+6,x
    inc a
    sta.w window_map+10,x
    inc a
    sta.w window_map+14,x
    lda.w menu_sprite_x
    sta.w window_map,x
    clc
    adc.w #$0008
    sta.w window_map+4,x
    clc
    adc.w #$0800
    sta.w window_map+12,x
    sec
    sbc.w #$0008
    sta.w window_map+8,x
    txa
    sec
    sbc.w #$0010
    tax
    sep #$20
    rts

; @routine C7:66E1 StatusDrawNumbers
; WHAT IT DOES: Draws the character's numbers, with a gauge for each of the first ten.
; HOW: Collects ten numbers from the record as words at $7E:A1E0: five of a byte from $E188, two from $E197,
; one from $E1A4, two words from $E1A5 and $E1A8. They are written in three lines of five; the last line
; is made of the five words after them, which this routine does not set. In the American version the
; third and the fourth number get two letters, ON and CE, over the blanks before them, which look like the
; ends of labels too long for their place; the Japanese one puts one letter before the third.
; WAITS: in the sending of the tiles.
; Entry: nothing. Exit: nothing.
    %at($C766E1, $C76789)
StatusDrawNumbers:
    ldx.w #$5898
    stx.w menu_next_tile
    ldx.w #$0000
    jsr.w StatusFindRecord
    rep #$20
    tya
    clc
    adc.w #$0008
    tay
    sep #$20
    lda.b #$05
    sta.w save_member_shown
.L1:
    jsr.w StatusTakeByteNumber
    dec.w save_member_shown
    bne .L1
    rep #$20
    tya
    clc
    adc.w #$000A
    tay
    sep #$20
    jsr.w StatusTakeByteNumber
    jsr.w StatusTakeByteNumber
    tya
    clc
    adc.b #$0B
    tay
    sep #$20
    jsr.w StatusTakeByteNumber
    jsr.w StatusTakeWordNumber
    iny
    jsr.w StatusTakeWordNumber
    jsr.w StatusSwapNumbers
    ldx.w #$0000
    ldy.w #$0000
    lda.b #$03
    sta.w menu_work_word
    stz.w menu_count_rows
.L2:
    lda.b #$05
    sta.w save_member_shown
.L3:
    lda.w choice_windows+1,y
    xba
    lda.w choice_windows,y
    iny
    iny
    phy
    tay
    phy
    phx
    jsr.w StatusDrawGaugeOfNumber
    plx
    ply
    jsr.w TextMakeNumber
if !JP == 0
    jsr.w TextPutBlank
else
    jsr.w TextPutThreeDigits
endif
if !JP == 0
    jsr.w TextPutThreeDigits
    rep #$20
endif
    lda.w menu_count_rows
if !JP == 0
    and.w #$00FF
    cmp.w #$0002
else
    cmp.b #$02
endif
if !JP == 0
    bne .L4
else
    bne .L6
endif
if !JP == 0
    lda.w #$A8A9
else
    lda.b #$91
endif
    sta.w text_buffer_back_four,x
if !JP == 0
    bra .L5
.L4:
    cmp.w #$0003
    bne .L5
    lda.w #$9F9D
    sta.w text_buffer_back_four,x
.L5:
    sep #$20
endif
.L6:
    ply
    inc.w menu_count_rows
    dec.w save_member_shown
    bne .L3
    jsr.w TextPutLineEnd
    dec.w menu_work_word
    bne .L2
    phx
    ldx.w #ver($68C0,$6780)
    stx.w text_vram_next
    ldx.w #ver($0280,$03C0)
    stx.w menu_dma_bytes
    ldx.w #ver($0140,$01E0)
    stx.w text_draw_step
    plx
    lda.b #$03
    sta.w menu_count_inner
    jsr.w TextDrawLines
    rts

; @routine C7:67A6 StatusSwapNumbers
; WHAT IT DOES: Puts the last numbers in the order in which the screen shows them.
; HOW: Exchanges the sixth with the seventh and the eighth with the ninth.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C767A6, $C76835)
StatusSwapNumbers:
    ldx.w choice_windows+10
    ldy.w choice_windows+12
    stx.w choice_windows+12
    sty.w choice_windows+10
    ldx.w choice_windows+14
    ldy.w choice_windows+16
    stx.w choice_windows+16
    sty.w choice_windows+14
    rts

; @routine C7:67BF StatusTakeByteNumber
; WHAT IT DOES: Takes a number of one byte out of the character's record.
; HOW: Stores it as a word at $7E:A1E0 plus the place.
; WAITS: no.
; Entry: X the place, Y the offset from $7E:E180. Exit: both moved on.
    %at($C767BF, $C7684E)
StatusTakeByteNumber:
    lda.w member_kind,y
    sta.w choice_windows,x
    inx
    stz.w choice_windows,x
    inx
    iny
    rts

; @routine C7:67CC StatusTakeWordNumber
; WHAT IT DOES: Takes a number of two bytes out of the character's record.
; HOW: Calls the routine for one byte and then runs on into it.
; WAITS: no.
; Entry: X the place, Y the offset from $7E:E180. Exit: both moved on.
    %at($C767CC, $C7685B)
StatusTakeWordNumber:
    jsr.w StatusTakeByte

; @routine C7:67CF StatusTakeByte
; WHAT IT DOES: Takes one byte out of the character's record.
; HOW: To $7E:A1E0 plus the place.
; WAITS: no.
; Entry: X the place, Y the offset from $7E:E180. Exit: both moved on.
    %at($C767CF, $C7685E)
StatusTakeByte:
    lda.w member_kind,y
    sta.w choice_windows,x
    inx
    iny
    rts

; @routine C7:67D8 StatusDrawGaugeOfNumber
; WHAT IT DOES: Draws the gauge for one of the first ten numbers.
; HOW: Turns the number into a length, then draws it. The numbers after the tenth have no gauge.
; WAITS: no.
; Entry: the number twice, of the first only the high byte; which one it is at $7E:A175. Exit: nothing.
    %at($C767D8, $C76867)
StatusDrawGaugeOfNumber:
    lda.w menu_count_rows
    cmp.b #$0A
    bcs .L1
    jsr.w StatusScaleNumber
    jsr.w StatusDrawGauge
.L1:
    rts

; @routine C7:67E6 StatusDrawGauge
; WHAT IT DOES: Draws one gauge straight into the tile map in video memory.
; HOW: The hardware divides the length by 16: so many full tiles, and one more for the rest. The place at
; $7E:A1C7 moves on to the next row.
; WAITS: no.
; Entry: the length in dots. Exit: nothing.
    %at($C767E6, $C76875)
StatusDrawGauge:
    phb
    lda.b #$00
    pha
    plb
    lda.b #$10
    jsr.w StatusDivide
    rep #$20
    lda.l menu_next_tile
    pha
    sta.w VMADDL
    lda.w menu_character
    and.w #$00FF
    clc
    adc.w #$0003
    xba
    asl a
    asl a
    clc
    adc.w #$204E
    tax
    lda.w RDMPYL
    jsr.w StatusSendGaugeTiles
    pla
    clc
    adc.w #$0040
    sta.l menu_next_tile
    sep #$20
    plb
    rts

; @routine C7:681F StatusSendGaugeTiles
; WHAT IT DOES: Writes a gauge's tiles into video memory.
; HOW: The full ones, then, if anything is left over, the one that is filled so far; those are two tile
; numbers apart.
; WAITS: no.
; Entry: the rest in dots, the full tile's map entry, how many of them. Exit: nothing.
    %at($C7681F, $C768AE)
StatusSendGaugeTiles:
    pha
    cpy.w #$0000
    beq .L2
.L1:
    stx.w VMDATAL
    dey
    bne .L1
.L2:
    pla
    beq .L3
    asl a
    sta.l menu_scratch
    lda.w menu_character
    and.w #$00FF
    clc
    adc.w #$0003
    xba
    asl a
    asl a
    clc
    adc.l menu_scratch
    clc
    adc.w #$2030
    sta.w VMDATAL
.L3:
    rts

; @routine C7:684D StatusScaleNumber
; WHAT IT DOES: Turns a number into the length of its gauge.
; HOW: Most count a dot for each point. The eighth and the tenth are made an eighth as long, less one
; point first. The sixth is multiplied by ten sixteenths with the hardware, as a signed number.
; WAITS: no.
; Entry: the number's high byte in A, the number; which one it is at $7E:A175. Exit: the length.
    %at($C7684D, $C768DC)
StatusScaleNumber:
    phb
    lda.b #$00
    pha
    plb
    lda.l menu_count_rows
    cmp.b #$05
    beq .L2
    cmp.b #$07
    beq .L1
    cmp.b #$09
    bne .L3
.L1:
    lda.b #$00
    pha
    plb
    dey
    rep #$20
    tya
    lsr a
    lsr a
    lsr a
    tay
    sep #$20
    bra .L3
.L2:
    lda.b #$00
    pha
    plb
    tya
    sta.w M7A
    xba
    sta.w M7A
    lda.b #$0A
    sta.w M7B
    ldy.w MPYL
    lda.b #$10
    sta.w M7B
    jsr.w StatusDivide
.L3:
    plb
    rts

; @routine C7:6AD2 StatusShowFigure
; WHAT IT DOES: Shows the character the status screen is about.
; HOW: Goes through a table of three routines by the character's number.
; WAITS: no.
; Entry: nothing. Exit: Y, the place after the last sprite.
    %at($C76AD2, $C76B61)
StatusShowFigure:
    lda.b #$00
    xba
    lda.l bank0(menu_character)
    asl a
    tax
    jsr.w (StatusFigureTable,x)
    rts

; @routine C7:6ADF StatusLayText
; WHAT IT DOES: Lays the tiles of the status screen's text into the tile map and sends the map.
; HOW: Two blocks of ten rows of letters, whose tile numbers run on. With ailments a
; third block of four rows takes on from the tile that is in the map already, in other colors, and a
; frame tile goes to both ends of two rows, mirrored at the right.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76ADF, $C76B6E)
StatusLayText:
    rep #$20
    lda.w #$2050
    ldx.w #$00E2
    ldy.w #ver($0005,$0004)
    jsr.w StatusLayTenRows
    ldx.w #ver($00EC,$00EA)
    ldy.w #ver($0002,$0003)
    jsr.w StatusLayTenRows
    jsr.w StatusGetAilments
    beq .L1
    ldx.w #$0402
    ldy.w #$000E
    lda.w menu_tilemap,x
    ora.w #$1400
    jsr.w StatusLayFourRows
    lda.w #$2022
    sta.w window_tile_buffer+256
    sta.w window_tile_buffer+320
    lda.w #$6022
    sta.w window_tile_buffer+286
    sta.w window_tile_buffer+350
.L1:
    sep #$20
    jsl MenuSendTileMapFar
    rts

; @routine C7:6B23 StatusLayFourRows
; WHAT IT DOES: Lays a block of four rows of letters into the tile map.
; HOW: Sets the width and the height for the shared routine.
; WAITS: no.
; Entry: the first tile, the place in the map, the width. Exit: nothing.
    %at($C76B23, $C76BB2)
StatusLayFourRows:
    sty.w menu_scratch
    ldy.w #$0004
    bra StatusLayRows

; @routine C7:6B2B StatusLayTenRows
; WHAT IT DOES: Lays a block of ten rows of letters into the tile map.
; HOW: Sets the width and the height for the shared routine.
; WAITS: no.
; Entry: the first tile, the place in the map, the width. Exit: the next tile.
    %at($C76B2B, $C76BBA)
StatusLayTenRows:
    sty.w menu_scratch
    ldy.w #$000A

; @routine C7:6B31 StatusLayRows
; WHAT IT DOES: Lays rows of letters into the tile map, tile numbers running on.
; HOW: A letter is two cells, one over the other, with tiles two apart; the next letter is four on. A row
; of letters takes two rows of the map.
; WAITS: no.
; Entry: the first tile, the place in the map, the rows; the width at $7E:A173. Exit: the next tile.
    %at($C76B31, $C76BC0)
StatusLayRows:
    sty.w menu_count_inner
.L1:
    ldy.w menu_scratch
    phx
.L2:
    sta.w menu_tilemap,x
    inc a
    inc a
    sta.w menu_tilemap+64,x
    inx
    inx
    inc a
    inc a
    dey
    bne .L2
    tay
    pla
    clc
    adc.w #$0080
    tax
    tya
    dec.w menu_count_inner
    bne .L1
    rts

; @routine C7:6B55 StatusMakeGaugeTiles
; WHAT IT DOES: Makes the 16 tiles of a gauge, from one dot filled to all, and sends them.
; HOW: A pattern of 16 dots gets one dot more from the left each time. Each is a pair of tiles, for the 512
; dot picture: eight bytes of the row's left or right half, then eight of nothing. They go to $7E:9400
; and from there to $6180 in video memory.
; WAITS: in the sending of the tiles.
; Entry: nothing. Exit: nothing.
    %at($C76B55, $C76BE4)
StatusMakeGaugeTiles:
    lda.b #$10
    sta.w menu_count_rows
    ldx.w #$0000
    ldy.w #$0080
    sty.w menu_next_tile
.L1:
    lda.w menu_next_tile
    jsr.w StatusFillHalfTile
    lda.b #$00
    jsr.w StatusFillHalfTile
    lda.w menu_next_tile+1
    jsr.w StatusFillHalfTile
    lda.b #$00
    jsr.w StatusFillHalfTile
    sec
    ror.w menu_next_tile
    ror.w menu_next_tile+1
    dec.w menu_count_rows
    bne .L1
    ldx.w #$0200
    stx.w menu_dma_bytes
    ldx.w #$6180
    stx.w text_vram_next
    jsl TextSendMenuLineFar
    rts

; @routine C7:6B96 StatusFillHalfTile
; WHAT IT DOES: Writes one byte eight times into the tiles being made.
; HOW: Four rows of two bit planes at $7E:9400 plus the place.
; WAITS: no.
; Entry: the byte, the place. Exit: the next place.
    %at($C76B96, $C76C25)
StatusFillHalfTile:
    ldy.w #$0004
.L1:
    sta.w window_tile_buffer,x
    inx
    sta.w window_tile_buffer,x
    inx
    dey
    bne .L1
    rts

; @routine C7:6BA5 StatusDivide
; WHAT IT DOES: Divides with the hardware.
; HOW: Writes both numbers, lets the 16 cycles pass and reads the quotient; the rest can be read after it.
; WAITS: 16 cycles.
; Entry: the divisor, the number. Exit: the quotient.
    %at($C76BA5, $C76C34)
StatusDivide:
    sty.w WRDIVL
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    ldy.w RDDIVL
    rts

; @routine C7:6BB7 MenuIsMemberThere
; WHAT IT DOES: Tells whether a character is in the party.
; HOW: The first byte of the character's record is 1.
; WAITS: no.
; Entry: the character's number. Exit: true if so.
    %at($C76BB7, $C76C46)
MenuIsMemberThere:
    rep #$20
    and.w #$00FF
    xba
    asl a
    tax
    sep #$20
    lda.l member_in_use,x
    dec a
    rtl

; @routine C7:6BC7 MenuNextMember
; WHAT IT DOES: Goes on to the next of the three characters.
; HOW: After the last comes the first.
; WAITS: no.
; Entry: a character's number. Exit: the next one's.
    %at($C76BC7, $C76C56)
MenuNextMember:
    inc a
    cmp.b #$03
    bne .L1
    lda.b #$00
.L1:
    rtl

; The jump table of StatusShowFigure.
    %at($C76BDD, $C76C6C)
StatusFigureTable:
    dw lo16(MenuShowGridFirst)
    dw lo16(MenuShowGridSecond)
    dw lo16(MenuShowGridThird)
