; The flight: the ground, turned, scaled and laid flat for every line of the screen.

; @routine C0:908B FlightMakeGround
; WHAT IT DOES: Works out how the ground lies on the screen for this frame of the
; flight: seen from the creature's height and in its direction, line by line.
; HOW: The heading at $F6 gives the sines. Seen from straight above (bit 7 of
; $F2) one matrix does for the whole screen. Otherwise the height at $F8
; decides how fast the rows of the map go by: $0F00 divided by a quarter of
; the height is the step from line to line, kept at $04, and the row itself is
; counted from the place at $FC in three bytes at $06. The scale of a line is
; a quarter of the height, times 256, divided by a number that grows by one
; each line, so the first division is started here. There are two sets of tables; bit
; 2 of $60 tells which one the screen is showing, and the other one is filled.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0908B, $C0908B)
FlightMakeGround:
    rep #$20
    lda.b flight_heading
    jsr.w FlightHeadingSines
    jsr.w FlightHeadingSigns
    sep #$30
    bit.b flight_view
    bpl .L1
    jmp.w FlightMakeGroundFromAbove
.L1:
    lda.b #$00
    sta.w WRDIVL
    lda.b #$0F
    sta.w WRDIVH
    lda.b flight_height
    lsr a
    lsr a
    sta.w WRDIVB
    stz.b scratch_g
    lda.b world_y
    sec
    sbc.b #$28
    sta.b scratch_h
    lda.b world_y+1
    and.b #$03
    sbc.b #$01
    sta.b scratch_i
    lda.w RDDIVL
    sta.b scratch_e
    lda.w RDDIVH
    sta.b scratch_f
    lda.b flight_height
    lsr a
    lsr a
    stz.w WRDIVL
    sta.w WRDIVH
    inc a
    sta.b scratch_a
    sta.w WRDIVB
    sec
    sbc.b #$18
    bcs .L2
    lda.b #$00
.L2:
    sta.b work_a
    ldy.b #$00
    ldx.b #$02
    lda.b #$04
    bit.b flight_ground_ready
    rep #$20
    bne .L3
    jmp.w FlightMakeGroundSecond
.L3:
    jsr.w FlightFillGroundFirst
    ldx.b #$80
    stx.b flight_ground_ready
    rts

; @routine C0:90FA FlightFillGroundFirst
; WHAT IT DOES: Fills the first set of tables that lay the ground out line by line.
; HOW: Rows of the map go to $1300, the matrix to $1000, $1100 and $1200, until
; the offset wraps at 256; then the last lines go to tables of their own at
; $0CC0 and $0C00 to $0C80, up to the offset at $10 but at least one. Each
; line uses the division started by the line before it. The carry is never
; cleared before the row is moved on, so a bit of the last product now and
; then adds a 256th of a row.
; WAITS: no.
; Entry: x the offset of the first line, 2; c the carry added to the first row.
; Exit: nothing.
    %at($C090FA, $C090FA)
FlightFillGroundFirst:
    lda.b scratch_h
    sta.w ground_rows
.L1:
    lda.b scratch_e
    adc.b scratch_g
    sta.b scratch_g
    bcc .L2
    inc.b scratch_i
.L2:
    lda.b scratch_h
    sta.w ground_rows,x
    ldy.w RDDIVL
    sty.w WRMPYA
    ldy.b flight_flat_cosine
    sty.w WRMPYB
    inc.b scratch_a
    ldy.b flight_flat_sine
    lda.w RDMPYL
    sty.w WRMPYB
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    bit.b unread_before_flight_signs
    bpl .L3
    eor.w #$FFFF
.L3:
    sta.w ground_cosines,x
    lda.w RDMPYL
    ldy.b scratch_a
    sty.w WRDIVB
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    bit.b unread_before_flight_signs
    bvc .L4
    sta.w ground_sines,x
    eor.w #$FFFF
    sta.w ground_sines_negated,x
    inx
    inx
    bne .L1
    beq .L5
.L4:
    sta.w ground_sines_negated,x
    eor.w #$FFFF
    sta.w ground_sines,x
    inx
    inx
    bne .L1
.L5:
    lda.b scratch_e
    adc.b scratch_g
    sta.b scratch_g
    bcc .L6
    inc.b scratch_i
.L6:
    lda.b scratch_h
    sta.w ground_rows_low,x
    ldy.w RDDIVL
    sty.w WRMPYA
    ldy.b flight_flat_cosine
    sty.w WRMPYB
    inc.b scratch_a
    ldy.b flight_flat_sine
    lda.w RDMPYL
    sty.w WRMPYB
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    bit.b unread_before_flight_signs
    bpl .L7
    eor.w #$FFFF
.L7:
    sta.w hero_body_tile_lists,x
    lda.w RDMPYL
    ldy.b scratch_a
    sty.w WRDIVB
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    bit.b unread_before_flight_signs
    bvc .L8
    sta.w ground_sines_low,x
    eor.w #$FFFF
    sta.w ground_sines_negated_low,x
    inx
    inx
    cpx.b work_a
    bcc .L5
    rts
.L8:
    sta.w ground_sines_negated_low,x
    eor.w #$FFFF
    sta.w ground_sines_low,x
    inx
    inx
    cpx.b work_a
    bcc .L5
    rts

; @routine C0:91C7 FlightMakeGroundSecond
; WHAT IT DOES: Fills the second set of ground tables and has them shown.
; HOW: Bit 7 of $60 tells the vertical blank that a set is ready, bit 2 that it
; is the second one.
; WAITS: no.
; Entry: x the offset of the first line; c the carry added to the first row.
; Exit: nothing.
    %at($C091C7, $C091C7)
FlightMakeGroundSecond:
    jsr.w FlightFillGroundSecond
    ldx.b #$84
    stx.b flight_ground_ready
    rts

; @routine C0:91CF FlightFillGroundSecond
; WHAT IT DOES: Fills the second set of tables that lay the ground out line by line.
; HOW: As for the first set, with the rows at $1700, the matrix at $1400, $1500
; and $1600, and the last lines at $0DC0 and $0D00 to $0D80.
; WAITS: no.
; Entry: x the offset of the first line, 2; c the carry added to the first row.
; Exit: nothing.
    %at($C091CF, $C091CF)
FlightFillGroundSecond:
    lda.b scratch_h
    sta.w ground_rows_second
.L1:
    lda.b scratch_e
    adc.b scratch_g
    sta.b scratch_g
    bcc .L2
    inc.b scratch_i
.L2:
    lda.b scratch_h
    sta.w ground_rows_second,x
    ldy.w RDDIVL
    sty.w WRMPYA
    ldy.b flight_flat_cosine
    sty.w WRMPYB
    inc.b scratch_a
    ldy.b flight_flat_sine
    lda.w RDMPYL
    sty.w WRMPYB
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    bit.b unread_before_flight_signs
    bpl .L3
    eor.w #$FFFF
.L3:
    sta.w ground_cosines_second,x
    lda.w RDMPYL
    ldy.b scratch_a
    sty.w WRDIVB
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    bit.b unread_before_flight_signs
    bvc .L4
    sta.w ground_sines_second,x
    eor.w #$FFFF
    sta.w ground_sines_negated_second,x
    inx
    inx
    bne .L1
    beq .L5
.L4:
    sta.w ground_sines_negated_second,x
    eor.w #$FFFF
    sta.w ground_sines_second,x
    inx
    inx
    bne .L1
.L5:
    lda.b scratch_e
    adc.b scratch_g
    sta.b scratch_g
    bcc .L6
    inc.b scratch_i
.L6:
    lda.b scratch_h
    sta.w ground_rows_low_second,x
    ldy.w RDDIVL
    sty.w WRMPYA
    ldy.b flight_flat_cosine
    sty.w WRMPYB
    inc.b scratch_a
    ldy.b flight_flat_sine
    lda.w RDMPYL
    sty.w WRMPYB
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    bit.b unread_before_flight_signs
    bpl .L7
    eor.w #$FFFF
.L7:
    sta.w ground_cosines_low_second,x
    lda.w RDMPYL
    ldy.b scratch_a
    sty.w WRDIVB
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    bit.b unread_before_flight_signs
    bvc .L8
    sta.w ground_sines_low_second,x
    eor.w #$FFFF
    sta.w ground_sines_negated_low_second,x
    inx
    inx
    cpx.b work_a
    bcc .L5
    rts
.L8:
    sta.w ground_sines_negated_low_second,x
    eor.w #$FFFF
    sta.w ground_sines_low_second,x
    inx
    inx
    cpx.b work_a
    bcc .L5
    rts

; @routine C0:929C FlightMakeGroundFromAbove
; WHAT IT DOES: Works out the matrix for a ground seen from straight above.
; HOW: The scale is $90, and the result made half as large again, when the
; heroes fly without the creature. Otherwise it is the height plus 4, and while
; the view swings round (the low six bits of $FE count it) it follows the
; count: all of it with bit 6 of $FE, three eighths of it and a bit without.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0929C, $C0929C)
FlightMakeGroundFromAbove:
    sep #$30
    lda.b #$00
    xba
    stz.b scratch_a
    stz.b scratch_b
    lda.b second_x_tile_or_flight_show
    beq .L1
    lda.b flight_kind
    bit.b #$06
    bne .L1
    lda.b map_pictures_state_or_scale
    jsr.w FlightScaleMatrix
    rep #$20
    lda.b flight_matrix_cosine
    cmp.w #$8000
    ror a
    adc.b flight_matrix_cosine
    sta.b flight_matrix_cosine
    lda.b flight_matrix_sine
    cmp.w #$8000
    ror a
    adc.b flight_matrix_sine
    sta.b flight_matrix_sine
    rts
.L1:
    lda.b flight_spin
    and.b #$3F
    bne .L2
    lda.b flight_height
    clc
    adc.b #$04
    bra FlightScaleMatrix
.L2:
    eor.b #$3F
    bit.b flight_spin
    bvs FlightScaleMatrix
    lsr a
    lsr a
    sta.b scratch_c
    lsr a
    sec
    adc.b scratch_c
    bra FlightScaleMatrix

; @routine C0:92E8 FlightScaleMatrix
; WHAT IT DOES: Makes the two numbers of a matrix that turns and scales the whole
; ground, at $36 (cosine) and $38 (sine).
; HOW: Each is the scale times a number of the sine table, whose 1 is $0100 and
; would not fit the multiplier: its high byte adds the scale once more. The
; signs are the two bits at $4C. The second factor is written while the first
; product is still being used, which saves writing the scale again.
; WAITS: no.
; Entry: a the scale in the low byte, a high byte that is added to the cosine
; (always 0), and 0 in the word at $00. Exit: nothing.
    %at($C092E8, $C092E8)
FlightScaleMatrix:
    tay
    sty.w WRMPYA
    ldx.b flight_cosine
    stx.w WRMPYB
    nop
    ldx.b flight_cosine+1
    beq .L1
    sty.b scratch_a
.L1:
    ldx.w RDMPYH
    txa
    ldx.b flight_sine
    stx.w WRMPYB
    rep #$20
    clc
    adc.b scratch_a
    bit.b unread_before_flight_signs
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    asl a
    sta.b flight_matrix_cosine
    ldx.b #$00
    stx.b scratch_a
    ldx.b flight_sine+1
    beq .L3
    sty.b scratch_a
.L3:
    ldx.w RDMPYH
    txa
    clc
    adc.b scratch_a
    bit.b unread_before_flight_signs
    bvs .L4
    eor.w #$FFFF
    inc a
.L4:
    asl a
    sta.b flight_matrix_sine
    ldx.b #$80
    stx.b flight_ground_ready
    rts

; @routine C0:9332 FlightHeadingSigns
; WHAT IT DOES: Sets the signs of sine and cosine for the quarter of the circle the
; flight heads into.
; HOW: The quarter is in the two low bits of $01, the high byte of the heading; the
; byte is shifted right once on the way. In $4C bit 7 stands for a negative
; cosine and bit 6 for a positive sine; $4D gets another pair for each quarter.
; WAITS: no.
; Entry: nothing. Exit: a the byte written to $4D.
    %at($C09332, $C09332)
FlightHeadingSigns:
    sep #$30
    lda.b #$02
    bit.b scratch_b
    beq .L1
    lsr.b scratch_b
    bcc .L3
    bcs .L4
.L1:
    lsr.b scratch_b
    bcs .L2
    lda.b #$40
    sta.b flight_signs
    lda.b #$00
    sta.b event_field_first
    rts
.L2:
    lda.b #$C0
    sta.b flight_signs
    lda.b #$80
    sta.b event_field_first
    rts
.L3:
    lda.b #$80
    sta.b flight_signs
    lda.b #$C0
    sta.b event_field_first
    rts
.L4:
    lda.b #$00
    sta.b flight_signs
    lda.b #$40
    sta.b event_field_first
    rts

; @routine C0:9368 FlightHeadingSines
; WHAT IT DOES: Looks up sine and cosine of the heading.
; HOW: The table holds a quarter of the circle in 256 steps, $0100 standing for
; 1; the cosine is read from its other end, and in every second quarter the
; two change places. The full numbers go to $30 and $32, five eighths of them,
; for the ground laid flat, to $34 and $35.
; WAITS: no.
; Entry: a the heading, 0 to $3FF for the full circle. Exit: nothing.
    %at($C09368, $C09368)
FlightHeadingSines:
    rep #$30
    sta.b scratch_a
    and.w #$00FF
    asl a
    tay
    eor.w #$01FE
    inc a
    inc a
    tax
    lda.w #$0100
    bit.b scratch_a
    beq .L1
    phy
    phx
    ply
    plx
.L1:
    lda.w quarter_sine,y
    sta.b flight_sine
    lsr a
    lsr a
    adc.b flight_sine
    lsr a
    tay
    lda.w quarter_sine,x
    sta.b flight_cosine
    lsr a
    lsr a
    adc.b flight_cosine
    lsr a
    tax
    sep #$10
    sty.b flight_flat_sine
    stx.b flight_flat_cosine
    rts
