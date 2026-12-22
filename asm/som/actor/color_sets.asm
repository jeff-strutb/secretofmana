; The 16 sets of 16 colors kept at $0600, and what fills them.

; @routine C2:26AC EffectColorsLoad
; WHAT IT DOES: Puts a list of 16 colors into one of the sets, by transfer.
; HOW: $033F keeps which list each set holds; the table at D0:BB24 has the lists' addresses in bank C2.
; WAITS: no.
; Entry: colors, the list's number; set, the set's. Exit: the low byte of the list's offset in the table.
    %at($C226AC, $C22689)
EffectColorsLoad:
    sep #$20
    sta.w colour_row_palettes,x
    rep #$20
    tay
    txa
    and.w #$000F
    xba
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$0600
    sta.l WMADDL
    tya
    asl a
    tax
    lda.l color_lists,x
    sta.l A1T7L
    lda.w #$0020
    sta.l DAS7L
    sep #$20
    lda.b #$00
    sta.l WMADDH
    lda.b #$00
    sta.l DMAP7
    lda.b #$80
    sta.l BBAD7
    lda.b #$C2
    sta.l A1B7
    lda.b #$80
    sta.l MDMAEN
    rep #$20
    rts

; @routine C2:26F9 EffectColorsSet
; WHAT IT DOES: Puts a list of 16 colors into one of the sets and notes that it is there.
; HOW: $033F keeps which list each set holds; the copy itself is EffectColorsCopy.
; WAITS: no.
; Entry: colors, the list's number; set, the set's. Exit: the list's offset in the table.
    %at($C226F9, $C226D6)
EffectColorsSet:
    sep #$20
    sta.w colour_row_palettes,x
    rep #$20

; @routine C2:2700 EffectColorsCopy
; WHAT IT DOES: Copies a list of 16 colors into one of the sets without noting it.
; HOW: Word by word through two pointers, so that it can be used while a transfer runs.
; WAITS: no.
; Entry: colors, the list's number; set, the set's. Exit: the list's offset in the table.
    %at($C22700, $C226DD)
EffectColorsCopy:
    tay
    txa
    and.w #$000F
    xba
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$0600
    sta.b actor_source
    lda.w #$C200
    sta.b actor_script+1
    tya
    asl a
    tax
    lda.l color_lists,x
    sta.b actor_script
    ldy.w #$0000
.L1:
    lda.b [actor_script],y
    sta.b (actor_source),y
    iny
    iny
    cpy.w #$0020
    bcc .L1
    rts
