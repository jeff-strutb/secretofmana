; Loading what a flight shows: the ground, the creature, the colours and the horizon.

; @routine C1:F828 FlightLoadPictures
; WHAT IT DOES: Loads all pictures and colours of a flight.
; HOW: The ground, the creature or the heroes, the colours, the hovering thing, then the colours go to
; the screen and the horizon's layers are laid out.
; WAITS: no.
; Entry: the kind of flight in $8C and $E3. Exit: nothing.
    %at($C1F828, $C1F828)
FlightLoadPictures:
    jsr.w FlightLoadGround
    jsr.w FlightLoadFlyer
    jsr.w FlightLoadColours
    jsl low(FlightHoverLoad)
    jsr.w FlightSendAllColours
    jsr.w FlightLoadHorizon
    rtl

; @routine C1:F83C FlightLoadGround
; WHAT IT DOES: Loads the 256 tiles of the ground seen from the air.
; HOW: In ROM a dot has only its low four bits, two dots a byte, 32 bytes a tile from C6:0000 on. The high
; four are the same for a whole tile: the table at C6:7D80 has them, half a byte a tile, spread out to
; a byte each at $0600 first. The dots go into the high bytes of video memory from $0000 on. Then the
; moving pictures are kept.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F83C, $C1F83C)
FlightLoadGround:
    sep #$30
    ldx.b #$00
    txy
.L1:
    lda.l flight_tile_rows,x
    pha
    asl a
    asl a
    asl a
    asl a
    sta.w screen_palettes,y
    iny
    pla
    and.b #$F0
    sta.w screen_palettes,y
    inx
    iny
    bne .L1
    lda.w screen_palettes
    sta.b scratch_e
    lda.b #$00
    tay
    sta.b scratch_d
    sta.b scratch_a
    sta.b scratch_b
    sta.w VMADDL
    sta.w VMADDH
    lda.b #$C6
    sta.b scratch_c
    lda.b #$80
    sta.w VMAIN
    ldx.b #$20
.L2:
    lda.b [scratch_a],y
    pha
    and.b #$0F
    ora.b scratch_e
    sta.w VMDATAH
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    ora.b scratch_e
    sta.w VMDATAH
    dex
    bne .L3
    inc.b scratch_d
    ldx.b scratch_d
    lda.w screen_palettes,x
    sta.b scratch_e
    ldx.b #$20
.L3:
    iny
    bne .L2
    inc.b scratch_b
    lda.b scratch_b
    cmp.b #$20
    bcc .L2
    jmp.w FlightKeepGroundPictures

; @routine C1:F8A7 FlightLoadFlyer
; WHAT IT DOES: Loads the sprite tiles of the creature that carries the heroes, or of the heroes alone.
; HOW: The registers of the DMA channel come from a table at C1:F8DE: $1000 bytes from C6:3000. In the
; flight without the creature the heroes' own pictures are made instead.
; WAITS: no.
; Entry: the kind of flight in $8C and $E3. Exit: nothing.
    %at($C1F8A7, $C1F8A7)
FlightLoadFlyer:
    sep #$30
    lda.b #$03
    sta.w OBSEL
    lda.b second_x_tile_or_flight_show
    beq .L1
    lda.b flight_kind
    and.b #$0F
    bne .L1
    jmp.w FlightLoadHeroes
.L1:
    lda.b #$80
    sta.w VMAIN
    lda.b #$00
    sta.w VMADDL
    lda.b #$60
    sta.w VMADDH
    ldx.b #$00
.L2:
    lda.l mirror(flight_creature_dma,1),x
    sta.w DMAP7,x
    inx
    cpx.b #$07
    bcc .L2
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine C1:F8E5 FlightLoadColoursFar
; WHAT IT DOES: Door for other banks to the loading of a flight's colours.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F8E5, $C1F8E5)
FlightLoadColoursFar:
    jsr.w FlightLoadColours
    rtl

; @routine C1:F8E9 FlightLoadColours
; WHAT IT DOES: Loads the colours of a flight into work RAM.
; HOW: 15 rows of 15 colours from C6:7E00, or from C6:4840 when bit 6 of $E3 is set. A copy without red
; goes to $7E:DE00. Bit 0 of $F5 and the top two bits of $F4 are cleared. For the heroes alone their
; own colours follow.
; WAITS: no.
; Entry: the kind of flight in $8C and $E3. Exit: nothing.
    %at($C1F8E9, $C1F8E9)
FlightLoadColours:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$30
    lda.w #$000F
    sta.b scratch_a
    ldx.w #$7E00
    bit.b screen_effects
    bvc .L1
    ldx.w #$4840
.L1:
    ldy.w #$0002
    stz.w screen_palettes
    stz.w map_colours
.L2:
    lda.l flight_ground_tiles,x
    sta.w screen_palettes,y
    and.w #$FFE0
    sta.w map_colours,y
    iny
    iny
    dec.b scratch_a
    bne .L3
    iny
    iny
    lda.w #$000F
    sta.b scratch_a
.L3:
    inx
    inx
    cpy.w #$01E0
    bcc .L2
    sep #$20
    lda.b #$01
    trb.b frame_counter+1
    lda.b #$C0
    trb.b frame_counter
    plb
    lda.b second_x_tile_or_flight_show
    beq .L4
    lda.b flight_kind
    and.b #$0F
    bne .L4
    jsr.w FlightLoadHeroColours
.L4:
    rts

; @routine C1:F944 FlightSendAllColours
; WHAT IT DOES: Sends all 256 colours from work RAM to the screen.
; HOW: DMA of $200 bytes from $0600.
; WAITS: no; the screen must be off.
; Entry: nothing. Exit: nothing.
    %at($C1F944, $C1F944)
FlightSendAllColours:
    sep #$10
    rep #$20
    ldx.b #$00
    stx.w CGADD
    lda.w #$0600
    sta.w A1T7L
    lda.w #$2200
    sta.w DMAP7
    ldx.b #$00
    stx.w A1B7
    lda.w #$0200
    sta.w DAS7L
    ldx.b #$80
    stx.w MDMAEN
    rts

; @routine C1:F96A FlightLoadHorizon
; WHAT IT DOES: Empties the maps of the two horizon layers, gives their rows colours and loads their tiles.
; HOW: $1000 zeros go to $5000. Then the high bytes of six strips of the maps at $5800 and $5C00 are
; filled with one value each, by a list at C1:F9F2 of five bytes: value, place, count. $1000 bytes of
; tiles go from C6:2000 to $4000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F96A, $C1F96A)
FlightLoadHorizon:
    rep #$20
    sep #$10
    ldy.b #$80
    sty.w VMAIN
    ldy.b #$00
    sty.w A1B7
    lda.w #$0000
    sta.w A1T7L
    lda.w #$1809
    sta.w DMAP7
    stz.b scratch_a
    lda.w #$5000
    sta.w VMADDL
    lda.w #$1000
    sta.w DAS7L
    ldy.b #$80
    sty.w MDMAEN
    lda.w #$1908
    sta.w DMAP7
    ldx.b #$00
.L1:
    lda.l mirror(flight_horizon_strips,1),x
    sta.b scratch_a
    lda.l mirror(flight_horizon_strips+1,1),x
    sta.w VMADDL
    lda.l mirror(flight_horizon_strips+3,1),x
    sta.w DAS7L
    sty.w MDMAEN
    txa
    clc
    adc.w #$0005
    tax
    cpx.b #$1E
    bcc .L1
    sep #$20
    lda.b #$80
    sta.w VMAIN
    lda.b #$C6
    sta.w A1B7
    rep #$30
    lda.w #$4000
    sta.w VMADDL
    lda.w #$1801
    ldx.w #$2000
    ldy.w #$1000
    jsr.w FlightSendByDma
    rts

; @routine C1:F9E1 FlightSendByDma
; WHAT IT DOES: Sends bytes by DMA channel 7.
; HOW: Sets the way, the address and the count, and starts the channel.
; WAITS: no.
; Entry: a the way and the register, x the address, y the count; the bank is set already. Exit: nothing.
    %at($C1F9E1, $C1F9E1)
FlightSendByDma:
    sta.w DMAP7
    stx.w A1T7L
    sty.w DAS7L
    sep #$20
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine C1:FA10 FlightKeepGroundPictures
; WHAT IT DOES: Takes the tiles of the ground that change during a flight back from video memory.
; HOW: 64 tiles from $2C00, the moving pictures, go to $7E:F000. Two groups of 16 tiles, $3C00 and $2800,
; the sunken land and what lies over it, go to $7E:E800 and $7E:EC00; with bit 7 of $E3 set the other
; way round. Their last tiles are put right, and the group at $7E:EC00 is sent to $2800.
; WAITS: no.
; Entry: the kind of flight in $E3. Exit: nothing.
    %at($C1FA10, $C1FA10)
FlightKeepGroundPictures:
    sep #$30
    lda.b #$80
    sta.w VMAIN
    lda.b #$7E
    sta.w A1B7
    rep #$20
    lda.w #$3A80
    sta.w DMAP7
    lda.w #$1000
    sta.w DAS7L
    lda.w #$F000
    sta.w A1T7L
    lda.w #$2C00
    sta.w VMADDL
    sep #$20
    lda.w RDVRAMH
    lda.b #$80
    sta.w MDMAEN
    rep #$20
    lda.w #$0400
    sta.w DAS7L
    lda.w #$E800
    sta.w A1T7L
    lda.w #$3C00
    bit.b screen_effects
    bpl .L1
    lda.w #$2800
.L1:
    sta.w VMADDL
    sep #$20
    lda.w RDVRAMH
    lda.b #$80
    sta.w MDMAEN
    rep #$20
    lda.w #$0400
    sta.w DAS7L
    lda.w #$EC00
    sta.w A1T7L
    lda.w #$2800
    bit.b screen_effects
    bpl .L2
    lda.w #$3C00
.L2:
    sta.w VMADDL
    sep #$20
    lda.w RDVRAMH
    lda.b #$80
    sta.w MDMAEN
    jsr.w FlightSettleLastTile
    rep #$20
    lda.w #$1900
    sta.w DMAP7
    lda.w #$0400
    sta.w DAS7L
    lda.w #$EC00
    sta.w A1T7L
    lda.w #$2800
    sta.w VMADDL
    sep #$20
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine C1:FAAF FlightSettleLastTile
; WHAT IT DOES: Puts the last tile of the two kept groups of ground right for the kind of flight.
; HOW: By the whole of $E3: for $80 and $40 the second group gets the first one's tile, for $02 the first
; gets the second one's, for $84 they change places. Else nothing. 64 bytes, from the end down.
; WAITS: no.
; Entry: the kind of flight in $E3. Exit: nothing.
    %at($C1FAAF, $C1FAAF)
FlightSettleLastTile:
    lda.b flight_kind
    cmp.b #$80
    beq .L1
    cmp.b #$84
    beq .L6
    cmp.b #$02
    beq .L4
    cmp.b #$40
    bne .L3
.L1:
    rep #$30
    ldx.w #$003E
.L2:
    lda.l object_count_or_ground+960,x
    sta.l band_window_edges+64,x
    dex
    dex
    bpl .L2
.L3:
    rts
.L4:
    rep #$30
    ldx.w #$003E
.L5:
    lda.l band_window_edges+64,x
    sta.l object_count_or_ground+960,x
    dex
    dex
    bpl .L5
    rts
.L6:
    rep #$30
    ldx.w #$003E
.L7:
    lda.l band_window_edges+64,x
    pha
    lda.l object_count_or_ground+960,x
    sta.l band_window_edges+64,x
    pla
    sta.l object_count_or_ground+960,x
    dex
    dex
    bpl .L7
    rts
