; The packed picture as a whole: line by line of squares, in step with the thread that wants it.

; @routine E0:9FA4 TitlePictureAskLine
; WHAT IT DOES: Tells the thread that wants the picture which line of squares comes next, and hears whether
; to go on as before.
; HOW: Sends a message of kind 3 with the line's number and takes the answer. If its kind (with the byte
; after it) is not 0, the colors are made and sent again and the picture's tiles are handed out afresh,
; passing over the 64 of each line that is done. The hardware multiplies the line's double by 32.
; WAITS: for the answer.
; Entry: the line's number, the number of the other thread. Exit: nothing.
    %title_at($E09FA4, $E09FA4)
TitlePictureAskLine:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0002
    tcd
    tcs
    lda.b 3,s
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    rep #$20
    sta.b fp+3
    stx.b fp+1
    jsr.w TitleMessageTake
    lda.w #$0003
    sta.w title_record_head+3,x
    lda.b fp+3
    sta.w title_record_head+4,x
    lda.b fp+1
    jsr.w TitleMessageSend
    jsr.w TitleMessageWait
    lda.w title_record_head+3,x
    beq .L1
    phx
    jsr.w TitleScenerySendColors
    lda.b fp+3
    asl a
    php
    sei
    sep #$20
    xba
    lda.b #$20
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    plp
    tax
    jsr.w TitleSceneryRenewTiles
    plx
.L1:
    jsr.w TitleMessageGive
    plb
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:A009 TitlePictureUnpack
; WHAT IT DOES: Unpacks the whole picture and sends its tiles.
; HOW: 12 lines of 16 squares, in Japan 13. Before each line the thread that wants the picture is told. The
; first number of the light starts from the high byte of the thread's word, which the caller has filled
; from the picture's table; the two of the colors start from 0.
; WAITS: for the other thread's answer before each line.
; Entry: the other thread's number in the low byte and the first light in the high byte, the place in bank
; 7F of the reader of the packed bits. Exit: X as the last tile's sending leaves it.
    %title_at($E0A009, $E0A009)
TitlePictureUnpack:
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
    lda.b #$00
    pha
    plb
    pla
    rep #$20
    sta.b fp+5
    stx.w title_picture_reader
    xba
    and.w #$00FF
    sta.w title_picture_light
    stz.w title_picture_blue
    stz.w title_picture_red
    stz.b fp+3
    lda.w #$0000
.L1:
    ldx.b fp+5
    jsr.w TitlePictureAskLine
    lda.w #$0010
    sta.b fp+1
.L2:
    jsr.w TitleSquareUnpack
    jsr.w TitleSquareDraw
    dec.b fp+1
    bne .L2
    lda.b fp+3
    inc a
    sta.b fp+3
    cmp.w #ver($000C,$000D)
    bne .L1
    plb
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts
