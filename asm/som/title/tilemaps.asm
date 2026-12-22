; The title program's tilemaps: one record for each background layer, its buffer and its video memory.

; @routine E0:C6B1 TitleTilemapInit
; WHAT IT DOES: Makes the table of the four layers' tilemaps, empty.
; HOW: Takes 32 bytes filled with 0 from the program's memory and keeps their address.
; WAITS: no.
; Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
    %title_at($E0C6B1, $E0C6B1)
TitleTilemapInit:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$00
    ldx.w #$0020
    jsr.w TitleMemoryTakeFilled
    stx.w title_tilemaps
    plb
    plp
    pld
    rts

; @routine E0:C6CB TitleTilemapFreeAll
; WHAT IT DOES: Gives back all tilemaps and the table itself.
; HOW: For each of the four layers the buffer goes back if there is one, and the video memory if its block
; is not 0. The table's address is left as it was. Nothing in the program calls it.
; WAITS: no.
; Entry: X, which is not used. Exit: nothing.
    %title_at($E0C6CB, $E0C6CB)
TitleTilemapFreeAll:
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
    ldy.w title_tilemaps
    beq .L4
    lda.b #$04
    sta.b fp+1
.L1:
    ldx.w title_record_head+2,y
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
    ldx.w title_tilemaps
    jsr.w TitleMemoryGive
.L4:
    plb
    pla
    pla
    plp
    pld
    rts

; @routine E0:C710 TitleTilemapOfLayer
; WHAT IT DOES: Finds a layer's tilemap record.
; HOW: The layer is in bits 2 and 3 of the number; the multiplier makes it times 8, with interrupts off.
; WAITS: no.
; Entry: the tilemap's number. Exit: the record's address in bank 7F.
    %title_at($E0C710, $E0C710)
TitleTilemapOfLayer:
    phd
    php
    rep #$30
    sep #$20
    lsr a
    lsr a
    and.b #$03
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
    adc.w title_tilemaps
    plp
    pld
    rts

; @routine E0:C73B TitleTilemapOfBuffer
; WHAT IT DOES: Finds the tilemap record that a buffer belongs to.
; HOW: Compares the four records' buffers with it.
; WAITS: no.
; Entry: the buffer's address in bank 7F. Exit: the record's address, or 0 if there is none.
    %title_at($E0C73B, $E0C73B)
TitleTilemapOfBuffer:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    lda.w #$0004
    sta.b fp+1
    stx.b fp+3
    ldx.w title_tilemaps
.L1:
    lda.w title_record_head+2,x
    cmp.b fp+3
    beq .L2
    clc
    txa
    adc.w #$0008
    tax
    dec.b fp+1
    bne .L1
    ldx.w #$0000
.L2:
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:C76D TitleTilemapOpen
; WHAT IT DOES: Makes a layer's tilemap: a cleared buffer, a place in video memory, and the layer set to it
; with its scroll at 0.
; HOW: Bits 0 and 1 of the number are the layout as the hardware has it (one, two, two or four screens),
; bits 2 and 3 the layer. The number without its low two bits is the owner's mark in the map of video
; memory, and its high four bits how the blocks are to lie. The block, times 4, with the layout goes to
; BGnSC. If no video memory is free, the $FF that says so is stored as the block all the same.
; WAITS: no.
; Entry: the number in the low byte. Exit: the buffer's address in bank 7F.
    %title_at($E0C76D, $E0C76D)
TitleTilemapOpen:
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
    jsr.w TitleTilemapOfLayer
    sta.b fp+2
    sep #$20
    lda.b fp+1
    and.b #$03
    ldx.w #$0800
    cmp.b #$00
    beq .L1
    ldx.w #$1000
    cmp.b #$01
    beq .L1
    cmp.b #$02
    beq .L1
    ldx.w #$2000
.L1:
    phx
    lda.b #$00
    jsr.w TitleMemoryTakeFilled
    rep #$20
    txa
    ldx.b fp+2
    sta.w title_record_head+2,x
    stz.w title_record_head+4,x
    stz.w title_record_head+6,x
    pla
    xba
    sep #$20
    sta.w title_record_head+1,x
    lsr a
    lsr a
    lsr a
    xba
    lda.b fp+1
    and.b #$FC
    xba
    jsr.w TitleVramTake
    ldx.b fp+2
    sta.w title_record_head,x
    asl a
    asl a
    sta.b fp+6
    lda.b fp+1
    and.b #$03
    ora.b fp+6
    sta.b fp+6
    lda.b fp+1
    lsr a
    lsr a
    and.b #$03
    sta.b fp+4
    clc
    adc.b #$07
    jsr.w TitleRegisterTake
    lda.b fp+6
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b fp+4
    asl a
    clc
    adc.b #$0D
    jsr.w TitleRegisterTake
    rep #$20
    stz.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b fp+4
    asl a
    clc
    adc.w #$000E
    jsr.w TitleRegisterTake
    stz.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    ldy.b fp+2
    ldx.w title_record_head+2,y
    plb
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine E0:C826 TitleTilemapClose
; WHAT IT DOES: Gives back a tilemap's buffer and its video memory.
; HOW: The record is found by the buffer; buffer, block and size become 0 in it.
; WAITS: no.
; Entry: the buffer's address in bank 7F. Exit: A, of which only the high byte means anything, as the video
; memory's routine leaves it.
    %title_at($E0C826, $E0C826)
TitleTilemapClose:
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
    rep #$20
    jsr.w TitleTilemapOfBuffer
    stx.b fp+1
    ldy.w title_record_head+2,x
    stz.w title_record_head+2,x
    tyx
    jsr.w TitleMemoryGive
    ldx.b fp+1
    lda.w title_record_head,x
    stz.w title_record_head,x
    jsr.w TitleVramGive
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:C858 TitleTilemapLayerBuffer
; WHAT IT DOES: Was meant to give the buffer of a layer's tilemap.
; HOW: An original bug: it has the layer's record worked out but never moves its address to X, so what it
; reads is the second word of whatever record the caller's X points to. The original leaves that word in X.
; Nothing in the program calls it.
; WAITS: no.
; Entry: the tilemap's number, a record's address in bank 7F. Exit: nothing.
    %title_at($E0C858, $E0C858)
TitleTilemapLayerBuffer:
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
    jsr.w TitleTilemapOfLayer
    ldy.w title_record_head+2,x
    tyx
    plb
    plp
    pld
    rts

; @routine E0:C870 TitleTilemapSend
; WHAT IT DOES: Has a tilemap's buffer copied to video memory in the next vertical blank.
; HOW: Finds the record by the buffer, takes a transfer record of the video memory kind and fills it: the
; block times $400 is the word address, the size in 256 bytes the length.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: the buffer's address in bank 7F. Exit: nothing.
    %title_at($E0C870, $E0C870)
TitleTilemapSend:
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
    jsr.w TitleTilemapOfBuffer
    lda.w title_record_head,x
    and.w #$00FF
    xba
    asl a
    asl a
    sta.b fp+1
    lda.w title_record_head+1,x
    and.w #$00FF
    xba
    sta.b fp+5
    lda.w #$0001
    jsr.w TitleTransferTake
    lda.b fp+1
    sta.w title_record_head+10,x
    lda.b fp+3
    sta.w title_record_head+2,x
    lda.b fp+5
    sta.w title_record_head+5,x
    sep #$20
    lda.b #$7F
    sta.w title_record_head+4,x
    jsr.w TitleTransferAsk
    plb
    rep #$20
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts
