; The world shown as a flat map with a marker on it.

; @routine C0:ABB3 MapFlatShow
; WHAT IT DOES: Shows the whole world as a flat map until the player leaves it.
; HOW: The first three bytes of the interrupt's jump at $0100 are kept and put back at the
; end. The marker's place, at $08 and $0A, is an eighth of the flight's. The map is drawn
; with the interrupts already on, dark at first ($0C) and to go up to brightness 15 ($0D).
; When the marker is in the lowest quarter the lower piece is shown.
; WAITS: for a whole vertical blank, then as drawing the map and the map's loop do.
; Entry: nothing. Exit: nothing.
    %at($C0ABB3, $C0ABB3)
MapFlatShow:
    jsr.w ScreenSwitchOff
    sep #$30
    lda.w vertical_blank_jump
    pha
    lda.w vertical_blank_jump+1
    pha
    lda.w vertical_blank_jump+2
    pha
    jsr.w MapFlatSetUp
    jsl low(MapWorldMarksSetUp)
    jsr.w MapWorldCopyUnpacker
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
    jsr.w MapFlatSetBlank
    rep #$20
    lda.w #$0F00
    sta.b scratch_m
    stz.b scratch_o
    sep #$20
.L1:
    lda.w RDNMI
    bpl .L1
.L2:
    lda.w RDNMI
    bmi .L2
    lda.b #$81
    sta.w NMITIMEN
    jsr.w MapFlatDraw
    rep #$20
    lda.b scratch_k
    and.w #$01FE
    cmp.w #$0180
    bcc .L3
    jsr.w MapFlatShowLower
.L3:
    jmp.w MapFlatRun

; @routine C0:AC14 MapFlatSetBlank
; WHAT IT DOES: Sends the vertical blank interrupt to the flat map's own handler.
; HOW: Copies a jump of four bytes to $0100, the last byte first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0AC14, $C0AC14)
MapFlatSetBlank:
    sep #$30
    ldx.b #$03
.L1:
    lda.w flat_map_blank_jump,x
    sta.w vertical_blank_jump,x
    dex
    bpl .L1
    rts

; @routine C0:AC26 MapFlatVerticalBlank
; WHAT IT DOES: The flat map's vertical blank: counts the frame, takes one step of the
; brightness if asked, and tells the program that the blank has come.
; HOW: $0E is what the program asks, $0F lets only a finished map be lit.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0AC26, $C0AC26)
MapFlatVerticalBlank:
    sep #$20
    pha
    phb
    lda.b #$00
    pha
    plb
    lda.w RDNMI
    inc.w frame_counter
    lda.w scratch_o
    and.w scratch_p
    beq .L1
    bmi .L1
    jsr.w MapFlatFade
.L1:
    lda.b #$00
    sta.w scratch_o
    plb
    pla
    rti

; @routine C0:AC49 MapFlatFade
; WHAT IT DOES: Brings the brightness one step nearer to the one that is wanted.
; HOW: $0C is the brightness, $0D the one wanted.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0AC49, $C0AC49)
MapFlatFade:
    lda.w scratch_m
    cmp.w scratch_n
    beq .L3
    bcs .L1
    inc a
    bra .L2
.L1:
    dec a
.L2:
    sta.w scratch_m
.L3:
    sta.w INIDISP
    rts

; @routine C0:AC5E MapFlatRun
; WHAT IT DOES: The flat map's loop: moves the marker by the pad until the player leaves the
; map or asks for the globe.
; HOW: Each pass waits for a frame, draws the marker and reads the pad. At the end the
; interrupt's jump is put back.
; WAITS: in each pass for the vertical blank to empty $0E.
; Entry: s1, s2 and s3 the third, second and first byte of the jump that was at $0100.
; Exit: nothing.
    %at($C0AC5E, $C0AC5E)
MapFlatRun:
    sep #$30
    lda.b #$01
    sta.b scratch_o
.L1:
    bit.b scratch_o
    bne .L1
    jsl low(MapWorldMarksShow)
    jsr.w MapFlatSteer
    bcc MapFlatRun
    cmp.b #$00
    beq .L2
    sep #$20
    pla
    sta.w vertical_blank_jump+2
    pla
    sta.w vertical_blank_jump+1
    pla
    sta.w vertical_blank_jump
    jmp.w MapGlobeShow
.L2:
    sep #$20
    pla
    sta.w vertical_blank_jump+2
    pla
    sta.w vertical_blank_jump+1
    pla
    sta.w vertical_blank_jump
    rts

; @routine C0:AC95 MapFlatSteer
; WHAT IT DOES: Reads the pad for the flat map: L asks for the globe, B leaves, the directions
; move the marker.
; HOW: The marker goes 4 fields a frame and round the world's edge. The whole map does not fit
; the screen; $15 is 1 while the lower piece shows. Going up past row $80, or down over the
; edge to row 0, the upper piece is brought back; going down to row $180, or up over
; the edge, the lower one.
; WAITS: as reading the pads does, and for a vertical blank when the piece changes.
; Entry: nothing. Exit: c set to end the map, with a 1 for the globe and 0 to leave; c
; clear to go on, a then the last byte worked on.
    %at($C0AC95, $C0AC95)
MapFlatSteer:
    jsr.w FlightReadPads
    sep #$30
    lda.b #$20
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
    beq .L5
    lsr a
    rep #$20
    bcc .L3
    lda.b scratch_i
    clc
    adc.w #$0004
    bra .L4
.L3:
    lda.b scratch_i
    sec
    sbc.w #$0004
.L4:
    and.w #$01FC
    sta.b scratch_i
.L5:
    sep #$30
    lda.b pads_held+1
    and.b #$0C
    bne .L6
    clc
    rts
.L6:
    bit.b #$04
    rep #$20
    bne .L9
    lda.b scratch_k
    sec
    sbc.w #$0004
    and.w #$01FC
    sta.b scratch_k
    cmp.w #$01FC
    beq .L10
    cmp.w #$0080
    bne .L8
    lda.b work_f
    lsr a
    bcc .L8
.L7:
    jsr.w MapFlatShowUpper
.L8:
    clc
    rts
.L9:
    lda.b scratch_k
    clc
    adc.w #$0004
    and.w #$01FC
    sta.b scratch_k
    beq .L7
    cmp.w #$0180
    bne .L11
    lda.b work_f
    lsr a
    bcs .L8
.L10:
    jsr.w MapFlatShowLower
.L11:
    clc
    rts

; @routine C0:AD17 MapFlatSetUp
; WHAT IT DOES: Sets the screen up for the flat map: one layer of 256 colours whose dots are the
; colours themselves.
; HOW: $0001 to $00CE and $F000 bytes of video memory are cleared. The layer's map counts
; through the 960 tiles there is room for and ends with the first 64 again. The colours of the
; 192 kinds of fields at C6:4780 are taken apart into red ($7F:D800), green ($D900) and blue
; ($DA00, moved down by two bits), so that four fields can be added up; the kind after the
; last is black.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0AD17, $C0AD17)
MapFlatSetUp:
    sep #$30
    lda.b #$80
    sta.w VMAIN
    tay
    ldx.b #$CE
.L1:
    stz.b scratch_a,x
    dex
    bne .L1
    stz.w BG1HOFS
    stz.w BG1HOFS
    stz.w BG1VOFS
    stz.w BG1VOFS
    lda.b #$03
    sta.w BGMODE
    stz.w CGADSUB
    lda.b #$78
    sta.w BG1SC
    stz.w BG12NBA
    lda.b #$01
    sta.w CGWSEL
    lda.b #$11
    sta.w TM
    lda.b #$80
    sta.w VMAIN
    stz.w A1B7
    rep #$20
    stz.b scratch_a
    stz.w VMADDL
    stz.w A1T7L
    lda.w #$1809
    sta.w DMAP7
    lda.w #$F000
    sta.w DAS7L
    sep #$20
    lda.b #$80
    sta.w MDMAEN
    rep #$30
    lda.w #$7800
    sta.w VMADDL
    ldx.w #$0000
.L2:
    stx.w VMDATAL
    inx
    cpx.w #$03C0
    bcc .L2
    ldx.w #$0000
.L3:
    stx.w VMDATAL
    inx
    cpx.w #$0040
    bcc .L3
    sep #$30
    ldx.b #$00
.L4:
    lda.l field_colours,x
    pha
    and.b #$07
    sta.l field_red,x
    pla
    pha
    and.b #$38
    sta.l field_green,x
    pla
    and.b #$C0
    lsr a
    lsr a
    sta.l field_blue,x
    inx
    cpx.b #$C0
    bne .L4
    lda.b #$00
    sta.l field_red,x
    sta.l field_green,x
    sta.l field_blue,x
    lda.b #$F1
    sta.w CGADD
    lda.b #$FF
    sta.w CGDATA
    sta.w CGDATA
    lda.b #$1F
    sta.w CGDATA
    stz.w CGDATA
    stz.w CGADD
    stz.w CGDATA
    stz.w CGDATA
    rts

; @routine C0:ADE3 MapFlatShowLower
; WHAT IT DOES: Brings the lower piece of the flat map on the screen.
; HOW: Notes 1 at $15 and has the kept rows at $7F:2000 sent.
; WAITS: for a vertical blank.
; Entry: nothing. Exit: a the scrolling that was set.
    %at($C0ADE3, $C0ADE3)
MapFlatShowLower:
    sep #$20
    lda.b #$01
    sta.b work_f
    rep #$20
    lda.w #$2000
    bra MapFlatSwapRows

; @routine C0:ADF0 MapFlatShowUpper
; WHAT IT DOES: Brings the upper piece of the flat map on the screen.
; HOW: Notes 0 at $15 and has the kept rows at $7F:1000 sent.
; WAITS: for a vertical blank.
; Entry: nothing. Exit: a the scrolling that was set.
    %at($C0ADF0, $C0ADF0)
MapFlatShowUpper:
    sep #$20
    stz.b work_f
    rep #$20
    lda.w #$1000

; @routine C0:ADF9 MapFlatSwapRows
; WHAT IT DOES: Puts the rows that belong to the other piece of the map in their place and
; scrolls to that piece.
; HOW: The first two rows of tiles, $1000 bytes, serve both ends of the map: its top, and
; after the scroll by 32 lines its bottom. They are sent in the vertical blank.
; WAITS: until the vertical blank empties $0E.
; Entry: a where the rows are kept in bank 7F. Exit: a the scrolling, 0 or 32.
    %at($C0ADF9, $C0ADF9)
MapFlatSwapRows:
    sta.w A1T7L
    lda.w #$1801
    sta.w DMAP7
    lda.w #$1000
    sta.w DAS7L
    sep #$20
    lda.b #$7F
    sta.w A1B7
    lda.b #$80
    sta.b scratch_o
.L1:
    bit.b scratch_o
    bne .L1
    lda.b #$80
    sta.w VMAIN
    stz.w VMADDL
    stz.w VMADDH
    lda.b #$80
    sta.w MDMAEN
    lda.b work_f
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.w BG1VOFS
    stz.w BG1VOFS
    rts

; @routine C0:AE35 MapFlatDrawMost
; WHAT IT DOES: Draws the flat map from its top edge on, 30 rows of tiles.
; HOW: Starts at row 0 of the world, to the start of video memory.
; WAITS: for eight vertical blanks a row of tiles.
; Entry: nothing. Exit: nothing.
    %at($C0AE35, $C0AE35)
MapFlatDrawMost:
    rep #$20
    lda.w #$001E
    sta.b work_c
    lda.w #$0010
    sta.b object_now
    stz.b work_a

; @routine C0:AE43 MapFlatDrawRows
; WHAT IT DOES: Draws rows of tiles of the flat map.
; HOW: 16 rows of the world, 512 fields each, are unpacked to $7F:E000 and make one row of
; 32 tiles, as a dot of the map is four fields. The channel that sends the tiles is
; set up once; its start is set again for each piece sent.
; WAITS: for eight vertical blanks a row of tiles.
; Entry: $10 the first row of the world, $12 the number of rows of tiles, $14 the row of
; the world after the first 16 that go to the start of video memory. Exit: nothing.
    %at($C0AE43, $C0AE43)
MapFlatDrawRows:
    sep #$20
    lda.b #$80
    sta.w VMAIN
    lda.b #$7F
    sta.w A1B7
    rep #$20
    lda.w #$1801
    sta.w DMAP7
    lda.w #$0040
    sta.w A1T7L
.L1:
    sep #$20
    lda.b #$01
    sta.w WMADDH
    rep #$30
    lda.b work_a
    tay
    and.w #$000F
    xba
    asl a
    clc
    adc.w #$E000
    sta.w WMADDL
    phb
    rep #$30
    lda.w #$0B00
    tcd
    jsr.w MapWorldUnpackRowTo
    plb
    rep #$30
    lda.b work_a
    inc a
    sta.b work_a
    and.w #$000F
    bne .L1
    jsr.w MapFlatDrawTiles
    sep #$20
    dec.b work_c
    bne .L1
    rts

; @routine C0:AE96 MapFlatDrawTiles
; WHAT IT DOES: Makes and sends one row of 32 tiles of the flat map.
; HOW: Goes down the 8 lines of a column of dots, then on to the next column. A dot is
; the mean of four fields, worked out for each colour by itself. Its eight bits are shifted
; into the eight planes of the tile at $7F:0000, so that a tile is whole after 8 columns.
; After four tiles, $100 bytes, they are sent in the vertical blank.
; WAITS: for eight vertical blanks, one for every four tiles.
; Entry: 16 rows of the world at $7F:E000; the place in video memory is 64 times $10 less
; $14. Exit: nothing.
    %at($C0AE96, $C0AE96)
MapFlatDrawTiles:
    rep #$20
    lda.b work_a
    sec
    sbc.b object_now
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.w VMADDL
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$10
    ldy.w #$0000
.L1:
    sep #$20
    lda.b #$00
    xba
    lda.w world_rows,y
    tax
    lda.w field_red,x
    sta.b scratch_a
    lda.w field_green,x
    sta.b scratch_b
    lda.w field_blue,x
    sta.b scratch_c
    lda.w world_rows+1,y
    tax
    lda.w field_red,x
    clc
    adc.b scratch_a
    sta.b scratch_a
    lda.w field_green,x
    clc
    adc.b scratch_b
    sta.b scratch_b
    lda.w field_blue,x
    clc
    adc.b scratch_c
    sta.b scratch_c
    lda.w world_rows+512,y
    tax
    lda.w field_red,x
    clc
    adc.b scratch_a
    sta.b scratch_a
    lda.w field_green,x
    clc
    adc.b scratch_b
    sta.b scratch_b
    lda.w field_blue,x
    clc
    adc.b scratch_c
    sta.b scratch_c
    lda.w world_rows+513,y
    tax
    lda.w field_red,x
    clc
    adc.b scratch_a
    lsr a
    lsr a
    sta.b scratch_a
    lda.w field_green,x
    clc
    adc.b scratch_b
    lsr a
    lsr a
    and.b #$38
    ora.b scratch_a
    sta.b scratch_a
    lda.w field_blue,x
    clc
    adc.b scratch_c
    and.b #$C0
    ora.b scratch_a
    sta.b scratch_a
    rep #$20
    tya
    and.w #$0030
    asl a
    asl a
    sta.b scratch_c
    tya
    xba
    lsr a
    and.w #$000E
    ora.b scratch_c
    tax
    sep #$20
    lda.b scratch_a
    lsr a
    rol.w map_fields,x
    lsr a
    rol.w map_fields+1,x
    lsr a
    rol.w map_fields+16,x
    lsr a
    rol.w map_fields+17,x
    lsr a
    rol.w map_fields+32,x
    lsr a
    rol.w map_fields+33,x
    lsr a
    rol.w map_fields+48,x
    lsr a
    rol.w map_fields+49,x
    rep #$20
    tya
    clc
    adc.w #$0400
    cmp.w #$2000
    bcs .L2
    tay
    brl .L1
.L2:
    and.w #$03FF
    inc a
    inc a
    tay
    and.w #$003F
    bne .L3
    jsr.w MapFlatWaitFrame
    rep #$20
    lda.w #$0100
    sta.l DAS7L
    lda.w #$0000
    sta.l A1T7L
    sep #$20
    lda.b #$80
    sta.l MDMAEN
    rep #$20
.L3:
    cpy.w #$0200
    bcs .L4
    brl .L1
.L4:
    plb
    rts

; @routine C0:AFA3 MapFlatWaitFrame
; WHAT IT DOES: Waits for the next vertical blank, which may change the brightness.
; HOW: Sets $0E to 1; the interrupt empties it.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C0AFA3, $C0AFA3)
MapFlatWaitFrame:
    sep #$20
    lda.b #$01
    sta.b scratch_o
.L1:
    bit.b scratch_o
    bne .L1
    rts

; @routine C0:AFAE MapFlatDraw
; WHAT IT DOES: Draws the whole flat map and keeps the rows that serve both of its ends.
; HOW: Video memory has room for 30 of the 32 rows of tiles. The last two are made first,
; at the start of video memory, read back to $7F:2000 and cleared; then the first 30
; are made and the first two of them read back to $7F:1000.
; WAITS: for a good many vertical blanks, eight for each row of tiles.
; Entry: nothing. Exit: nothing.
    %at($C0AFAE, $C0AFAE)
MapFlatDraw:
    jsr.w MapFlatDrawLast
    rep #$20
    lda.w #$2000
    jsr.w MapFlatKeepRows
    jsr.w MapFlatClearRows
    jsr.w MapFlatDrawMost
    rep #$20
    lda.w #$1000

; @routine C0:AFC4 MapFlatKeepRows
; WHAT IT DOES: Reads the first two rows of tiles back from video memory.
; HOW: A transfer of $1000 bytes the other way round, in the vertical blank. Two ports are
; read once before it: the high byte of video memory, which moves its place on, and the one for
; colours.
; WAITS: until the vertical blank empties $0E.
; Entry: a where to keep them in bank 7F. Exit: nothing.
    %at($C0AFC4, $C0AFC4)
MapFlatKeepRows:
    sta.w A1T7L
    lda.w #$3981
    sta.w DMAP7
    lda.w #$1000
    sta.w DAS7L
    sep #$20
    lda.b #$7F
    sta.w A1B7
    lda.b #$80
    sta.b scratch_o
.L1:
    bit.b scratch_o
    bne .L1
    stz.w VMADDL
    stz.w VMADDH
    lda.b #$80
    sta.w VMAIN
    lda.w RDVRAMH
    lda.w RDCGRAM
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine C0:AFF9 MapFlatDrawLast
; WHAT IT DOES: Draws the last two rows of tiles of the flat map to the start of video memory.
; HOW: Starts at row $1E0 of the world.
; WAITS: for eight vertical blanks a row of tiles.
; Entry: nothing. Exit: nothing.
    %at($C0AFF9, $C0AFF9)
MapFlatDrawLast:
    rep #$20
    lda.w #$0002
    sta.b work_c
    lda.w #$01F0
    sta.b object_now
    lda.w #$01E0
    sta.b work_a
    brl MapFlatDrawRows

; @routine C0:B00D MapFlatClearRows
; WHAT IT DOES: Clears the first two rows of tiles and lets the screen be lit from now on.
; HOW: $1000 bytes from the zero word at $00; $FF at $0F lets the interrupt change the
; brightness.
; WAITS: until the vertical blank empties $0E.
; Entry: nothing. Exit: nothing.
    %at($C0B00D, $C0B00D)
MapFlatClearRows:
    sep #$20
    lda.b #$80
    sta.b scratch_o
    sta.w VMAIN
.L1:
    bit.b scratch_o
    bne .L1
    rep #$20
    stz.b scratch_a
    stz.w VMADDL
    stz.w A1T7L
    lda.w #$1809
    sta.w DMAP7
    lda.w #$1000
    sta.w DAS7L
    sep #$20
    stz.w A1B7
    lda.b #$80
    sta.w MDMAEN
    lda.b #$FF
    sta.b scratch_p
    rts
