; The map of the world: the frame that shows a place on it and the mark of the goal.

; @routine C2:A801 MapWorldFrameMiddle
; WHAT IT DOES: Shows the frame in the middle of the screen, blinking.
; HOW: Hidden for 16 frames of each 32, which hides the goal too. The four sprites are
; sent.
; WAITS: no; it is for the vertical blank.
; Entry: the frame counter. Exit: nothing.
    %at($C2A801, $C2A801)
MapWorldFrameMiddle:
    bit.w #$0010
    beq .L1
    lda.w #$E0FF
    sta.w sprite_table
    sta.w sprite_table+4
    sta.w sprite_table+8
    sta.w sprite_table+16
    bra .L2
.L1:
    lda.w #$6070
    sta.w sprite_table
    lda.w #$6080
    sta.w sprite_table+4
    lda.w #$7070
    sta.w sprite_table+8
    lda.w #$7080
.L2:
    sta.w sprite_table+12
    lda.w #$0000
    sta.w OAMADDL
    lda.w #$0800
    sta.w A1T7L
    lda.w #$0400
    sta.w DMAP7
    ldx.b #$00
    stx.w A1B7
    lda.w #$0010
    sta.w DAS7L
    ldx.b #$80
    stx.w MDMAEN
    rtl

; @routine C2:A852 MapWorldMarksShow
; WHAT IT DOES: Shows the frame at its place on the map of the world, and the goal.
; HOW: The goal's tile changes every 8 frames with an empty one; the frame is hidden for
; 16 frames of each 32. Five sprites are sent.
; WAITS: no.
; Entry: the frame counter in $F4. Exit: nothing.
    %at($C2A852, $C2A852)
MapWorldMarksShow:
    rep #$20
    sep #$10
    lda.b frame_counter
    bit.w #$0008
    bne .L1
    lda.w #$3FE1
    bra .L2
.L1:
    lda.w #$3FE2
.L2:
    sta.w sprite_table+18
    lda.b frame_counter
    bit.w #$0010
    beq .L3
    lda.w #$E0FF
    sta.w sprite_table
    sta.w sprite_table+4
    sta.w sprite_table+8
    bra .L4
.L3:
    jsr.w MapWorldMarksPlace
    sta.w sprite_table
    sep #$20
    pha
    clc
    adc.b #$10
    rep #$20
    sta.w sprite_table+4
    sep #$20
    pla
    xba
    clc
    adc.b #$10
    xba
    rep #$20
    sta.w sprite_table+8
    sep #$20
    clc
    adc.b #$10
    rep #$20
.L4:
    sta.w sprite_table+12
    lda.w #$0000
    sta.w OAMADDL
    lda.w #$0800
    sta.w A1T7L
    lda.w #$0400
    sta.w DMAP7
    ldx.b #$00
    stx.w A1B7
    lda.w #$0014
    sta.w DAS7L
    ldx.b #$80
    stx.w MDMAEN
    rtl

; @routine C2:A8C8 MapWorldMarksPlace
; WHAT IT DOES: Works out where on the screen the frame and the goal are.
; HOW: The goal is a sixteenth of its place in the world, shown only while bit 6 of $E3 is
; set; the frame is half of the place in $08 and $0A. The map stands 32 lines higher while
; $15 is not 0. The borrow of the first subtraction goes into the next.
; WAITS: no.
; Entry: the values named. Exit: the frame's upper left corner, line in the high byte.
    %at($C2A8C8, $C2A8C8)
MapWorldMarksPlace:
    sep #$20
    lda.b work_f
    beq .L1
    lda.b #$20
.L1:
    sta.b scratch_c
    bit.b flight_kind
    bvc .L2
    rep #$20
    lda.w flight_hover_x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_a
    lda.w flight_hover_y
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sec
    sbc.b scratch_c
    sbc.b #$08
    sta.w sprite_table+17
    lda.b scratch_a
    sta.w sprite_table+16
.L2:
    lda.b scratch_i+1
    lsr a
    lda.b scratch_i
    ror a
    sec
    sbc.b #$10
    sta.b scratch_a
    lda.b scratch_k+1
    lsr a
    lda.b scratch_k
    ror a
    sec
    sbc.b #$10
    sbc.b scratch_c
    sta.b scratch_b
    rep #$20
    lda.b scratch_a
    rts

; @routine C2:ADEE MapWorldMarksSetUp
; WHAT IT DOES: Puts the pictures, the sprites and the colour of the marks on the screen.
; HOW: Writes the tiles by hand to video memory at $7E00 (three tiles) and $7F00 (two), then
; clears the sprites and sends them.
; WAITS: no; the screen has to be off.
; Entry: nothing. Exit: nothing.
    %at($C2ADEE, $C2ADEE)
MapWorldMarksSetUp:
    sep #$20
    lda.b #$80
    sta.w VMAIN
    stz.w VMADDL
    lda.b #$7E
    sta.w VMADDH
    ldx.b #$00
    jsr.w MapWorldMarkTile
    jsr.w MapWorldMarkTile
    jsr.w MapWorldMarkTileSecond
    stz.w VMADDL
    lda.b #$7F
    sta.w VMADDH
    jsr.w MapWorldMarkTile
    jsr.w MapWorldMarkTile
    jsr.w MapWorldMarksSprites
    jsr.w MapWorldSpritesSend
    rtl

; @routine C2:AE1D MapWorldMarkTile
; WHAT IT DOES: Sends one tile whose picture is in the first plane, colour 1.
; HOW: A byte a row from the pictures of the marks.
; WAITS: no.
; Entry: the place in the pictures. Exit: the place after the tile.
    %at($C2AE1D, $C2AE1D)
MapWorldMarkTile:
    ldy.b #$00
.L1:
    lda.l mirror(world_mark_tiles,2),x
    sta.w VMDATAL
    stz.w VMDATAH
    inx
    iny
    cpy.b #$08
    bcc .L1
.L2:
    stz.w VMDATAL
    stz.w VMDATAH
    dey
    bne .L2
    rts

; @routine C2:AE39 MapWorldMarkTileSecond
; WHAT IT DOES: Sends one tile whose picture is in the second plane, colour 2.
; HOW: A byte a row from the pictures of the marks.
; WAITS: no.
; Entry: the place in the pictures. Exit: the place after the tile.
    %at($C2AE39, $C2AE39)
MapWorldMarkTileSecond:
    ldy.b #$00
.L1:
    stz.w VMDATAL
    lda.l mirror(world_mark_tiles,2),x
    sta.w VMDATAH
    inx
    iny
    cpy.b #$08
    bcc .L1
.L2:
    stz.w VMDATAL
    stz.w VMDATAH
    dey
    bne .L2
    rts

; @routine C2:AE55 MapWorldMarksSprites
; WHAT IT DOES: Hides all sprites, gives the four corners of the frame their tile and sets
; the frame's colour to white.
; HOW: The high table is cleared by words that overlap, so one byte after it is cleared
; too. The first four sprites are large.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AE55, $C2AE55)
MapWorldMarksSprites:
    rep #$30
    ldx.w #$0000
    lda.w #$E0FF
.L1:
    sta.w sprite_table,x
    inx
    inx
    inx
    inx
    cpx.w #$0200
    bcc .L1
.L2:
    stz.w sprite_table,x
    inx
    cpx.w #$0220
    bcc .L2
    lda.w #$00AA
    sta.w sprite_high_table
    lda.w #$3FE0
    sta.w sprite_table+2
    lda.w #$7FE0
    sta.w sprite_table+6
    lda.w #$BFE0
    sta.w sprite_table+10
    lda.w #$FFE0
    sta.w sprite_table+14
    sep #$30
    lda.b #$03
    sta.w OBSEL
    lda.b #$81
    sta.w CGADD
    lda.b #$FF
    sta.w CGDATA
    sta.w CGDATA
    rts

; @routine C2:AEA5 MapWorldSpritesSend
; WHAT IT DOES: Sends the whole sprite table to the screen.
; HOW: Channel 7 with $220 bytes from $0800.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AEA5, $C2AEA5)
MapWorldSpritesSend:
    rep #$20
    lda.w #$0000
    sta.w OAMADDL
    lda.w #$0800
    sta.w A1T7L
    lda.w #$0400
    sta.w DMAP7
    lda.w #$0220
    sta.w DAS7L
    sep #$20
    ldx.b #$00
    stx.w A1B7
    ldx.b #$80
    stx.w MDMAEN
    rts
