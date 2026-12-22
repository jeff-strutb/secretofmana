; Entering a map: how its layers are laid over each other, and the way back out of a dungeon.

; @routine C2:AA5C MapScreenSetUpFar
; WHAT IT DOES: Sets the screen up for a map, for callers in another bank.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the number of the setting in $30. Exit: nothing.
    %at($C2AA5C, $C2AA5C)
MapScreenSetUpFar:
    jsr.w MapScreenSetUp
    rtl

; @routine C2:AA60 MapScreenSetUp
; WHAT IT DOES: Sets which layers a map shows, which are mixed, and the colour behind them.
; HOW: Nine bytes for each setting: the mosaic, the main screen, the sub screen, how
; colours are added, three bytes kept in $24 to $26, and the first colour of the
; palette. Windows are switched off, the banks the channels read their values from are
; cleared, and sprites get their size and place.
; WAITS: no.
; Entry: the number of the setting in the low six bits of $30. Exit: nothing.
    %at($C2AA60, $C2AA60)
MapScreenSetUp:
    rep #$30
    lda.b flight_sine
    and.w #$003F
    sta.b scratch_a
    asl a
    asl a
    asl a
    clc
    adc.b scratch_a
    tax
    lda.l map_screen_settings,x
    sta.b map_mosaic
    lda.l map_screen_settings+2,x
    sta.b map_sub_screens
    lda.l map_screen_settings+4,x
    sta.b map_pieces_end
    lda.l map_screen_settings+5,x
    sta.b map_pieces_end+1
    lda.l map_screen_settings+7,x
    sta.b map_back_colour
    sta.w screen_palettes
    sta.l map_colours
    stz.b line_effect_channels
    stz.b map_rows_wanted
    stz.w DAS0H
    stz.w DAS1H
    stz.w DAS2H
    stz.w DAS3H
    stz.w DAS4H
    stz.w DAS5H
    stz.w DAS6H
    stz.w DAS7H
    sep #$30
    lda.b map_mosaic
    sta.w MOSAIC
    stz.w W12SEL
    stz.w W34SEL
    stz.w WOBJSEL
    stz.w WBGLOG
    stz.w WOBJLOG
    lda.b map_main_screens
    sta.w TM
    lda.b map_sub_screens
    sta.w TS
    stz.w TMW
    stz.w TSW
    lda.b #$02
    sta.w CGWSEL
    lda.b map_colour_sums
    sta.w CGADSUB
    stz.w COLDATA
    lda.b #$00
    sta.w WH0
    sta.w WH2
    lda.b #$FF
    sta.w WH1
    sta.w WH3
    lda.b #$60
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    ora.b #$60
    sta.b map_sprite_setup
    sta.w OBSEL
    rts

; @routine C2:AB03 MapNoteWayBack
; WHAT IT DOES: Takes the byte that says what kind of place a map is, and on entering a
; dungeon notes the door, so that one can come back to it.
; HOW: The low five bits are how the layers move and go to $80. The byte is kept with the
; one of the map before. If bit 5 is set in only one of them: going in, the door just
; used is noted; coming out, 0. Nothing is kept while $E8 is $83.
; WAITS: no.
; Entry: the byte. Exit: nothing.
    %at($C2AB03, $C2AB03)
MapNoteWayBack:
    pha
    and.b #$1F
    sta.b layer_movement
    pla
    xba
    lda.b map_arrival_kind
    cmp.b #$83
    beq .L2
    lda.w place_now
    rep #$20
    sta.w place_before
    and.w #$2020
    beq .L2
    cmp.w #$2020
    beq .L2
    eor.w #$0020
    beq .L1
    lda.w door_number
.L1:
    sta.w door_kept
.L2:
    sep #$20
    rtl
