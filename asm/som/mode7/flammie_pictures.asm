; The pictures and colors of the show of Flammie's coming.

; @routine C6:438F FlightFlammieLoadPictures
; WHAT IT DOES: Fills video memory and the palette: Flammie for the Mode 7 layer, the sun and the clouds
; for the sprites.
; HOW: The Mode 7 map gets tiles 1 to 16 as a square of four by four in its upper left corner, all else
; tile 0, with $20 as the tile number and the zero at $21 as the source of the filling. Tile 0 is left
; empty; the others are packed at C6:6A00, two dots a byte, the low half first. The colors go out after the
; start of a vertical blank; the first of them, the sky, is kept at $48. The sprite tiles from C6:6700 go to
; the places in rows of sixteen where 16 by 16 sprites find them: the sun left, the clouds right of it.
; WAITS: for the vertical blank, once.
; Entry: nothing. Exit: nothing.
    %at($C6438F, $C6438F)
FlightFlammieLoadPictures:
    stz.w VMAIN
    stz.w VMADDL
    stz.w VMADDH
    lda.b #$01
    sta.b flammie_sprite_column
    stz.b flammie_sprite_size
    lda.b #$08
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$0021
    stx.w A1T0L
    stz.w A1B0
    ldy.w #$0004
.L1:
    ldx.w #$0004
.L2:
    lda.b flammie_sprite_column
    sta.w VMDATAL
    inc.b flammie_sprite_column
    dex
    bne .L2
    ldx.w #$007C
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    dey
    bne .L1
    ldx.w #$3E00
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    stz.w VMADDL
    stz.w VMADDH
    ldx.w #$0020
.L3:
    stz.w VMDATAH
    stz.w VMDATAH
    dex
    bne .L3
    phb
    lda.b #$C6
    pha
    plb
    ldx.w #$6A00
    ldy.w #$0200
.L4:
    lda.w flight_ground_tiles,x
    pha
    and.b #$0F
    sta.l VMDATAH
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    sta.l VMDATAH
    inx
    dey
    bne .L4
    jsr.w FlightFlammieWaitColors
    ldx.w #$75D0
    lda.b #$00
    sta.l CGADD
    lda.w flight_ground_tiles,x
    sta.b flammie_sky_color
    lda.w flight_ground_tiles+1,x
    sta.b flammie_sky_color+1
    ldy.w #$0010
.L5:
    lda.w flight_ground_tiles,x
    sta.l CGDATA
    lda.w flight_ground_tiles+1,x
    sta.l CGDATA
    inx
    inx
    dey
    bne .L5
    lda.b #$80
    sta.l CGADD
    ldx.w #$75F0
    ldy.w #$0008
.L6:
    lda.w flight_ground_tiles,x
    sta.l CGDATA
    lda.w flight_ground_tiles+1,x
    sta.l CGDATA
    inx
    inx
    dey
    bne .L6
    plb
    ldx.w #$4000
    stx.w VMADDL
    lda.b #$01
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$6700
    stx.w A1T0L
    lda.b #$C6
    sta.w A1B0
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    ldx.w #$4100
    stx.w VMADDL
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    ldx.w #$4200
    stx.w VMADDL
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    ldx.w #$4300
    stx.w VMADDL
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    ldx.w #$4040
    stx.w VMADDL
    ldx.w #$00C0
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    ldx.w #$4180
    stx.w VMADDL
    ldx.w #$0040
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts
