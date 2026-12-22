; The packed picture's dots: a square of blocks read, tinted and turned into the hardware's tiles.

; @routine E0:9D0E TitleBlockUnpack
; WHAT IT DOES: Brings one block of the packed picture from its bits to the values of its dots.
; HOW: Reads the 64 numbers, scales them and transforms them.
; WAITS: no.
; Entry: the first number of the block before of the same sort, the direct page for the block. Exit: this
; block's first number.
    %title_at($E09D0E, $E09D0E)
TitleBlockUnpack:
    txa
    ldx.w title_picture_reader
    jsr.w TitleBlockRead
    pha
    jsr.w TitleBlockScale
    jsr.w TitleBlockTransform
    plx
    rts

; @routine E0:9D1E TitleTileMake
; WHAT IT DOES: Turns 64 dots of red, green and blue into a tile of 256 colors and sends it off.
; HOW: Each dot's color is looked up in the palette, and its number takes the dot's place at the start of
; the block. Then the tile is made at $C0 behind it: for each pair of bit planes eight lines of two bytes,
; by shifting the numbers out bit by bit. The caller of the original gets the high byte of the tile's
; address from the last line's.
; WAITS: only as the routine that sends the tile does.
; Entry: the block's address in bank 0. Exit: X as the sending routine leaves it.
    %title_at($E09D1E, $E09D1E)
TitleTileMake:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$000B
    tcd
    tcs
    sep #$20
    stx.b fp+2
    txy
    lda.b #$40
    sta.b fp+1
.L1:
    phx
    phy
    jsr.w TitleColorNumber
    ply
    plx
    sta.w title_pointed_bytes,y
    clc
    rep #$20
    txa
    adc.w #$0004
    tax
    sep #$20
    iny
    dec.b fp+1
    bne .L1
    ldx.b fp+2
    txy
    lda.b #$08
    sta.b fp+9
.L2:
    stx.b fp+4
    sty.b fp+6
    lda.b #$04
    sta.b fp+8
.L3:
    ldx.b fp+4
    lda.b #$08
    sta.b fp+10
.L4:
    lsr.w title_pointed_bytes,x
    rol a
    inx
    dec.b fp+10
    bne .L4
    sta.w title_block_tile,y
    iny
    ldx.b fp+4
    lda.b #$08
    sta.b fp+10
.L5:
    lsr.w title_pointed_bytes,x
    rol a
    inx
    dec.b fp+10
    bne .L5
    sta.w title_block_tile,y
    clc
    rep #$20
    tya
    adc.w #$000F
    tay
    sep #$20
    dec.b fp+8
    bne .L3
    rep #$20
    lda.b fp+4
    clc
    adc.w #$0008
    tax
    ldy.b fp+6
    iny
    iny
    sep #$20
    dec.b fp+9
    bne .L2
    lda.b fp+2
    clc
    adc.b #$C0
    tax
    lda.b #$00
    jsr.w TitleSceneryAddTile
    rep #$20
    tsc
    clc
    adc.w #$000B
    tcs
    plp
    pld
    rts

; @routine E0:9DB6 TitleSquareUnpack
; WHAT IT DOES: Unpacks the six blocks of a square of 16 by 16 dots: four of light, one of blue, one of red.
; HOW: Each block's first number is stored as the difference to the one before of its sort; the last ones
; are kept for the next square.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E09DB6, $E09DB6)
TitleSquareUnpack:
    phd
    lda.w #$1600
    tcd
    ldx.w title_picture_light
    jsr.w TitleBlockUnpack
    lda.w #$1700
    tcd
    jsr.w TitleBlockUnpack
    lda.w #$1800
    tcd
    jsr.w TitleBlockUnpack
    lda.w #$1900
    tcd
    jsr.w TitleBlockUnpack
    stx.w title_picture_light
    lda.w #$1A00
    tcd
    ldx.w title_picture_blue
    jsr.w TitleBlockUnpack
    stx.w title_picture_blue
    lda.w #$1B00
    tcd
    ldx.w title_picture_red
    jsr.w TitleBlockUnpack
    stx.w title_picture_red
    pld
    rts

; @routine E0:9DF5 TitleSquareTints
; WHAT IT DOES: Works out what each of the square's 64 cells adds to red, green and blue.
; HOW: Red gets half the red difference, blue half the blue one, and green loses a quarter of the red and
; an eighth of the blue one. All are stored as words over one another, so that of each the low byte stays,
; and blue's high byte in the fourth place.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E09DF5, $E09DF5)
TitleSquareTints:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    ldy.w #$0000
    tyx
    lda.w #$0040
    sta.b fp+1
.L1:
    lda.w title_red_block,x
    lsr a
    sta.w title_tints,y
    lsr a
    sta.b fp+3
    lda.w title_blue_block,x
    lsr a
    lsr a
    lsr a
    clc
    adc.b fp+3
    eor.w #$FFFF
    inc a
    sta.w title_tints+1,y
    lda.w title_blue_block,x
    lsr a
    sta.w title_tints+2,y
    inx
    inx
    iny
    iny
    iny
    iny
    dec.b fp+1
    bne .L1
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:9E3D TitleBlockColor
; WHAT IT DOES: Gives a block of light its tints and makes a tile of it.
; HOW: From the last dot to the first, so that the four bytes a dot takes can grow over the two of its
; light. The light is a quarter of the word. A cell of tint serves two dots across and two down.
; What goes above 63 or below 0 is taken off that color and given to the other two, so that the dot keeps
; its light; the result is halved to 0 to 31. An original bug: the signed compares go by the overflow of
; the sum before them, not by their own.
; WAITS: only as the routine that sends the tile does.
; Entry: the block's address, the address of its quarter of the tints, both in bank 0. Exit: X as the
; sending routine leaves it.
    %title_at($E09E3D, $E09E3D)
TitleBlockColor:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$000B
    tcd
    tcs
    sep #$20
    stx.b fp+6
    sty.b fp+8
    ldy.w #$0100
    lda.b fp+8
    clc
    adc.b #$70
    sta.b fp+8
    lda.b #$04
    sta.b fp+1
.L1:
    lda.b #$02
    sta.b fp+2
.L2:
    lda.b #$04
    sta.b fp+3
.L3:
    lda.b #$02
    sta.b fp+4
.L4:
    rep #$20
    lda.w title_block_last_light,x
    dex
    dex
    lsr a
    lsr a
    sep #$20
    sta.b fp+10
    stz.b fp+11
    lda.b #$03
    sta.b fp+5
    dec.b fp+8
    dey
.L5:
    dec.b fp+8
    lda.b (fp+8)
    clc
    adc.b fp+10
    dey
    sta.b (fp+6),y
    bit.b #$80
    beq .L8
    cmp.b fp+11
    bmi .L6
    bvc .L8
    bra .L7
.L6:
    bvs .L8
.L7:
    sta.b fp+11
.L8:
    cmp.b #$3F
    beq .L13
    bmi .L9
    bvs .L13
    bra .L10
.L9:
    bvc .L13
.L10:
    cmp.b fp+11
    beq .L13
    bmi .L11
    bvs .L13
    bra .L12
.L11:
    bvc .L13
.L12:
    sta.b fp+11
.L13:
    dec.b fp+5
    bne .L5
    iny
    iny
    iny
    lda.b #$03
    sta.b fp+5
    lda.b fp+11
    beq .L30
    cmp.b #$3F
    bmi .L14
    bvs .L23
    bra .L15
.L14:
    bvc .L23
.L15:
    sec
    sbc.b #$3F
    sta.b fp+11
.L16:
    dey
    lda.b (fp+6),y
    cmp.b #$3F
    beq .L19
    bmi .L17
    bvs .L19
    bra .L18
.L17:
    bvc .L19
.L18:
    sec
    sbc.b fp+11
    bra .L22
.L19:
    clc
    adc.b fp+11
    cmp.b #$3F
    beq .L22
    bmi .L20
    bvs .L22
    bra .L21
.L20:
    bvc .L22
.L21:
    lda.b #$3F
.L22:
    lsr a
    sta.b (fp+6),y
    dec.b fp+5
    bne .L16
    bra .L31
.L23:
    dey
    lda.b (fp+6),y
    cmp.b #$00
    bmi .L24
    bvc .L26
    bra .L25
.L24:
    bvs .L26
.L25:
    sec
    sbc.b fp+11
    bra .L29
.L26:
    clc
    adc.b fp+11
    cmp.b #$00
    bmi .L27
    bvc .L29
    bra .L28
.L27:
    bvs .L29
.L28:
    lda.b #$00
.L29:
    lsr a
    sta.b (fp+6),y
    dec.b fp+5
    bne .L23
    bra .L31
.L30:
    dey
    lda.b (fp+6),y
    lsr a
    sta.b (fp+6),y
    dec.b fp+5
    bne .L30
.L31:
    lda.b fp+8
    clc
    adc.b #$04
    sta.b fp+8
    dec.b fp+4
    beq .L32
    jmp.w .L4
.L32:
    sec
    sbc.b #$04
    sta.b fp+8
    dec.b fp+3
    beq .L33
    jmp.w .L3
.L33:
    clc
    adc.b #$10
    sta.b fp+8
    dec.b fp+2
    beq .L34
    jmp.w .L2
.L34:
    sec
    sbc.b #$20
    sta.b fp+8
    dec.b fp+1
    beq .L35
    jmp.w .L1
.L35:
    ldx.b fp+6
    jsr.w TitleTileMake
    rep #$20
    tsc
    clc
    adc.w #$000B
    tcs
    plp
    pld
    rts

; @routine E0:9F74 TitleSquareDraw
; WHAT IT DOES: Makes the four tiles of an unpacked square.
; HOW: The tints first, then the blocks of light in their order: top left, bottom left, bottom right, top
; right.
; WAITS: only as the routine that sends a tile does.
; Entry: nothing. Exit: X as the sending routine leaves it.
    %title_at($E09F74, $E09F74)
TitleSquareDraw:
    phd
    php
    rep #$30
    sep #$20
    jsr.w TitleSquareTints
    ldx.w #$1600
    ldy.w #$1C00
    jsr.w TitleBlockColor
    ldx.w #$1700
    ldy.w #$1C80
    jsr.w TitleBlockColor
    ldx.w #$1800
    ldy.w #$1C90
    jsr.w TitleBlockColor
    ldx.w #$1900
    ldy.w #$1C10
    jsr.w TitleBlockColor
    plp
    pld
    rts
