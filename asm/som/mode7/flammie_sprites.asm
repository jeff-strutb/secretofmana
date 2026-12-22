; The sprites in the show of Flammie's coming: a list of five bytes each, and the form the hardware wants.

; @routine C6:4604 FlightFlammieAddSprite
; WHAT IT DOES: Puts one sprite at the end of the list.
; HOW: The list is at $1100, $4E counts what is in it. An entry has the two upper bits (size, ninth bit of
; the column), the column, the line, the tile and the attributes, taken from $21, $20, $22, $24, $25.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C64604, $C64604)
FlightFlammieAddSprite:
    rep #$20
    lda.b flammie_sprite_count
    asl a
    asl a
    clc
    adc.b flammie_sprite_count
    clc
    adc.w #$1100
    tax
    inc.b flammie_sprite_count
    sep #$20
    lda.b flammie_sprite_size
    sta.b flammie_pointed_bytes,x
    lda.b flammie_sprite_column
    sta.b flammie_pointed_bytes+1,x
    lda.b flammie_sprite_line
    sta.b flammie_pointed_bytes+2,x
    lda.b flammie_sprite_tile
    sta.b flammie_pointed_bytes+3,x
    lda.b flammie_sprite_attributes
    sta.b flammie_pointed_bytes+4,x
    rtl

; @routine C6:462B FlightFlammieBuildSprites
; WHAT IT DOES: Turns the list of sprites into the table that is sent to the hardware.
; HOW: Puts all 128 sprites of the table at $15E0 below the screen and clears the 32 bytes of upper bits
; at $17E0. Then copies each entry's four bytes and packs its two upper bits, four sprites a
; byte from the lowest bits up. $30 counts the entries, $32 is the byte of upper bits, $34 the place in it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C6462B, $C6462B)
FlightFlammieBuildSprites:
    rep #$20
    ldx.w #$15E0
    ldy.w #$0080
    lda.w #$E000
.L1:
    sta.w flammie_pointed_bytes,x
    stz.w flammie_pointed_bytes+2,x
    inx
    inx
    inx
    inx
    dey
    bne .L1
    ldy.w #$0008
.L2:
    stz.w flammie_pointed_bytes,x
    stz.w flammie_pointed_bytes+2,x
    inx
    inx
    inx
    inx
    dey
    bne .L2
    lda.b flammie_sprite_count
    beq .L9
    sta.b flammie_scratch_number
    ldy.w #$1100
    ldx.w #$15E0
    lda.w #$17E0
    sta.b flammie_scratch_factor
    stz.b flammie_scratch_quotient
.L3:
    lda.w flammie_pointed_bytes+1,y
    sta.b flammie_pointed_bytes,x
    lda.w flammie_pointed_bytes+3,y
    sta.b flammie_pointed_bytes+2,x
    sep #$20
    phx
    ldx.b flammie_scratch_factor
    lda.b flammie_scratch_quotient
    beq .L6
    cmp.b #$01
    beq .L5
    cmp.b #$02
    beq .L4
    lda.w flammie_pointed_bytes,y
    ror a
    ror a
    ror a
    and.b #$C0
    ora.b flammie_pointed_bytes,x
    sta.b flammie_pointed_bytes,x
    inx
    stx.b flammie_scratch_factor
    stz.b flammie_scratch_quotient
    bra .L8
.L4:
    lda.w flammie_pointed_bytes,y
    asl a
    asl a
    asl a
    asl a
    ora.b flammie_pointed_bytes,x
    bra .L7
.L5:
    lda.w flammie_pointed_bytes,y
    asl a
    asl a
    ora.b flammie_pointed_bytes,x
    bra .L7
.L6:
    lda.w flammie_pointed_bytes,y
.L7:
    sta.b flammie_pointed_bytes,x
    inc.b flammie_scratch_quotient
.L8:
    plx
    rep #$20
    txa
    clc
    adc.w #$0004
    tax
    tya
    clc
    adc.w #$0005
    tay
    dec.b flammie_scratch_number
    bne .L3
.L9:
    sep #$20
    rtl

; @routine C6:46C5 FlightFlammieSendSprites
; WHAT IT DOES: Sends the sprite table to the hardware.
; HOW: One transfer of $220 bytes from $15E0 on channel 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C646C5, $C646C5)
FlightFlammieSendSprites:
    stz.w OAMADDL
    stz.w OAMADDH
    lda.b #$00
    sta.w DMAP0
    lda.b #$04
    sta.w BBAD0
    ldx.w #$15E0
    stx.w A1T0L
    stz.w A1B0
    ldx.w #$0220
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rtl
