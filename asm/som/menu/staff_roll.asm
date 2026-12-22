; The staff roll: a text of its own kind that runs up the screen, called for by byte $7D of a text.

; @routine CC:0900 TextRollFrame
; WHAT IT DOES: Does one frame's work of the staff roll.
; HOW: Keeps the order $7D standing in $7E:A170, so that the text engine comes back here every frame, and
; goes to the routine of the step the roll is at. The steps: 0 load, 1 empty the screen, 2 read a line,
; 3 move up by a line, 4 move the last lines out, 5 end; 6 only loads the tiles of the dots, and is the
; step the text engine starts out with.
; WAITS: no.
; Entry: Y, which some steps hand back. Exit: A (its high byte) and Y as the step leaves them.
    %at($CC0900, $C9FD80)
TextRollFrame:
    phb
    lda.b #$7E
    pha
    plb
    lda.b #$7D
    sta.w text_command
    lda.b #$01
    sta.l bank0(window_requests)
    lda.b #$00
    xba
    lda.w staff_roll_step
    asl a
    tax
    jsr.w (TextRollStepTable,x)
    plb
    rtl

; @routine CC:091D TextRollLoad
; WHAT IT DOES: First step of the staff roll: loads its letters and its text.
; HOW: The letters are packed at C7:C1C0; they are unpacked to $7E:9400 and asked to be sent, $400 bytes,
; to $4800 in the video memory. The whole map is to be sent from now on. The first line starts at the
; second column of the map.
; WAITS: no.
; Entry: nothing. Exit: the place behind the text copied; Y its low byte.
    %at($CC091D, $C9FD9D)
TextRollLoad:
    lda.b #$7E
    xba
    lda.b #$C7
    ldx.w #$C1C0
    ldy.w #$9400
    jsl SpriteDoorBlockCopy
    rep #$20
    lda.w #$4800
    sta.l bank0(window_tiles_vram)
    lda.w #$0400
    sta.l bank0(window_tiles_bytes)
    lda.w #$0800
    sta.l bank0(window_map_bytes)
    sep #$20
    lda.l bank0(text_status)
    ora.b #$07
    sta.l bank0(text_status)
    ldx.w #$0002
    stx.w staff_roll_line
    jsr.w TextRollCopyText
    inc.w staff_roll_step
    rts

; @routine CC:095C TextRollClear
; WHAT IT DOES: Second step of the staff roll: an empty screen, the scroll and the colors.
; HOW: Clears the map from its last byte to its first and has it sent. The layer starts 28 lines down.
; Three colors, two white and a grey, go into the copy of the palette.
; WAITS: no.
; Entry: nothing. Exit: A's high byte is the last byte of the colors; Y their length.
    %at($CC095C, $C9FDDC)
TextRollClear:
    ldx.w #$0800
.L1:
    stz.w menu_tilemap+1023,x
    dex
    bne .L1
    phb
    lda.b #$00
    pha
    plb
    lda.b #$44
    tsb.w text_status
    rep #$20
    stz.w text_layer_x
    lda.w #$001C
    sta.w text_layer_y
    ldy.w #$0000
    ldx.w #$0000
    sep #$20
    lda.b #$06
.L2:
    xba
    lda.l staff_roll_colors,x
    sta.w staff_roll_palette,y
    inx
    iny
    xba
    dec a
    bne .L2
    plb
    inc.w staff_roll_step
    rts

; @routine CC:0997 TextRollReadLine
; WHAT IT DOES: Writes the next line of the staff roll into the map.
; HOW: Empties the line, then takes byte after byte: $7C to $7F are orders with a routine each, all others
; are letters. The routine tells whether the line is over. Then the map is sent and the roll goes on to
; the next step; the order that ends the whole text has already gone on by one more.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte) as the last order leaves it; the low byte of the place in the
; text.
    %at($CC0997, $C9FE17)
TextRollReadLine:
    jsr.w TextRollEmptyLine
    ldx.w staff_roll_line
    stx.w staff_roll_put_at
    ldy.w menu_scratch
.L1:
    lda.b #$00
    xba
    lda.w menu_tilemap,y
    sec
    sbc.b #$7C
    bcs .L2
    lda.b #$04
.L2:
    asl a
    tax
    jsr.w (TextRollOrderTable,x)
    bcc .L1
    sty.w menu_scratch
    lda.b #$03
    sta.w menu_blank_count
    lda.l bank0(text_status)
    ora.b #$44
    sta.l bank0(text_status)
    inc.w staff_roll_step
    rts

; @routine CC:09CD TextRollColumn
; WHAT IT DOES: Order $7C of the staff roll: goes on writing at a given column.
; HOW: The byte behind the order, times two, counts from the start of the line.
; WAITS: no.
; Entry: the order's place in the text. Exit: A (its high byte) the place in the map, the place behind the
; order, and no carry: the line goes on.
    %at($CC09CD, $C9FE4D)
TextRollColumn:
    iny
    rep #$20
    lda.w menu_tilemap,y
    iny
    and.w #$00FF
    asl a
    clc
    adc.w staff_roll_line
    sta.w staff_roll_put_at
    sep #$20
    rts

; @routine CC:09E2 TextRollCountAfresh
; WHAT IT DOES: Order $7D of the staff roll: sets the count of dots moved back to 0.
; HOW: One byte.
; WAITS: no.
; Entry: the order's place in the text. Exit: the place behind it, and no carry: the line goes on.
    %at($CC09E2, $C9FE62)
TextRollCountAfresh:
    iny
    stz.w menu_count_inner
    clc
    rts

; @routine CC:09E8 TextRollTextEnd
; WHAT IT DOES: Order $7E of the staff roll: the last line is over.
; HOW: Goes on by one step more than a line's end does, so that the roll only moves out from here, and
; counts the dots moved from 0.
; WAITS: no.
; Entry: the order's place in the text. Exit: A (its high byte) the next line's place in the map, the place
; behind the order, and carry: the line is over.
    %at($CC09E8, $C9FE68)
TextRollTextEnd:
    iny
    inc.w staff_roll_step
    stz.w menu_count_inner
    jsr.w TextRollNextLine
    sec
    rts

; @routine CC:09F4 TextRollLineEnd
; WHAT IT DOES: Order $7F of the staff roll: the line is over.
; HOW: Goes on to the next line of the map.
; WAITS: no.
; Entry: the order's place in the text. Exit: A (its high byte) the next line's place in the map, the place
; behind the order, and carry: the line is over.
    %at($CC09F4, $C9FE74)
TextRollLineEnd:
    iny
    jsr.w TextRollNextLine
    sec
    rts

; @routine CC:09FA TextRollLetter
; WHAT IT DOES: Writes one letter of the staff roll into the map.
; HOW: The text is in ASCII and has only capitals, the point and the space. The tiles count from $0100 on,
; two for each letter: first the empty one, then A to Z and the point. The entry has the bit that puts it in
; front.
; WAITS: no.
; Entry: the letter's place in the text. Exit: A (its high byte) the next place in the map, the place behind
; the letter, and no carry: the line goes on.
    %at($CC09FA, $C9FE7A)
TextRollLetter:
    ldx.w staff_roll_put_at
    lda.w menu_tilemap,y
    iny
    cmp.b #$20
    beq .L1
    cmp.b #$2E
    beq .L2
    sec
    sbc.b #$40
    bra .L3
.L1:
    lda.b #$00
    bra .L3
.L2:
    lda.b #$1B
.L3:
    rep #$20
    and.w #$00FF
    asl a
    clc
    adc.w #$2100
    sta.w window_tile_buffer,x
    inx
    inx
    txa
    sta.w staff_roll_put_at
    sep #$20
    clc
    rts

; @routine CC:0A2B TextRollMoveLine
; WHAT IT DOES: Moves the staff roll up until there is room for the next line.
; HOW: A dot every second frame; after 16 dots the step before this one, which reads a line, has the turn
; again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CC0A2B, $C9FEAB)
TextRollMoveLine:
    lda.w menu_blank_count
    dec a
    and.b #$01
    sta.w menu_blank_count
    bne TextRollReturn
    lda.l bank0(text_layer_y)
    inc a
    sta.l bank0(text_layer_y)
    inc.w menu_count_inner
    lda.w menu_count_inner
    and.b #$0F
    bne TextRollReturn
    dec.w staff_roll_step

; @routine CC:0A4C TextRollReturn
; WHAT IT DOES: Nothing; the end the two moving steps share.
; HOW: A return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CC0A4C, $C9FECC)
TextRollReturn:
    rts

; @routine CC:0A4D TextRollMoveOut
; WHAT IT DOES: Moves the last lines of the staff roll up and out of the screen.
; HOW: A dot every second frame. Every 16 dots the next line of the map is emptied and sent. After 256 dots,
; when the count is back at 0, the roll goes on to its end.
; WAITS: no.
; Entry: A (its high byte). Exit: the same, or the next line's place in the map if one was emptied.
    %at($CC0A4D, $C9FECD)
TextRollMoveOut:
    lda.w menu_blank_count
    dec a
    and.b #$01
    sta.w menu_blank_count
    bne .L2
    lda.l bank0(text_layer_y)
    inc a
    sta.l bank0(text_layer_y)
    inc.w menu_count_inner
    lda.w menu_count_inner
    pha
    and.b #$0F
    bne .L1
    jsr.w TextRollEmptyLine
    jsr.w TextRollNextLine
    lda.l bank0(text_status)
    ora.b #$44
    sta.l bank0(text_status)
.L1:
    pla
    cmp.b #$00
    bne TextRollReturn
    inc.w staff_roll_step
.L2:
    rts

; @routine CC:0A85 TextRollEnd
; WHAT IT DOES: Last step of the staff roll: gives the turn back to the text it was called from.
; HOW: No order stands any more, the next roll would begin at its first step, the layer's scroll goes back to
; 0, and as much of the map is sent as the windows need.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte), the bytes of the map.
    %at($CC0A85, $C9FF05)
TextRollEnd:
    stz.w text_command
    stz.w staff_roll_step
    lda.b #$00
    sta.l bank0(window_requests)
    sta.l bank0(text_layer_y)
    rep #$20
    lda.w #$0536
    sta.l bank0(window_map_bytes)
    sep #$20
    rts

; @routine CC:0AA1 TextRollLoadDots
; WHAT IT DOES: What the first order $7D after the text engine's start does: readies an effect and loads
; eight small tiles.
; HOW: Calls the routine that sets up the effect kept at $7E:8436. The tiles at DC:FF80 are of two planes;
; they go to $7E:9400 two at a time with 32 empty bytes behind each pair, and one more zero follows, from
; which the sending fills the block after them. The text goes on two bytes further, and the next order $7D
; starts the staff roll.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte), where the text goes on; Y 0.
    %at($CC0AA1, $C9FF21)
TextRollLoadDots:
    jsl EffectDoorSetUp
    stz.w staff_roll_step
    ldx.w #$0000
    ldy.w #$0000
    lda.b #$04
    sta.w menu_count_rows
.L1:
    lda.b #$20
.L2:
    xba
    lda.l dot_tiles,x
    sta.w window_tile_buffer,y
    inx
    iny
    xba
    dec a
    bne .L2
    phx
    lda.b #$00
    ldx.w #$0020
.L3:
    sta.w window_tile_buffer,y
    iny
    dex
    bne .L3
    plx
    dec.w menu_count_rows
    bne .L1
    sta.w window_tile_buffer,y
    lda.b #$05
    sta.w window_requests
    lda.l bank0(text_status)
    ora.b #$04
    sta.l bank0(text_status)
    rep #$20
    lda.l bank0(text_pointer)
    inc a
    inc a
    sta.l bank0(text_pointer)
    sep #$20
    stz.w text_command
    lda.b #$04
    sta.l bank0(window_requests)
    rts

; @routine CC:0B00 TextRollCopyText
; WHAT IT DOES: Copies the text of the staff roll into work RAM.
; HOW: From where the text engine is reading to the first $7E, which is copied too; a 0 is put behind it.
; The text engine goes on behind the $7E.
; WAITS: no.
; Entry: nothing. Exit: where the text engine goes on; Y its low byte.
    %at($CC0B00, $C9FF80)
TextRollCopyText:
    ldx.w #$0000
    stx.w menu_scratch
    rep #$20
    lda.l bank0(text_pointer)
    tay
    sep #$20
    lda.l bank0(text_bank)
    phb
    pha
    plb
    ldx.w #$0000
.L1:
    lda.w at_pointer,y
    sta.l menu_tilemap,x
    inx
    iny
    cmp.b #$7E
    bne .L1
    lda.b #$00
    sta.l menu_tilemap,x
    rep #$20
    tya
    sta.l bank0(text_pointer)
    sep #$20
    plb
    rts

; @routine CC:0B37 TextRollNextLine
; WHAT IT DOES: Goes on to the next line of the staff roll's map.
; HOW: Two rows on; behind the last line comes the first again.
; WAITS: no.
; Entry: nothing. Exit: the line's place in the map.
    %at($CC0B37, $C9FFB7)
TextRollNextLine:
    rep #$20
    lda.w staff_roll_line
    clc
    adc.w #$0080
    cmp.w #$0800
    bcc .L1
    lda.w #$0002
.L1:
    sta.w staff_roll_line
    sep #$20
    rts

; @routine CC:0B4E TextRollEmptyLine
; WHAT IT DOES: Empties the row of the map that the next line of the staff roll goes to.
; HOW: 64 bytes from the line's place on, which is the second column; so the first entry of the row below is
; cleared as well.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CC0B4E, $C9FFCE)
TextRollEmptyLine:
    ldx.w staff_roll_line
    lda.b #$40
.L1:
    stz.w window_tile_buffer,x
    inx
    dec a
    bne .L1
    rts

; The jump table of TextRollFrame.
    %at($CC0B61, $C9FFE1)
TextRollStepTable:
    dw lo16(TextRollLoad)
    dw lo16(TextRollClear)
    dw lo16(TextRollReadLine)
    dw lo16(TextRollMoveLine)
    dw lo16(TextRollMoveOut)
    dw lo16(TextRollEnd)
    dw lo16(TextRollLoadDots)

; The jump table of TextRollReadLine.
    %at($CC0B6F, $C9FFEF)
TextRollOrderTable:
    dw lo16(TextRollColumn)
    dw lo16(TextRollCountAfresh)
    dw lo16(TextRollTextEnd)
    dw lo16(TextRollLineEnd)
    dw lo16(TextRollLetter)
