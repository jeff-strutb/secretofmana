; The scenery: the packed picture behind the prologue, and the tilemap's last lines.

; @routine E0:964B TitleSceneryInit
; WHAT IT DOES: Gets the memory, the tilemap and the tables for unpacking the scenery.
; HOW: One call after the other. Two of them are given an A whose high byte goes on to the memory routine,
; which does not look at it.
; WAITS: only as the routines called do.
; Entry: nothing. Exit: nothing.
    %title_at($E0964B, $E0964B)
TitleSceneryInit:
    phd
    php
    rep #$30
    sep #$20
    jsr.w TitleSceneryLayTilemap
    jsr.w TitleBitsInit
    jsr.w TitleSceneryColorsInit
    jsr.w TitleSceneryLoadSteps
    plp
    pld
    rts

; @routine E0:9660 TitleSceneryFree
; WHAT IT DOES: Gives back all that TitleSceneryInit took.
; HOW: The four counterparts, in the opposite order.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E09660, $E09660)
TitleSceneryFree:
    phd
    php
    rep #$30
    sep #$20
    jsr.w TitleSceneryFreeSteps
    jsr.w TitleSceneryColorsFree
    jsr.w TitleBitsFree
    jsr.w TitleSceneryFreeTilemap
    plp
    pld
    rts

; @routine E0:9675 TitleSceneryThreadEnd
; WHAT IT DOES: What the scenery's thread does when it is ended: gives its memory back.
; HOW: A frame later, so that nothing is still being sent from it. The table of threads names it.
; WAITS: a frame.
; Entry: nothing. Exit: nothing.
    %title_at($E09675, $E09675)
TitleSceneryThreadEnd:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w #$0001
    jsr.w TitleThreadWait
    jsr.w TitleSceneryFree
    plb
    plp
    pld
    rtl

; @routine E0:968D TitleSceneryThread
; WHAT IT DOES: The scenery's thread: unpacks the picture behind the prologue and shows it. The program
; starts it from its table of threads.
; HOW: The picture starts with a table for its packed bits, a word and three bytes for each entry; the
; entries are one more than the word's high byte says. The reader is set behind them. The colors come
; first, and once they are on their way the thread that started this one is told, with a message of kind
; 2, and has to answer. Then the picture is unpacked line of blocks by line of blocks, a message of kind 4
; says that it is done, and after the answer the memory goes back.
; WAITS: for the two answers, and as the unpacking does.
; Entry: nothing. Exit: nothing.
    %title_at($E0968D, $E0968D)
TitleSceneryThread:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0005
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    jsr.w TitleThreadParent
    sta.b fp+3
    jsr.w TitleSceneryInit
    ldx.w #ver($E536,$C500)
    lda.w #ver($00D2,$00C7)
    jsr.w TitleBitsMakeTree
    sta.b fp+4
    xba
    and.w #$00FF
    inc a
    sta.b fp+1
    asl a
    clc
    adc.b fp+1
    clc
    adc.w #ver($E536,$C500)
    tay
    lda.w #ver($00D2,$00C7)
    ldx.w #$0080
    jsr.w TitleBitsOpen
    ldy.w #$00E8
    jsr.w TitleSceneryReadColors
    jsr.w TitleColorCubeFill
    jsr.w TitleScenerySendColors
    jsr.w TitleMessageTake
    lda.w #$0002
    sta.w title_record_head+3,x
    lda.b fp+3
    jsr.w TitleMessageSend
    jsr.w TitleMessageWait
    jsr.w TitleMessageGive
    lda.b fp+3
    ldx.w #$0080
    jsr.w TitlePictureUnpack
    jsr.w TitleMessageTake
    lda.w #$0004
    sta.w title_record_head+3,x
    lda.b fp+3
    jsr.w TitleMessageSend
    jsr.w TitleMessageWait
    jsr.w TitleMessageGive
    jsr.w TitleSceneryFree
    plb
    tsc
    clc
    adc.w #$0005
    tcs
    plp
    pld
    rtl

; @routine E0:9716 TitleTextTilemapTail
; WHAT IT DOES: Fills the end of the intro's text tilemap and loads the colors of the sprites.
; HOW: 192 bytes from $7E:5000 go to the given place. Of the sprite palettes eight are taken, so that the
; last one is the one that gets its upper eight colors, from $7E:5140; the other seven are not given back.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: the place in bank 7F. Exit: nothing.
    %title_at($E09716, $E09716)
TitleTextTilemapTail:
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
    ldy.w #$00C0
    phy
    lda.b #$7E
    pha
    ldy.w #$5000
    phy
    lda.b #$7F
    pha
    phx
    jsr.w TitleMemoryCopyFar
    rep #$20
    tsc
    clc
    adc.w #$0008
    tcs
    sep #$20
    lda.b #$08
    sta.b fp+1
.L1:
    lda.b #$08
    jsr.w TitlePaletteTake
    dec.b fp+1
    bne .L1
    phx
    lda.b #$7E
    ldy.w #$5140
    xba
    lda.b #$87
    jsr.w TitlePaletteLoad
    plx
    jsr.w TitlePaletteSend
    plb
    pla
    pla
    plp
    pld
    rts

; @routine E0:9763 TitleSceneryTilemapTail
; WHAT IT DOES: Fills the part of the scenery's tilemap under the picture.
; HOW: Copies 256 bytes, four lines, from $7E:50C0.
; WAITS: no.
; Entry: the place in bank 7F. Exit: nothing.
    %title_at($E09763, $E09763)
TitleSceneryTilemapTail:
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
    ldy.w #$0100
    phy
    lda.b #$7E
    pha
    ldy.w #$50C0
    phy
    lda.b #$7F
    pha
    phx
    jsr.w TitleMemoryCopyFar
    rep #$20
    tsc
    clc
    adc.w #$0008
    tcs
    sep #$20
    plb
    pla
    pla
    plp
    pld
    rts

; @routine E0:991C TitleSceneryLoadSteps
; WHAT IT DOES: Puts the steps, by which the numbers of a block are multiplied, where the unpacking wants
; them.
; HOW: Copies 64 bytes from bank 7E to $1D00 and sets a 0 behind them as their end.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0991C, $E0991C)
TitleSceneryLoadSteps:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    ldx.w #$0040
    phx
    lda.b #$7E
    pha
    ldx.w #ver($5FCA,$5FDB)
    phx
    lda.b #$00
    pha
    ldx.w #$1D00
    phx
    jsr.w TitleMemoryCopyFar
    rep #$20
    tsc
    clc
    adc.w #$0008
    tcs
    sep #$20
    stz.w title_block_steps+64
    plb
    plp
    pld
    rts

; @routine E0:994D TitleSceneryFreeSteps
; WHAT IT DOES: Nothing: the counterpart of TitleSceneryLoadSteps, which took no memory.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0994D, $E0994D)
TitleSceneryFreeSteps:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    plb
    plp
    pld
    rts
