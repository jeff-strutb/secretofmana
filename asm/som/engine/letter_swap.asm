; Two tiles of the text's letters that look different for about a second.

; @routine C2:CFB8 ScreenSwapLetters
; WHAT IT DOES: Shows two of the third layer's tiles with other pictures for 64 frames.
; HOW: Puts the other pictures into the video memory, counts 64 vertical blanks and puts the usual ones
; back.
; WAITS: for 66 vertical blanks, each until the interrupt has cleared bit 1 of $EC.
; Entry: nothing. Exit: a word whose high byte is $80.
    %at($C2CFB8, $C2CFB8)
ScreenSwapLetters:
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    lda.b #$01
    jsr.w ScreenSendLetters
    lda.b #$40
.L1:
    xba
    jsr.w ScreenWaitBlank
    xba
    dec a
    bne .L1
    lda.b #$00
    jsr.w ScreenSendLetters
    plb
    rtl

; @routine C2:CFD5 ScreenWaitBlank
; WHAT IT DOES: Waits for the next vertical blank.
; HOW: Sets bit 1 of $EC, which the interrupt clears.
; WAITS: until the interrupt has cleared bit 1 of $EC.
; Entry: nothing. Exit: nothing.
    %at($C2CFD5, $C2CFD5)
ScreenWaitBlank:
    sep #$20
    lda.b #$02
    sta.b blank_wanted
.L1:
    bit.b blank_wanted
    bne .L1
    rts

; @routine C2:CFE0 ScreenSendLetters
; WHAT IT DOES: Sends one of two sets of pictures for tiles $17 and $28 of the third layer.
; HOW: 16 bytes each through channel 7 in the vertical blank: with bit 0 of the parameter two tiles that
; follow each other at C2:D057, else the usual ones from D2:7FF0 and D2:8100.
; WAITS: until the interrupt has cleared bit 1 of $EC.
; Entry: which set. Exit: a word whose high byte is $80.
    %at($C2CFE0, $C2CFE0)
ScreenSendLetters:
    xba
    jsr.w ScreenWaitBlank
    lda.b #$80
    sta.w VMAIN
    rep #$10
    ldy.w #$1801
    sty.w DMAP7
    xba
    lsr a
    bcs .L1
    ldy.w #$40B8
    sty.w VMADDL
    ldy.w #$7FF0
    sty.w A1T7L
    lda.b #$D2
    sta.w A1B7
    ldy.w #$0010
    sty.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldy.w #$4140
    sty.w VMADDL
    ldy.w #$8100
    sty.w A1T7L
    ldy.w #$0010
    sty.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts
.L1:
    ldy.w #$40B8
    sty.w VMADDL
    ldy.w #$D057
    sty.w A1T7L
    lda.b #$02
    sta.w A1B7
    ldy.w #$0010
    sty.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldy.w #$4140
    sty.w VMADDL
    ldy.w #$0010
    sty.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts
