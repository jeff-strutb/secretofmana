; The threads that write the prologue and the makers' names into the intro's text layer.

; @routine E0:8820 TitleTextWriteLine
; WHAT IT DOES: Writes one line of text, 32 columns, into a tilemap's buffer.
; HOW: A line of text is the number of blanks before it, the letters, and a 0. The letters are tile numbers;
; a space becomes tile $60, and the rest of the line is filled with it. A 0 where the number of blanks should
; be is the end of the texts.
; WAITS: no.
; Entry: the text's offset, the place in bank 7F. Exit: the offset of the next line of text, or 0 at the end.
    %title_at($E08820, $E08820)
TitleTextWriteLine:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    lda.l title_texts,x
    beq .L6
    sta.b fp+1
    sta.b fp+2
    lda.b #$60
.L1:
    sta.w title_record_head,y
    iny
    iny
    dec.b fp+1
    bne .L1
.L2:
    inx
    lda.l title_texts,x
    beq .L4
    cmp.b #$20
    bne .L3
    lda.b #$60
.L3:
    sta.w title_record_head,y
    iny
    iny
    inc.b fp+2
    bra .L2
.L4:
    inx
.L5:
    lda.b fp+2
    cmp.b #$20
    bcs .L7
    lda.b #$60
    sta.w title_record_head,y
    iny
    iny
    inc.b fp+2
    bra .L5
.L6:
    ldx.w #$0000
.L7:
    pla
    pla
    plp
    pld
    rts

; @routine E0:8B00 TitleTextWait
; WHAT IT DOES: Waits a number of frames, and before that for as long as the adapter for more controllers is
; on the first port.
; HOW: Asks for the ports' state over and over; the interrupt changes it. Then the thread gives way for the
; frames.
; WAITS: for the adapter to be gone, then the frames.
; Entry: how many frames. Exit: nothing.
    %title_at($E08B00, $E08B00)
TitleTextWait:
    phd
    php
    rep #$30
    sep #$20
    phx
.L1:
    jsr.w TitlePadAdapters
    and.b #$40
    bne .L1
    plx
    jsr.w TitleThreadWait
    plp
    pld
    rts

; @routine E0:8BA5 TitlePrologueScrollLine
; WHAT IT DOES: Moves the prologue's text up by one line, and fades the strip near the top in or out when its
; time has come.
; HOW: Counts the lines. As a rule the text goes a dot every eight frames. From line 38 to 42 the strip fades
; in instead, with the text moving on: 32 steps of two frames, a dot every fourth. Once its second color is
; full, the strip is only switched over to stand without the fading, and the text goes on as before. At line
; 43 it is switched back and fades out in the same way. The line of text the strip shows is made blank before
; the one and after the other.
; WAITS: 65 or 66 frames, and as TitleTextWait does.
; Entry: the text layer's buffer in bank 7F. Exit: nothing.
    %title_at($E08BA5, $E08BA5)
TitlePrologueScrollLine:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    sep #$20
    stx.b fp+3
    lda.w title_prologue_line
    inc a
    sta.w title_prologue_line
    cmp.b #$26
    bcc .L2
    cmp.b #$2B
    bcc .L4
    bne .L2
    jmp.w .L7
.L1:
    sep #$20
    ldx.w title_text_edges
    lda.b #$FF
    sta.w title_record_head+3,x
    ldx.w title_text_layers
    stz.w title_record_head+3,x
.L2:
    rep #$20
    ldx.w #$0001
    jsr.w TitleTextWait
    lda.w #$FFF8
    sta.w title_scroll_3
.L3:
    ldx.w #$0008
    jsr.w TitleTextWait
    inc.w title_scroll_3
    bne .L3
    jmp.w .L10
.L4:
    rep #$20
    ldx.w title_text_colors_2
    lda.w title_record_head+4,x
    cmp.l title_text_fade_2+62
    beq .L1
    lda.b fp+3
    clc
    adc.w #$0080
    tay
    ldx.w #ver($01A0,$0193)
    jsr.w TitleTextWriteLine
    ldx.w #$0001
    jsr.w TitleTextWait
    lda.w #$FFF8
    sta.w title_scroll_3
    lda.w #$0020
    sta.b fp+1
    stz.b fp+5
.L5:
    ldx.w #$0002
    jsr.w TitleTextWait
    ldx.b fp+5
    jsr.w TitlePrologueStripColors
    inx
    inx
    stx.b fp+5
    lda.b fp+1
    and.w #$0003
    dec a
    bne .L6
    inc.w title_scroll_3
.L6:
    dec.b fp+1
    bne .L5
    bra .L10
.L7:
    ldx.w title_text_edges
    stz.w title_record_head+3,x
    ldx.w title_text_layers
    lda.b #$02
    sta.w title_record_head+3,x
    rep #$20
    ldx.w #$0001
    jsr.w TitleTextWait
    lda.w #$FFF8
    sta.w title_scroll_3
    ldx.w #$0001
    jsr.w TitleTextWait
    lda.w #$FFF8
    sta.w title_scroll_3
    lda.w #$0020
    sta.b fp+1
    asl a
    sta.b fp+5
.L8:
    ldx.w #$0002
    jsr.w TitleTextWait
    ldx.b fp+5
    dex
    dex
    jsr.w TitlePrologueStripColors
    stx.b fp+5
    lda.b fp+1
    and.w #$0003
    dec a
    bne .L9
    inc.w title_scroll_3
.L9:
    dec.b fp+1
    bne .L8
    lda.b fp+3
    clc
    adc.w #$0080
    tay
    ldx.w #ver($019E,$0191)
    jsr.w TitleTextWriteLine
.L10:
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine E0:8D1A TitlePrologueThread
; WHAT IT DOES: The thread that rolls the prologue over the intro's picture. The program starts it from its
; table of threads.
; HOW: Tells the thread that started it, whose answer has the text layer's buffer. Then line by line: the
; eight lines of text in the buffer move up by one, a new one comes in below them, where it cannot be seen
; yet, the buffer is sent, and the scroll brings it up. At the texts' end it undoes the screen's settings and
; says so with a message of kind 2.
; WAITS: for the answer, and for frames.
; Entry: nothing. Exit: nothing.
    %title_at($E08D1A, $E08D1A)
TitlePrologueThread:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0005
    tcd
    tcs
    sep #$20
    stz.w title_prologue_line
    jsr.w TitleThreadParent
    sta.b fp+1
    jsr.w TitleMessageTake
    lda.b #$01
    sta.w title_record_head+3,x
    lda.b fp+1
    jsr.w TitleMessageSend
    jsr.w TitleMessageWait
    rep #$20
    lda.w title_record_head+4,x
    sta.b fp+2
    jsr.w TitleMessageGive
    jsr.w TitlePrologueTablesStart
    ldx.w #$0000
    stx.b fp+4
.L1:
    lda.b fp+2
    clc
    adc.w #$0480
    tay
    lda.b fp+2
    clc
    adc.w #$04C0
    tax
    lda.w #$0200
    jsr.w TitleMemoryCopyUp
    ldx.b fp+2
    jsr.w TitleTilemapSend
    lda.b fp+2
    clc
    adc.w #$0680
    tay
    ldx.b fp+4
    jsr.w TitleTextWriteLine
    stx.b fp+4
    ldx.b fp+2
    jsr.w TitlePrologueScrollLine
    lda.b fp+4
    bne .L1
    ldx.b fp+2
    jsr.w TitleTilemapSend
    jsr.w TitlePrologueTablesStop
    jsr.w TitleMessageTake
    lda.w #$0002
    sta.w title_record_head+3,x
    lda.b fp+1
    jsr.w TitleMessageSend
    tsc
    clc
    adc.w #$0005
    tcs
    plp
    pld
    rtl

; @routine E0:8DA0 TitlePrologueThreadEnd
; WHAT IT DOES: What the prologue's thread does when it is ended: undoes the screen's settings.
; HOW: TitlePrologueTablesStop does it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E08DA0, $E08DA0)
TitlePrologueThreadEnd:
    phd
    php
    rep #$30
    sep #$20
    jsr.w TitlePrologueTablesStop
    plp
    pld
    rts

; @routine E0:8DCD TitleMakersThread
; WHAT IT DOES: The thread that shows the names of the game's makers, one line after the other. The program
; starts it from its table of threads.
; HOW: Tells the thread that started it, whose answer has the text layer's buffer. After a second each line
; of text goes to the same place, fades in over 31 frames, stays for 240 frames (180 in the Japanese version)
; and fades out. At the end the place is made blank, the colors' transfers end, and a message of kind 2 says
; so.
; WAITS: for the answer, and for frames.
; Entry: nothing. Exit: nothing.
    %title_at($E08DCD, $E08DCD)
TitleMakersThread:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0009
    tcd
    tcs
    sep #$20
    jsr.w TitleThreadParent
    sta.b fp+1
    jsr.w TitleMessageTake
    lda.b #$01
    sta.w title_record_head+3,x
    lda.b fp+1
    jsr.w TitleMessageSend
    jsr.w TitleMessageWait
    rep #$20
    lda.w title_record_head+4,x
    sta.b fp+2
    clc
    adc.w #$0440
    sta.b fp+4
    jsr.w TitleMessageGive
    ldx.w #$003C
    jsr.w TitleTextWait
    jsr.w TitleMakersTablesStart
    sep #$20
    ldx.w #ver($01BE,$01B1)
    stx.b fp+8
.L1:
    ldy.b fp+4
    jsr.w TitleTextWriteLine
    cpx.w #$0000
    beq .L4
    stx.b fp+8
    ldx.b fp+2
    jsr.w TitleTilemapSend
    lda.b #$1F
    sta.b fp+6
.L2:
    ldx.w #$0001
    jsr.w TitleTextWait
    lda.b #$20
    sec
    sbc.b fp+6
    asl a
    rep #$20
    and.w #$00FF
    tax
    jsr.w TitleMakersLineColors
    sep #$20
    dec.b fp+6
    bne .L2
    ldx.w #ver($00F0,$00B4)
    jsr.w TitleTextWait
    lda.b #$1F
    sta.b fp+6
.L3:
    ldx.w #$0001
    jsr.w TitleTextWait
    lda.b fp+6
    dec a
    asl a
    rep #$20
    and.w #$00FF
    tax
    jsr.w TitleMakersLineColors
    sep #$20
    dec.b fp+6
    bne .L3
    ldx.b fp+8
    bne .L1
.L4:
    ldx.w #ver($019E,$0191)
    ldy.b fp+4
    jsr.w TitleTextWriteLine
    ldx.b fp+2
    jsr.w TitleTilemapSend
    ldx.w #$0001
    jsr.w TitleTextWait
    jsr.w TitleMakersTablesStop
    jsr.w TitleMessageTake
    lda.b #$02
    sta.w title_record_head+3,x
    lda.b fp+1
    jsr.w TitleMessageSend
    rep #$20
    tsc
    clc
    adc.w #$0009
    tcs
    plp
    pld
    rtl
