; The title program's colors: sixteen palettes in bank 7F, taken and given back one by one.

; @routine E0:BB67 TitlePaletteInit
; WHAT IT DOES: Gets the memory for the palettes and marks all sixteen as free.
; HOW: 1024 bytes of 0; the second half is for copies.
; WAITS: no.
; Entry: nothing. Exit: A, of which only the high byte means anything: the address behind the palettes.
    %title_at($E0BB67, $E0BB67)
TitlePaletteInit:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    ldx.w #$0400
    lda.w #$0000
    jsr.w TitleMemoryTakeFilled
    stx.w title_palettes
    ldy.w #$0010
.L1:
    lda.w #$8000
    sta.w title_record_head,x
    clc
    txa
    adc.w #$0020
    tax
    dey
    bne .L1
    plb
    plp
    pld
    rts

; @routine E0:BB96 TitlePaletteFreeAll
; WHAT IT DOES: Gives back the memory of the palettes.
; HOW: Hands its address to the memory routine. Nothing in the program calls it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0BB96, $E0BB96)
TitlePaletteFreeAll:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_palettes
    jsr.w TitleMemoryGive
    plb
    plp
    pld
    rts

; @routine E0:BBAB TitlePaletteTake
; WHAT IT DOES: Takes a free palette.
; HOW: Looks at eight of them, from the given one on, for the first with the free mark, and clears that
; color.
; WAITS: no.
; Entry: the first palette to look at: 0 for the layers, 8 for the sprites. Exit: the palette's address in
; bank 7F, or 0 if none is free.
    %title_at($E0BBAB, $E0BBAB)
TitlePaletteTake:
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
    and.w #$000F
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w title_palettes
    tax
    ldy.w #$0008
.L1:
    lda.w #$8000
    bit.w title_record_head,x
    bne .L2
    clc
    txa
    adc.w #$0020
    tax
    dey
    bne .L1
    ldx.w #$0000
    bra .L3
.L2:
    stz.w title_record_head,x
.L3:
    plb
    plp
    pld
    rts

; @routine E0:BBE7 TitlePaletteGive
; WHAT IT DOES: Gives a palette back.
; HOW: Sets the free mark in its first color. Nothing in the program calls it.
; WAITS: no.
; Entry: the palette's address in bank 7F. Exit: nothing.
    %title_at($E0BBE7, $E0BBE7)
TitlePaletteGive:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.w #$8000
    sta.w title_record_head,x
    plb
    plp
    pld
    rts

; @routine E0:BBFE TitlePaletteSend
; WHAT IT DOES: Has a palette's colors sent to the hardware in the next vertical blank, and tells its number.
; HOW: A transfer of the color kind. Half the offset in the table is the number of the first color, and a
; sixteenth of that the palette's.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: the palette's address in bank 7F. Exit: its number, 0 to 15, in the low byte; the high byte is as
; the asking for the transfer leaves it.
    %title_at($E0BBFE, $E0BBFE)
TitlePaletteSend:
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
    stx.b fp+1
    lda.w #$0002
    jsr.w TitleTransferTake
    lda.w #$0020
    sta.w title_record_head+5,x
    lda.b fp+1
    sta.w title_record_head+2,x
    lda.b fp+1
    sec
    sbc.w title_palettes
    lsr a
    sep #$20
    pha
    sta.w title_record_head+10,x
    lda.b #$7F
    sta.w title_record_head+4,x
    jsr.w TitleTransferAsk
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    plb
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine E0:BC43 TitlePaletteFetch
; WHAT IT DOES: Has a palette's colors read back from the hardware in the next vertical blank.
; HOW: The same transfer as for sending, turned round: from CGDATAREAD into memory. The first color is set
; to 0 at once, so the palette counts as taken. The original leaves the palette's number in A. Nothing in
; the program calls it.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: the palette's address in bank 7F. Exit: nothing.
    %title_at($E0BC43, $E0BC43)
TitlePaletteFetch:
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
    stx.b fp+1
    lda.w #$0002
    jsr.w TitleTransferTake
    lda.w #$0020
    sta.w title_record_head+5,x
    lda.b fp+1
    sta.w title_record_head+2,x
    lda.b fp+1
    sec
    sbc.w title_palettes
    lsr a
    sep #$20
    pha
    sta.w title_record_head+10,x
    lda.b #$7F
    sta.w title_record_head+4,x
    lda.b #$80
    sta.w title_record_head,x
    lda.b #$3B
    sta.w title_record_head+1,x
    jsr.w TitleTransferAsk
    ldx.b fp+1
    stz.w title_record_head,x
    stz.w title_record_head+1,x
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    plb
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine E0:BC9A TitlePaletteLoad
; WHAT IT DOES: Copies some colors into a palette.
; HOW: The low byte of A says which: the first one in its high four bits, one less than their number in its
; low four.
; WAITS: no.
; Entry: which colors in the low byte and the source's bank in the high one, the palette's address in bank
; 7F, the source's address. Exit: nothing.
    %title_at($E0BC9A, $E0BC9A)
TitlePaletteLoad:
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
    sta.b fp+1
    xba
    sta.b fp+5
    xba
    sty.b fp+3
    stx.b fp+6
    rep #$20
    and.w #$00F0
    lsr a
    lsr a
    lsr a
    clc
    adc.b fp+6
    tax
    lda.b fp+1
    and.w #$000F
    inc a
    sta.b fp+1
    ldy.w #$0000
.L1:
    lda.b [fp+3],y
    sta.w title_record_head,x
    iny
    iny
    inx
    inx
    dec.b fp+1
    bne .L1
    plb
    tsc
    clc
    adc.w #$0007
    tcs
    plp
    pld
    rts

; @routine E0:BD09 TitlePaletteSendPlain
; WHAT IT DOES: Has a palette shown in black, but for its first visible color, which is white.
; HOW: As TitlePaletteSend, but the 32 bytes come from a table right before this routine, so the palette in
; memory stays as it is. The original leaves the palette's number in A. Nothing in the program calls it.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: the palette's address in bank 7F. Exit: nothing.
    %title_at($E0BD09, $E0BD09)
TitlePaletteSendPlain:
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
    stx.b fp+1
    lda.w #$0002
    jsr.w TitleTransferTake
    lda.w #$0020
    sta.w title_record_head+5,x
    lda.w #$BCE9
    sta.w title_record_head+2,x
    lda.b fp+1
    sec
    sbc.w title_palettes
    lsr a
    sep #$20
    pha
    sta.w title_record_head+10,x
    lda.b #$7E
    sta.w title_record_head+4,x
    jsr.w TitleTransferAsk
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    plb
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine E0:BD4F TitlePaletteTurnDown
; WHAT IT DOES: Turns a stretch of a palette's colors by one, each to the next lower place.
; HOW: Keeps the lowest one, moves the others down and puts it at the top. Nothing is done if the last is
; not above the first. Nothing in the program calls it.
; WAITS: no.
; Entry: the first color in the low byte and the last in the high one, the palette's address in bank 7F.
; Exit: nothing.
    %title_at($E0BD4F, $E0BD4F)
TitlePaletteTurnDown:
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
    stx.b fp+1
    sta.b fp+5
    and.w #$00FF
    sta.b fp+3
    lda.b fp+5
    xba
    and.w #$00FF
    sec
    sbc.b fp+3
    beq .L2
    bcc .L2
    sta.b fp+5
    asl.b fp+3
    clc
    txa
    adc.b fp+3
    tax
    lda.w title_record_head,x
    sta.b fp+3
.L1:
    lda.w title_record_head+2,x
    sta.w title_record_head,x
    inx
    inx
    dec.b fp+5
    bne .L1
    lda.b fp+3
    sta.w title_record_head,x
.L2:
    plb
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine E0:BDA7 TitlePaletteTurnUp
; WHAT IT DOES: Turns a stretch of a palette's colors by one, each to the next higher place.
; HOW: Keeps the highest one, moves the others up from the top and puts it at the bottom. Nothing is done if
; the last is not above the first. Nothing in the program calls it.
; WAITS: no.
; Entry: the first color in the low byte and the last in the high one, the palette's address in bank 7F.
; Exit: nothing.
    %title_at($E0BDA7, $E0BDA7)
TitlePaletteTurnUp:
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
    stx.b fp+1
    sta.b fp+5
    and.w #$00FF
    sta.b fp+3
    lda.b fp+5
    xba
    and.w #$00FF
    sta.b fp+5
    sec
    sbc.b fp+3
    beq .L2
    bcc .L2
    sta.b fp+3
    asl.b fp+5
    clc
    txa
    adc.b fp+5
    tax
    lda.w title_record_head,x
    sta.b fp+5
.L1:
    dex
    dex
    lda.w title_record_head,x
    sta.w title_record_head+2,x
    dec.b fp+3
    bne .L1
    lda.b fp+5
    sta.w title_record_head,x
.L2:
    plb
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine E0:BE01 TitlePaletteNumber
; WHAT IT DOES: Tells the number of a palette, 0 to 7, from its address.
; HOW: The original takes the table's address from X, divides by 32 and leaves the low three bits in A. As
; nothing in the program calls it, and nobody gets the number, only the look at the table's address is left.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0BE01, $E0BE01)
TitlePaletteNumber:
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
    sec
    sbc.w title_palettes
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$0007
    plb
    plp
    pld
    rts

; @routine E0:BE1F TitlePaletteKeep
; WHAT IT DOES: Puts a second copy of a palette aside.
; HOW: Copies its 32 bytes to 512 bytes further on. Nothing in the program calls it.
; WAITS: no.
; Entry: the palette's address in bank 7F. Exit: nothing.
    %title_at($E0BE1F, $E0BE1F)
TitlePaletteKeep:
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
    clc
    adc.w #$0200
    tay
    lda.w #$0020
    jsr.w TitleMemoryCopyUp
    plb
    plp
    pld
    rts

; @routine E0:BE3C TitlePaletteRestore
; WHAT IT DOES: Fetches the second copy of a palette back.
; HOW: Copies its 32 bytes from 512 bytes further on. Nothing in the program calls it.
; WAITS: no.
; Entry: the palette's address in bank 7F. Exit: nothing.
    %title_at($E0BE3C, $E0BE3C)
TitlePaletteRestore:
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
    clc
    adc.w #$0200
    txy
    tax
    lda.w #$0020
    jsr.w TitleMemoryCopyUp
    plb
    plp
    pld
    rts
