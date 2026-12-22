; The compass at the top of the screen during a flight.

; @routine C1:FDB8 FlightCompassLoad
; WHAT IT DOES: Loads the five tiles of the compass.
; HOW: $A0 bytes from C7:FB00 go to $7000 of video memory, sprite tiles $100 to $104.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1FDB8, $C1FDB8)
FlightCompassLoad:
    sep #$20
    rep #$10
    lda.b #$80
    sta.w VMAIN
    ldx.w #$7000
    stx.w VMADDL
    ldx.w #$1801
    stx.w DMAP7
    ldx.w #$FB00
    stx.w A1T7L
    lda.b #$C7
    sta.w A1B7
    ldx.w #$00A0
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rtl

; @routine C1:FDE4 FlightCompassDraw
; WHAT IT DOES: Draws the parts of the compass that are in sight, the hovering thing behind them, and puts
; the rest of the flight's sprites out of sight.
; HOW: Eight marks stand round a circle of 1024 steps, 128 apart; the table at C1:FEE2 says where each
; one's list is. The way from the heading to a mark is taken the shorter way round, and marks less than
; 128 steps to either side are drawn. Sprites 64 to 83 are used. Nothing but the last step is done in
; a flight that goes by itself or while bit 15 of $F1 is set. If all twenty sprites were in use, the
; count of the rest would be 0 and the loop would go round 65536 times.
; WAITS: as the hovering thing does when it is entered.
; Entry: the heading in $F6. Exit: nothing.
    %at($C1FDE4, $C1FDE4)
FlightCompassDraw:
    rep #$30
    ldy.w #$0100
    lda.b hold_marks
    bmi .L6
    lda.b second_x_tile_or_flight_show
    bne .L6
    stz.b work_a
    stz.b work_c
    stz.w sprite_high_table+16
    stz.w sprite_high_table+18
    ldx.b work_c
.L1:
    rep #$20
    lda.l mirror(compass_marks,1),x
    tax
    lda.l mirror(scratch_a,1),x
    sta.b scratch_a
    sec
    sbc.b flight_heading
    bcc .L2
    cmp.w #$0200
    bcc .L3
    sbc.w #$0400
    bra .L3
.L2:
    cmp.w #$FE00
    bcs .L3
    adc.w #$0400
.L3:
    cmp.w #$0080
    bcc .L4
    cmp.w #$FF80
    bcc .L5
.L4:
    jsr.w FlightCompassDrawMark
.L5:
    ldx.b work_c
    inx
    inx
    stx.b work_c
    cpx.w #$0010
    bcc .L1
    jsl low(FlightHoverUpdate)
.L6:
    rep #$20
    tya
    eor.w #$FFFF
    sec
    adc.w #$0150
    lsr a
    lsr a
    tax
.L7:
    lda.w #$E0FF
    sta.w sprite_table,y
    iny
    iny
    iny
    iny
    dex
    bne .L7
    rtl

; @routine C1:FE58 FlightCompassDrawMark
; WHAT IT DOES: Draws one mark of the compass, three or four sprites beside each other.
; HOW: The middle of the mark is one and a half dots a step away from the middle of the screen, on line 16.
; Marks between two main directions (bit 7 of their place) have four sprites, the others three. A
; sprite across the left edge gets its ninth bit in the table at $0A00; one that is quite outside is left
; out.
; WAITS: no.
; Entry: a the way from the heading to the mark, x its list, whose first word is at $00 already, y the
; next free sprite as an offset. Exit: the next free sprite.
    %at($C1FE58, $C1FE58)
FlightCompassDrawMark:
    inx
    inx
    sta.b scratch_c
    cmp.w #$8000
    ror a
    clc
    adc.b scratch_c
    eor.w #$FFFF
    sec
    adc.w #$0080
    sta.b scratch_c
    lda.w #$0080
    bit.b scratch_a
    beq .L1
    lda.w #$0004
    sta.b scratch_e
    lda.w #$FFF0
    bra .L2
.L1:
    lda.w #$0003
    sta.b scratch_e
    lda.w #$FFF4
.L2:
    clc
    adc.b scratch_c
    sta.b scratch_c
    cmp.w #$0100
    bcc .L7
    cmp.w #$FFF8
    bcc .L8
    and.w #$00FF
    pha
    phy
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    pha
    tya
    sep #$20
    and.b #$0C
    beq .L5
    cmp.b #$04
    beq .L4
    cmp.b #$08
    beq .L3
    lda.b #$40
    bra .L6
.L3:
    lda.b #$10
    bra .L6
.L4:
    lda.b #$04
    bra .L6
.L5:
    lda.b #$01
.L6:
    ply
    ora.w sprite_high_table,y
    sta.w sprite_high_table,y
    rep #$20
    ply
    pla
.L7:
    ora.w #$1000
    sta.w sprite_table,y
    lda.l mirror(scratch_a,1),x
    sta.w sprite_table+2,y
    iny
    iny
    iny
    iny
.L8:
    inx
    inx
    lda.w #$0008
    dec.b scratch_e
    bne .L2
    rts
