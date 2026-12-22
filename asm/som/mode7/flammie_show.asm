; The show in which Flammie comes down from the sky: from the first black screen to the last fade.

; @routine C6:4000 FlightFlammieArrives
; WHAT IT DOES: Plays the show in which Flammie comes spinning out of the sun, and keeps the map's variables.
; HOW: Copies the $30 bytes from $20 on to $1040, plays the show, and copies them back.
; WAITS: for the vertical blank, many times, in the show.
; Entry: nothing. Exit: nothing.
    %at($C64000, $C64000)
FlightFlammieArrives:
    php
    phb
    rep #$30
    ldx.w #$0020
    ldy.w #$1040
    lda.w #$002F
    mvn $00,$00
    sep #$20
    jsr.w FlightFlammieShow
    rep #$20
    ldx.w #$1040
    ldy.w #$0020
    lda.w #$002F
    mvn $00,$00
    sep #$20
    plb
    plp
    rtl

; @routine C6:4028 FlightFlammieShow
; WHAT IT DOES: The show itself: the view climbs from a black screen into the sky, past clouds, up to the
; sun; there Flammie appears as a dot and comes closer, spinning, until the picture fades to black.
; HOW: Sets Mode 7 with the picture out of sight below, the pictures and colors, and two line tables for
; color 0.
; $4A counts the lines climbed: 16 a frame up to 224, then slower, a line less every three frames,
; down to 2, at last 1 a frame. Flammie's size at $46 doubles every four frames with three steps
; between; when it leaves its 16 bits the show is over. The picture turns by 5 degrees a frame about
; its middle ($10, $10), and moves down with the sun. $48 has the color of the sky.
; WAITS: for the vertical blank in every frame.
; Entry: nothing. Exit: nothing.
    %at($C64028, $C64028)
FlightFlammieShow:
    lda.b #$8F
    sta.w INIDISP
    lda.b #$01
    sta.w NMITIMEN
    stz.w HDMAEN
    lda.b #$02
    sta.w OBSEL
    lda.b #$07
    sta.w BGMODE
    stz.w MOSAIC
    stz.w BG1HOFS
    stz.w BG1HOFS
    lda.b #$FF
    sta.w BG1VOFS
    lda.b #$FE
    sta.w BG1VOFS
    lda.b #$80
    sta.w M7SEL
    lda.b #$01
    stz.w M7A
    sta.w M7A
    stz.w M7B
    stz.w M7B
    stz.w M7C
    stz.w M7C
    stz.w M7D
    sta.w M7D
    stz.w M7X
    stz.w M7X
    stz.w M7Y
    stz.w M7Y
    lda.b #$11
    sta.w TM
    stz.w TS
    stz.w TMW
    stz.w TSW
    stz.w CGWSEL
    stz.w CGADSUB
    lda.b #$E0
    sta.w COLDATA
    jsr.w FlightFlammieLoadPictures
    lda.b #$00
    sta.w DMAP6
    lda.b #$21
    sta.w BBAD6
    ldx.w #$1000
    stx.w A1T6L
    stz.w A1B6
    lda.b #$02
    sta.w DMAP7
    lda.b #$22
    sta.w BBAD7
    ldx.w #$1020
    stx.w A1T7L
    stz.w A1B7
    stz.b flammie_sky_climbed
    stz.b flammie_sky_climbed+1
    jsr.w FlightFlammieSkyLines
    ldx.w #$2801
    stx.w sound_order
    ldx.w #$FF0E
    stx.w sound_order+2
    jsl SoundOrderDoor
    jsr.w FlightFlammieWaitFrame
    lda.b #$C0
    sta.w HDMAEN
    lda.b #$0F
    sta.w INIDISP
.L1:
    jsr.w FlightFlammieDrawSky
    jsr.w FlightFlammieWaitFrame
    jsr.w FlightFlammieSkyLines
    jsl FlightFlammieSendSprites
    lda.b flammie_sky_climbed
    clc
    adc.b #$10
    sta.b flammie_sky_climbed
    cmp.b #$E0
    bne .L1
    jsr.w FlightFlammieDrawSky
    jsr.w FlightFlammieWaitFrame
    stz.w HDMAEN
    stz.w CGADD
    lda.b flammie_sky_color
    sta.w CGDATA
    lda.b flammie_sky_color+1
    sta.w CGDATA
    lda.b #$03
    sta.b flammie_climb_frames
    ldx.w #$0010
    stx.b flammie_climb_speed
    bra .L3
.L2:
    jsr.w FlightFlammieDrawSky
    jsr.w FlightFlammieWaitFrame
.L3:
    jsl FlightFlammieSendSprites
    rep #$20
    lda.b flammie_sky_climbed
    clc
    adc.b flammie_climb_speed
    sta.b flammie_sky_climbed
    sep #$20
    dec.b flammie_climb_frames
    bne .L2
    lda.b #$03
    sta.b flammie_climb_frames
    dec.b flammie_climb_speed
    lda.b flammie_climb_speed
    cmp.b #$01
    bne .L2
    jsr.w FlightFlammieDrawSky
    jsr.w FlightFlammieWaitFrame
    jsl FlightFlammieSendSprites
    lda.b #$4C
    sta.w BG1HOFS
    lda.b #$FF
    sta.w BG1HOFS
    lda.b #$D9
    sta.b flammie_scroll_down
    sta.w BG1VOFS
    lda.b #$FF
    sta.w BG1VOFS
    sta.w M7X
    stz.w M7X
    sta.w M7Y
    stz.w M7Y
    lda.b #$30
    sta.b flammie_angle
    ldx.w #$0001
    stx.b flammie_size_across
    stx.b flammie_size_down
    stx.b flammie_size_doubled
    jsr.w FlightFlammieSetMatrix
    rep #$20
    lda.b flammie_sky_climbed
    clc
    adc.w #$0001
    sta.b flammie_sky_climbed
    sep #$20
    stz.b flammie_size_step
.L4:
    jsr.w FlightFlammieDrawSky
    jsr.w FlightFlammieWaitFrame
    jsl FlightFlammieSendSprites
    lda.b flammie_scroll_down
    sta.w BG1VOFS
    lda.b #$FF
    sta.w BG1VOFS
    dec.b flammie_scroll_down
    lda.b #$10
    sta.w M7X
    stz.w M7X
    sta.w M7Y
    stz.w M7Y
    jsr.w FlightFlammieSetMatrix
    dec.b flammie_angle
    bpl .L5
    lda.b #$47
    sta.b flammie_angle
.L5:
    ldx.b flammie_size_doubled
    stx.b flammie_scratch_number
    lda.b flammie_size_step
    sta.b flammie_scratch_factor+1
    jsr.w FlightFlammieMultiply
    rep #$20
    lda.b flammie_scratch_number
    lsr.b flammie_scratch_factor
    ror a
    lsr.b flammie_scratch_factor
    ror a
    clc
    adc.b flammie_size_doubled
    sta.b flammie_size_across
    sta.b flammie_size_down
    lda.b flammie_sky_climbed
    clc
    adc.w #$0001
    sta.b flammie_sky_climbed
    sep #$20
    inc.b flammie_size_step
    lda.b flammie_size_step
    cmp.b #$04
    bcc .L6
    asl.b flammie_size_doubled
    rol.b flammie_size_doubled+1
    stz.b flammie_size_step
.L6:
    ldx.b flammie_size_doubled
    bne .L4
    jsr.w FlightFlammieFadeOut
    rts

; @routine C6:45BA FlightFlammieFadeOut
; WHAT IT DOES: Fades the screen to black.
; HOW: After two frames more, takes the brightness down from 15 to 0, one step a frame.
; WAITS: for the vertical blank, 17 times.
; Entry: nothing. Exit: nothing.
    %at($C645BA, $C645BA)
FlightFlammieFadeOut:
    jsr.w FlightFlammieWaitFrame
    jsr.w FlightFlammieWaitFrame
    lda.b #$0F
    sta.w INIDISP
    lda.b #$0E
.L1:
    pha
    jsr.w FlightFlammieWaitFrame
    pla
    sta.w INIDISP
    dec a
    bpl .L1
    rts
