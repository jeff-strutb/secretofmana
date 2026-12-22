; A band across the screen in which the map's first layer is cut away, for the map behind door 0.

; @routine C2:C7B2 MapBandSetChannels
; WHAT IT DOES: Sets up the two line effect channels of the band.
; HOW: Channel 3 writes both edges of the first window from a table of pointers at $7E:EF00, channel 2 the
; background mode from a plain table at $7E:EF20.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C7B2, $C2C7B2)
MapBandSetChannels:
    rep #$20
    lda.w #$2641
    sta.w DMAP3
    lda.w #$EF00
    sta.w A1T3L
    lda.w #$007E
    sta.w A1B3
    xba
    sta.w DAS3H
    lda.w #$0500
    sta.w DMAP2
    lda.w #$EF20
    sta.w A1T2L
    lda.w #$007E
    sta.w A1B2
    rts

; @routine C2:CEC1 MapBandSetUp
; WHAT IT DOES: Puts a band of three rows of tiles across the third layer and cuts the first layer away
; there.
; HOW: Moves the second layer's scroll by 2 and 1 dots. Six tiles from C8:0380 go to the third layer's
; tile $20 on, three rows of them into its tile map; the first byte at C8:0340 is the row. The rest of the
; 128 bytes there are the edges of the window for each line, copied to $7E:EF80, where the first pair
; becomes 1 and 0, a window of no width. The window's table: that pair for four times the row and once
; more less one line, then 31 lines of their own, then the first pair again. The background mode is 9 for
; 96 lines and 1 below. Bits 2 and 3 of $2C let the vertical blank start channels 2 and 3.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CEC1, $C2CEC1)
MapBandSetUp:
    rep #$20
    lda.b layer_2_shown_x
    dec a
    dec a
    sta.b layer_2_shown_x
    lda.b layer_2_shown_y
    dec a
    sta.b layer_2_shown_y
    sep #$10
    lda.w #$0380
    sta.w A1T7L
    ldx.b #$C8
    stx.w A1B7
    lda.w #$1801
    sta.w DMAP7
    lda.w #$0060
    sta.w DAS7L
    ldx.b #$80
    stx.w VMAIN
    lda.w #$4100
    sta.w VMADDL
    ldx.b #$80
    stx.w MDMAEN
    lda.l band_rows
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    ora.w #$5800
    sta.w VMADDL
    ldx.b #$10
.L1:
    lda.w #$3020
    sta.w VMDATAL
    lda.w #$3021
    sta.w VMDATAL
    dex
    bne .L1
    ldx.b #$10
.L2:
    lda.w #$3022
    sta.w VMDATAL
    lda.w #$3023
    sta.w VMDATAL
    dex
    bne .L2
    ldx.b #$10
.L3:
    lda.w #$3424
    sta.w VMDATAL
    lda.w #$3425
    sta.w VMDATAL
    dex
    bne .L3
    ldx.b #$00
.L4:
    lda.l band_rows,x
    sta.l band_window_edges,x
    inx
    inx
    cpx.b #$80
    bcc .L4
    lda.w #$0001
    sta.l band_window_edges
    lda.w #$EF80
    sta.l flight_ground_shown+769
    sta.l flight_ground_shown+772
    sta.l flight_ground_shown+778
    lda.w #$EF82
    sta.l flight_ground_shown+775
    lda.w #$0960
    sta.l band_mode_table
    lda.w #$0160
    sta.l band_mode_table+2
    lda.w #$0000
    sta.l band_mode_table+4
    jsr.w MapBandSetChannels
    sep #$20
    lda.b #$00
    sta.l flight_ground_shown+780
    lda.l band_rows
    asl a
    asl a
    sta.l band_window_table
    dec a
    sta.l flight_ground_shown+771
    lda.b #$9F
    sta.l flight_ground_shown+774
    lda.b #$40
    sta.l flight_ground_shown+777
    lda.b #$0C
    sta.b line_effect_channels
    lda.b #$22
    sta.w W12SEL
    lda.b #$03
    sta.w W34SEL
    lda.b #$01
    sta.w TMW
    rtl
