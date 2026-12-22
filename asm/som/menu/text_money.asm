; The line of text that says how much money the party has.

; @routine C0:1999 TextPrepareMoney
; WHAT IT DOES: Makes the party's money a line of text and points the text at it.
; HOW: Copies the amount to where it is turned into digits, writes the digits as
; characters at choice_windows, and sets the text pointer there.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01999, $C01CBD)
TextPrepareMoney:
    ldy.w #$0000
    lda.b #$04
    ldx.w #$0000
.L1:
    xba
    lda.w party_money,x
    sta.w number_digits,y
    inx
    iny
    xba
    dec a
    bne .L1
    jsl TextMakeDigits
    jsr.w TextMoneyDigits
    rep #$20
    lda.w #$A1E0
    sta.l bank0(text_pointer)
    sep #$20
    lda.b #$7E
    sta.l bank0(text_bank)
    rts

; @routine C0:19C7 TextMoneyDigits
; WHAT IT DOES: Writes the seven digits of an amount as text, with the word for the
; money behind them.
; HOW: Zeros in front of the number become blanks, all but the last digit. A
; Japanese digit takes two bytes, the first of which chooses its page of the
; font. The word is copied with its end byte.
; WAITS: no.
; Entry: the digits at number_digits. Exit: nothing.
    %at($C019C7, $C01CEB)
TextMoneyDigits:
    ldy.w #$0000
    ldx.w #$0000
    lda.b #$06
.L1:
    xba
    lda.w number_digits,y
    iny
    cmp.b #$00
    bne .L2
if !JP == 0
    lda.b #$80
else
    lda.b #$FF
endif
    sta.w choice_windows,x
    inx
    xba
    dec a
    bne .L1
    iny
    xba
.L2:
    xba
    dey
    inc a
.L3:
    xba
if !JP
    lda.b #$60
    sta.w choice_windows,x
    inx
endif
    lda.w number_digits,y
    iny
    clc
if !JP == 0
    adc.b #$B5
else
    adc.b #$80
endif
    sta.w choice_windows,x
    inx
    xba
    dec a
    bne .L3
    stz.w choice_windows,x
    txy
    ldx.w #$0000
.L4:
    lda.l money_word,x
    sta.w choice_windows,y
    php
    inx
    iny
    plp
    bne .L4
    rts
