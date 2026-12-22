; The title program's tiles in video memory: eight groups, one for each use, and who holds each tile.

; @routine E0:8000 TitleTilesInit
; WHAT IT DOES: Makes the table of the tile groups, all empty.
; HOW: Takes 64 bytes filled with 0 and keeps their address.
; WAITS: no.
; Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
    %title_at($E08000, $E08000)
TitleTilesInit:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$00
    ldx.w #$0040
    jsr.w TitleMemoryTakeFilled
    stx.w title_tile_groups
    plb
    plp
    pld
    rts

; @routine E0:801A TitleTilesFreeAll
; WHAT IT DOES: Gives back all tile groups and the table itself.
; HOW: For each group its list of owners goes back if there is one, and the video memory if its block is not
; 0. The table's address is left as it was. Nothing in the program calls it.
; WAITS: no.
; Entry: X, which is not used. Exit: nothing.
    %title_at($E0801A, $E0801A)
TitleTilesFreeAll:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldy.w title_tile_groups
    beq .L4
    lda.b #$08
    sta.b fp+1
.L1:
    ldx.w title_record_head+6,y
    beq .L2
    phy
    jsr.w TitleMemoryGive
    ply
.L2:
    lda.w title_record_head,y
    beq .L3
    phy
    jsr.w TitleVramGive
    ply
.L3:
    clc
    rep #$20
    tya
    adc.w #$0008
    tay
    sep #$20
    dec.b fp+1
    bne .L1
    ldx.w title_tile_groups
    jsr.w TitleMemoryGive
.L4:
    plb
    pla
    pla
    plp
    pld
    rts

; @routine E0:805F TitleTilesOfGroup
; WHAT IT DOES: Finds a tile group's record.
; HOW: Bits 2 to 4 and bits 4 to 6 of the number laid over each other are the record's number; the
; multiplier makes it times 8, with interrupts off.
; WAITS: no.
; Entry: the group's number in the low byte. Exit: the record's address in bank 7F.
    %title_at($E0805F, $E0805F)
TitleTilesOfGroup:
    phd
    php
    rep #$30
    pha
    tsc
    inc a
    tcd
    pla
    phb
    sep #$20
    lsr a
    lsr a
    sta.b fp+1
    lsr a
    lsr a
    ora.b fp+1
    and.b #$07
    php
    sei
    xba
    lda.b #$08
    xba
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    sep #$20
    plp
    rep #$20
    and.w #$00FF
    clc
    adc.w title_tile_groups
    sep #$20
    sta.b 1,s
    pla
    plp
    pld
    rts

; @routine E0:809B TitleTilesOpen
; WHAT IT DOES: Makes a tile group: room in video memory for a number of tiles, a list of who holds them, and
; the screen register that tells the layer or the sprites where their tiles are.
; HOW: The list has a byte for each tile. The tiles are counted in units of 4 colors, 128 to a block of 2 KB,
; and rounded up. The number without its low two bits is the owner's mark in the map of video memory. The
; registers want the place in steps of 8 KB for a layer and 16 KB for the sprites. If no video memory is
; free, the $FF that says so is stored as the block all the same.
; WAITS: no.
; Entry: the group's number in the low byte, how many tiles. Exit: the group's word address in video memory,
; in both.
    %title_at($E0809B, $E0809B)
TitleTilesOpen:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    lda.b 5,s
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    rep #$20
    sta.b fp+1
    stx.b fp+2
    jsr.w TitleTilesOfGroup
    rep #$20
    sta.b fp+4
    ldx.b fp+2
    lda.w #$0000
    jsr.w TitleMemoryTakeFilled
    txa
    ldx.b fp+4
    sta.w title_record_head+6,x
    sta.w title_record_head+4,x
    sep #$20
    lda.b fp+1
    and.b #$03
    sta.w title_record_head+2,x
    dec a
    jsr.w TitleBitOfNumber
    rep #$20
    txa
.L1:
    lsr a
    bcs .L2
    asl.b fp+2
    bra .L1
.L2:
    lda.b fp+2
    clc
    adc.w #$007F
    and.w #$FF80
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    ldx.b fp+4
    sta.w title_record_head+1,x
    xba
    lda.b fp+1
    and.b #$FC
    xba
    jsr.w TitleVramTake
    ldx.b fp+4
    sta.w title_record_head,x
    lsr a
    lsr a
    sta.b fp+6
    lda.b fp+1
    and.b #$FC
    cmp.b #$80
    beq .L6
    cmp.b #$40
    beq .L5
    cmp.b #$44
    beq .L4
    cmp.b #$48
    beq .L3
    lda.b fp+6
    asl a
    asl a
    asl a
    asl a
    sta.b fp+6
    lda.b #$0C
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    and.b #$0F
    ora.b fp+6
    sta.w title_record_head+2,x
    bra .L7
.L3:
    lda.b #$0C
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    and.b #$F0
    ora.b fp+6
    sta.w title_record_head+2,x
    bra .L7
.L4:
    lda.b fp+6
    asl a
    asl a
    asl a
    asl a
    sta.b fp+6
    lda.b #$0B
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    and.b #$0F
    ora.b fp+6
    sta.w title_record_head+2,x
    bra .L7
.L5:
    lda.b #$0B
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    and.b #$F0
    ora.b fp+6
    sta.w title_record_head+2,x
    bra .L7
.L6:
    lda.b fp+6
    lsr a
    sta.b fp+6
    lda.b #$01
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    and.b #$F8
    ora.b fp+6
    sta.w title_record_head+2,x
.L7:
    jsr.w TitleRegisterQueue
    ldx.b fp+4
    lda.w title_record_head,x
    asl a
    asl a
    xba
    rep #$20
    and.w #$FF00
    tax
    plb
    sta.b 5,s
    tsc
    clc
    adc.w #$0004
    tcs
    pla
    plp
    pld
    rts

; @routine E0:81AA TitleTilesClose
; WHAT IT DOES: Gives back a tile group's video memory and its list of owners.
; HOW: List, block and number of blocks become 0 in the record first.
; WAITS: no.
; Entry: the group's number in the low byte. Exit: nothing.
    %title_at($E081AA, $E081AA)
TitleTilesClose:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    rep #$20
    jsr.w TitleTilesOfGroup
    tax
    ldy.w title_record_head+6,x
    stz.w title_record_head+6,x
    lda.w title_record_head,x
    stz.w title_record_head,x
    tyx
    pha
    jsr.w TitleMemoryGive
    pla
    jsr.w TitleVramGive
    plb
    plp
    pld
    rts

; @routine E0:81D6 TitleTileTake
; WHAT IT DOES: Takes a free tile of a group for the running thread.
; HOW: Looks through the list of owners from the tile that was taken last, around its end, until it is back
; there. The list's end is worked out from the group's blocks and its depth. The thread's number goes into
; the list.
; WAITS: no.
; Entry: the group's number in the low byte. Exit: the tile's word address in video memory, or $FFFF if all
; are taken.
    %title_at($E081D6, $E081D6)
TitleTileTake:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0007
    tcd
    tcs
    lda.b 8,s
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    rep #$20
    jsr.w TitleTilesOfGroup
    sta.b fp+8
    tax
    lda.w title_record_head+4,x
    sta.b fp+4
    lda.w title_record_head+6,x
    sta.b fp+2
    lda.w title_record_head+2,x
    and.w #$00FF
    tay
    lda.w title_record_head+1,x
    and.w #$00FF
    xba
.L1:
    lsr a
    dey
    bne .L1
    clc
    adc.b fp+2
    sta.b fp+6
    ldx.b fp+4
    sep #$20
.L2:
    lda.w title_record_head,x
    beq .L4
    inx
    cpx.b fp+6
    bcc .L3
    ldx.b fp+2
.L3:
    cpx.b fp+4
    bne .L2
    ldx.w #$FFFF
    bra .L6
.L4:
    stx.b fp+4
    jsr.w TitleThreadSelf
    ldy.b fp+4
    sta.w title_record_head,y
    rep #$20
    tya
    ldx.b fp+8
    sta.w title_record_head+4,x
    sec
    sbc.b fp+2
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b fp+4
    lda.w title_record_head+2,x
    cmp.w #$0003
    beq .L5
    lsr.b fp+4
    cmp.w #$0002
    beq .L5
    lsr.b fp+4
.L5:
    lda.w title_record_head,x
    and.w #$00FF
    asl a
    asl a
    xba
    clc
    adc.b fp+4
    tax
    sep #$20
.L6:
    plb
    rep #$20
    tsc
    clc
    adc.w #$0009
    tcs
    plp
    pld
    rts

; @routine E0:8277 TitleTileGive
; WHAT IT DOES: Gives one tile back.
; HOW: The map of video memory tells whose block it lies in, and that mark which group. From the way to the
; group's start and the depth comes the tile's number; its owner becomes 0, and the next search starts there.
; Nothing in the program calls it.
; WAITS: no.
; Entry: the tile's word address in video memory. Exit: nothing.
    %title_at($E08277, $E08277)
TitleTileGive:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    stx.b fp+3
    jsr.w TitleVramOwner
    jsr.w TitleTilesOfGroup
    sta.b fp+1
    tax
    lda.w title_record_head+2,x
    and.w #$0003
    sta.b fp+5
    lda.w title_record_head,x
    and.w #$00FF
    xba
    asl a
    asl a
    sec
    sbc.b fp+3
    eor.w #$FFFF
    inc a
    lsr a
    lsr a
    lsr a
    dec.b fp+5
    beq .L1
    lsr a
    dec.b fp+5
    beq .L1
    lsr a
.L1:
    clc
    adc.w title_record_head+6,x
    sta.w title_record_head+4,x
    tax
    sep #$20
    stz.w title_record_head,x
    plb
    rep #$20
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine E0:82D4 TitleTileSend
; WHAT IT DOES: Has one tile copied to video memory in the next vertical blank.
; HOW: The map of video memory and the group's depth tell how many bytes the tile has: 16, 32 or 64. If asked
; for, the memory the tile comes from is given back once it is sent.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: the tile's bank in the low byte, anything but 0 in the high byte to have its memory given back; the
; word address in video memory; the tile's address. Exit: X as the asking for the transfer leaves it.
    %title_at($E082D4, $E082D4)
TitleTileSend:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0005
    tcd
    tcs
    lda.b 6,s
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    stx.b fp+2
    sty.b fp+4
    sta.b fp+1
    xba
    rep #$20
    bit.w #$00FF
    bne .L1
    lda.w #$0001
    bra .L2
.L1:
    lda.w #$0009
.L2:
    jsr.w TitleTransferTake
    stx.b fp+6
    ldx.b fp+2
    jsr.w TitleVramOwner
    jsr.w TitleTilesOfGroup
    tax
    lda.w title_record_head+2,x
    jsr.w TitleBitOfNumber
    txa
    asl a
    asl a
    asl a
    ldx.b fp+6
    sta.w title_record_head+5,x
    lda.b fp+2
    sta.w title_record_head+10,x
    lda.b fp+4
    sta.w title_record_head+2,x
    sep #$20
    lda.b fp+1
    sta.w title_record_head+4,x
    jsr.w TitleTransferAsk
    plb
    rep #$20
    tsc
    clc
    adc.w #$0007
    tcs
    plp
    pld
    rts
