; A round of light that spreads from the hero over the screen and shrinks again, with sparks around it.

; @routine C2:C976 EffectLightRing
; WHAT IT DOES: The whole show of the round of light, which stops the game until it is over.
; HOW: Line effect, tiles and sparks are set up and the table of the circle is made, then it runs.
; WAITS: for some hundred vertical blanks, as the frames of the show do.
; Entry: nothing. Exit: nothing.
    %at($C2C976, $C2C976)
EffectLightRing:
    phb
    sep #$20
    lda.b #$7E
    pha
    plb
    jsr.w EffectLightRingPrepare
    jsr.w EffectSparksPrepare
    jsr.w EffectLightRingCircle
    jsr.w EffectLightRingRun
    plb
    rtl

; @routine C2:C98B EffectLightRingRun
; WHAT IT DOES: Lets the round of light grow and shrink, then puts the screen back.
; HOW: One frame for each size from 0 to 255 and one for each back to 0. At the end the window is off, the
; layers and the colour sums are those of $21 and $23, and the fixed colour is black.
; WAITS: as each frame does.
; Entry: nothing. Exit: nothing.
    %at($C2C98B, $C2C98B)
EffectLightRingRun:
    rep #$30
    stz.b work_i
.L1:
    jsr.w EffectLightRingFrame
    sep #$20
    lda.b work_i
    clc
    adc.b #$01
    bcs .L2
    sta.b work_i
    bra .L1
.L2:
    dec.b work_j
.L3:
    jsr.w EffectLightRingFrame
    sep #$20
    lda.b work_i
    sec
    sbc.b #$01
    bcc .L4
    sta.b work_i
    bra .L3
.L4:
    jsr.w EffectSparksHide
    sep #$20
    stz.b line_effect_channels
    lda.b #$00
    sta.l WOBJSEL
    lda.b map_main_screens
    sta.l TM
    lda.b #$02
    sta.l CGWSEL
    lda.b map_colour_sums
    sta.l CGADSUB
    lda.b #$E0
    sta.l COLDATA
    rts

; @routine C2:C9D7 EffectLightRingFrame
; WHAT IT DOES: One frame of the show.
; HOW: The round, then the old sparks away, then the new ones.
; WAITS: as the round does.
; Entry: nothing. Exit: nothing.
    %at($C2C9D7, $C2C9D7)
EffectLightRingFrame:
    jsr.w EffectLightRingDraw
    jsr.w EffectSparksHide
    brl EffectSparksStep

; @routine C2:C9E0 EffectLightRingDraw
; WHAT IT DOES: Works out the round of light for its size now and shows it.
; HOW: The edge of a circle of 256 dots stands at $F700. One line of the wanted size is 255 * 256 / size
; there, in parts of 256; every second line is worked out with the hardware's product and the lines
; between are the mean of their neighbours. Beyond the end the widths are 0. From the middle's line the
; left and right edges of the window are put into the table at $F220, first upwards, then downwards. After
; the wait the light, an eighth of the size, is set for all three colours and the table is copied to
; $F020, which the line effect reads.
; WAITS: until the interrupt has cleared bits 2 and 3 of $EC.
; Entry: nothing. Exit: nothing.
    %at($C2C9E0, $C2C9E0)
EffectLightRingDraw:
    sep #$30
    lda.b #$00
    sta.l WRDIVL
    lda.b #$FF
    sta.l WRDIVH
    lda.b work_i
    bne .L1
    lda.b #$01
.L1:
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.l RDDIVL
    sta.b scratch_g
    sta.b scratch_h
    lda.l RDDIVH
    sta.b scratch_i
    stz.b scratch_i+1
    lda.b work_i
    sta.l WRMPYA
    ldx.b #$00
    txy
    lda.w circle_table,y
    sta.l WRMPYB
    nop
    nop
    nop
    nop
    lda.l RDMPYH
    sta.w light_ring_widths,x
    inx
    inx
    ldy.b scratch_i
    rep #$10
    lda.b #$00
    xba
.L2:
    lda.w circle_table,y
    sta.l WRMPYB
    nop
    nop
    nop
    nop
    lda.l RDMPYH
    sta.w light_ring_widths,x
    clc
    adc.w flight_moving_pictures+1278,x
    ror a
    sta.w flight_moving_pictures+1279,x
    inx
    inx
    cpx.w #$00E0
    bcs .L5
    lda.b scratch_g
    clc
    adc.b scratch_h
    sta.b scratch_g
    tya
    adc.b scratch_i
    bcs .L3
    tay
    bra .L2
.L3:
    dex
.L4:
    stz.w light_ring_widths,x
    inx
    cpx.w #$00E0
    bcc .L4
.L5:
    rep #$30
    lda.b work_p
    and.w #$00FF
    asl a
    tay
    ldx.w #$0000
    phy
    sep #$20
.L6:
    lda.b work_o
    sec
    sbc.w light_ring_widths,x
    bcs .L7
    lda.b #$00
.L7:
    sta.w light_ring_next_edges,y
    cmp.b work_o
    bne .L8
    dec a
    bra .L9
.L8:
    lda.b work_o
    clc
    adc.w light_ring_widths,x
    bcc .L9
    lda.b #$FF
.L9:
    sta.w light_ring_next_edges+1,y
    inx
    dey
    dey
    bpl .L6
    ply
    lda.b #$E0
    sec
    sbc.b work_p
    sta.b scratch_i
    ldx.w #$0000
.L10:
    lda.b work_o
    sec
    sbc.w light_ring_widths,x
    bcs .L11
    lda.b #$00
.L11:
    sta.w light_ring_next_edges,y
    cmp.b work_o
    bne .L12
    dec a
    bra .L13
.L12:
    lda.b work_o
    clc
    adc.w light_ring_widths,x
    bcc .L13
    lda.b #$FF
.L13:
    sta.w light_ring_next_edges+1,y
    iny
    iny
    inx
    dec.b scratch_i
    bne .L10
    lda.b #$04
    sta.b line_effect_channels
    lda.b work_i
    lsr a
    lsr a
    lsr a
    ora.b #$E0
    pha
    lda.b #$0C
    sta.b blank_wanted
.L14:
    bit.b blank_wanted
    bne .L14
    pla
    sta.l COLDATA
    lda.b #$30
    sta.l WOBJSEL
    lda.b #$20
    sta.l CGWSEL
    lda.b #$13
    sta.l TM
    lda.b #$33
    sta.l CGADSUB
    ldx.w #$0000
    rep #$20
.L15:
    lda.w light_ring_next_edges,x
    sta.w light_ring_edges,x
    inx
    inx
    cpx.w #$01C0
    bcc .L15
    rts

; @routine C2:CB1A EffectLightRingPrepare
; WHAT IT DOES: Sets up the line effect of the round of light and finds its middle.
; HOW: Channel 2 writes both edges of the first window from the table at $7E:F018: 127 lines from $F020
; and 96 from $F11E. The middle is the first hero's place on the screen, at the height of his body.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CB1A, $C2CB1A)
EffectLightRingPrepare:
    rep #$20
    lda.w #$2641
    sta.l DMAP2
    lda.w #$F018
    sta.l A1T2L
    lda.w #$007E
    sta.l A1B2
    lda.w #$7E00
    sta.l DAS2H
    lda.w #$F020
    sta.w flight_moving_pictures+25
    lda.w #$F11E
    sta.w flight_moving_pictures+28
    lda.w #$0000
    sta.w flight_moving_pictures+30
    lda.w object_screen_x
    sta.b work_o
    lda.w object_height
    and.w #$007F
    clc
    adc.w object_lift
    eor.w #$FFFF
    sec
    adc.w object_screen_y
    sep #$20
    sta.b work_p
    lda.b #$FF
    sta.w light_ring_table
    lda.b #$E0
    sta.w flight_moving_pictures+27
    rts

; @routine C2:CB6F EffectLightRingCircle
; WHAT IT DOES: Makes the table of a quarter of a circle: for each height half the width there, both up to
; 255.
; HOW: For 256 angles the sine is the height and the cosine the width written there. Heights that no angle
; hit hold 0 and take the width of the height before; only the first 208 are looked at.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CB6F, $C2CB6F)
EffectLightRingCircle:
    rep #$30
    ldy.w #$0000
.L1:
    rep #$20
    tyx
    lda.l bank0(quarter_sine),x
    sta.b scratch_i
    tya
    eor.w #$01FE
    inc a
    inc a
    tax
    lda.l bank0(quarter_sine),x
    sta.b scratch_k
    sep #$20
    lda.b #$FF
    sta.l WRMPYA
    lda.b scratch_i+1
    beq .L2
    lda.b #$FF
    bra .L3
.L2:
    lda.b scratch_i
    sta.l WRMPYB
    nop
    nop
    nop
    nop
    lda.l RDMPYH
.L3:
    sta.b scratch_i
    lda.b scratch_k+1
    beq .L4
    lda.b #$FF
    bra .L5
.L4:
    lda.b scratch_k
    sta.l WRMPYB
    nop
    nop
    nop
    nop
    lda.l RDMPYH
.L5:
    sta.b scratch_k
    lda.b #$00
    xba
    lda.b scratch_i
    tax
    lda.b scratch_k
    sta.w circle_table,x
    iny
    iny
    cpy.w #$0200
    bcc .L1
    ldx.w #$0000
    ldy.w #$00D0
    lda.b #$FF
    sta.b scratch_i
.L6:
    lda.w circle_table,x
    bne .L7
    lda.b scratch_i
    sta.w circle_table,x
.L7:
    sta.b scratch_i
    inx
    dey
    bne .L6
    rts

; @routine C2:CBEF EffectSparksStep
; WHAT IT DOES: Moves and draws the twenty sparks of the round of light.
; HOW: $08 counts the bytes of the sprites written.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CBEF, $C2CBEF)
EffectSparksStep:
    rep #$10
    ldy.w #$0000
    sty.b scratch_i
.L1:
    jsr.w EffectSparkMove
    rep #$20
    tya
    clc
    adc.w #$0008
    tay
    cpy.w #$00A0
    bcc .L1
    rts

; @routine C2:CC07 EffectSparkMove
; WHAT IT DOES: One frame of one spark: it flies out from the middle, slower and slower, and starts again.
; HOW: Its eight bytes from $F640 on: how far it flies, its time and what is added to it each frame, its
; direction in 256 parts of a circle, a byte not used, the time of its picture and its sprite's tile and
; look. When its time is up it starts again, turned by a 32nd of the circle and with another distance;
; while the round shrinks and is less than half its size it stays out at 255 instead. Sine and cosine of
; the direction times the distance give the place. A spark whose place across or down does not fit in a
; byte is not drawn.
; WAITS: no.
; Entry: the spark's offset. Exit: nothing.
    %at($C2CC07, $C2CC07)
EffectSparkMove:
    sep #$20
    lda.b work_i
    bit.b #$03
    bne .L1
    tya
    lda.w spark_picture_time,y
    clc
    adc.b #$55
    sta.w spark_picture_time,y
    and.b #$03
    asl a
    ora.b #$20
    sta.w spark_tile,y
.L1:
    lda.w spark_time,y
    clc
    adc.w spark_speed,y
    bcc .L2
    lda.w spark_direction,y
    eor.b #$08
    sta.w spark_direction,y
    lda.w spark_distance,y
    eor.b #$10
    sta.w spark_distance,y
    lda.b #$00
    bit.b work_j
    bpl .L2
    bit.b work_i
    bmi .L2
    sta.w spark_speed,y
    lda.b #$FF
    sta.w spark_distance,y
.L2:
    sta.w spark_time,y
    rep #$20
    and.w #$00FF
    eor.w #$00FF
    asl a
    tax
    lda.w #$0100
    sec
    sbc.l bank0(quarter_sine),x
    cmp.w #$0100
    sep #$20
    bcc .L3
    lda.w spark_distance,y
    bra .L4
.L3:
    sta.l WRMPYA
    lda.w spark_distance,y
    sta.l WRMPYB
    nop
    nop
    nop
    nop
    lda.l RDMPYH
.L4:
    sta.b scratch_a
    lda.w spark_direction,y
    and.b #$40
    cmp.b #$40
    rep #$20
    lda.w spark_direction,y
    and.w #$003F
    bcc .L5
    eor.w #$003F
.L5:
    asl a
    asl a
    asl a
    tax
    lda.l bank0(quarter_sine),x
    cmp.w #$0100
    bcc .L6
    lda.w #$00FF
.L6:
    sta.b scratch_c
    txa
    eor.w #$01FE
    inc a
    inc a
    tax
    lda.l bank0(quarter_sine),x
    cmp.w #$0100
    bcc .L7
    lda.w #$00FF
.L7:
    sta.b scratch_e
    sep #$20
    lda.b scratch_a
    sta.l WRMPYA
    lda.b scratch_c
    sta.l WRMPYB
    nop
    nop
    nop
    nop
    lda.l RDMPYH
    sta.b scratch_c
    lda.b scratch_e
    sta.l WRMPYB
    nop
    nop
    nop
    nop
    lda.l RDMPYH
    sta.b scratch_e
    lda.w spark_direction,y
    bmi .L8
    cmp.b #$40
    bcc .L10
    lda.b scratch_e
    eor.b #$FF
    sta.b scratch_e
    lda.b scratch_f
    eor.b #$FF
    sta.b scratch_f
    bra .L10
.L8:
    cmp.b #$C0
    bcs .L9
    lda.b scratch_e
    eor.b #$FF
    sta.b scratch_e
    lda.b scratch_f
    eor.b #$FF
    sta.b scratch_f
.L9:
    lda.b scratch_c
    eor.b #$FF
    sta.b scratch_c
    lda.b scratch_d
    eor.b #$FF
    sta.b scratch_d
.L10:
    rep #$20
    lda.b work_o
    and.w #$00FF
    sec
    sbc.w #$0004
    clc
    adc.b scratch_c
    cmp.w #$0100
    bcs .L11
    sta.b scratch_c
    lda.b work_p
    sec
    sbc.w #$0004
    and.w #$00FF
    clc
    adc.b scratch_e
    cmp.w #$0100
    bcc .L12
.L11:
    rts
.L12:
    sta.b scratch_d
    ldx.b scratch_i
    lda.b scratch_c
    sta.w sprite_table+256,x
    lda.w spark_tile,y
    sta.w sprite_table+258,x
    inx
    inx
    inx
    inx
    stx.b scratch_i
    rts

; @routine C2:CD55 EffectSparksHide
; WHAT IT DOES: Takes the sprites of the twenty sparks off the screen.
; HOW: Writes a place below the picture, the last sprite first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CD55, $C2CD55)
EffectSparksHide:
    rep #$30
    ldx.w #$004C
    lda.w #$E0FF
.L1:
    sta.w sprite_table+256,x
    dex
    dex
    dex
    dex
    bpl .L1
    rts

; @routine C2:CD67 EffectSparksPrepare
; WHAT IT DOES: Gets the sparks ready.
; HOW: Their tiles and colours, then their records.
; WAITS: as sending the tiles does.
; Entry: nothing. Exit: nothing.
    %at($C2CD67, $C2CD67)
EffectSparksPrepare:
    rep #$10
    jsr.w EffectSparksSendTiles
    jsr.w EffectSparksStart
    rts

; @routine C2:CD70 EffectSparksSendTiles
; WHAT IT DOES: Loads the sparks' colours and sends their four tiles.
; HOW: The colour set $83 is loaded the way an effect on the second hero gets his, and five of its colours
; are copied to the palettes at $BE00 as well. In the vertical blank four tiles from $7E:39E0 on go to
; $7200 in the video memory, an empty one from $7E:CB00 behind each, and eight empty ones to $7300, the
; row below.
; WAITS: until the interrupt has cleared bit 1 of $EC.
; Entry: nothing. Exit: nothing.
    %at($C2CD70, $C2CD70)
EffectSparksSendTiles:
    ldy.w #$0200
    sty.b object_now
    sep #$20
    lda.b #$83
    sta.w object_effect_colours,y
    jsl low(EffectPictureGatherFar)
    rep #$20
    lda.w sprite_palettes+140
    sta.w moved_palettes+396
    lda.w sprite_palettes+142
    sta.w moved_palettes+398
    lda.w sprite_palettes+144
    sta.w moved_palettes+400
    lda.w sprite_palettes+146
    sta.w moved_palettes+402
    lda.w sprite_palettes+148
    sta.w moved_palettes+404
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    ldy.w #$1801
    sty.w DMAP7
    sty.w DMAP6
    lda.b #$7E
    sta.w A1B7
    sta.w A1B6
    lda.b #$02
    sta.b blank_wanted
.L1:
    bit.b blank_wanted
    bne .L1
    ldy.w #$39E0
    sty.w A1T7L
    lda.b #$80
    sta.w VMAIN
    ldy.w #$7200
    sty.w VMADDL
    lda.b #$04
.L2:
    pha
    ldy.w #$0020
    sty.w DAS7L
    sty.w DAS6L
    lda.b #$80
    sta.w MDMAEN
    ldy.w #$CB00
    sty.w A1T6L
    lda.b #$40
    sta.w MDMAEN
    pla
    dec a
    bne .L2
    ldy.w #$7300
    sty.w VMADDL
    lda.b #$08
.L3:
    pha
    ldy.w #$CB00
    sty.w A1T6L
    ldy.w #$0020
    sty.w DAS6L
    lda.b #$40
    sta.w MDMAEN
    pla
    dec a
    bne .L3
    plb
    rts

; @routine C2:CE11 EffectSparksStart
; WHAT IT DOES: Gives the twenty sparks their first records.
; HOW: Copies 160 bytes from the ROM, the last first, as words that overlap by a byte.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CE11, $C2CE11)
EffectSparksStart:
    rep #$20
    ldx.w #$009E
.L1:
    lda.l mirror(spark_starts,2),x
    sta.w spark_distance,x
    dex
    bpl .L1
    rts
