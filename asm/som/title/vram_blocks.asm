; Who holds which part of video memory in the title program: one byte for each of its 32 blocks of 2 KB.

; @routine E0:D5C4 TitleVramInit
; WHAT IT DOES: Makes the map of video memory, all of it free.
; HOW: Takes 32 bytes filled with 0 and keeps their address.
; WAITS: no.
; Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
    %title_at($E0D5C4, $E0D5C7)
TitleVramInit:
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
    stx.w title_vram_owners
    plb
    plp
    pld
    rts

; @routine E0:D5DE TitleVramFreeMap
; WHAT IT DOES: Gives back the memory of the map.
; HOW: Hands its address to the memory routine. Nothing in the program calls it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0D5DE, $E0D5E1)
TitleVramFreeMap:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_vram_owners
    jsr.w TitleMemoryGive
    plb
    plp
    pld
    rts

; @routine E0:D5F3 TitleVramTake
; WHAT IT DOES: Takes a run of free blocks of video memory for an owner.
; HOW: The owner's high four bits say at which blocks the run may start: every first, second, fourth or
; eighth. As many starts are tried as fit in 32 blocks; the run itself is not kept from going past the
; map's end. All of its blocks get the owner's mark. High bits of 0 would never end, a count of 0 stands
; for 256.
; WAITS: no.
; Entry: how many blocks in the low byte, the owner's mark in the high one. Exit: the first block, or $FF
; if there is no room.
    %title_at($E0D5F3, $E0D5F6)
TitleVramTake:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    lda.b 7,s
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    sta.b fp+2
    xba
    sta.b fp+4
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b fp+5
    stz.b fp+6
    lda.b #$20
    sta.b fp+1
    lda.b fp+5
    ldx.w title_vram_owners
.L1:
    lsr a
    bcs .L2
    lsr.b fp+1
    bra .L1
.L2:
    lda.w title_record_head,x
    bne .L4
    stx.b fp+7
    lda.b fp+2
    sta.b fp+3
.L3:
    dec.b fp+3
    beq .L5
    inx
    lda.w title_record_head,x
    beq .L3
    ldx.b fp+7
.L4:
    clc
    rep #$20
    txa
    adc.b fp+5
    tax
    sep #$20
    dec.b fp+1
    bne .L2
    lda.b #$FF
    bra .L7
.L5:
    lda.b fp+2
    sta.b fp+1
    ldx.b fp+7
    lda.b fp+4
.L6:
    sta.w title_record_head,x
    inx
    dec.b fp+1
    bne .L6
    rep #$20
    lda.b fp+7
    sec
    sbc.w title_vram_owners
    sep #$20
.L7:
    plb
    rep #$20
    sta.b 7,s
    tsc
    clc
    adc.w #$0006
    tcs
    pla
    plp
    pld
    rts

; @routine E0:D678 TitleVramGive
; WHAT IT DOES: Gives back all video memory of the owner that holds a block.
; HOW: Reads the block's mark and clears every block with the same one.
; WAITS: no.
; Entry: the block in the low byte. Exit: A, of which only the high byte means anything: that of the block's
; address in the map.
    %title_at($E0D678, $E0D67B)
TitleVramGive:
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
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    rep #$20
    and.w #$00FF
    clc
    adc.w title_vram_owners
    tax
    sep #$20
    lda.b #$20
    sta.b fp+1
    lda.w title_record_head,x
    ldx.w title_vram_owners
.L1:
    cmp.w title_record_head,x
    bne .L2
    stz.w title_record_head,x
.L2:
    inx
    dec.b fp+1
    bne .L1
    plb
    pla
    plp
    pld
    rts

; @routine E0:D6B3 TitleVramOwner
; WHAT IT DOES: Tells who holds a place in video memory.
; HOW: The high six bits of a word address are the block's number.
; WAITS: no.
; Entry: a word address in video memory. Exit: the owner's mark in the low byte, the next block's in the
; high.
    %title_at($E0D6B3, $E0D6B6)
TitleVramOwner:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    txa
    and.w #$FC00
    xba
    lsr a
    lsr a
    clc
    adc.w title_vram_owners
    tax
    lda.w title_record_head,x
    plb
    plp
    pld
    rts
