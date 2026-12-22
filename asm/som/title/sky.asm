; A sky with blinking sprites: a scene of its own, a thread in the program's table.

; @routine E0:934F TitleSkyThread
; WHAT IT DOES: The thread of the sky: builds it and then keeps it blinking. It stands in the program's
; table of threads.
; HOW: One call after the other; the second does not come back.
; WAITS: for ever, frame by frame.
; Entry: nothing. Exit: none.
    %title_at($E0934F, $E0934F)
TitleSkyThread:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    jsr.w TitleSkyBuild
    jsr.w TitleSkyBlink

; @routine E0:9364 TitleSkyThreadEnd
; WHAT IT DOES: What the sky's thread does when it is ended: nothing.
; HOW: Returns. The table of threads names it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E09364, $E09364)
TitleSkyThreadEnd:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    plb
    plp
    pld
    rtl

; @routine E0:9373 TitleSkyFigure
; WHAT IT DOES: Puts one of three figures of four sprites at the right side of the sky.
; HOW: Chance chooses the figure. A table has twelve bytes for each: down, right, and the tile with its
; flips, for each sprite. The addresses of the sprites are kept in a list. If the routine that takes a
; sprite drops its caller, this one ends too.
; WAITS: no.
; Entry: X, which goes on to the random numbers. Exit: nothing.
    %title_at($E09373, $E09373)
TitleSkyFigure:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    lda.w #$0004
    sta.b fp+1
    lda.w title_sky_figure
    sta.b fp+5
    lda.w #$0003
    jsr.w TitleRandomBelow
    sta.b fp+3
    asl a
    clc
    adc.b fp+3
    asl a
    asl a
    sta.b fp+3
.L1:
    lda.w #$000B
    jsr.w TitleSpriteTake
    txa
    ldy.b fp+5
    sta.w title_record_head,y
    iny
    iny
    sty.b fp+5
    stz.w title_record_head,x
    stz.w title_record_head+2,x
    stz.w title_record_head+4,x
    stz.w title_record_head+6,x
    txy
    ldx.b fp+3
    sep #$20
    lda.l title_sky_figures,x
    clc
    adc.b #$38
    sta.w title_record_head+2,y
    inx
    lda.l title_sky_figures,x
    sta.w title_record_head+4,y
    inx
    lda.l title_sky_figures,x
    and.b #$3F
    sta.w title_record_head+6,y
    lda.l title_sky_figures,x
    and.b #$C0
    sta.w title_record_head,y
    inx
    stx.b fp+3
    tyx
    jsr.w TitleSpriteDraw
    rep #$20
    dec.b fp+1
    bne .L1
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine E0:93F4 TitleSkyLoadSprites
; WHAT IT DOES: Loads the tiles and colors of the sky's sprites and gets memory for the lists of them.
; HOW: 46 tiles from $7E:5200 go to video memory, 15 colors from $7E:5160 to a free sprite palette. The
; lists are 32 bytes for the blinking sprites and 8 for the figure, taken as 0.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: nothing. Exit: the address of the second list.
    %title_at($E093F4, $E093F4)
TitleSkyLoadSprites:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    lda.w #$0082
    ldx.w #$002E
    jsr.w TitleTilesOpen
    stx.b fp+3
    lda.w #$0001
    jsr.w TitleTransferTake
    lda.b fp+3
    sta.w title_record_head+10,x
    lda.w #$5200
    sta.w title_record_head+2,x
    lda.w #$05C0
    sta.w title_record_head+5,x
    sep #$20
    lda.b #$7E
    sta.w title_record_head+4,x
    jsr.w TitleTransferAsk
    lda.b #$08
    jsr.w TitlePaletteTake
    phx
    lda.b #$7E
    xba
    lda.b #$1E
    ldy.w #$5160
    jsr.w TitlePaletteLoad
    plx
    jsr.w TitlePaletteSend
    ldx.w #$0020
    lda.b #$00
    jsr.w TitleMemoryTakeFilled
    stx.w title_sky_stars
    ldx.w #$0008
    lda.b #$00
    jsr.w TitleMemoryTakeFilled
    stx.w title_sky_figure
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:945D TitleSkyStars
; WHAT IT DOES: Strews the sky's sixteen small sprites over it.
; HOW: Chance gives each its place, any column and one of 104 lines from line 56 on, and one of four
; tiles. Their addresses fill the list from its end. If the routine that takes a sprite drops its caller,
; this one ends too.
; WAITS: no.
; Entry: X, which goes on to the routine that takes a sprite. Exit: the list's address.
    %title_at($E0945D, $E0945D)
TitleSkyStars:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    lda.w #$0010
    sta.b fp+1
.L1:
    lda.w #$000B
    jsr.w TitleSpriteTake
    stx.b fp+3
    lda.w #$0000
    jsr.w TitleRandomBelow
    ldx.b fp+3
    sta.w title_record_head+4,x
    lda.w #$0068
    jsr.w TitleRandomBelow
    clc
    adc.w #$0038
    ldx.b fp+3
    sta.w title_record_head+2,x
    lda.w #$0004
    jsr.w TitleRandomBelow
    clc
    adc.w #$001C
    ldx.b fp+3
    sta.w title_record_head+6,x
    stz.w title_record_head,x
    jsr.w TitleSpriteDraw
    lda.b fp+1
    dec a
    asl a
    clc
    adc.w title_sky_stars
    tax
    lda.b fp+3
    sta.w title_record_head,x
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

; @routine E0:94BF TitleSkyBackdrop
; WHAT IT DOES: Colors the sky in sixteen bands from top to bottom.
; HOW: Two transfers line by line: one sets the color's number, always 0, the other its value. A table in
; bank 7E has pairs of a number of lines and the 0, and is sent as it is; from it and the sixteen colors
; at $7E:51C0 a second table is made in memory taken for it, three bytes a band. The transfers are asked
; for with interrupts off.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: nothing. Exit: nothing.
    %title_at($E094BF, $E094BF)
TitleSkyBackdrop:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$000A
    tcd
    tcs
    sep #$20
    ldx.w #$0031
    jsr.w TitleMemoryTake
    stx.b fp+3
    ldy.w #ver($5ECD,$5EDE)
    sty.b fp+5
    lda.b #$7E
    sta.b fp+7
    ldy.w #$51C0
    sty.b fp+8
    lda.b #$7E
    sta.b fp+10
    ldy.w #$0000
    lda.b #$10
    sta.b fp+1
.L1:
    lda.b [fp+5],y
    sta.w title_record_head,x
    rep #$20
    lda.b [fp+8],y
    sta.w title_record_head+1,x
    sep #$20
    inx
    inx
    inx
    iny
    iny
    dec.b fp+1
    bne .L1
    lda.b #$00
    sta.w title_record_head,x
    lda.b #$00
    xba
    lda.b #$05
    jsr.w TitleTransferTake
    lda.b #$02
    sta.w title_record_head,x
    lda.b #$22
    sta.w title_record_head+1,x
    lda.b #$7F
    sta.w title_record_head+4,x
    php
    sei
    rep #$20
    lda.b fp+3
    sta.w title_record_head+2,x
    jsr.w TitleTransferAsk
    lda.w #$0005
    jsr.w TitleTransferTake
    lda.w #ver($5ECD,$5EDE)
    sta.w title_record_head+2,x
    sep #$20
    lda.b #$00
    sta.w title_record_head,x
    lda.b #$21
    sta.w title_record_head+1,x
    lda.b #$7E
    sta.w title_record_head+4,x
    jsr.w TitleTransferAsk
    plp
    rep #$20
    tsc
    clc
    adc.w #$000A
    tcs
    plp
    pld
    rts

; @routine E0:9558 TitleSkyBuild
; WHAT IT DOES: Builds the sky: the sprites, the bands of color, and two more threads.
; HOW: After the sky's own parts it starts one thread, waits a frame and starts the one that draws the
; picture on layer 1. Then screen mode 1 with layer 3 in front, and layers 1 and 3 and the sprites are
; switched on.
; WAITS: for one frame, and for a transfer record if all are in use.
; Entry: nothing. Exit: the address of the program's copy of the last register.
    %title_at($E09558, $E09558)
TitleSkyBuild:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$000C
    tcd
    tcs
    lda.w #$0B01
    jsr.w TitleSpriteInit
    lda.w #$0000
    ldx.w #$0100
    ldy.w #$00E0
    jsr.w TitleScreenAreaSet
    jsr.w TitleSkyBackdrop
    jsr.w TitleSkyLoadSprites
    jsr.w TitleSkyStars
    jsr.w TitleSkyFigure
    lda.w #$007E
    ldx.w #ver($601E,$602F)
    jsr.w TitleThreadStart
    ldx.w #$0001
    jsr.w TitleThreadWait
    lda.w #$007E
    ldx.w #ver($60BE,$60CF)
    jsr.w TitleThreadStart
    lda.w #$0005
    jsr.w TitleRegisterTake
    lda.w #$0009
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.w #$002C
    jsr.w TitleRegisterTake
    lda.w #$0015
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    tsc
    clc
    adc.w #$000C
    tcs
    plp
    pld
    rts

; @routine E0:95C0 TitleSkyFadeIn
; WHAT IT DOES: Brings the screen up to full brightness.
; HOW: A step every fourth frame. If it is bright already, the copy of the register that it was lent is
; not queued.
; WAITS: 4 frames a step.
; Entry: nothing. Exit: nothing.
    %title_at($E095C0, $E095C0)
TitleSkyFadeIn:
    phd
    php
    rep #$30
    sep #$20
.L1:
    ldx.w #$0004
    jsr.w TitleThreadWait
    lda.b #$00
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    cmp.b #$0F
    bcs .L2
    inc a
    sta.w title_record_head+2,x
    pha
    jsr.w TitleRegisterQueue
    pla
    cmp.b #$0F
    bcc .L1
.L2:
    plp
    pld
    rts

; @routine E0:95E8 TitleSkyBlink
; WHAT IT DOES: Fades the sky in and then lets its small sprites blink for good.
; HOW: Each frame the sprite that was hidden the last time comes back. Then a random number of 256: 0 to
; 15 hides that sprite for a frame, by the high byte of its line; 16 starts, one time in eight, a thread
; with a sprite of its own.
; WAITS: for ever, a frame each time round.
; Entry: X, which is not used. Exit: none.
    %title_at($E095E8, $E095E8)
TitleSkyBlink:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    jsr.w TitleSkyFadeIn
    stz.b fp+1
    stz.b fp+2
.L1:
    ldx.w #$0001
    jsr.w TitleThreadWait
    ldx.b fp+1
    beq .L2
    stz.w title_record_head+3,x
    jsr.w TitleSpriteDraw
    stz.b fp+1
    stz.b fp+2
.L2:
    lda.b #$00
    jsr.w TitleRandomBelow
    cmp.b #$10
    beq .L3
    bcs .L1
    asl a
    rep #$20
    and.w #$00FF
    clc
    adc.w title_sky_stars
    tay
    sep #$20
    ldx.w title_record_head,y
    stx.b fp+1
    lda.b #$01
    sta.w title_record_head+3,x
    jsr.w TitleSpriteDraw
    bra .L1
.L3:
    lda.b #$08
    jsr.w TitleRandomBelow
    cmp.b #$00
    bne .L1
    lda.b #$7E
    ldx.w #ver($6014,$6025)
    jsr.w TitleThreadStart
    bra .L1

; @routine E0:9646 TitleSkyBlinkTail
; WHAT IT DOES: Nothing: the end of TitleSkyBlink, which its endless loop never reaches.
; HOW: The original pulls the saved registers here and returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E09646, $E09646)
TitleSkyBlinkTail:
    pla
    pla
    plp
    pld
    rts
