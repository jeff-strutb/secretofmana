; The flight: the shadow of the creature on the ground, cut out with a window.

; @routine C0:9550 FlightShadowSetUp
; WHAT IT DOES: Makes the shadow's window ready at the start of a flight: a round
; shadow in the middle, and the window switched off.
; HOW: Writes the sides of the 16 lines, an empty line before and after them, and
; sets transfer channel 7 to write both sides of window 1 on every line from
; the table at $1820.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C09550, $C09550)
FlightShadowSetUp:
    sep #$30
    lda.b #$00
    sta.b flight_window_state
    sta.w W12SEL
    ldx.b #$00
    ldy.b #$00
.L1:
    lda.w shadow_half_widths,y
    sta.b scratch_a
    ora.b #$80
    sta.w shadow_line_sides+3,x
    lda.b #$80
    sec
    sbc.b scratch_a
    sta.w shadow_line_sides+2,x
    inx
    inx
    iny
    cpx.b #$20
    bcc .L1
    lda.b #$01
    sta.w shadow_line_sides
    sta.w shadow_line_sides+32
    lda.b #$00
    sta.w shadow_line_sides+1
    sta.w shadow_line_sides+33
    ldx.b #$00
.L2:
    lda.w shadow_channel,x
    sta.w DMAP7,x
    inx
    cpx.b #$08
    bcc .L2
    rts

; @routine C0:95A0 FlightShadowDraw
; WHAT IT DOES: Shapes the creature's shadow for this frame of the flight.
; HOW: There is none seen from above, without the creature, from a height of $70
; on, or while the last one still waits for the vertical blank ($2D). The height
; gives the line on the screen and a row of 16 scales. Each line's half width,
; from one of four shapes, is multiplied by its scale and set off on both sides
; of a middle that leans to the side the creature turns to. Seen from the front
; it has a shape of its own; and while up or down is held without left or right
; the shape changes to another and back every eight frames. Lines of scale 0
; are left out and the later ones move up. The table at $1820 for the transfer
; has the empty lines above, the 16 lines and the end.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C095A0, $C095A0)
FlightShadowDraw:
    sep #$10
    rep #$20
    ldx.b flight_view
    bpl .L2
.L1:
    rts
.L2:
    lda.b second_x_tile_or_flight_show
    bne .L1
    ldx.b flight_window_state
    bne .L1
    lda.w #$1830
    sta.w shadow_transfer+1
    sta.w shadow_transfer+4
    lda.w #$1832
    sta.w shadow_transfer+7
    lda.w #$96E2
    sta.b work_c
    sep #$20
    lda.b pads_held+1
    and.b #$03
    bne .L3
    lda.b pads_held+1
    and.b #$0C
    beq .L3
    rep #$20
    lda.b frame_counter
    asl a
    asl a
    and.w #$0020
    clc
    adc.b work_c
    sta.b work_c
    sep #$20
.L3:
    lda.b flight_height
    cmp.b #$70
    bcs .L1
    lsr a
    lsr a
    sec
    sbc.b #$04
    tax
    cpx.b #$18
    bcc .L4
    ldx.b #$17
.L4:
    lda.w shadow_lines,x
    sta.b party_gathering
    txa
    cmp.b #$10
    bcc .L5
    lda.b #$0F
    tax
.L5:
    asl a
    asl a
    asl a
    asl a
    rep #$20
    and.w #$00FF
    adc.w #$973A
    sta.b scratch_o
    sep #$20
    lda.b #$00
    sta.b event_wait_frames
    lda.b #$00
    sta.w shadow_transfer+9
    lda.b #$91
    sta.w shadow_transfer+6
    lda.b #$7F
    sta.w shadow_transfer
    lda.b party_gathering
    sec
    sbc.b #$8F
    sta.w shadow_transfer+3
    lda.b #$20
    sta.w A1T7L
    lda.b #$01
    sta.b flight_window_state
    sep #$30
    lda.b pads_held+1
    tay
    and.b #$03
    tax
    lda.b flight_facing_or_shake_y
    cmp.b #$04
    bne .L6
    rep #$20
    lda.b work_c
    clc
    adc.w #$0010
    sta.b work_c
.L6:
    rep #$20
    lda.w #$96B2
    cpx.b #$00
    beq .L7
    lda.w #$96C2
    cpx.b #$02
    beq .L7
    lda.w #$96D2
.L7:
    sta.b work_a
    lda.w #$1832
    sta.b scratch_m
    lda.w #$0001
    ldy.b #$20
.L8:
    sta.b (scratch_m),y
    dey
    dey
    bpl .L8
    stz.b scratch_g
    sep #$20
.L9:
    ldy.b scratch_g
    lda.b (scratch_o),y
    beq .L10
    tax
    lda.b (work_c),y
    sta.w WRMPYA
    stx.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYL
    asl a
    lda.w RDMPYH
    rol a
    sta.b scratch_a
    clc
    adc.b (work_a),y
    xba
    lda.b (work_a),y
    sec
    sbc.b scratch_a
    rep #$20
    ldy.b #$00
    sta.b (scratch_m),y
    sep #$20
    inc.b scratch_m
    inc.b scratch_m
.L10:
    inc.b scratch_g
    lda.b scratch_g
    cmp.b #$10
    bcc .L9
    rts
