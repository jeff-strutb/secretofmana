; Places on the ring of the ring menu: from an angle and a radius to a place on the screen.

; @routine D9:FC00 RingPlaceOnCircle
; WHAT IT DOES: Works out where on the screen an angle of the ring lies.
; HOW: $0400 is the full turn, 0 the top, and the angle grows clockwise. The upper two bits of the angle are
; the quarter, the lower eight the way through it. Radius times sine and radius times cosine are added to
; the middle or taken from it as the quarter asks: across first, which also changes the word at $186A.
; WAITS: no.
; Entry: nothing; angle, middle and radius lie at $1868 to $186E. Exit: A the line, Y the place across.
    %at($D9FC00, $D9FC00)
RingPlaceOnCircle:
    rep #$30
    lda.w ring_place_angle
    and.w #$03FF
    pha
    and.w #$00FF
    tay
    pla
    xba
    and.w #$00FF
    bne .L1
    jsr.w RingPlaceSine
    jsr.w RingPlaceGoRight
    jsr.w RingPlaceCosine
    bra .L4
.L1:
    dec a
    bne .L2
    jsr.w RingPlaceCosine
    jsr.w RingPlaceGoRight
    jsr.w RingPlaceSine
    bra .L5
.L2:
    dec a
    bne .L3
    jsr.w RingPlaceSine
    jsr.w RingPlaceGoLeft
    jsr.w RingPlaceCosine
    bra .L5
.L3:
    jsr.w RingPlaceCosine
    jsr.w RingPlaceGoLeft
    jsr.w RingPlaceSine
.L4:
    eor.w #$FFFF
    inc a
.L5:
    clc
    adc.w ring_place_y
    ldy.w ring_place_x
    rtl

; @routine D9:FC50 RingPlaceGoLeft
; WHAT IT DOES: Takes a distance from the place across.
; HOW: Adds it with the other sign.
; WAITS: no.
; Entry: the distance. Exit: nothing.
    %at($D9FC50, $D9FC50)
RingPlaceGoLeft:
    eor.w #$FFFF
    inc a

; @routine D9:FC54 RingPlaceGoRight
; WHAT IT DOES: Adds a distance to the place across.
; HOW: In the word at $186A, which held the middle until then.
; WAITS: no.
; Entry: the distance. Exit: nothing.
    %at($D9FC54, $D9FC54)
RingPlaceGoRight:
    clc
    adc.w ring_place_x
    sta.w ring_place_x
    rts

; @routine D9:FC5C RingPlaceCosine
; WHAT IT DOES: The radius times the cosine of an angle within a quarter turn.
; HOW: The sine of what is left to the quarter. At 0 that would be one step past the table, so the radius
; itself is handed back.
; WAITS: no.
; Entry: the angle, 0 to 255. Exit: the distance.
    %at($D9FC5C, $D9FC5C)
RingPlaceCosine:
    tya
    ora.w #$0000
    beq .L1
    eor.w #$FFFF
    inc a
    and.w #$00FF
    tax
    bra RingPlaceTimesRadius
.L1:
    lda.w ring_place_radius
    and.w #$00FF
    rts

; @routine D9:FC73 RingPlaceSine
; WHAT IT DOES: The radius times the sine of an angle within a quarter turn.
; HOW: The multiplication right behind does it.
; WAITS: no.
; Entry: the angle, 0 to 255. Exit: the distance.
    %at($D9FC73, $D9FC73)
RingPlaceSine:
    tyx

; @routine D9:FC74 RingPlaceTimesRadius
; WHAT IT DOES: Multiplies the radius by a number of the sine table.
; HOW: By the hardware; the table counts in parts of 256, so the high byte of the product is the distance.
; WAITS: no.
; Entry: the place in the table. Exit: the distance.
    %at($D9FC74, $D9FC74)
RingPlaceTimesRadius:
    sep #$20
    lda.l sine_table,x
    sta.w WRMPYA
    lda.w ring_place_radius
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYH
    rep #$20
    and.w #$00FF
    rts
