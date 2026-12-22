; The pictures and colours of the three heroes for the flight without the creature.

; @routine C1:FB01 FlightLoadHeroes
; WHAT IT DOES: Makes the pictures of the heroes who tumble through the air.
; HOW: Sets the data bank to work RAM round the routine that does it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1FB01, $C1FB01)
FlightLoadHeroes:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    jsr.w FlightMakeHeroFrames
    plb
    rts

; @routine C1:FB0D FlightMakeHeroFrames
; WHAT IT DOES: Makes four frames for each of the three heroes.
; HOW: The frame counter decides which hero begins with which four frames; the three always differ. Each
; hero gets a first tile and a row of colours. Then in four rounds each hero's next frame is made.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1FB0D, $C1FB0D)
FlightMakeHeroFrames:
    rep #$10
    lda.b frame_counter
    and.b #$0F
.L1:
    cmp.b #$03
    bcc .L2
    sbc.b #$03
    bra .L1
.L2:
    asl a
    asl a
    pha
    clc
    adc.b #$86
    sta.w object_forced_frame
    pla
    clc
    adc.b #$04
    cmp.b #$0C
    bcc .L3
    sbc.b #$0C
.L3:
    pha
    clc
    adc.b #$86
    sta.w girl_forced_frame
    pla
    clc
    adc.b #$04
    cmp.b #$0C
    bcc .L4
    sbc.b #$0C
.L4:
    clc
    adc.b #$86
    sta.w sprite_child_forced_frame
    rep #$20
    lda.w #$3A00
    sta.w object_body_tile
    lda.w #$3C08
    sta.w girl_body_tile
    lda.w #$3E20
    sta.w sprite_child_body_tile
    lda.w #$0004
    sta.b work_o
    stz.b work_m
.L5:
    ldx.w #$0000
    jsr.w FlightMakeHeroFrame
    ldx.w #$0200
    jsr.w FlightMakeHeroFrame
    ldx.w #$0400
    jsr.w FlightMakeHeroFrame
    sep #$20
    dec.b work_o
    bne .L5
    rts

; @routine C1:FB79 FlightMakeHeroFrame
; WHAT IT DOES: Makes the next frame of one hero, loads its tiles and notes its pieces.
; HOW: The frame's entry in bank D1 gives how the picture is turned over and its number in the hero's own
; list of pictures. The object routines make the pieces and the list of tiles, at $0E00 and up. After that
; the first tile moves on by $28, and by $10 more if that would lie in the second of two rows (the
; carry of the first sum goes into the second, which only counts past the end of the 256 tiles).
; WAITS: no.
; Entry: x the hero's record. Exit: nothing.
    %at($C1FB79, $C1FB79)
FlightMakeHeroFrame:
    sep #$20
    lda.b #$0E
    sta.w object_body_tiles+1,x
    stz.w object_priority,x
    lda.b #$D1
    sta.b scratch_c
    lda.w object_forced_frame,x
    rep #$20
    and.w #$00FF
    asl a
    adc.w object_frame_list,x
    sta.b scratch_a
    lda.b [scratch_a]
    pha
    xba
    and.w #$00FF
    asl a
    sta.b scratch_a
    pla
    sep #$20
    and.b #$C0
    sta.w object_flips,x
    lda.w object_body_bank,x
    sta.b scratch_c
    sta.b work_c
    rep #$20
    lda.w object_body_list,x
    clc
    adc.b scratch_a
    sta.b scratch_a
    lda.b [scratch_a]
    stx.b object_now
    jsl low(ObjectMakeFrameFar)
    jsr.w FlightSendHeroTiles
    sep #$20
    rep #$10
    ldx.b object_now
    inc.w object_forced_frame,x
    lda.w object_body_tile,x
    clc
    adc.b #$28
    bit.b #$10
    beq .L1
    adc.b #$10
.L1:
    sta.w object_body_tile,x
    rts

; @routine C1:FBDC FlightSendHeroTiles
; WHAT IT DOES: Sends the tiles of the frame just made to video memory and keeps its pieces.
; HOW: All eight DMA channels are set up, one a tile. The first run sends the upper tiles of the four
; pieces of 16 by 16 dots, the second the lower ones, a row of tiles further down.
; WAITS: no; the screen must be off.
; Entry: the hero's record in $14. Exit: nothing.
    %at($C1FBDC, $C1FBDC)
FlightSendHeroTiles:
    rep #$30
    ldx.b object_now
    ldy.w object_body_tiles,x
    lda.w object_body_tile,x
    and.w #$01FF
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$6000
    sta.b scratch_a
    lda.w object_body_tile_bank,x
    sep #$20
    xba
    lda.b #$00
    phb
    pha
    plb
    xba
    sta.w A1B0
    sta.w A1B1
    sta.w A1B2
    sta.w A1B3
    sta.w A1B4
    sta.w A1B5
    sta.w A1B6
    sta.w A1B7
    lda.b #$80
    sta.w VMAIN
    rep #$20
    lda.w #$1801
    sta.w DMAP0
    sta.w DMAP1
    sta.w DMAP2
    sta.w DMAP3
    sta.w DMAP4
    sta.w DMAP5
    sta.w DMAP6
    sta.w DMAP7
    jsr.w FlightSendEightTiles
    inc.b scratch_b
    iny
    iny
    iny
    iny
    jsr.w FlightSendEightTiles
    plb
    jmp.w FlightKeepHeroPieces

; @routine C1:FC49 FlightSendEightTiles
; WHAT IT DOES: Sends eight tiles to a place in video memory, one with each DMA channel.
; HOW: The list has eight bytes for each piece of 16 by 16 dots, the addresses of its four tiles; two of
; each of four pieces are taken here.
; WAITS: no.
; Entry: y the list in bank 0, the place in video memory in $00. Exit: nothing.
    %at($C1FC49, $C1FC49)
FlightSendEightTiles:
    rep #$30
    lda.b scratch_a
    sta.w VMADDL
    lda.w scratch_a,y
    sta.w A1T0L
    lda.w scratch_c,y
    sta.w A1T1L
    lda.w scratch_i,y
    sta.w A1T2L
    lda.w scratch_k,y
    sta.w A1T3L
    lda.w work_a,y
    sta.w A1T4L
    lda.w work_c,y
    sta.w A1T5L
    lda.w work_i,y
    sta.w A1T6L
    lda.w work_k,y
    sta.w A1T7L
    lda.w #$0020
    sta.w DAS0L
    sta.w DAS1L
    sta.w DAS2L
    sta.w DAS3L
    sta.w DAS4L
    sta.w DAS5L
    sta.w DAS6L
    sta.w DAS7L
    sep #$20
    lda.b #$FF
    sta.w MDMAEN
    rts

; @routine C1:FCA3 FlightKeepHeroPieces
; WHAT IT DOES: Keeps the pieces of the frame just made for the time of the flight.
; HOW: Room for four pieces, four bytes each, is copied to $7E:E700 and up, one frame behind the other. The
; ones the frame does not have get a place far outside; a frame of none counts as one piece.
; WAITS: no.
; Entry: x the hero's record, $1C where the next frame goes. Exit: nothing.
    %at($C1FCA3, $C1FCA3)
FlightKeepHeroPieces:
    rep #$20
    lda.w #$0008
    sta.b scratch_a
    ldy.b work_m
    lda.w object_body_pieces,x
    and.w #$000F
    cmp.w #$0004
    bcs .L3
    cmp.w #$0003
    beq .L2
    cmp.w #$0002
    beq .L1
    lda.w #$7F7F
    sta.w object_body_list_made+4,x
    sta.w object_body_list_made+8,x
    sta.w object_body_list_made+12,x
    bra .L3
.L1:
    lda.w #$7F7F
    sta.w object_body_list_made+8,x
    sta.w object_body_list_made+12,x
    bra .L3
.L2:
    lda.w #$7F7F
    sta.w object_body_list_made+12,x
.L3:
    lda.w object_body_list_made,x
    sta.w flight_hero_pieces,y
    inx
    inx
    iny
    iny
    dec.b scratch_a
    bne .L3
    lda.b work_m
    clc
    adc.w #$0010
    sta.b work_m
    rts

; @routine C1:FCF7 FlightLoadHeroColours
; WHAT IT DOES: Loads the colours of the three heroes for the flight without the creature.
; HOW: Sets $80, $81 and $82 of the objects' colours go into the sprite rows 5, 6 and 7.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1FCF7, $C1FCF7)
FlightLoadHeroColours:
    sep #$20
    rep #$10
    lda.b #$80
    ldy.w #$00A2
    jsr.w FlightLoadObjectColours
    lda.b #$81
    ldy.w #$00C2
    jsr.w FlightLoadObjectColours
    lda.b #$82
    ldy.w #$00E2

; @routine C1:FD10 FlightLoadObjectColours
; WHAT IT DOES: Copies one set of 15 colours into the sprite palettes in work RAM.
; HOW: A set is 30 bytes from C8:1000 on; the multiplier finds it.
; WAITS: no.
; Entry: a the set, y the place in the palettes. Exit: nothing.
    %at($C1FD10, $C1FD10)
FlightLoadObjectColours:
    sep #$20
    sta.w WRMPYA
    lda.b #$1E
    sta.w WRMPYB
    lda.b #$0F
    sta.b scratch_a
    stz.b scratch_b
    rep #$20
    ldx.w RDMPYL
.L1:
    lda.l object_colour_sets,x
    sta.w sprite_palettes,y
    iny
    iny
    inx
    inx
    dec.b scratch_a
    bne .L1
    sep #$20
    rts
