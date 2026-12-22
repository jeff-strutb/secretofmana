; Spell effects: 16 palettes in work RAM, one for each of the picture hardware's, and what the
; effects do with their colours.
; 
; The block is $400 bytes: 16 palettes of 16 colours, and a second set $200 behind the first
; where the colours are kept that a palette had before. $8000 in a palette's first colour marks
; it as free: no real colour has that bit.

; @routine C1:4161 EffectPalettesOpen
; WHAT IT DOES: Takes the memory for the palettes and marks all 16 as free.
; HOW: $400 cleared bytes, then the mark in each palette's first colour.
; WAITS: no.
; Entry: nothing. Exit: only A's high byte: that of the address behind the last palette.
    %at($C14161, $C14161)
EffectPalettesOpen:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.w #$0400
    lda.w #$0000
    jsr.w EffectMemoryTakeFilled
    stx.w effect_palettes
    ldy.w #$0010
.L1:
    lda.w #$8000
    sta.w record_head,x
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

; @routine C1:4190 EffectPalettesClose
; WHAT IT DOES: Gives the palettes' memory back; nothing calls it.
; HOW: Hands its address to the routine that frees memory.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C14190, $C14190)
EffectPalettesClose:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    ldx.w effect_palettes
    jsr.w EffectMemoryGive
    plb
    plp
    pld
    rts

; @routine C1:41A5 EffectPaletteTake
; WHAT IT DOES: Takes a free palette, among eight from the one given on.
; HOW: Looks for the mark and clears that colour. It is called with 0 for the layers' eight
; and with 8 for the sprites'.
; WAITS: no.
; Entry: the number to begin at, 0 to 15. Exit: the palette's address, or 0 if none is free.
    %at($C141A5, $C141A5)
EffectPaletteTake:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$7E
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
    adc.w effect_palettes
    tax
    ldy.w #$0008
.L1:
    lda.w #$8000
    bit.w record_head,x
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
    stz.w record_head,x
.L3:
    plb
    plp
    pld
    rts

; @routine C1:41E1 EffectPaletteGive
; WHAT IT DOES: Frees a palette.
; HOW: Writes the mark into its first colour.
; WAITS: no.
; Entry: the palette's address. Exit: nothing.
    %at($C141E1, $C141E1)
EffectPaletteGive:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$8000
    sta.w record_head,x
    plb
    plp
    pld
    rts

; @routine C1:41F8 EffectPaletteSend
; WHAT IT DOES: Puts a palette on the list of transfers to the picture hardware.
; HOW: The first colour is made black. The palette's place in the block gives the number of
; its first colour. The original also leaves the palette's number in A, which nobody uses.
; WAITS: with every transfer record taken, until the vertical blank has sent some.
; Entry: the palette's address. Exit: nothing.
    %at($C141F8, $C141F8)
EffectPaletteSend:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    stx.b fp+1
    stz.w record_head,x
    lda.w #$0002
    jsr.w EffectQueueTakeRecord
    lda.w #$0020
    sta.w record_head+5,x
    lda.b fp+1
    sta.w record_head+2,x
    lda.b fp+1
    sec
    sbc.w effect_palettes
    lsr a
    sep #$20
    pha
    sta.w record_head+10,x
    lda.b #$7E
    sta.w record_head+4,x
    jsr.w EffectQueueAdd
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

; @routine C1:4240 EffectPaletteFetch
; WHAT IT DOES: Has a palette read back from the picture hardware into work RAM.
; HOW: A transfer record as for sending, turned round: mode $80, and register $213B, where
; colours are read. The palette's first colour is cleared at once, before the transfer runs.
; The original also leaves the palette's number in A, which nobody uses.
; WAITS: with every transfer record taken, until the vertical blank has sent some.
; Entry: the palette's address. Exit: nothing.
    %at($C14240, $C14240)
EffectPaletteFetch:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    stx.b fp+1
    lda.w #$0002
    jsr.w EffectQueueTakeRecord
    lda.w #$0020
    sta.w record_head+5,x
    lda.b fp+1
    sta.w record_head+2,x
    lda.b fp+1
    sec
    sbc.w effect_palettes
    lsr a
    sep #$20
    pha
    sta.w record_head+10,x
    lda.b #$7E
    sta.w record_head+4,x
    lda.b #$80
    sta.w record_head,x
    lda.b #$3B
    sta.w record_head+1,x
    jsr.w EffectQueueAdd
    ldx.b fp+1
    stz.w record_head,x
    stz.w record_head+1,x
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

; @routine C1:4297 EffectPaletteCopyColours
; WHAT IT DOES: Copies colours from the ROM into a palette.
; HOW: A's low byte tells which: the high digit is the first colour to write, the low digit
; how many less one.
; WAITS: no.
; Entry: the colours' bank in A's high byte and which in the low one, the palette, the colours'
; address. Exit: nothing.
    %at($C14297, $C14297)
EffectPaletteCopyColours:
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
    lda.b #$7E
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
    sta.w record_head,x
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

; @routine C1:42E6 EffectPaletteTurnDown
; WHAT IT DOES: Turns a run of a palette's colours by one place towards the front; nothing
; calls it.
; HOW: The first one goes to the end. A run of one colour or fewer is left alone.
; WAITS: no.
; Entry: the first colour's number in A's low byte and the last one's in the high one, the
; palette. Exit: nothing.
    %at($C142E6, $C142E6)
EffectPaletteTurnDown:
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
    lda.b #$7E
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
    lda.w record_head,x
    sta.b fp+3
.L1:
    lda.w record_head+2,x
    sta.w record_head,x
    inx
    inx
    dec.b fp+5
    bne .L1
    lda.b fp+3
    sta.w record_head,x
.L2:
    plb
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine C1:433E EffectPaletteTurnUp
; WHAT IT DOES: Turns a run of a palette's colours by one place towards the end.
; HOW: The last one goes to the front. A run of one colour or fewer is left alone.
; WAITS: no.
; Entry: the first colour's number in A's low byte and the last one's in the high one, the
; palette. Exit: nothing.
    %at($C1433E, $C1433E)
EffectPaletteTurnUp:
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
    lda.b #$7E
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
    lda.w record_head,x
    sta.b fp+5
.L1:
    dex
    dex
    lda.w record_head,x
    sta.w record_head+2,x
    dec.b fp+3
    bne .L1
    lda.b fp+5
    sta.w record_head,x
.L2:
    plb
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine C1:4398 EffectPaletteNumber
; WHAT IT DOES: Was to tell a palette's number among its eight; nothing calls it.
; HOW: Takes the block's address from the palette's, given in X, divides by 32 and keeps three
; bits, all in A. Nothing in memory changes, so the C has only the read of the address.
; WAITS: no.
; Entry: nothing. Exit: nothing that anybody reads.
    %at($C14398, $C14398)
EffectPaletteNumber:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    txa
    sec
    sbc.w effect_palettes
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

; @routine C1:43B6 EffectPaletteKeep
; WHAT IT DOES: Keeps a palette's colours, to have them back later.
; HOW: Copies them $200 up, into the second set.
; WAITS: no.
; Entry: the palette's address. Exit: nothing.
    %at($C143B6, $C143B6)
EffectPaletteKeep:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    txa
    clc
    adc.w #$0200
    tay
    lda.w #$0020
    jsr.w EffectMemoryCopy
    plb
    plp
    pld
    rts

; @routine C1:43D3 EffectPaletteRestore
; WHAT IT DOES: Gives a palette the colours back that were kept.
; HOW: Copies them from $200 up.
; WAITS: no.
; Entry: the palette's address. Exit: nothing.
    %at($C143D3, $C143D3)
EffectPaletteRestore:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    txa
    clc
    adc.w #$0200
    txy
    tax
    lda.w #$0020
    jsr.w EffectMemoryCopy
    plb
    plp
    pld
    rts
