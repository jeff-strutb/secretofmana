; The band of lines in the middle of the intro's screen in which the picture shows.

; @routine E0:CE6B TitleIntroBandSet
; WHAT IT DOES: Shows the picture and the sprites only in a band of lines around a centre.
; HOW: Writes a table for a transfer line by line to the register that switches the layers on: lines above
; the band without them, the band's lines with them, then to the end without them. A stretch of $80 lines or
; more takes two entries. The entries are put off to the vertical blank as small copies. If the band starts
; at line 0 the first part is left out and the layers stay on. A band that reaches line $DF loses one line.
; The register's own copy is kept in step. The first call starts the transfer. The original also hands back
; the band's end in Y.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: the band's height, its centre line. Exit: the band's first line.
    %title_at($E0CE6B, $E0CE6B)
TitleIntroBandSet:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0008
    tcd
    tcs
    tya
    asl a
    tay
    stx.b fp+5
    sec
    sbc.b fp+5
    bcs .L1
    lda.w #$0000
.L1:
    lsr a
    sta.b fp+1
    tya
    clc
    adc.b fp+5
    cmp.w #$01C0
    bcc .L2
    lda.w #$01BF
.L2:
    lsr a
    sta.b fp+3
    sec
    sbc.b fp+1
    sta.b fp+5
    lda.w #$002C
    jsr.w TitleRegisterTake
    stx.b fp+7
    ldy.w title_intro_band
    sep #$20
    lda.b fp+1
    beq .L4
    cmp.b #$80
    bcc .L3
    phy
    lda.w title_record_head+2,x
    and.b #$EE
    pha
    jsr.w TitleCopyTake
    lda.b #$7F
    sta.w title_record_head+5,x
    pla
    sta.w title_record_head+6,x
    lda.b #$02
    sta.w title_record_head+4,x
    rep #$20
    lda.b 1,s
    sta.w title_record_head+1,x
    sep #$20
    jsr.w TitleCopyQueue
    ldx.b fp+7
    ply
    iny
    iny
    lda.b fp+1
    sec
    sbc.b #$7F
.L3:
    phy
    pha
    lda.w title_record_head+2,x
    and.b #$EE
    pha
    sta.w title_record_head+2,x
    jsr.w TitleCopyTake
    pla
    sta.w title_record_head+6,x
    pla
    sta.w title_record_head+5,x
    lda.b #$02
    sta.w title_record_head+4,x
    rep #$20
    lda.b 1,s
    sta.w title_record_head+1,x
    sep #$20
    jsr.w TitleCopyQueue
    ldx.b fp+7
    ply
    iny
    iny
    lda.b fp+3
    cmp.b #$DF
    bcc .L5
    lda.b fp+5
    beq .L5
    dec.b fp+5
    dec.b fp+3
    bra .L5
.L4:
    lda.w title_record_head+2,x
    ora.b #$11
    sta.w title_record_head+2,x
.L5:
    lda.b fp+5
    beq .L7
    cmp.b #$80
    bcc .L6
    phy
    lda.w title_record_head+2,x
    ora.b #$11
    pha
    jsr.w TitleCopyTake
    pla
    sta.w title_record_head+6,x
    lda.b #$7F
    sta.w title_record_head+5,x
    lda.b #$02
    sta.w title_record_head+4,x
    rep #$20
    lda.b 1,s
    sta.w title_record_head+1,x
    sep #$20
    jsr.w TitleCopyQueue
    ldx.b fp+7
    ply
    iny
    iny
    lda.b fp+5
    sec
    sbc.b #$7F
.L6:
    phy
    pha
    lda.w title_record_head+2,x
    ora.b #$11
    pha
    jsr.w TitleCopyTake
    pla
    sta.w title_record_head+6,x
    pla
    sta.w title_record_head+5,x
    lda.b #$02
    sta.w title_record_head+4,x
    rep #$20
    lda.b 1,s
    sta.w title_record_head+1,x
    sep #$20
    jsr.w TitleCopyQueue
    ply
    iny
    iny
.L7:
    phy
    jsr.w TitleCopyTake
    ldy.b fp+7
    lda.b #$01
    sta.w title_record_head+5,x
    lda.w title_record_head+2,y
    sta.w title_record_head+6,x
    stz.w title_record_head+7,x
    lda.b #$03
    sta.w title_record_head+4,x
    rep #$20
    lda.b 1,s
    sta.w title_record_head+1,x
    sep #$20
    jsr.w TitleCopyQueue
    ply
    ldx.b fp+7
    jsr.w TitleRegisterQueue
    ldx.w title_intro_band_transfer
    bne .L8
    rep #$20
    lda.w #$0005
    jsr.w TitleTransferTake
    stx.w title_intro_band_transfer
    lda.w title_intro_band
    sta.w title_record_head+2,x
    sep #$20
    lda.b #$00
    sta.w title_record_head,x
    lda.b #$2C
    sta.w title_record_head+1,x
    lda.b #$7F
    sta.w title_record_head+4,x
    jsr.w TitleTransferAsk
.L8:
    ldx.b fp+1
    ldy.b fp+3
    rep #$20
    tsc
    clc
    adc.w #$0008
    tcs
    plp
    pld
    rts

; @routine E0:D2FC TitleIntroBandOpen
; WHAT IT DOES: Starts the prologue's text and opens the picture's band to 64 lines.
; HOW: Sets the picture's scroll, starts the text's thread and keeps its number, then makes the band two
; lines higher every three frames.
; WAITS: for frames, through TitleIntroWait.
; Entry: X, which is not used. Exit: A's low byte 0 if the intro was broken off; X as the wait left it, or
; the height it stopped at.
    %title_at($E0D2FC, $E0D2FC)
TitleIntroBandOpen:
    phd
    php
    rep #$30
    phb
    phx
    tsc
    tcd
    sep #$20
    lda.b #$0E
    jsr.w TitleRegisterTake
if !JP == 0
    lda.b #$2F
else
    lda.b #$3F
endif
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    ldx.w #ver($5EA0,$5EB1)
    lda.b #$7E
    jsr.w TitleThreadStart
    sta.w title_intro_text
    ldx.w #$0000
    stx.b fp+2
.L1:
    ldx.b fp+2
    inx
    inx
    cpx.w #$0040
    beq .L2
    bcs .L3
.L2:
    stx.b fp+2
    ldy.w #$0070
    jsr.w TitleIntroBandSet
    ldx.w #$0003
    jsr.w TitleIntroWait
    cmp.b #$00
    bne .L1
.L3:
    sta.b 3,s
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:D348 TitleIntroScroll
; WHAT IT DOES: Moves the picture slowly to its last place in the band.
; HOW: One line every eight frames on layer 1's scroll, a word, until it is -16 (US) or -8 (Japan).
; WAITS: for frames, through TitleIntroWait.
; Entry: nothing. Exit: A 0 if the intro was broken off, else not; X the scroll's record, or as the wait left
; it.
    %title_at($E0D348, $E0D348)
TitleIntroScroll:
    phd
    php
    rep #$30
.L1:
    lda.w #$000E
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    dec a
    sta.w title_record_head+2,x
    pha
    jsr.w TitleRegisterQueue
    pla
    cmp.w #ver($FFF0,$FFF8)
    beq .L2
    ldx.w #$0008
    jsr.w TitleIntroWait
    and.w #$00FF
    bne .L1
    lda.w #$0080
.L2:
    eor.w #$0080
    plp
    pld
    rts

; @routine E0:D377 TitleIntroBandWiden
; WHAT IT DOES: Opens the picture's band from 64 lines to nearly the whole screen.
; HOW: One line more every three frames, until the band starts at line 16 (US) or 8 (Japan).
; WAITS: for frames, through TitleIntroWait.
; Entry: X, which is not used. Exit: A's low byte 0 if the intro was broken off, else 1 with the band's first
; line in X.
    %title_at($E0D377, $E0D377)
TitleIntroBandWiden:
    phd
    php
    rep #$30
    phb
    phx
    tsc
    tcd
    sep #$20
    ldx.w #$0040
    stx.b fp+2
.L1:
    ldx.b fp+2
    inx
    stx.b fp+2
    ldy.w #$0070
    jsr.w TitleIntroBandSet
    lda.b #$01
    cpx.w #ver($0010,$0008)
    beq .L2
    ldx.w #$0003
    jsr.w TitleIntroWait
    cmp.b #$00
    bne .L1
.L2:
    sta.b 3,s
    pla
    pla
    pla
    plp
    pld
    rts
