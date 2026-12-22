; Whole screens of the title program: the picture, the intro's text screens, and what goes with them.

; @routine E0:CA41 TitlePictureThread
; WHAT IT DOES: The thread that puts up the picture on layer 1 and lets it come out of the dark. The program
; starts it from its table of threads.
; HOW: Draws it, then stays in TitlePictureLighten for good.
; WAITS: for ever, frame by frame.
; Entry: nothing. Exit: none.
    %title_at($E0CA41, $E0CA41)
TitlePictureThread:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    jsr.w TitlePictureStart
    jsr.w TitlePictureLighten

; @routine E0:CA56 TitlePictureThreadEnd
; WHAT IT DOES: What the picture's thread does when it is ended: nothing.
; HOW: Returns. The table of threads names it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0CA56, $E0CA56)
TitlePictureThreadEnd:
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

; @routine E0:CA65 TitlePictureDraw
; WHAT IT DOES: Loads the picture's tiles and colors and lays its tilemap on layer 1.
; HOW: 17 tiles from $7E:57C0 go to video memory, 15 colors from $7E:51A0 to a free palette, and the 29 lines
; of tile numbers become a tilemap with that palette and priority.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: nothing. Exit: nothing.
    %title_at($E0CA65, $E0CA65)
TitlePictureDraw:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$000A
    tcd
    tcs
    lda.w #$0042
    ldx.w #$0011
    jsr.w TitleTilesOpen
    stx.b fp+7
    lda.w #$0001
    jsr.w TitleTransferTake
    lda.b fp+7
    sta.w title_record_head+10,x
    lda.w #$57C0
    sta.w title_record_head+2,x
    lda.w #$0220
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
    lda.b #$1E
    ldy.w #$51A0
    jsr.w TitlePaletteLoad
    plx
    jsr.w TitlePaletteSend
    asl a
    asl a
    ora.b #$20
    sta.b fp+6
    rep #$20
    lda.w #$0010
    jsr.w TitleTilemapOpen
    stx.b fp+3
    txy
    ldx.w #$0000
    sep #$20
    lda.b #$1D
    sta.b fp+1
.L1:
    lda.b #$20
    sta.b fp+9
    lda.b fp+5
.L2:
    lda.l title_picture_screen,x
    inx
    sta.w title_record_head,y
    iny
    lda.b fp+6
    sta.w title_record_head,y
    iny
    dec.b fp+9
    bne .L2
    dec.b fp+1
    bne .L1
    ldx.b fp+3
    jsr.w TitleTilemapSend
    rep #$20
    tsc
    clc
    adc.w #$000A
    tcs
    plp
    pld
    rts

; @routine E0:CAF8 TitlePictureStart
; WHAT IT DOES: Draws the picture and makes it black.
; HOW: Color math takes the fixed color, all of it, away from layer 1.
; WAITS: only as TitlePictureDraw does.
; Entry: nothing. Exit: nothing.
    %title_at($E0CAF8, $E0CAF8)
TitlePictureStart:
    phd
    php
    rep #$30
    sep #$20
    jsr.w TitlePictureDraw
    lda.b #$30
    jsr.w TitleRegisterTake
    lda.b #$00
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b #$31
    jsr.w TitleRegisterTake
    lda.b #$81
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b #$32
    jsr.w TitleRegisterTake
    lda.b #$FF
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    plp
    pld
    rts

; @routine E0:CB2B TitlePictureLighten
; WHAT IT DOES: Lets the picture come out of the dark after six seconds.
; HOW: Waits 360 frames, then every fourth frame takes one step off the fixed color that is taken away, down
; to none. It never ends: once the color is 0 it goes on looking.
; WAITS: for ever, 4 frames each time round.
; Entry: nothing. Exit: none.
    %title_at($E0CB2B, $E0CB2B)
TitlePictureLighten:
    phd
    php
    rep #$30
    sep #$20
    ldx.w #$0168
    jsr.w TitleThreadWait
.L1:
    lda.b #$32
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    and.b #$1F
    beq .L2
    dec a
    ora.b #$E0
    sta.w title_record_head+2,x
.L2:
    jsr.w TitleRegisterQueue
    ldx.w #$0004
    jsr.w TitleThreadWait
    bra .L1

; @routine E0:CB54 TitlePictureLightenTail
; WHAT IT DOES: Nothing: the end of TitlePictureLighten, which its endless loop never reaches.
; HOW: The original pulls the saved registers here and returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0CB54, $E0CB54)
TitlePictureLightenTail:
    plp
    pld
    rts

; @routine E0:CD82 TitleIntroShowScreen
; WHAT IT DOES: Puts one of the intro's two text screens on layer 1.
; HOW: Lays its 29 lines into the tilemap's buffer and has that sent to video memory. The first is the logo
; with the copyright lines, the second the presenter's name.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: the screen's offset from the first one, 0 or $3A0. Exit: nothing.
    %title_at($E0CD82, $E0CD82)
TitleIntroShowScreen:
    phd
    php
    rep #$30
    phb
    phx
    tsc
    tcd
    sep #$20
    lda.w title_intro_attributes
    sta.b fp+3
    ldy.w title_intro_buffer
    lda.b #$1D
    sta.b fp+2
.L1:
    lda.b #$20
    sta.b fp+1
.L2:
    lda.l title_intro_screens,x
    inx
    sta.w title_record_head,y
    iny
    lda.b fp+3
    sta.w title_record_head,y
    iny
    dec.b fp+1
    bne .L2
    dec.b fp+2
    bne .L1
    ldx.w title_intro_buffer
    jsr.w TitleTilemapSend
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:CDBF TitleIntroScreenInit
; WHAT IT DOES: Gets the intro's text layer ready: letters, colors, tilemap, screen mode, and the memory for
; the table of the picture's band.
; HOW: 128 tiles from $7E:4000 go to video memory, 14 colors from $7E:5120 to a free palette. The tilemap is
; layer 2's; TitleTextTilemapTail puts 192 more bytes behind its 29 lines and loads the sprites' colors. Layer 2 is
; switched on and the screen mode set to 3.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: nothing. Exit: nothing.
    %title_at($E0CDBF, $E0CDBF)
TitleIntroScreenInit:
    phd
    php
    rep #$30
    phb
    phx
    tsc
    tcd
    sep #$20
    lda.b #$46
    ldx.w #$0080
    jsr.w TitleTilesOpen
    lda.b #$46
    jsr.w TitleTileTake
    stx.w title_intro_tiles
    rep #$20
    lda.w #$0001
    jsr.w TitleTransferTake
    lda.w #$4000
    sta.w title_record_head+2,x
    lda.w title_intro_tiles
    sta.w title_record_head+10,x
    lda.w #$1000
    sta.w title_record_head+5,x
    sep #$20
    lda.b #$7E
    sta.w title_record_head+4,x
    jsr.w TitleTransferAsk
    lda.b #$00
    jsr.w TitlePaletteTake
    stx.w title_intro_palette
    lda.b #$7E
    ldy.w #$5120
    xba
    lda.b #$1D
    jsr.w TitlePaletteLoad
    ldx.w title_intro_palette
    jsr.w TitlePaletteSend
    asl a
    asl a
    ora.b #$20
    sta.w title_intro_attributes
    lda.b #$14
    jsr.w TitleTilemapOpen
    stx.w title_intro_buffer
    rep #$20
    lda.w title_intro_buffer
    clc
    adc.w #$0740
    tax
    jsr.w TitleTextTilemapTail
    sep #$20
    lda.b #$2C
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    ora.b #$02
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b #$05
    jsr.w TitleRegisterTake
    lda.b #$03
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    ldx.w #$0009
    lda.b #$00
    jsr.w TitleMemoryTakeFilled
    stx.w title_intro_band
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:CE62 TitleIntroNothing
; WHAT IT DOES: Nothing.
; HOW: Returns. The intro's thread calls it after the screen is ready.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0CE62, $E0CE62)
TitleIntroNothing:
    phd
    php
    rep #$30
    sep #$20
    plp
    pld
    rts

; @routine E0:D445 TitleIntroCheckConsole
; WHAT IT DOES: On a 50 Hz console, says that the game is not made for it and stops there.
; HOW: Bit 4 of STAT78 tells. The screen goes to full brightness, TitleNoticeWrongConsole writes the three lines, and an
; endless loop follows; the interrupts still put the text on the screen.
; WAITS: for ever on a 50 Hz console, else no.
; Entry: nothing. Exit: nothing.
    %title_at($E0D445, $E0D445)
TitleIntroCheckConsole:
    phd
    php
    rep #$30
    sep #$20
    lda.l STAT78
    and.b #$10
    cmp.b #$00
    beq .L2
    lda.b #$00
    jsr.w TitleRegisterTake
    lda.b #$0F
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    ldx.w title_intro_buffer
    jsr.w TitleNoticeWrongConsole
    ldx.w title_intro_buffer
    jsr.w TitleTilemapSend
.L1:
    bra .L1
.L2:
    plp
    pld
    rts

; @routine E0:D52F TitleIntroAdapterLine
; WHAT IT DOES: Shows or takes away the line about an error of the multi player adapter.
; HOW: TitleNoticeAdapter writes it, or a blank one, into the text layer's buffer, which is then sent to video memory.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: anything but 0 to show it, 0 to take it away. Exit: nothing.
    %title_at($E0D52F, $E0D52F)
TitleIntroAdapterLine:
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
    ldx.w title_intro_buffer
    jsr.w TitleNoticeAdapter
    ldx.w title_intro_buffer
    jsr.w TitleTilemapSend
    plb
    plp
    pld
    rts
