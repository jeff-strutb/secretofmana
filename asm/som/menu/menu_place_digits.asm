; A help for the game's makers: the boy's place on the map, shown in digits while a ring is open.

; @routine D0:DE29 MenuShowPlace
; WHAT IT DOES: Shows where on the map the boy stands, if the flag at $CFF5 asks for it.
; HOW: One large sprite, the table's last, is made of four digits: above the column, below the line, each
; two hexadecimal digits counted in squares of 16 dots.
; WAITS: for the vertical blank, if there is something to show.
; Entry: nothing. Exit: nothing.
    %at($D0DE29, $D0DE26)
MenuShowPlace:
    rep #$30
    lda.l show_place_flag
    and.w #$00FF
    beq .L1
    lda.w #$B010
    sta.w sprite_table+508
    lda.w #$3350
    sta.w sprite_table+510
    lda.l object_x
    jsr.w MenuPlaceDigits
    sep #$30
    sta.w ring_icon_list
    sty.w ring_icon_list+1
    rep #$30
    lda.l object_y
    jsr.w MenuPlaceDigits
    sep #$30
    sta.w ring_icon_list+2
    sty.w ring_icon_list+3
    rep #$30
    ldx.w #$0000
    lda.w #$7500
    jsr.w MenuSendDigit
    lda.w #$7510
    jsr.w MenuSendDigit
    lda.w #$7600
    jsr.w MenuSendDigit
    lda.w #$7610
    jsr.w MenuSendDigit
    jsl RingWaitFrameFar
.L1:
    rtl

; @routine D0:DE82 MenuSendDigit
; WHAT IT DOES: Makes the tile of one digit and sends it to video memory.
; HOW: The digit's eight rows lie at D9:FF08. In the tile the ground has color 1 and the digit color 15. A
; transfer through channel 5 follows at once; the screen is not waited for.
; WAITS: no.
; Entry: the tile's place in video memory, which of the digits at $1880. Exit: a word of no meaning, the
; next digit.
    %at($D0DE82, $D0DE7F)
MenuSendDigit:
    phx
    pha
    lda.w ring_icon_list,x
    and.w #$000F
    asl a
    asl a
    asl a
    tax
    ldy.w #$0000
.L1:
    phx
    sep #$20
    lda.l place_digit_pictures,x
    tyx
    sta.l ring_colors_kept+1,x
    sta.l ring_colors_kept+16,x
    sta.l ring_colors_kept+17,x
    lda.b #$FF
    sta.l ring_colors_kept,x
    rep #$20
    plx
    inx
    iny
    iny
    cpy.w #$0010
    bne .L1
    pla
    sep #$10
    sta.w VMADDL
    ldx.b #$01
    stx.w DMAP5
    ldx.b #$18
    stx.w BBAD5
    lda.w #$8100
    sta.w A1T5L
    ldx.b #$7E
    stx.w A1B5
    lda.w #$0020
    sta.w DAS5L
    ldx.b #$20
    stx.w MDMAEN
    rep #$30
    plx
    inx
    rts

; @routine D0:DEE1 MenuPlaceDigits
; WHAT IT DOES: Takes the two digits that count squares of 16 dots out of a place on the map.
; HOW: The high byte, and the word divided by 16; who uses them looks at the lower four bits.
; WAITS: no.
; Entry: the place. Exit: the first digit, the second digit.
    %at($D0DEE1, $D0DEDE)
MenuPlaceDigits:
    rep #$30
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    pla
    xba
    rts

if !JP
; @routine_jp D0:DEE9 MenuPlaceDigitsRest
; WHAT IT DOES: Nothing that is used: what is left of an older copy of MenuPlaceDigits.
; HOW: The original shifts a value, pulls the one that its lost beginning had pushed, and returns. Nothing
; calls it; called, it would take its return address for that value.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0DEE9, $D0DEE9)
MenuPlaceDigitsRest:
    lsr a
    lsr a
    lsr a
    tay
    pla
    xba
    rts
endif

if !JP
; @routine_jp D0:DEF0 MenuPlaceDigitsScrap
; WHAT IT DOES: Nothing that is used: a still shorter end of an older copy of MenuPlaceDigits.
; HOW: As MenuPlaceDigitsRest, with one shift left of it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0DEF0, $D0DEF0)
MenuPlaceDigitsScrap:
    lsr a
    tay
    pla
    xba
    rts
endif
