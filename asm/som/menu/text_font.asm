; The font: the characters of a line become dots, with a border drawn round them.

; @routine C0:15B9 TextBorderUpDown
; WHAT IT DOES: Makes the picture of the line with a border above and below each dot.
; HOW: The rows go into both planes one row down; then the first plane alone gets
; them again one row higher and one row lower. A US character is one tile wide,
; a Japanese one two, whose tiles lie $20 bytes apart.
; WAITS: no.
; Entry: the rows at menu_tilemap. Exit: the picture at window_tile_buffer; the high byte of
; A, and Y.
    %at($C015B9, $C017F4)
TextBorderUpDown:
    ldx.w #$0000
    ldy.w #$0000
if !JP == 0
    lda.b #$20
else
    lda.b #$10
endif
    sta.w menu_count_outer
.L1:
    lda.b #$0C
.L2:
    xba
    lda.w menu_tilemap,y
    sta.w window_tile_buffer+4,x
    sta.w window_tile_buffer+5,x
if !JP
    lda.w menu_tilemap+1,y
    sta.w window_tile_buffer+36,x
    sta.w window_tile_buffer+37,x
endif
    inx
    inx
if !JP
    iny
endif
    iny
    xba
    dec a
    bne .L2
if !JP == 0
    inx
    inx
    inx
    inx
    inx
    inx
    inx
    inx
else
    rep #$20
    txa
    clc
    adc.w #$0028
    tax
    sep #$20
endif
    dec.w menu_count_outer
    bne .L1
    ldx.w #$0000
    ldy.w #$0000
if !JP == 0
    lda.b #$20
else
    lda.b #$10
endif
    sta.w menu_count_outer
.L3:
    rep #$20
    lda.w #$0000
if !JP
    sta.w window_tile_buffer,x
    sta.w window_tile_buffer+2,x
    sta.w kana_tile_buffer+28,x
    sta.w kana_tile_buffer+30,x
else
    sta.w window_tile_buffer,x
endif
if !JP
    sta.w kana_tile_buffer+32,x
else
    sta.w window_tile_buffer+2,x
endif
if !JP
    sta.w window_tile_buffer+34,x
else
    sta.w window_tile_buffer+28,x
endif
if !JP
    sta.w window_tile_buffer+60,x
else
    sta.w window_tile_buffer+30,x
endif
if !JP
    sta.w window_tile_buffer+62,x
endif
    sep #$20
    lda.b #$0C
.L4:
    xba
    lda.w menu_tilemap,y
    ora.w window_tile_buffer+2,x
    sta.w window_tile_buffer+2,x
if !JP == 0
    lda.w menu_tilemap,y
else
    lda.w menu_tilemap+1,y
endif
if !JP == 0
    ora.w window_tile_buffer+6,x
else
    ora.w window_tile_buffer+34,x
endif
if !JP == 0
    sta.w window_tile_buffer+6,x
else
    sta.w window_tile_buffer+34,x
endif
if !JP == 0
    inx
    inx
else
    lda.w menu_tilemap,y
    ora.w kana_tile_buffer+6,x
    sta.w kana_tile_buffer+6,x
    lda.w menu_tilemap+1,y
    ora.w window_tile_buffer+38,x
    sta.w window_tile_buffer+38,x
    inx
    inx
    iny
endif
    iny
    xba
    dec a
    bne .L4
if !JP == 0
    inx
    inx
    inx
    inx
    inx
    inx
    inx
    inx
else
    rep #$20
    txa
    clc
    adc.w #$0028
    tax
    sep #$20
endif
    dec.w menu_count_outer
    bne .L3
    rts

; @routine C0:162C TextBorderSides
; WHAT IT DOES: Adds the border to the left and the right of each dot of the line.
; HOW: Each row goes into the first plane again, moved left and moved right by one
; dot. The US routine moves left with a rotation whose carry is never cleared:
; the last dot of the row before comes in at the right edge. In the Japanese one
; the carry takes the dots from one half of the row to the other, as it should.
; WAITS: no.
; Entry: the rows at menu_tilemap, the picture at window_tile_buffer, the carry. Exit: the
; high byte of A, and Y.
    %at($C0162C, $C01894)
TextBorderSides:
    ldx.w #$0000
    ldy.w #$0000
if !JP == 0
    lda.b #$20
    sta.w menu_count_outer
.L1:
    lda.b #$0C
.L2:
    xba
else
    lda.b #$10
    sta.w menu_count_outer
.J1:
    lda.b #$0C
.J2:
    xba
    lda.w menu_tilemap+1,y
    asl a
    ora.w window_tile_buffer+36,x
    sta.w window_tile_buffer+36,x
endif
    lda.w menu_tilemap,y
    rol a
    ora.w window_tile_buffer+4,x
    sta.w window_tile_buffer+4,x
    lda.w menu_tilemap,y
    lsr a
    ora.w window_tile_buffer+4,x
    sta.w window_tile_buffer+4,x
if !JP == 0
    inx
    inx
else
    lda.w menu_tilemap+1,y
    ror a
    ora.w window_tile_buffer+36,x
    sta.w window_tile_buffer+36,x
    inx
    inx
    iny
endif
    iny
    xba
    dec a
if !JP == 0
    bne .L2
else
    bne .J2
endif
if !JP == 0
    inx
    inx
    inx
    inx
    inx
    inx
    inx
    inx
    dec.w menu_count_outer
    bne .L1
    rts
else
    rep #$20
    txa
    clc
    adc.w #$0028
    tax
    sep #$20
    dec.w menu_count_outer
    bne .J1
    rts
endif

if !JP
; @routine_jp C0:18E2 TextUnpackRows
; WHAT IT DOES: Unpacks the drawn line: rows of 12 dots, two in three bytes,
; become two bytes each, moved right by one dot.
; HOW: Six pairs of rows for each of 16 characters. A row's first byte is its
; left half, so the bytes change places before and after the shifts.
; WAITS: no.
; Entry: the packed rows at window_tile_buffer. Exit: the unpacked ones at menu_tilemap; the
; high byte of A, and Y.
    %at($C018E2, $C018E2)
TextUnpackRows:
    lda.b #$10
    sta.w text_places_left
    ldy.w #$0000
    ldx.w #$0000
.J1:
    lda.b #$06
    sta.w font_row_pairs_left
.J2:
    rep #$20
    lda.w window_tile_buffer,x
    xba
    and.w #$FFF0
    lsr a
    xba
    sta.w menu_tilemap,y
    inx
    iny
    iny
    lda.w window_tile_buffer,x
    inx
    inx
    xba
    asl a
    asl a
    asl a
    asl a
    lsr a
    xba
    sta.w menu_tilemap,y
    sep #$20
    iny
    iny
    dec.w font_row_pairs_left
    bne .J2
    dec.w text_places_left
    bne .J1
endif

; @routine C0:1663 TextUnpackNothing
; WHAT IT DOES: Nothing: the US font's rows are whole bytes and need no unpacking.
; HOW: Returns. It is also the return of the Japanese routine that unpacks.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01663, $C01920)
TextUnpackNothing:
    rts

; @routine C0:1664 TextDrawLine
; WHAT IT DOES: Draws the characters of the line with the font.
; HOW: An empty line goes straight to the next line's start, and the window's
; program on from there, except in the menus. The US font has 12 bytes a
; character, from $80 on, copied to menu_tilemap. The Japanese one has pages of 128
; characters of 18 bytes; they go to window_tile_buffer through the work RAM port. There
; the table's address is added with the carry of the sum before.
; WAITS: no.
; Entry: the line at text_line_buffer. Exit: the high byte of A, and Y.
    %at($C01664, $C01921)
TextDrawLine:
    lda.w text_line_count
    and.b #$7F
if !JP == 0
    bne .L1
else
    bne .J1
endif
    lda.l bank0(text_mode)
    cmp.b #$05
if !JP == 0
    beq .L1
else
    beq .J1
endif
    jsr.w TextNextLine
if !JP == 0
    lda.b #$07
    sta.w text_step
    bra .L4
.L1:
    lda.b #$20
    sta.w menu_count_outer
    ldx.w #$0000
    txy
.L2:
    lda.w text_line_buffer,x
    inx
    phx
    rep #$20
    and.w #$00FF
    sec
    sbc.w #$0080
    asl a
    asl a
    sta.w menu_next_tile
    asl a
    clc
    adc.w menu_next_tile
    tax
    sep #$20
    lda.b #$0C
.L3:
    xba
    lda.l font_letters,x
    sta.w menu_tilemap,y
    iny
else
    lda.b #$0B
    sta.w text_step
    bra .J4
.J1:
    lda.b #$10
    sta.w menu_count_outer
    ldx.w #$0000
    ldy.w #$9400
    lda.b #$00
    sta.l WMADDH
.J2:
    rep #$20
    lda.w text_line_buffer,x
    and.w #$0F00
    clc
    adc.w #$0100
    lsr a
    sta.w menu_next_tile
    lda.w text_line_buffer,x
    inx
    inx
    phx
    sec
    sbc.w menu_next_tile
    asl a
    sta.w menu_next_tile
    asl a
    asl a
    asl a
    clc
    adc.w menu_next_tile
    adc.w #$DC00
    tax
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    sty.w WMADDL
    lda.b #$12
.J3:
    xba
    lda.l font_data_bank,x
    sta.w WMDATA
endif
    inx
    xba
    dec a
if !JP == 0
    bne .L3
else
    bne .J3
endif
if !JP == 0
    plx
    dec.w menu_count_outer
    bne .L2
.L4:
    rts
else
    plb
    plx
    rep #$20
    tya
    clc
    adc.w #$0012
    tay
    sep #$20
    dec.w menu_count_outer
    bne .J2
.J4:
    rts
endif
