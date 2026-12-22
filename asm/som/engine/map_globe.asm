; The world shown as a globe, which can be turned and travelled round.

; @routine C0:A5CC MapGlobeShow
; WHAT IT DOES: Shows the world as a globe until the player leaves it.
; HOW: The first three bytes of the jump at $0100, which the vertical blank
; interrupt goes through, are kept and put back at the end. The place of the
; flight, an eighth of $FA and $FC, is the field in the middle. The first
; picture is made before the interrupts start.
; WAITS: as the globe's loop does.
; Entry: nothing. Exit: nothing.
    %at($C0A5CC, $C0A5CC)
MapGlobeShow:
    jsr.w ScreenSwitchOff
    sep #$30
    lda.w vertical_blank_jump
    pha
    lda.w vertical_blank_jump+1
    pha
    lda.w vertical_blank_jump+2
    pha
    jsr.w MapGlobeSetUp
    jsl low(MapWorldMarksSetUp)
    jsr.w MapWorldCopyUnpacker
    jsr.w MapGlobeMakeRows
    rep #$20
    sep #$10
    lda.b world_x
    lsr a
    lsr a
    lsr a
    sta.b scratch_i
    lda.b world_y
    lsr a
    lsr a
    lsr a
    sta.b scratch_k
    stz.b work_o
    jsr.w MapGlobeSetBlank
    rep #$20
    lda.w #$0001
    stz.b scratch_o
    sta.b scratch_m
    sep #$20
    jsr.w MapGlobeClear
    jsr.w MapGlobeDraw
    jmp.w MapGlobeRun

; @routine C0:A615 MapGlobeClear
; WHAT IT DOES: Empties the picture of the globe and sets its first turn.
; HOW: The picture is 128 rows of 128 tile numbers at $7F:0000; tile $C0 is
; empty. $1E keeps the interrupt from using the matrix until the picture is
; made.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0A615, $C0A615)
MapGlobeClear:
    sep #$30
    inc.b work_o
    sep #$30
    lda.b #$01
    stz.w WMADDL
    stz.w WMADDM
    sta.w WMADDH
    ldx.b #$40
    ldy.b #$00
    lda.b #$C0
.L1:
    sta.w WMDATA
    iny
    bne .L1
    dex
    bne .L1
    jmp.w MapGlobeTurn

; @routine C0:A638 MapGlobeSetBlank
; WHAT IT DOES: Sends the vertical blank interrupt to the globe's own handler.
; HOW: Copies a jump of four bytes to $0100, the last byte first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0A638, $C0A638)
MapGlobeSetBlank:
    sep #$30
    ldx.b #$03
.L1:
    lda.w globe_blank_jump,x
    sta.w vertical_blank_jump,x
    dex
    bpl .L1
    rts

; @routine C0:A64A MapGlobeVerticalBlank
; WHAT IT DOES: The globe's vertical blank: counts the frame, sends the marker's
; sprites, then does one step of a fade or sends a third of a new picture, and
; sets the matrix.
; HOW: Fades ($0C) begin only when a picture has been shown ($0D). While one runs no
; new picture is sent. $0E counts the thirds from 1 to 3 and back to 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0A64A, $C0A64A)
MapGlobeVerticalBlank:
    rep #$30
    pha
    phx
    phy
    phd
    phb
    sep #$30
    lda.l RDNMI
    lda.b #$00
    pha
    plb
    rep #$20
    lda.w #$0000
    tcd
    lda.b frame_counter
    inc a
    sta.b frame_counter
    jsl low(MapWorldFrameMiddle)
    sep #$20
    lda.b scratch_n
    beq .L1
    lda.b scratch_m
    beq .L1
    jsr.w MapGlobeFade
    bra .L2
.L1:
    lda.b scratch_o
    beq .L2
    tay
    inc a
    and.b #$03
    sta.b scratch_o
    jsr.w MapGlobeSendPart
.L2:
    jsr.w MapGlobeSetMatrix
    rep #$30
    plb
    pld
    ply
    plx
    pla
    rti

; @routine C0:A691 MapGlobeSetMatrix
; WHAT IT DOES: Turns the picture of the globe to the heading.
; HOW: The cosine at $36 is the first and last number of the matrix, the sine at $38
; the second and, with the other sign, the third. Nothing happens while a picture
; is being sent ($0E), before the first one ($0D) or while one is made ($1E).
; $1F is emptied, so that the heading may change again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0A691, $C0A691)
MapGlobeSetMatrix:
    sep #$30
    lda.b scratch_o
    beq .L2
.L1:
    rts
.L2:
    lda.b scratch_n
    beq .L1
    lda.b work_o
    bne .L1
    stz.b work_p
    lda.b flight_matrix_cosine
    sta.w M7A
    lda.b flight_matrix_cosine+1
    sta.w M7A
    lda.b flight_matrix_cosine
    sta.w M7D
    lda.b flight_matrix_cosine+1
    sta.w M7D
    lda.b flight_matrix_sine
    sta.w M7B
    lda.b flight_matrix_sine+1
    sta.w M7B
    lda.b flight_matrix_sine
    eor.b #$FF
    clc
    adc.b #$01
    sta.w M7C
    lda.b flight_matrix_sine+1
    eor.b #$FF
    adc.b #$00
    sta.w M7C
    rts

; @routine C0:A6D4 MapGlobeFade
; WHAT IT DOES: One step of the globe's fading in or out.
; HOW: The count at $0C goes up by 1 a frame. From 1 to $3F it brightens, from $80 to
; $FF it darkens; at the end it is 0. The brightness is a quarter of the count, or of
; its complement, and is left alone where that would be 16 or more.
; WAITS: no.
; Entry: a the count before the step. Exit: nothing.
    %at($C0A6D4, $C0A6D4)
MapGlobeFade:
    tax
    bmi .L1
    inc a
    and.b #$3F
    sta.b scratch_m
    bra .L2
.L1:
    inc a
    sta.b scratch_m
    bne .L2
    rts
.L2:
    txa
    cmp.b #$80
    bcc .L3
    eor.b #$FF
.L3:
    cmp.b #$40
    bcs .L4
    lsr a
    lsr a
    sta.w INIDISP
.L4:
    rts

; @routine C0:A6F5 MapGlobeSendPart
; WHAT IT DOES: Sends a third of the globe's picture to video memory.
; HOW: Only the low bytes, the tile numbers, are written, $1556 of them each time; the
; place in bank 7F and in video memory is the same number. With the last third the
; line effects are stopped and $0D says that there is a picture.
; WAITS: no.
; Entry: y the third, 1 to 3. Exit: nothing.
    %at($C0A6F5, $C0A6F5)
MapGlobeSendPart:
    stz.w VMAIN
    lda.b #$7F
    sta.w A1B7
    rep #$20
    lda.w #$1800
    sta.w DMAP7
    lda.w #$1556
    sta.w DAS7L
    dey
    bne .L1
    lda.w #$0000
    bra .L3
.L1:
    dey
    bne .L2
    lda.w #$1555
    bra .L3
.L2:
    lda.w #$2AAA
    ldx.b #$00
    stx.w HDMAEN
    ldx.b #$01
    stx.b scratch_n
.L3:
    sta.w A1T7L
    sta.w VMADDL
    ldx.b #$80
    stx.w MDMAEN
    rts

; @routine C0:A733 MapGlobeRun
; WHAT IT DOES: The globe's loop: moves it by the pad until the player leaves it or asks for
; the flat map.
; HOW: After each move a new picture is made, and the next move waits until it has been
; sent. In a frame without a move only bit 0 of the frame counter is waited for. At
; the end the jump of the interrupt is put back.
; WAITS: for a whole vertical blank at the start; for the interrupt to send the picture
; and end the fade ($0E and $0C), and for the frame counter $F4.
; Entry: s1, s2 and s3 the third, second and first byte of the jump that was at $0100.
; Exit: nothing.
    %at($C0A733, $C0A733)
MapGlobeRun:
    sep #$20
.L1:
    lda.w RDNMI
    bpl .L1
.L2:
    lda.w RDNMI
    bmi .L2
    lda.b #$81
    sta.w NMITIMEN
.L3:
    rep #$20
    sep #$30
.L4:
    lda.b scratch_o
    bne .L4
    lda.b scratch_m
    bne .L4
.L5:
    jsr.w MapGlobeSteer
    bcs .L9
    sep #$20
    cmp.b #$01
    bcs .L8
    lda.b #$01
    bit.b frame_counter
    beq .L7
.L6:
    bit.b frame_counter
    bne .L6
    bra .L5
.L7:
    bit.b frame_counter
    beq .L7
    bra .L5
.L8:
    jsr.w MapGlobeDraw
    bra .L3
.L9:
    sep #$20
    cmp.b #$01
    bcc .L10
    sep #$20
    pla
    sta.w vertical_blank_jump+2
    pla
    sta.w vertical_blank_jump+1
    pla
    sta.w vertical_blank_jump
    jmp.w MapFlatShow
.L10:
    sep #$20
    pla
    sta.w vertical_blank_jump+2
    pla
    sta.w vertical_blank_jump+1
    pla
    sta.w vertical_blank_jump
    rts

; @routine C0:A7D8 MapGlobeSteer
; WHAT IT DOES: Reads the pad for the globe: R asks for the flat map, B leaves, left and right
; turn, up and down travel along the heading.
; HOW: The heading turns at most once between two uses of the matrix ($1F). A step
; is the flight's own, with a divisor of 11: down adds it to the place at $08 and $0A, up
; takes it away.
; WAITS: as reading the pads does.
; Entry: nothing. Exit: c set to end the globe, with a 1 for the flat map and 0 to leave;
; c clear with a 1 when the place has changed, 0 when not.
    %at($C0A7D8, $C0A7D8)
MapGlobeSteer:
    jsr.w FlightReadPads
    sep #$30
    lda.b #$10
    trb.b pads_pressed
    beq .L1
    lda.b #$01
    sec
    rts
.L1:
    lda.b #$08
    trb.b pads_pressed
    beq .L2
    lda.b #$00
    sec
    rts
.L2:
    lda.b pads_held+1
    and.b #$03
    beq .L3
    lda.b work_p
    bne .L3
    inc.b work_p
    jsr.w FlightTurnByPad
    jsr.w MapGlobeTurn
.L3:
    sep #$30
    lda.b pads_held+1
    and.b #$0C
    bne .L4
    clc
    rts
.L4:
    ldx.b #$0B
    stx.b flight_slowness_or_shake_x
    jsr.w FlightSplitSpeed
    sep #$30
    lda.b pads_held+1
    and.b #$04
    rep #$20
    beq .L5
    lda.b scratch_k
    clc
    adc.b flight_step_y
    sta.b scratch_k
    lda.b scratch_i
    clc
    adc.b flight_step_x
    sta.b scratch_i
    bra .L6
.L5:
    lda.b scratch_k
    sec
    sbc.b flight_step_y
    sta.b scratch_k
    lda.b scratch_i
    sec
    sbc.b flight_step_x
    sta.b scratch_i
.L6:
    lda.w #$0001
    clc
    rts

; @routine C0:A841 MapGlobeSetUp
; WHAT IT DOES: Sets the screen up for the globe: one turning layer whose tiles are plain
; squares, one colour for each kind of field.
; HOW: Colours come straight from the dots (direct colour), so a field's tile is its
; colour byte out of C6:4780 64 times. Tile $C0 is empty. $0001 to $00CE are cleared.
; Tables for effects by the line are laid out at $1080 to $122F and $1100 to $11FF and
; channel 4 is made ready for the fixed colour; nothing seen here switches it on. The first
; two are copied word by word at every byte, so each byte is written twice.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0A841, $C0A841)
MapGlobeSetUp:
    sep #$30
    ldy.b #$06
    stz.w M7A
    sty.w M7A
    ldy.b #$08
    stz.w M7B
    stz.w M7B
    stz.w M7C
    stz.w M7C
    stz.w M7D
    sty.w M7D
    lda.b #$80
    sta.w M7SEL
    lda.b #$01
    sta.w CGWSEL
    lda.b #$11
    sta.w TM
    lda.b #$80
    sta.w VMAIN
    stz.w VMADDL
    stz.w VMADDH
    lda.b #$00
    tay
    ldx.b #$CE
.L1:
    sta.b scratch_a,x
    dex
    bne .L1
.L2:
    ldy.b #$40
    lda.l field_colours,x
.L3:
    sta.w VMDATAH
    dey
    bne .L3
    inc a
    inx
    cpx.b #$C0
    bcc .L2
    ldy.b #$40
.L4:
    stz.w VMDATAH
    dey
    bne .L4
    lda.b #$F1
    sta.w CGADD
    lda.b #$FF
    sta.w CGDATA
    sta.w CGDATA
    stz.w CGADD
    stz.w CGDATA
    stz.w CGDATA
    sep #$20
    lda.b #$02
    stz.w M7X
    sta.w M7X
    stz.w M7Y
    sta.w M7Y
    lda.b #$07
    sta.w BGMODE
    lda.b #$00
    sta.w CGADSUB
    ldx.b #$80
    ldy.b #$90
    lda.b #$01
    stx.w BG1HOFS
    sta.w BG1HOFS
    sty.w BG1VOFS
    sta.w BG1VOFS
    rep #$20
    ldx.b #$00
    ldy.b #$7E
.L5:
    lda.w globe_line_sizes,x
    asl a
    asl a
    asl a
    sta.w ground_sines+128,x
    sta.w ground_sines,y
    dey
    dey
    inx
    inx
    cpx.b #$80
    bcc .L5
    ldx.b #$00
.L6:
    lda.w globe_line_lights,x
    sta.w ground_cosines+128,x
    lda.w globe_line_shades,x
    sta.w ground_sines_negated,x
    inx
    cpx.b #$30
    bcc .L6
    ldx.b #$00
.L7:
    lda.w globe_line_channel,x
    sta.w DMAP4,x
    inx
    inx
    cpx.b #$08
    bcc .L7
    sep #$20
    lda.b #$B0
    sta.w CGADD
    stz.w CGDATA
    lda.b #$70
    sta.w CGDATA
    rts

; @routine C0:A9E1 MapGlobeTurn
; WHAT IT DOES: Makes the matrix that turns the globe to the heading.
; HOW: The flight's routines give sine and cosine at a scale of $FF; both are then
; taken three and a half times, as four times less a half.
; WAITS: no.
; Entry: the heading at $F6. Exit: the matrix at $36 and $38.
    %at($C0A9E1, $C0A9E1)
MapGlobeTurn:
    rep #$30
    lda.b flight_heading
    jsr.w FlightHeadingSines
    jsr.w FlightHeadingSigns
    sep #$30
    sep #$30
    stz.b scratch_a
    stz.b scratch_b
    lda.b #$00
    xba
    lda.b #$FF
    jsr.w FlightScaleMatrix
    rep #$20
    lda.b flight_matrix_cosine
    asl a
    ror.b flight_matrix_cosine
    asl a
    sec
    sbc.b flight_matrix_cosine
    sta.b flight_matrix_cosine
    lda.b flight_matrix_sine
    asl a
    ror.b flight_matrix_sine
    asl a
    sec
    sbc.b flight_matrix_sine
    sta.b flight_matrix_sine
    rts

; @routine C0:AA14 MapGlobeDraw
; WHAT IT DOES: Makes the picture of the globe as seen from above the place at $08 and $0A.
; HOW: 128 rows of 128 tile numbers at $7F:0000. The table at C0:A798 gives for each row how
; far north or south of the middle it lies; that row of the world is unpacked to
; $7F:FE00. The row's list, made beforehand, says for each dot from the middle outwards
; how far east or west it lies: first the left half is written, from the edge to the
; middle, then the right half. $10 counts the rows in twos. At the end $0E asks for
; the picture to be sent and $1E lets the matrix be used.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0AA14, $C0AA14)
MapGlobeDraw:
    rep #$20
    stz.b work_a
    stz.b work_c
    sep #$20
    lda.b #$01
    sta.w WMADDH
.L1:
    sep #$30
    lda.b work_a
    bpl .L2
    eor.b #$FE
.L2:
    pha
    eor.b #$7E
    lsr a
    tax
    lda.w globe_curve,x
    rep #$20
    and.w #$00FF
    ldx.b work_a
    bmi .L3
    eor.w #$FFFF
    inc a
.L3:
    clc
    adc.b scratch_k
    and.w #$01FF
    rep #$30
    tay
    lda.w #$0B00
    tcd
    lda.w #$FE00
    sta.w WMADDL
    jsr.w MapWorldUnpackRowTo
    sep #$30
    lda.b #$7F
    pha
    plb
    rep #$20
    plx
    lda.w globe_row_lists,x
    sta.b scratch_c
    lda.w globe_row_sizes,x
    sta.b scratch_a
    lda.b work_a
    xba
    lsr a
    lsr a
    adc.w #$0040
    sec
    sbc.b scratch_a
    sta.l WMADDL
    sep #$20
    lda.b #$01
    sta.l WMADDH
    rep #$20
    lda.b scratch_a
    asl a
    sta.b scratch_e
    tay
    dey
    dey
    rep #$10
.L4:
    lda.b scratch_i
    sec
    sbc.b (scratch_c),y
    and.w #$01FF
    tax
    sep #$20
    lda.w world_row,x
    sta.l WMDATA
    rep #$20
    dey
    dey
    bpl .L4
    iny
    iny
.L5:
    lda.b (scratch_c),y
    clc
    adc.b scratch_i
    and.w #$01FF
    tax
    sep #$20
    lda.w world_row,x
    sta.l WMDATA
    rep #$20
    iny
    iny
    cpy.b scratch_e
    bcc .L5
    sep #$30
    lda.b #$00
    pha
    plb
    inc.b work_a
    inc.b work_a
    beq .L6
    jmp.w .L1
.L6:
    inc.b scratch_o
    stz.b work_o
    rts

; @routine C0:AAD2 MapGlobeMakeRows
; WHAT IT DOES: Works out the shape of the globe: how wide each row is, and how far round the
; world each of its dots lies.
; HOW: For the 64 rows from the edge to the middle the angle at C0:AB73 gives a cosine, a
; quarter of which is the half width (64 for the cosine 1). For each dot the share of
; the width, in 64ths, is looked up at C0:A798. The lists of words stand one after another from
; $7F:5100 on; where each starts is at $7F:5000 and its number of dots at $7F:5080, a word a row.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0AAD2, $C0AAD2)
MapGlobeMakeRows:
    sep #$10
    rep #$20
    stz.b scratch_e
    lda.w #$5100
    sta.b scratch_i
.L1:
    sep #$30
    lda.b scratch_f
    eor.b #$7E
    lsr a
    tax
    lda.w globe_row_angles,x
    rep #$30
    and.w #$00FF
    asl a
    eor.w #$01FE
    tax
    lda.w quarter_sine,x
    sta.b flight_cosine
    sep #$30
    lda.b flight_cosine+1
    beq .L2
    lda.b #$40
    bra .L3
.L2:
    lda.b flight_cosine
    lsr a
    lsr a
.L3:
    sta.b scratch_h
    ldx.b scratch_f
    stz.b scratch_g
    ldy.b #$00
    rep #$20
    lda.b scratch_i
    sta.l globe_row_lists,x
    lda.b scratch_h
    and.w #$00FF
    sta.l globe_row_sizes,x
    lda.b scratch_i
    sta.w WMADDL
    ldx.b #$01
    stx.w WMADDH
.L4:
    rep #$20
    tya
    xba
    lsr a
    lsr a
    sta.w WRDIVL
    ldx.b scratch_h
    stx.w WRDIVB
    sep #$20
    iny
    cpy.b scratch_h
    bcs .L5
    nop
    nop
    nop
    nop
    ldx.w RDDIVL
    lda.w globe_curve,x
    sta.w WMDATA
    stz.w WMDATA
    bra .L4
.L5:
    ldx.b #$3F
    lda.w globe_curve,x
    sta.w WMDATA
    stz.w WMDATA
    rep #$20
    lda.b scratch_h
    and.w #$00FF
    asl a
    clc
    adc.b scratch_i
    sta.b scratch_i
    sep #$20
    inc.b scratch_f
    inc.b scratch_f
    bmi .L6
    jmp.w .L1
.L6:
    rts
