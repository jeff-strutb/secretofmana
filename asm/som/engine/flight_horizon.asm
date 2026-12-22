; The flight: the far hills and the sky above the ground, which move past as the flyer turns.

; @routine C0:8455 FlightTurnHorizon
; WHAT IT DOES: Moves the two layers above the horizon by one frame's turn.
; HOW: The near one goes by 7 dots, the far one by 5, or half of that for a slow
; turn. Every 8 dots a new column of 16 tiles is needed at the edge that comes
; into sight: at the left one, or 32 columns further. The pictures are $E0
; and $A0 columns wide and come round. Between the two layers a factor is
; written to the multiplier that nobody uses.
; WAITS: no.
; Entry: x is 0 for a turn to the left, $20 for one to the right; y is 4 for the full
; speed, else half. Exit: nothing.
    %at($C08455, $C08455)
FlightTurnHorizon:
    rep #$20
    stx.b scratch_a
    lda.w #$0700
    sta.b scratch_c
    lda.w #$0500
    sta.b scratch_e
    cpy.b #$04
    beq .L1
    lsr.b scratch_c
    lsr.b scratch_e
.L1:
    ldx.b scratch_a
    bne .L2
    lda.b map_scroll_x
    sec
    sbc.b scratch_c
    sta.b map_scroll_x
    bcs .L3
    dec.b map_scroll_y
    bra .L3
.L2:
    lda.b map_scroll_x
    clc
    adc.b scratch_c
    sta.b map_scroll_x
    bcc .L3
    inc.b map_scroll_y
.L3:
    lda.b map_scroll_x+1
    and.w #$01F8
    cmp.b layer_1_shown_x
    bne .L4
    stz.b layer_2_shown_x
    bra .L10
.L4:
    sta.b layer_1_shown_x
    lsr a
    lsr a
    lsr a
    sep #$20
    clc
    adc.b scratch_a
    and.b #$3F
    cmp.b #$20
    rep #$20
    ora.w #$5000
    bcc .L5
    and.w #$001F
    ora.w #$5400
.L5:
    sta.b layer_2_shown_y
    sep #$20
    lda.b scratch_a
    bne .L7
    lda.b place_count
    sec
    sbc.b #$01
    bcs .L6
    adc.b #$E0
.L6:
    sta.b place_count
    bra .L9
.L7:
    lda.b place_count
    inc a
    cmp.b #$E0
    bcc .L8
    sbc.b #$E0
.L8:
    sta.b place_count
    clc
    adc.b scratch_a
    cmp.b #$E0
    bcc .L9
    sbc.b #$E0
.L9:
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    adc.w #$5700
    sta.b layer_2_shown_x
.L10:
    ldx.b #$A0
    stx.w WRMPYB
    ldx.b scratch_a
    bne .L11
    lda.b map_second_scroll_x
    sec
    sbc.b scratch_e
    sta.b map_second_scroll_x
    bcs .L12
    dec.b map_second_scroll_y
    bra .L12
.L11:
    lda.b map_second_scroll_x
    clc
    adc.b scratch_e
    sta.b map_second_scroll_x
    bcc .L12
    inc.b map_second_scroll_y
.L12:
    lda.b map_second_scroll_x+1
    and.w #$01F8
    cmp.b layer_1_shown_y
    bne .L13
    stz.b map_header_marks
    rts
.L13:
    sta.b layer_1_shown_y
    lsr a
    lsr a
    lsr a
    sep #$20
    clc
    adc.b scratch_a
    and.b #$3F
    cmp.b #$20
    rep #$20
    ora.w #$5800
    bcc .L14
    and.w #$001F
    ora.w #$5C00
.L14:
    sta.b leader_record
    sep #$20
    lda.b scratch_a
    bne .L16
    lda.b place_next
    sec
    sbc.b #$01
    bcs .L15
    adc.b #$A0
.L15:
    sta.b place_next
    bra .L18
.L16:
    lda.b place_next
    inc a
    cmp.b #$A0
    bcc .L17
    sbc.b #$A0
.L17:
    sta.b place_next
    clc
    adc.b scratch_a
    cmp.b #$A0
    bcc .L18
    sbc.b #$A0
.L18:
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    adc.w #$4A00
    sta.b map_header_marks
    rts

; @routine C0:8566 FlightPlaceHorizon
; WHAT IT DOES: Finds the columns of the two layers above the horizon for the heading.
; HOW: The heading is made a multiple of 4. What it lacks to a full circle, in
; 256ths, times the width of each picture gives its column.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08566, $C08566)
FlightPlaceHorizon:
    sep #$10
    rep #$20
    lda.b flight_heading
    and.w #$03FC
    sta.b flight_heading
    eor.w #$03FF
    lsr a
    lsr a
    sep #$20
    sta.w WRMPYA
    lda.b #$E0
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYH
    sta.b place_count
    lda.b #$A0
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYH
    sta.b place_next
    rts
