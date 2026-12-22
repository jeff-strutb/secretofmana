; Lines the intro writes into its text layer by itself, and the end of the thread with the makers' names.

; @routine E0:8E94 TitleMakersThreadEnd
; WHAT IT DOES: What the thread with the makers' names does when it is ended: gives back what it held.
; HOW: TitleMakersTablesStop does it. The program's table of threads names this routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E08E94, $E08E94)
TitleMakersThreadEnd:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    jsr.w TitleMakersTablesStop
    plb
    plp
    pld
    rtl

; @routine E0:8EA6 TitleNoticeWrongConsole
; WHAT IT DOES: Writes the three lines that say the game is not made for this console.
; HOW: The texts follow one another, so each call goes on where the last one stopped. They go to lines 15,
; 17 and 19.
; WAITS: no.
; Entry: the text layer's buffer in bank 7F. Exit: nothing.
    %title_at($E08EA6, $E08EA6)
TitleNoticeWrongConsole:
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
    txa
    sta.b fp+1
    clc
    adc.w #$03C0
    tay
    ldx.w #ver($0215,$0226)
    jsr.w TitleTextWriteLine
    lda.b fp+1
    clc
    adc.w #$0440
    tay
    jsr.w TitleTextWriteLine
    lda.b fp+1
    clc
    adc.w #$04C0
    tay
    jsr.w TitleTextWriteLine
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:8EE0 TitleNoticeAdapter
; WHAT IT DOES: Writes the line about an error of the multi player adapter, or a blank line over it.
; HOW: Line 15 of the buffer gets the one text or the other.
; WAITS: no.
; Entry: anything but 0 for the message, 0 for the blank line; the text layer's buffer. Exit: nothing.
    %title_at($E08EE0, $E08EE0)
TitleNoticeAdapter:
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
    txy
    ldx.w #ver($01A2,$0195)
    and.w #$00FF
    bne .L1
    ldx.w #ver($019E,$0191)
.L1:
    clc
    tya
    adc.w #$03C0
    tay
    jsr.w TitleTextWriteLine
    plb
    plp
    pld
    rts
