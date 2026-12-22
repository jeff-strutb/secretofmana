; Walking on the map: whether an object may take its step, and sliding along slanting edges and corners.

; @routine C1:B93E ObjectCheckStep
; WHAT IT DOES: Tells if an object is stopped on its way, and lets it slide where it can.
; HOW: Looks first at the tile its middle would come to. Tiles from number $4D on
; are only for the hero a player leads, or for the others too where bit 14 of the
; tile's first word is set; bit 12 closes a tile to all but the heroes. While an
; event runs, or $E01C of the record is set, they are closed to these too (the
; first kind only while $FF is 0). On a tile with bit 3, where one changes level,
; nothing else is looked at. Then come the edges.
; WAITS: no.
; Entry: the values listed at the top of the file. Exit: true if it is stopped;
; the step in $1E, $1F as it may be taken.
    %at($C1B93E, $C1B93E)
ObjectCheckStep:
    sep #$20
    rep #$10
    lda.b work_o
    cmp.b #$80
    rep #$20
    and.w #$000F
    bcs .L1
    clc
    adc.b work_c
    cmp.b map_wrap_width
    bcc .L2
    sbc.b map_wrap_width
    bra .L2
.L1:
    eor.w #$FFFF
    sec
    adc.b work_c
    bpl .L2
    clc
    adc.b map_wrap_width
.L2:
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_i
    sep #$20
    lda.b work_p
    cmp.b #$80
    rep #$20
    and.w #$000F
    bcs .L3
    clc
    adc.b object_now
    cmp.b map_wrap_height
    bcc .L4
    sbc.b map_wrap_height
    bra .L4
.L3:
    eor.w #$FFFF
    sec
    adc.b object_now
    bpl .L4
    clc
    adc.b map_wrap_height
.L4:
    and.w #$0FF0
    asl a
    asl a
    asl a
    ora.b scratch_i
    tay
    lda.b [scratch_k],y
    and.w #$00FF
    sta.b scratch_a
    asl a
    asl a
    tay
    sep #$20
    ldx.b work_a
    lda.b scratch_a
    cmp.b event_field_first
    bcc .L7
    cpx.w #$0600
    bcs .L5
    lda.w object_player,x
    bne .L6
    rep #$20
    lda.b [scratch_n],y
    bit.w #$4000
    bne .L7
.L5:
    sec
    rtl
.L6:
    lda.b leave_state
    bne .L7
    lda.b event_state
    ora.w object_deed,x
    bne .L5
.L7:
    rep #$20
    lda.b [scratch_n],y
    bit.w #$1000
    sep #$20
    beq .L8
    cpx.w #$0600
    bcs .L5
    lda.b event_state
    ora.w object_deed,x
    bne .L5
.L8:
    and.b #$08
    beq .L9
    clc
    rtl
.L9:
    jsr.w ObjectCheckEdges
    rtl

; @routine C1:B9EA ObjectCheckAcross
; WHAT IT DOES: Tells if an object can go on to the left or right, and else turns
; its step into one up or down where it can slide.
; HOW: Looks at the side ahead, half its width and the step away, from 4 dots
; below its place upwards. Stopped at a slanting edge it gets a step down of the
; same length beside the one it has, and both are checked; at a corner it gets
; the step down alone. The step down it already has is added in two's complement
; but then read as a direction bit and a length, so a step up of n dots, more
; than 4, looks 132 - n dots up instead of n - 4: an original slip.
; WAITS: no.
; Entry: the steps in $1E and $1F; true to be told only, without sliding. Exit:
; true if it is stopped.
    %at($C1B9EA, $C1B9EA)
ObjectCheckAcross:
    php
    lda.b work_k
    lsr a
    clc
    adc.b work_o
    cmp.b #$80
    rep #$20
    and.w #$007F
    bcs .L1
    clc
    adc.b work_c
    cmp.b map_wrap_width
    bcc .L2
    sbc.b map_wrap_width
    bra .L2
.L1:
    eor.w #$FFFF
    sec
    adc.b work_c
    bpl .L2
    clc
    adc.b map_wrap_width
.L2:
    sta.b scratch_e
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_i
    sep #$20
    lda.b work_p
    bpl .L3
    eor.b #$7F
    inc a
.L3:
    clc
    adc.b #$04
    cmp.b #$80
    rep #$20
    and.w #$007F
    bcs .L4
    adc.b object_now
    cmp.b map_wrap_height
    bcc .L5
    sbc.b map_wrap_height
    bra .L5
.L4:
    eor.w #$FFFF
    sec
    adc.b object_now
    bpl .L5
    clc
    adc.b map_wrap_height
.L5:
    pha
    xba
    sep #$20
    lda.b scratch_e
    rep #$20
    and.w #$0F0F
    sta.b scratch_e
    pla
    and.w #$0FF0
    asl a
    asl a
    asl a
    ora.b scratch_i
    sta.b scratch_i
    tay
    lda.b [scratch_k],y
    and.w #$00FF
    asl a
    asl a
    tay
    sep #$20
    lda.b [scratch_n],y
    sta.b scratch_h
    iny
    iny
    lda.b [scratch_n],y
    sta.b scratch_g
    and.b #$F0
    cmp.b #$10
    beq .L6
    stz.b scratch_g
.L6:
    jsr.w ObjectProbeUpwards
    bcs .L7
    plp
    clc
    rts
.L7:
    plp
    bcs .L9
    lda.b scratch_c
    bne .L10
.L8:
    stz.b work_o
.L9:
    sec
    rts
.L10:
    cmp.b #$08
    bcc .L13
    beq .L12
    cmp.b #$09
    bne .L8
    lda.b work_o
    eor.b #$80
.L11:
    sta.b work_p
    stz.b work_o
    inc.b work_n
    sec
    brl ObjectCheckUpDown
.L12:
    lda.b work_o
    bra .L11
.L13:
    bit.b work_o
    bmi .L15
    cmp.b #$05
    bne .L14
    lda.b work_o
    sta.b work_p
    inc.b work_n
    brl ObjectCheckSlanting
.L14:
    cmp.b #$07
    bne .L8
    lda.b work_o
    eor.b #$80
    sta.b work_p
    inc.b work_n
    brl ObjectCheckSlanting
.L15:
    cmp.b #$04
    bne .L16
    lda.b work_o
    sta.b work_p
    inc.b work_n
    brl ObjectCheckSlanting
.L16:
    cmp.b #$06
    bne .L8
    lda.b work_o
    eor.b #$80
    sta.b work_p
    inc.b work_n
    brl ObjectCheckSlanting

; @routine C1:BAE2 ObjectCheckUpDown
; WHAT IT DOES: Tells if an object can go on up or down, and else turns its step
; into one across where it can slide.
; HOW: Looks at the side ahead, 4 dots and the step away, from its right end
; leftwards. Else as ObjectCheckAcross.
; WAITS: no.
; Entry: the steps in $1E and $1F; true to be told only, without sliding. Exit:
; true if it is stopped.
    %at($C1BAE2, $C1BAE2)
ObjectCheckUpDown:
    php
    lda.b work_p
    clc
    adc.b #$04
    cmp.b #$80
    rep #$20
    and.w #$007F
    bcs .L1
    clc
    adc.b object_now
    cmp.b map_wrap_height
    bcc .L2
    sbc.b map_wrap_height
    bra .L2
.L1:
    eor.w #$FFFF
    sec
    adc.b object_now
    bpl .L2
    clc
    adc.b map_wrap_height
.L2:
    sta.b scratch_e
    and.w #$0FF0
    asl a
    asl a
    asl a
    sta.b scratch_i
    sep #$20
    lda.b work_o
    bpl .L3
    eor.b #$7F
    inc a
.L3:
    sta.b scratch_a
    lda.b work_k
    lsr a
    clc
    adc.b scratch_a
    bpl .L4
    rep #$20
    ora.w #$FF00
    clc
    adc.b work_c
    bpl .L5
    clc
    adc.b map_wrap_width
    bra .L5
.L4:
    rep #$20
    and.w #$007F
    clc
    adc.b work_c
    cmp.b map_wrap_width
    bcc .L5
    sbc.b map_wrap_width
.L5:
    pha
    xba
    sep #$20
    lda.b scratch_e
    rep #$20
    xba
    and.w #$0F0F
    sta.b scratch_e
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$007F
    ora.b scratch_i
    sta.b scratch_i
    tay
    lda.b [scratch_k],y
    and.w #$00FF
    asl a
    asl a
    tay
    sep #$20
    lda.b [scratch_n],y
    sta.b scratch_h
    iny
    iny
    lda.b [scratch_n],y
    sta.b scratch_g
    and.b #$F0
    cmp.b #$10
    beq .L6
    stz.b scratch_g
.L6:
    jsr.w ObjectProbeLeftwards
    bcs .L7
    plp
    clc
    rts
.L7:
    plp
    bcs .L9
    lda.b scratch_c
    bne .L10
.L8:
    stz.b work_p
.L9:
    sec
    rts
.L10:
    cmp.b #$08
    bcc .L13
    beq .L12
    cmp.b #$09
    bne .L8
    lda.b work_p
    eor.b #$80
.L11:
    sta.b work_o
    stz.b work_p
    inc.b work_m
    sec
    brl ObjectCheckAcross
.L12:
    lda.b work_p
    bra .L11
.L13:
    bit.b work_p
    bmi .L15
    cmp.b #$04
    bne .L14
    lda.b work_p
    sta.b work_o
    inc.b work_m
    brl ObjectCheckSlanting
.L14:
    cmp.b #$07
    bne .L8
    lda.b work_p
    eor.b #$80
    sta.b work_o
    inc.b work_m
    brl ObjectCheckSlanting
.L15:
    cmp.b #$05
    bne .L16
    lda.b work_p
    sta.b work_o
    inc.b work_m
    brl ObjectCheckSlanting
.L16:
    cmp.b #$06
    bne .L8
    lda.b work_p
    eor.b #$80
    sta.b work_o
    inc.b work_m
    brl ObjectCheckSlanting

; @routine C1:BBE3 ObjectCheckEdges
; WHAT IT DOES: Tells if an object's step is stopped by what lies ahead of it.
; HOW: A step in one direction may slide; a slanting one is tried in its parts. No
; step at all counts as stopped.
; WAITS: no.
; Entry: the steps in $1E and $1F. Exit: true if it is stopped.
    %at($C1BBE3, $C1BBE3)
ObjectCheckEdges:
    sep #$20
    lda.b work_o
    bne .L2
    lda.b work_p
    beq .L1
    clc
    brl ObjectCheckUpDown
.L1:
    sec
    rts
.L2:
    lda.b work_p
    bne ObjectCheckSlanting
    clc
    brl ObjectCheckAcross

; @routine C1:BBFB ObjectCheckSlanting
; WHAT IT DOES: Takes as much of a slanting step as the ground allows.
; HOW: Both parts together, then only the part across, then only the one up or
; down. What cannot be taken is set to 0.
; WAITS: no.
; Entry: the steps in $1E and $1F. Exit: true if nothing is left of the step.
    %at($C1BBFB, $C1BBFB)
ObjectCheckSlanting:
    sec
    jsr.w ObjectCheckAcross
    bcs .L1
    sec
    jsr.w ObjectCheckUpDown
    bcs .L1
    rts
.L1:
    lda.b work_p
    pha
    stz.b work_p
    sec
    jsr.w ObjectCheckAcross
    bcs .L2
    pla
    rts
.L2:
    pla
    sta.b work_p
    lda.b work_o
    pha
    stz.b work_o
    sec
    jsr.w ObjectCheckUpDown
    bcs .L3
    pla
    rts
.L3:
    pla
    stz.b work_o
    stz.b work_p
    sec
    rts

; @routine C1:BC2C ObjectCheckBothUnused
; WHAT IT DOES: Tries the step across and then the one up or down, without sliding.
; HOW: The second only if the first is not stopped. Nothing calls it; the original
; leaves the answer in the carry.
; WAITS: no.
; Entry: the steps in $1E and $1F. Exit: nothing.
    %at($C1BC2C, $C1BC2C)
ObjectCheckBothUnused:
    sec
    jsr.w ObjectCheckAcross
    bcs .L1
    sec
    jsr.w ObjectCheckUpDown
.L1:
    rts

; @routine C1:BC37 ObjectProbeLeftwards
; WHAT IT DOES: Tells if the ground along the upper or lower side of an object is closed.
; HOW: Goes from its right end cell by cell to the left, as far as it is wide. A
; wall under only its right or left 8 dots, while it goes straight up or down, is
; a corner it can slip round. In a tile with a slanting edge the ends of the
; object are held against the diagonal; a tile that is solid at the side the
; object comes from stops it at once. Going straight, a dot or two in the very
; tip of the solid half do not count.
; WAITS: no.
; Entry: the right end in $04, $05 and $08 with its tile in $06, $07; the steps.
; Exit: true if it is closed, and why in $02.
    %at($C1BC37, $C1BC37)
ObjectProbeLeftwards:
    sep #$20
    lda.b work_k
    sta.b scratch_d
    stz.b scratch_c
    lda.b scratch_h
    and.b #$07
    beq .L1
    cmp.b #$04
    bcs .L1
    cmp.b #$03
    beq .L4
    eor.b work_l
    and.b #$03
    cmp.b #$03
    beq .L4
.L1:
    lda.b scratch_g
    and.b #$07
    bne .L6
    lda.b scratch_e
    sec
    sbc.b scratch_d
    bpl .L2
    brl .L22
.L2:
    clc
    rts
.L3:
    sec
    rts
.L4:
    lda.b work_o
    bne .L3
    lda.b scratch_e
    cmp.b #$08
    bcs .L3
    lda.b #$09
    bit.b work_p
    bpl .L5
    lda.b #$08
.L5:
    sta.b scratch_c
    lda.b scratch_e
    sec
    sbc.b scratch_d
    brl .L22
.L6:
    cmp.b #$04
    bne .L9
    lda.b scratch_e
    cmp.b scratch_f
    bcs .L8
.L7:
    lda.b #$04
    sta.b scratch_c
    sec
    rts
.L8:
    beq .L7
    sbc.b scratch_d
    bmi .L7
    cmp.b scratch_f
    beq .L7
    bcc .L7
    clc
    rts
.L9:
    cmp.b #$05
    bne .L13
    bit.b work_p
    bmi .L10
    lda.b work_o
    bne .L10
    lda.b scratch_e
    cmp.b #$02
    bcc .L12
.L10:
    lda.b scratch_e
    cmp.b scratch_f
    bcc .L11
    lda.b #$05
    sta.b scratch_c
    sec
    rts
.L11:
    sec
    sbc.b scratch_d
    bmi .L22
.L12:
    clc
    rts
.L13:
    cmp.b #$06
    bne .L16
    lda.b scratch_e
    eor.b #$0F
    cmp.b scratch_f
    bcc .L15
.L14:
    lda.b #$06
    sta.b scratch_c
    sec
    rts
.L15:
    lda.b scratch_e
    sec
    sbc.b scratch_d
    bmi .L14
    eor.b #$0F
    cmp.b scratch_f
    bcs .L14
    clc
    rts
.L16:
    cmp.b #$07
    bne .L21
    bit.b work_p
    bpl .L17
    lda.b work_o
    bne .L17
    lda.b scratch_e
    cmp.b #$02
    bcc .L20
.L17:
    lda.b scratch_e
    eor.b #$0F
    cmp.b scratch_f
    bcs .L19
.L18:
    lda.b #$07
    sta.b scratch_c
    sec
    rts
.L19:
    beq .L18
    lda.b scratch_e
    sec
    sbc.b scratch_d
    bmi .L22
.L20:
    clc
    rts
.L21:
    clc
    rts
.L22:
    eor.b #$FF
    inc a
.L23:
    sta.b scratch_d
    lda.b #$0F
    sta.b scratch_e
    lda.b scratch_i
    and.b #$7F
    dec a
    bpl .L24
    lda.b layer_1_tiles_x
    dec a
.L24:
    bit.b scratch_i
    bpl .L25
    ora.b #$80
.L25:
    sta.b scratch_i
    ldy.b scratch_i
    lda.b [scratch_k],y
    rep #$20
    and.w #$00FF
    asl a
    asl a
    tay
    sep #$20
    lda.b [scratch_n],y
    sta.b scratch_h
    iny
    iny
    lda.b [scratch_n],y
    sta.b scratch_g
    and.b #$F0
    cmp.b #$10
    beq .L26
    stz.b scratch_g
.L26:
    lda.b scratch_h
    and.b #$07
    beq .L27
    cmp.b #$04
    bcs .L27
    cmp.b #$03
    beq .L30
    eor.b work_l
    and.b #$03
    cmp.b #$03
    beq .L30
.L27:
    lda.b scratch_g
    and.b #$07
    bne .L32
    lda.b scratch_d
    sec
    sbc.b #$10
    bpl .L23
    lda.b scratch_c
    bne .L29
    clc
    rts
.L28:
    stz.b scratch_c
.L29:
    sec
    rts
.L30:
    lda.b work_o
    bne .L28
    lda.b scratch_c
    bne .L28
    lda.b scratch_e
    sec
    sbc.b scratch_d
    bmi .L28
    cmp.b #$08
    bcc .L28
    lda.b #$08
    bit.b work_p
    bpl .L31
    lda.b #$09
.L31:
    sta.b scratch_c
    sec
    rts
.L32:
    cmp.b #$04
    bne .L37
    lda.b scratch_e
    sec
    sbc.b scratch_d
    bpl .L34
.L33:
    lda.b #$04
    sta.b scratch_c
    sec
    rts
.L34:
    sta.b scratch_e
    bit.b work_p
    bpl .L35
    lda.b work_o
    bne .L35
    lda.b scratch_e
    cmp.b #$0E
    bcs .L36
.L35:
    lda.b scratch_e
    cmp.b scratch_f
    beq .L33
    bcc .L33
.L36:
    clc
    rts
.L37:
    cmp.b #$05
    bne .L39
    lda.b scratch_c
    cmp.b #$08
    bcs .L38
    lda.b #$05
    sta.b scratch_c
.L38:
    sec
    rts
.L39:
    cmp.b #$06
    bne .L44
    lda.b scratch_e
    sec
    sbc.b scratch_d
    bpl .L41
.L40:
    lda.b #$06
    sta.b scratch_c
    sec
    rts
.L41:
    sta.b scratch_e
    bit.b work_p
    bpl .L42
    lda.b work_o
    bne .L42
    lda.b scratch_e
    cmp.b #$0E
    bcs .L43
.L42:
    lda.b scratch_e
    eor.b #$0F
    cmp.b scratch_f
    bcs .L40
.L43:
    clc
    rts
.L44:
    cmp.b #$07
    bne .L46
    lda.b scratch_c
    cmp.b #$08
    bcs .L45
    lda.b #$07
    sta.b scratch_c
.L45:
    sec
    rts
.L46:
    clc
    rts

; @routine C1:BE15 ObjectProbeUpwards
; WHAT IT DOES: Tells if the ground along the left or right side of an object is closed.
; HOW: As ObjectProbeLeftwards, from the lower end 8 dots up, which reaches into
; one more cell at the most. Going straight, up to four dots in the tip of a solid
; half do not count.
; WAITS: no.
; Entry: the lower end in $04, $05 and $08 with its tile in $06, $07; the steps.
; Exit: true if it is closed, and why in $02.
    %at($C1BE15, $C1BE15)
ObjectProbeUpwards:
    sep #$20
    lda.b #$08
    sta.b scratch_d
    stz.b scratch_c
    lda.b scratch_h
    and.b #$07
    beq .L1
    cmp.b #$04
    bcs .L1
    cmp.b #$03
    beq .L5
    eor.b work_l
    and.b #$03
    cmp.b #$03
    beq .L5
.L1:
    lda.b scratch_g
    and.b #$07
    bne .L7
    lda.b scratch_f
    sec
    sbc.b scratch_d
    bpl .L3
.L2:
    brl .L23
.L3:
    clc
    rts
.L4:
    sec
    rts
.L5:
    lda.b work_p
    bne .L4
    lda.b scratch_f
    cmp.b #$08
    bcs .L4
    lda.b #$09
    bit.b work_o
    bpl .L6
    lda.b #$08
.L6:
    sta.b scratch_c
    lda.b scratch_f
    sec
    sbc.b scratch_d
    bmi .L2
    sec
    rts
.L7:
    cmp.b #$04
    bne .L11
    bit.b work_o
    bmi .L8
    lda.b work_p
    bne .L8
    lda.b scratch_f
    cmp.b #$04
    bcc .L10
.L8:
    lda.b scratch_f
    cmp.b scratch_e
    bcc .L9
    lda.b #$04
    sta.b scratch_c
    sec
    rts
.L9:
    sec
    sbc.b scratch_d
    bmi .L23
.L10:
    clc
    rts
.L11:
    cmp.b #$05
    bne .L14
    lda.b scratch_f
    cmp.b scratch_e
    bcs .L13
.L12:
    lda.b #$05
    sta.b scratch_c
    sec
    rts
.L13:
    beq .L12
    sec
    sbc.b scratch_d
    bmi .L12
    cmp.b scratch_e
    bcc .L12
    beq .L12
    clc
    rts
.L14:
    cmp.b #$06
    bne .L17
    lda.b scratch_e
    eor.b #$0F
    cmp.b scratch_f
    bcc .L16
.L15:
    lda.b #$06
    sta.b scratch_c
    sec
    rts
.L16:
    lda.b scratch_f
    sec
    sbc.b scratch_d
    bmi .L15
    eor.b #$0F
    cmp.b scratch_e
    bcs .L15
    clc
    rts
.L17:
    cmp.b #$07
    bne .L22
    bit.b work_o
    bpl .L18
    lda.b work_p
    bne .L18
    lda.b scratch_f
    cmp.b #$04
    bcc .L21
.L18:
    lda.b scratch_e
    eor.b #$0F
    cmp.b scratch_f
    bcs .L20
.L19:
    lda.b #$07
    sta.b scratch_c
    sec
    rts
.L20:
    beq .L19
    lda.b scratch_f
    sec
    sbc.b scratch_d
    bmi .L23
.L21:
    clc
    rts
.L22:
    clc
    rts
.L23:
    eor.b #$FF
    inc a
    sta.b scratch_d
    lda.b #$0F
    sta.b scratch_f
    lda.b scratch_i+1
    asl.b scratch_i
    rol a
    and.b #$7F
    dec a
    bpl .L24
    lda.b layer_1_tiles_y
    dec a
.L24:
    lsr a
    sta.b scratch_i+1
    ror.b scratch_i
    ldy.b scratch_i
    lda.b [scratch_k],y
    rep #$20
    and.w #$00FF
    asl a
    asl a
    tay
    sep #$20
    lda.b [scratch_n],y
    sta.b scratch_h
    iny
    iny
    lda.b [scratch_n],y
    sta.b scratch_g
    and.b #$F0
    cmp.b #$10
    beq .L25
    stz.b scratch_g
.L25:
    lda.b scratch_h
    and.b #$07
    beq .L26
    cmp.b #$04
    bcs .L26
    cmp.b #$03
    beq .L29
    eor.b work_l
    and.b #$03
    cmp.b #$03
    beq .L29
.L26:
    lda.b scratch_g
    and.b #$07
    bne .L31
    lda.b scratch_c
    bne .L28
    clc
    rts
.L27:
    stz.b scratch_c
.L28:
    sec
    rts
.L29:
    lda.b work_p
    bne .L27
    lda.b scratch_c
    bne .L27
    lda.b scratch_f
    sec
    sbc.b scratch_d
    cmp.b #$08
    bcc .L27
    lda.b #$08
    bit.b work_o
    bpl .L30
    lda.b #$09
.L30:
    sta.b scratch_c
    sec
    rts
.L31:
    cmp.b #$04
    bne .L33
    lda.b scratch_c
    cmp.b #$08
    bcs .L32
    lda.b #$04
    sta.b scratch_c
.L32:
    sec
    rts
.L33:
    cmp.b #$05
    bne .L38
    bit.b work_o
    bpl .L34
    lda.b work_p
    bne .L34
    lda.b scratch_f
    cmp.b #$0C
    bcs .L37
.L34:
    lda.b scratch_f
    sec
    sbc.b scratch_d
    cmp.b scratch_e
    bcs .L36
.L35:
    lda.b #$05
    sta.b scratch_c
    sec
    rts
.L36:
    beq .L35
.L37:
    clc
    rts
.L38:
    cmp.b #$06
    bne .L41
    bit.b work_o
    bmi .L39
    lda.b work_p
    bne .L39
    lda.b scratch_f
    cmp.b #$0C
    bcs .L40
.L39:
    lda.b scratch_f
    sec
    sbc.b scratch_d
    eor.b #$0F
    cmp.b scratch_e
    bcc .L40
    lda.b #$06
    sta.b scratch_c
    sec
    rts
.L40:
    clc
    rts
.L41:
    cmp.b #$07
    bne .L43
    lda.b scratch_c
    cmp.b #$08
    bcs .L42
    lda.b #$07
    sta.b scratch_c
.L42:
    sec
    rts
.L43:
    clc
    rts
