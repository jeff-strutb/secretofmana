; A picture on layer 3 with a moving part made of nine sprites: a thread of the title program.

; @routine E0:B949 TitlePanelThread
; WHAT IT DOES: The thread of the panel: draws it and then keeps its nine sprites moving.
; HOW: One call after the other; the second does not come back. Nothing that was found starts it.
; WAITS: for ever, frame by frame.
; Entry: X, which is not used. Exit: none.
    %title_at($E0B949, $E0B949)
TitlePanelThread:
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
    jsr.w TitlePanelInit
    stx.b fp+1
    ldx.b fp+1
    jsr.w TitlePanelRun

; @routine E0:B96B TitlePanelThreadEnd
; WHAT IT DOES: Nothing. It lies where the other threads have the routine that is run when they are ended.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0B96B, $E0B96B)
TitlePanelThreadEnd:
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

; @routine E0:B97A TitlePanelInit
; WHAT IT DOES: Draws the panel and makes its nine sprites.
; HOW: Gets 24 bytes for the thread, a sprite palette with 15 colors from $7E:5180, and nine sprites. A
; table of pairs, how far down and how far right, places them from line $86 and column $60. Only the first
; sprite is asked for with priority group 9; an original slip leaves the low byte of the last sprite's
; address in A for the others. If the routine that takes a sprite drops its caller, the original pulls a
; return address out of its own variables and runs astray; here the routine ends.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: nothing. Exit: the address of the thread's 24 bytes.
    %title_at($E0B97A, $E0B97A)
TitlePanelInit:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$000A
    tcd
    tcs
    sep #$20
    jsr.w TitlePanelDraw
    ldx.w #$0018
    lda.b #$00
    jsr.w TitleMemoryTakeFilled
    stx.b fp+3
    lda.b #$08
    jsr.w TitlePaletteTake
    phx
    lda.b #$7E
    xba
    lda.b #$1E
    ldy.w #$5180
    jsr.w TitlePaletteLoad
    plx
    jsr.w TitlePaletteSend
    ldx.b fp+3
    sta.w title_tile_groups,x
    sta.b fp+5
    lda.b #$09
    sta.b fp+1
    stz.b fp+7
    stz.b fp+8
.L1:
    stx.b fp+9
    jsr.w TitleSpriteTake
    lda.b fp+5
    sta.w title_record_head+1,x
    stz.w title_record_head+3,x
    txy
    ldx.b fp+7
    lda.l title_panel_sprite_places,x
    inx
    clc
    adc.b #$86
    sta.w title_record_head+2,y
    lda.l title_panel_sprite_places,x
    rep #$20
    and.w #$00FF
    inx
    clc
    adc.w #$0060
    sta.w title_record_head+4,y
    stx.b fp+7
    ldx.b fp+9
    tya
    sta.w title_record_head,x
    inx
    inx
    sep #$20
    dec.b fp+1
    bne .L1
    ldx.b fp+3
    rep #$20
    tsc
    clc
    adc.w #$000A
    tcs
    plp
    pld
    rts

; @routine E0:BA01 TitlePanelRun
; WHAT IT DOES: Keeps the panel's sprites moving.
; HOW: A step, then the wait the step has asked for, over and over.
; WAITS: for ever, 8 or 16 frames each time round.
; Entry: the address of the thread's 24 bytes. Exit: none.
    %title_at($E0BA01, $E0BA01)
TitlePanelRun:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    stx.b fp+1
.L1:
    ldx.b fp+1
    jsr.w TitlePanelStep
    ldx.b fp+1
    ldy.w title_panel_delay,x
    tyx
    jsr.w TitleThreadWait
    bra .L1

; @routine E0:BA1C TitlePanelRunTail
; WHAT IT DOES: Nothing: the end of TitlePanelRun, which its endless loop never reaches.
; HOW: The original pulls the saved registers here and returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0BA1C, $E0BA1C)
TitlePanelRunTail:
    pla
    pla
    plp
    pld
    rts

; @routine E0:BA21 TitlePanelStep
; WHAT IT DOES: Shows the next of the four frames of the panel's sprites.
; HOW: After the last frame it starts again and lets chance choose how fast the next round goes: 8 frames
; a step in one of four cases, else 16. A table gives each frame's first tile; the nine sprites have tiles
; that follow each other.
; WAITS: no.
; Entry: the address of the thread's 24 bytes. Exit: nothing.
    %title_at($E0BA21, $E0BA21)
TitlePanelStep:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    stx.b fp+3
    lda.w title_panel_frame,x
    inc a
    cmp.w #$0004
    bcc .L2
    lda.w #$0004
    jsr.w TitleRandomBelow
    tax
    beq .L1
    lda.w #$0008
.L1:
    clc
    adc.w #$0008
    ldx.b fp+3
    sta.w title_panel_delay,x
    lda.w #$0000
.L2:
    sta.w title_panel_frame,x
    tax
    lda.w #$0009
    sta.b fp+1
    lda.l title_panel_frame_tiles,x
    and.w #$00FF
    ldx.b fp+3
.L3:
    ldy.w title_record_head,x
    sta.w title_record_head+6,y
    phx
    pha
    tyx
    jsr.w TitleSpriteDraw
    pla
    plx
    inc a
    inx
    inx
    dec.b fp+1
    bne .L3
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:BA7F TitlePanelDraw
; WHAT IT DOES: Puts the panel's picture on layer 3.
; HOW: 512 tiles from $7E:2000 go to video memory and three colors from $7E:5150 to a free palette. The
; tilemap is two screens wide. Its first 14 lines have 32 tiles each: 16 that go on from line to line, and
; beside them the 16 that lie 256 tiles further on. The rest is tile $10F. The layer is moved so that the
; picture begins 56 lines down.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: nothing. Exit: nothing.
    %title_at($E0BA7F, $E0BA7F)
TitlePanelDraw:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0008
    tcd
    tcs
    lda.w #$0049
    ldx.w #$0200
    jsr.w TitleTilesOpen
    stx.b fp+7
    lda.w #$0001
    jsr.w TitleTransferTake
    lda.b fp+7
    sta.w title_record_head+10,x
    lda.w #$2000
    sta.w title_record_head+2,x
    lda.w #$1000
    sta.w title_record_head+5,x
    sep #$20
    lda.b #$7E
    sta.w title_record_head+4,x
    rep #$20
    jsr.w TitleTransferAsk
    lda.w #$0001
    jsr.w TitleTransferTake
    lda.b fp+7
    clc
    adc.w #$0800
    sta.w title_record_head+10,x
    lda.w #$3000
    sta.w title_record_head+2,x
    lda.w #$1000
    sta.w title_record_head+5,x
    sep #$20
    lda.b #$7E
    sta.w title_record_head+4,x
    jsr.w TitleTransferAsk
    lda.b #$00
    jsr.w TitlePaletteTake
    phx
    lda.b #$7E
    xba
    lda.b #$12
    ldy.w #$5150
    jsr.w TitlePaletteLoad
    plx
    jsr.w TitlePaletteSend
    asl a
    asl a
    ora.b #$20
    xba
    lda.b #$00
    rep #$20
    sta.b fp+5
    lda.w #$0019
    jsr.w TitleTilemapOpen
    stx.b fp+3
    lda.w #$000E
    sta.b fp+1
.L1:
    ldy.w #$0010
    lda.b fp+5
.L2:
    sta.w title_record_head,x
    eor.w #$0100
    sta.w title_area_number_2,x
    eor.w #$0100
    inx
    inx
    inc a
    dey
    bne .L2
    sta.b fp+5
    clc
    txa
    adc.w #$0020
    tax
    dec.b fp+1
    bne .L1
    ldy.w #$0640
    lda.w #$210F
.L3:
    sta.w title_record_head,x
    inx
    inx
    dey
    bne .L3
    ldx.b fp+3
    jsr.w TitleTilemapSend
    lda.w #$0012
    jsr.w TitleRegisterTake
    lda.w #$FFC8
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.w #$0011
    jsr.w TitleRegisterTake
    lda.w #$0000
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    tsc
    clc
    adc.w #$0008
    tcs
    plp
    pld
    rts
