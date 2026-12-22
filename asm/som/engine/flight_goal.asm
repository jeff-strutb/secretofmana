; The flight without the creature: finding the way to the goal, and a picture uncovered byte by byte.

; @routine C0:8FF3 FlightUncoverByte
; WHAT IT DOES: Copies one more byte of a picture of 1024 bytes to the place it is
; shown from.
; HOW: The offset goes on by 45 each time and wraps at 1024. As 45 is odd every
; byte has its turn once in 1024 calls, scattered over the picture.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08FF3, $C08FF3)
FlightUncoverByte:
    rep #$20
    lda.b map_y_tile_or_show_part_y
    clc
    adc.w #$002D
    and.w #$03FF
    sta.b map_y_tile_or_show_part_y
    tax
    sep #$20
    lda.w object_count_or_ground,x
    sta.w flight_ground_shown,x
    rts

; @routine C0:900A FlightHeadToGoal
; WHAT IT DOES: Turns the flight towards a goal that lies a given way off.
; HOW: The distances across ($84) and down ($88) change places in every second
; quarter of the circle. Both are halved until they fit a byte, the smaller is
; divided by the larger in sixteenths, and a table of 17 angles gives the
; heading within the eighth; past the eighth it is counted from the other side.
; Two distances of 0 divide by 0, which the hardware answers with a number
; that is held at the last entry.
; WAITS: no.
; Entry: the quarter of the circle in $F7. Exit: the heading in $F6 and again in
; $96, $97.
    %at($C0900A, $C0900A)
FlightHeadToGoal:
    rep #$20
    lda.b scroll_step_x
    sta.b scratch_a
    lda.b flight_heading+1
    lsr a
    lda.b map_x_tile_or_show_way_y
    bcc .L1
    sta.b scratch_a
    lda.b scroll_step_x
.L1:
    sta.b scratch_c
    stz.b scratch_e
.L2:
    lda.b scratch_a
    cmp.w #$0100
    bcs .L3
    lda.b scratch_c
    cmp.w #$0100
    bcc .L4
.L3:
    lsr.b scratch_a
    lsr.b scratch_c
    bra .L2
.L4:
    lda.b scratch_a
    cmp.b scratch_c
    bcc .L5
    pha
    lda.b scratch_c
    sta.b scratch_a
    pla
    sta.b scratch_c
    dec.b scratch_e
.L5:
    lda.b scratch_a
    asl a
    asl a
    asl a
    asl a
    sta.w WRDIVL
    sep #$20
    lda.b scratch_c
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
    cmp.b #$11
    bcc .L6
    lda.b #$10
.L6:
    sep #$10
    tax
    lda.l bank0(angle_of_ratio),x
    bit.b scratch_e
    bpl .L7
    eor.b #$FF
.L7:
    sta.b picture_part_to_or_heading
    sta.b flight_heading
    lda.b flight_heading+1
    sta.b picture_part_to_or_heading+1
    rts
