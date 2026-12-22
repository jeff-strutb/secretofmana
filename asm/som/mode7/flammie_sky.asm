; The sky in the show of Flammie's coming: its color line by line, the sun and the clouds.

; @routine C6:41F6 FlightFlammieSkyLines
; WHAT IT DOES: Makes the line tables that show the sky above and black below.
; HOW: The table at $1000 always names color 0, the one at $1020 gives its value: the color at $48 for
; the lines climbed ($4A), black for the rest of the 224. A stretch of 128 lines or more
; takes two entries, the first with what is over 127. With nothing climbed the first entry has 0 lines,
; which ends both tables at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C641F6, $C641F6)
FlightFlammieSkyLines:
    ldx.w #$1000
    ldy.w #$1020
    lda.b flammie_sky_climbed
    cmp.b #$80
    bcs .L1
    sta.b flammie_pointed_bytes,x
    sta.w flammie_pointed_bytes,y
    stz.b flammie_pointed_bytes+1,x
    lda.b flammie_sky_color
    sta.w flammie_pointed_bytes+1,y
    lda.b flammie_sky_color+1
    sta.w flammie_pointed_bytes+2,y
    bra .L2
.L1:
    sbc.b #$7F
    sta.b flammie_pointed_bytes,x
    sta.w flammie_pointed_bytes,y
    stz.b flammie_pointed_bytes+1,x
    lda.b #$7F
    sta.b flammie_pointed_bytes+2,x
    sta.w flammie_pointed_bytes+3,y
    stz.b flammie_pointed_bytes+3,x
    lda.b flammie_sky_color
    sta.w flammie_pointed_bytes+1,y
    sta.w flammie_pointed_bytes+4,y
    lda.b flammie_sky_color+1
    sta.w flammie_pointed_bytes+2,y
    sta.w flammie_pointed_bytes+5,y
    inx
    inx
    iny
    iny
    iny
.L2:
    lda.b #$E0
    sec
    sbc.b flammie_sky_climbed
    cmp.b #$80
    bcs .L3
    sta.b flammie_pointed_bytes+2,x
    sta.w flammie_pointed_bytes+3,y
    stz.b flammie_pointed_bytes+3,x
    lda.b #$00
    sta.w flammie_pointed_bytes+4,y
    sta.w flammie_pointed_bytes+5,y
    stz.b flammie_pointed_bytes+4,x
    lda.b #$00
    sta.w flammie_pointed_bytes+6,y
    bra .L4
.L3:
    sbc.b #$7F
    sta.b flammie_pointed_bytes+2,x
    sta.w flammie_pointed_bytes+3,y
    stz.b flammie_pointed_bytes+3,x
    lda.b #$7F
    sta.b flammie_pointed_bytes+4,x
    sta.w flammie_pointed_bytes+6,y
    stz.b flammie_pointed_bytes+5,x
    lda.b #$00
    sta.w flammie_pointed_bytes+4,y
    sta.w flammie_pointed_bytes+5,y
    sta.w flammie_pointed_bytes+7,y
    sta.w flammie_pointed_bytes+8,y
    stz.b flammie_pointed_bytes+6,x
    lda.b #$00
    sta.w flammie_pointed_bytes+9,y
.L4:
    rts

; @routine C6:4285 FlightFlammieDrawSky
; WHAT IT DOES: Draws the sun and the sixteen clouds where the view has got to.
; HOW: The upper edge of the view lies at $320 less the lines climbed. The sun, at line $D0 of the sky,
; is four sprites of 16 by 16. Two lists at C7:FBA0 give 8 wide clouds of four small sprites and 8 round
; ones of one large sprite, three bytes each: column, then line of the sky in 16 bits. A thing that is not
; wholly below the upper edge is left out. $20 to $25 hold one sprite: column, size bits,
; line, unused, tile, attributes. Last the sprites are put in the hardware's order.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C64285, $C64285)
FlightFlammieDrawSky:
    phb
    lda.b #$C7
    pha
    plb
    rep #$20
    stz.b flammie_sprite_count
    lda.w #$0320
    sec
    sbc.b flammie_sky_climbed
    sta.b flammie_view_top
    lda.w #$00F0
    sec
    sbc.b flammie_view_top
    bcc .L1
    sbc.w #$0020
    cmp.w #$00E0
    bcs .L1
    sep #$20
    sta.b flammie_sprite_line
    lda.b #$B4
    sta.b flammie_sprite_column
    lda.b #$02
    sta.b flammie_sprite_size
    ldx.w #$0000
    stx.b flammie_sprite_tile
    jsl FlightFlammieAddSprite
    lda.b flammie_sprite_column
    clc
    adc.b #$10
    sta.b flammie_sprite_column
    lda.b #$02
    sta.b flammie_sprite_tile
    jsl FlightFlammieAddSprite
    lda.b flammie_sprite_line
    clc
    adc.b #$10
    sta.b flammie_sprite_line
    lda.b #$22
    sta.b flammie_sprite_tile
    jsl FlightFlammieAddSprite
    lda.b flammie_sprite_column
    sec
    sbc.b #$10
    sta.b flammie_sprite_column
    lda.b #$20
    sta.b flammie_sprite_tile
    jsl FlightFlammieAddSprite
    rep #$20
.L1:
    ldy.w #$FBA0
    lda.w #$0008
    sta.b flammie_clouds_left
.L2:
    lda.w window_data_bank+1,y
    clc
    adc.w #$0010
    sec
    sbc.b flammie_view_top
    bcc .L3
    sbc.w #$0010
    cmp.w #$00E0
    bcs .L3
    sep #$20
    sta.b flammie_sprite_line
    lda.w window_data_bank,y
    sta.b flammie_sprite_column
    lda.b #$00
    sta.b flammie_sprite_size
    ldx.w #$0004
    stx.b flammie_sprite_tile
    jsl FlightFlammieAddSprite
    lda.b flammie_sprite_column
    clc
    adc.b #$08
    sta.b flammie_sprite_column
    inc.b flammie_sprite_tile
    jsl FlightFlammieAddSprite
    lda.b flammie_sprite_column
    clc
    adc.b #$08
    sta.b flammie_sprite_column
    inc.b flammie_sprite_tile
    jsl FlightFlammieAddSprite
    lda.b flammie_sprite_column
    clc
    adc.b #$08
    sta.b flammie_sprite_column
    inc.b flammie_sprite_tile
    jsl FlightFlammieAddSprite
    rep #$20
.L3:
    iny
    iny
    iny
    dec.b flammie_clouds_left
    bne .L2
    ldy.w #$FBB8
    lda.w #$0008
    sta.b flammie_clouds_left
.L4:
    lda.w window_data_bank+1,y
    clc
    adc.w #$0020
    sec
    sbc.b flammie_view_top
    bcc .L5
    sbc.w #$0020
    cmp.w #$00E0
    bcs .L5
    sep #$20
    sta.b flammie_sprite_line
    lda.w window_data_bank,y
    sta.b flammie_sprite_column
    lda.b #$02
    sta.b flammie_sprite_size
    ldx.w #$0008
    stx.b flammie_sprite_tile
    jsl FlightFlammieAddSprite
    rep #$20
.L5:
    iny
    iny
    iny
    dec.b flammie_clouds_left
    bne .L4
    sep #$20
    plb
    jsl FlightFlammieBuildSprites
    rts
