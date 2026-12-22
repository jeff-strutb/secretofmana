; A menu screen's texts: the letters of its lines, their tiles, and the labels on the map.

; @routine C0:2169 TextWidenFrameTiles
; WHAT IT DOES: Makes the window frame's tiles twice as wide, for the 512 dot picture.
; HOW: 28 tiles of 16 bytes at $7E:9000 become 28 pairs of tiles at $7E:9400.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02169, $C02487)
TextWidenFrameTiles:
    ldx.w #$0000
    ldy.w #$0000
    lda.b #$1C
    sta.w menu_count_outer
.L1:
    lda.b #$10
    sta.w menu_count_inner
.L2:
    jsr.w TextWidenByte
    dec.w menu_count_inner
    bne .L2
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    sep #$20
    dec.w menu_count_outer
    bne .L1
    rts

; @routine C0:2191 TextWidenByte
; WHAT IT DOES: Makes a row of eight dots into two rows of eight, every dot twice.
; HOW: The lower four dots go to the right tile, 16 bytes on, the upper four to the left.
; WAITS: no.
; Entry: X where in $7E:9400 it goes, Y where in $7E:9000 it comes from. Exit: both one on.
    %at($C02191, $C024AF)
TextWidenByte:
    stz.w window_tile_buffer,x
    stz.w window_tile_buffer+16,x
    lda.w menu_tilemap,y
    iny
    xba
    lda.b #$04
.L1:
    xba
    lsr a
    php
    ror.w window_tile_buffer+16,x
    plp
    ror.w window_tile_buffer+16,x
    xba
    dec a
    bne .L1
    lda.b #$04
.L2:
    xba
    lsr a
    php
    ror.w window_tile_buffer,x
    plp
    ror.w window_tile_buffer,x
    xba
    dec a
    bne .L2
    inx
    rts

; @routine C0:21BE TextLoadFrameTiles
; WHAT IT DOES: Fetches the window frame's tiles from ROM.
; HOW: 28 tiles of 16 bytes from D2:D880 to $7E:9000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C021BE, $C024DC)
TextLoadFrameTiles:
    ldx.w #$0000
    lda.b #$1C
    sta.w menu_count_inner
.L1:
    lda.b #$10
.L2:
    xba
    lda.l window_frame_tiles,x
    sta.w menu_tilemap,x
    inx
    xba
    dec a
    bne .L2
    dec.w menu_count_inner
    bne .L1
    rts

; @routine C0:21DB MenuDrawScreen
; WHAT IT DOES: Draws a whole menu screen: its title, its help text, then windows and labels.
; HOW: The letters are made into tiles first, the map after them. The Japanese name
; screen has its letters laid out in two halves. A screen that lists the files has
; their lines made here too.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C021DB, $C024F9)
MenuDrawScreen:
    stz.w piece_attributes
    jsr.w TextMakeLabels
    lda.w menu_screen
    cmp.b #$03
    bne .L1
if !JP
    lda.b #$10
    tsb.w menu_flags
endif
.L1:
    jsr.w TextMakeHelp
    lda.b #$02
    bit.w menu_state
    beq MenuDrawMap
    trb.w menu_state
    jsl SaveDrawList

; @routine C0:21F9 MenuDrawMap
; WHAT IT DOES: Builds the tile map of a menu screen and sends it.
; HOW: Labels first, then the windows, whose insides take the help text's tiles in
; the order they were made; the first is tile $50. The status screen starts at $184.
; The window edit screen's sample is drawn under it all.
; WAITS: no.
; Entry: nothing. Exit: Y as the last step leaves it.
    %at($C021F9, $C0251C)
MenuDrawMap:
    jsr.w MenuClearBuffers
    lda.w menu_screen
    cmp.b #$05
    bne .L1
    jsl MenuDrawWindowSample
.L1:
    ldx.w #$2050
    stx.w menu_next_tile
    jsr.w TextPlaceLabels
    lda.w menu_screen
    cmp.b #$07
    bne .L2
    ldx.w #$2184
    stx.w menu_next_tile
.L2:
    jsr.w WindowDrawList
    jsr.w TextHideMagicLabel
    jsr.w MenuSendTileMap
    rts

; @routine C0:2227 TextMakeLabels
; WHAT IT DOES: Makes the tiles for a screen's title and labels and sends them.
; HOW: The text is the first word of the screen's record. A line at a time is read,
; drawn and sent to VRAM $6000 plus eight words a tile; each starts where the letters
; of the one before end, two tiles a letter, four in the Japanese version.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02227, $C0254A)
TextMakeLabels:
    stz.w text_line_shown
    lda.b #$C7
    sta.l bank0(text_bank)
    phb
    pha
    plb
    rep #$20
    lda.w #$0050
    sta.l text_vram_tile
    lda.l menu_record
    tay
    lda.w window_data_bank,y
    sta.l bank0(text_pointer)
    sep #$20
    plb
    stz.w text_font_page
    lda.b #$01
    trb.w menu_state
.L1:
    lda.b #$00
    sta.l bank0(text_state)
if !JP == 0
    jsr.w TextMakeMenuLineUs
else
    jsr.w TextMakeMenuLine
endif
    rep #$20
    lda.w text_vram_tile
    pha
    asl a
    asl a
    asl a
    clc
    adc.w #$6000
    sta.w text_vram_next
    lda.w text_line_count
    and.w #$007F
    sta.w menu_scratch
    pla
    clc
    adc.w menu_scratch
    adc.w menu_scratch
if !JP
    adc.w menu_scratch
    adc.w menu_scratch
endif
    sta.w text_vram_tile
    sep #$20
    ldx.w #$0400
    stx.w menu_dma_bytes
    jsr.w TextSendMenuLine
    lda.w menu_state
    and.b #$01
    beq .L1
    rts

; @routine C0:2293 TextMakeHelp
; WHAT IT DOES: Makes the tiles for a screen's help text and sends them.
; HOW: $A20F is the text's number in a table of pointers, 24-bit ones in the American
; version, 16-bit ones into bank C7 in the Japanese; $FF is no text. Each line takes
; $38 tiles, and every other one eight more. The Japanese letter grid goes by $40 and
; $14 in turns for its first sixteen lines.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02293, $C025BC)
TextMakeHelp:
    stz.w window_rows_left
if !JP == 0
    lda.b #$C0
else
    lda.b #$C7
endif
    sta.l bank0(text_bank)
    rep #$20
    stz.w menu_second_work_word
    lda.w help_text
    and.w #$00FF
    cmp.w #$00FF
if !JP == 0
    bne .L1
else
    bne .L2
endif
    jmp.w .L7
if !JP == 0
.L1:
    sta.w menu_scratch
endif
.L2:
    asl a
if !JP == 0
    clc
    adc.w menu_scratch
endif
    tax
if !JP == 0
    lda.l help_text_pointers+1,x
    sta.l bank0(text_pointer)+1
endif
    lda.l help_text_pointers,x
    sta.l bank0(text_pointer)
    sep #$20
    stz.w text_font_page
    lda.b #$01
    trb.w menu_state
.L3:
    lda.b #$00
    sta.l bank0(text_state)
if !JP == 0
    jsr.w TextMakeMenuLineUs
else
    jsr.w TextMakeMenuLine
endif
    rep #$20
    lda.w text_vram_tile
    pha
    asl a
    asl a
    asl a
    clc
    adc.w #$6000
    sta.w text_vram_next
    lda.w menu_flags
    and.w #$0010
    beq .L4
    pla
    tax
    clc
    adc.w #$0040
    sta.w text_vram_tile
    lda.w menu_second_work_word
    inc a
    sta.w menu_second_work_word
    and.w #$0001
    bne .L5
    txa
    clc
    adc.w #$0014
    sta.w text_vram_tile
    bra .L5
.L4:
    pla
    clc
    adc.w #$0038
    sta.w text_vram_tile
    lda.w menu_second_work_word
    inc a
    sta.w menu_second_work_word
    and.w #$0001
    beq .L5
    lda.w text_vram_tile
    clc
    adc.w #$0008
    sta.w text_vram_tile
.L5:
    sep #$20
    ldx.w #$0400
    stx.w menu_dma_bytes
    jsr.w TextSendMenuLine
    inc.w window_rows_left
    lda.w window_rows_left
    cmp.b #$10
    bne .L6
    lda.b #$10
    trb.w menu_flags
.L6:
    lda.w menu_state
    bit.b #$01
    beq .L3
.L7:
    sep #$20
    rts

if !JP
; @routine_jp C0:266E TextMakeMenuLine
; WHAT IT DOES: Reads the next line of a menu text, up to 16 letters, and makes its tiles.
; HOW: Reads the letters, fetches their pictures of 12 dots, spreads them and lays
; them out as tiles for the 512 dot picture.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0266E, $C0266E)
TextMakeMenuLine:
    lda.b #$10
    sta.w window_line_chars
    jsr.w TextReadLineKana
    jsr.w TextDrawLine
    jsr.w TextUnpackRows
    jsr.w TextLettersToTiles
    rts
endif

if !JP == 0
; @routine C0:2354 TextMakeMenuLineUs
; WHAT IT DOES: Reads the next line of a menu text, up to 32 letters, and makes its tiles.
; HOW: Reads the letters, fetches their pictures and lays them out as tiles for the
; 512 dot picture. A step the Japanese version needs is an empty routine here.
; WAITS: no.
; Entry: A's high byte, which the reader passes on. Exit: nothing.
    %at($C02354, $C02354)
TextMakeMenuLineUs:
    lda.b #$20
    sta.w window_line_chars
    jsr.w TextReadLine
    jsr.w TextDrawLine
    jsr.w TextUnpackNothing
    jsr.w TextLettersToTiles
    rts
endif

; @routine C0:2366 TextLettersToTiles
; WHAT IT DOES: Lays a line's letters out as tiles, at $7E:9400.
; HOW: 32 pairs of the narrow American letters, twice what a line holds, or 16 of the
; Japanese ones, which the two routines after this one do in turns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02366, $C02680)
TextLettersToTiles:
    ldx.w #$0000
    ldy.w #$0000
if !JP == 0
    lda.b #$20
else
    lda.b #$10
endif
    sta.w menu_count_outer
if !JP == 0
.L1:
    jsr.w TextLetterToTiles
    jsr.w TextLetterToTiles
    rep #$20
    txa
    clc
    adc.w #$0020
    tax
    sep #$20
    dec.w menu_count_outer
    bne .L1
    rts
endif

if !JP
; @routine_jp C0:268B TextLetterToFourTiles
; WHAT IT DOES: Makes one letter of twelve rows into four tiles.
; HOW: Two empty rows, six rows, over to the lower pair of tiles, six rows; the last
; two empty ones are done by the routine it runs on into, which comes back here while
; there are letters left. Every row goes to both bit planes.
; WAITS: no.
; Entry: X where in $7E:9400 it goes, Y where in $7E:9000 it comes from. Exit: nothing.
    %at($C0268B, $C0268B)
TextLetterToFourTiles:
    lda.b #$04
.J1:
    stz.w window_tile_buffer,x
    stz.w window_tile_buffer+16,x
    inx
    dec a
    bne .J1
    lda.b #$06
.J2:
    xba
    lda.w menu_tilemap,y
    iny
    sta.w window_tile_buffer,x
    sta.w window_tile_buffer+1,x
    lda.w menu_tilemap,y
    iny
    sta.w window_tile_buffer+16,x
    sta.w window_tile_buffer+17,x
    inx
    inx
    xba
    dec a
    bne .J2
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    sep #$20
    lda.b #$06
.J3:
    xba
    lda.w menu_tilemap,y
    iny
    sta.w window_tile_buffer,x
    sta.w window_tile_buffer+1,x
    lda.w menu_tilemap,y
    iny
    sta.w window_tile_buffer+16,x
    sta.w window_tile_buffer+17,x
    inx
    inx
    xba
    dec a
    bne .J3
endif

if !JP == 0
; @routine C0:2387 TextLetterToTiles
; WHAT IT DOES: Makes one letter of twelve rows into two tiles, one over the other.
; HOW: Two empty rows, then six rows for the upper tile and six for the lower one,
; whose last two rows are the other empty ones. Every row goes to both bit planes.
; WAITS: no.
; Entry: X where in $7E:9400 it goes, Y where in $7E:9000 it comes from.
; Exit: X 16 on, at the next tile; Y at the next letter.
    %at($C02387, $C02387)
TextLetterToTiles:
    jsr.w TextLetterMargins
    lda.b #$06
.L1:
    xba
    lda.w menu_tilemap,y
    sta.w window_tile_buffer,x
    sta.w window_tile_buffer+1,x
    lda.w menu_tilemap+6,y
    iny
    sta.w window_tile_buffer+28,x
    sta.w window_tile_buffer+29,x
    inx
    inx
    xba
    dec a
    bne .L1
    iny
    iny
    iny
    iny
    iny
    iny
    rts
endif

; @routine C0:23AD TextLetterMargins
; WHAT IT DOES: Makes the empty rows above and below a letter.
; HOW: Four bytes are two rows. The American version clears the first two of the upper
; tile and the last two of the lower. The Japanese one is at the end of a letter: it
; clears the last two of both lower tiles, counts the letter and goes back for the next.
; WAITS: no.
; Entry: X where in $7E:9400, Y where the letters are read. Exit: X after the rows; in the
; Japanese version after those of the last letter, each of which takes 64 bytes.
    %at($C023AD, $C026DB)
TextLetterMargins:
    lda.b #$04
.L1:
    stz.w window_tile_buffer,x
if !JP == 0
    stz.w window_tile_buffer+44,x
else
    stz.w window_tile_buffer+16,x
endif
    inx
    dec a
if !JP
    bne .L1
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    sep #$20
    dec.w menu_count_outer
else
    bne .L1
endif
if !JP
    bne TextLetterToFourTiles
endif
    rts

; @routine C0:23CF TextPlaceLabels
; WHAT IT DOES: Puts the title's and the labels' tiles into the tile map.
; HOW: The third word of the screen's record points at two lists, each ended by a zero:
; single letters as tile and place, then runs as number, first tile and place. A letter
; is two tiles, one over the other, so the next one's is four on. $A1C7 is left at the
; tile after the last run, which the windows' insides go on from; the tile $20, or no
; run at all, stands for $50.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C023CF, $C0270C)
TextPlaceLabels:
    ldx.w menu_record
    inx
    inx
    inx
    inx
    phb
    lda.b #$C7
    pha
    plb
    ldy.w window_data_bank,x
.L1:
    lda.b #$20
    xba
    lda.w window_data_bank,y
    beq .L2
    iny
    ldx.w window_data_bank,y
    iny
    iny
    sta.l menu_tilemap,x
    inc a
    inc a
    sta.l menu_tilemap+64,x
    xba
    sta.l menu_tilemap+1,x
    sta.l menu_tilemap+65,x
    bra .L1
.L2:
    iny
.L3:
    lda.w window_data_bank,y
    beq .L5
    iny
    xba
    lda.w window_data_bank,y
    iny
    ldx.w window_data_bank,y
    iny
    iny
    xba
.L4:
    xba
    sta.l menu_tilemap,x
    inc a
    inc a
    sta.l menu_tilemap+64,x
    inc a
    inc a
    pha
    lda.b #$20
    sta.l menu_tilemap+1,x
    sta.l menu_tilemap+65,x
    pla
    inx
    inx
    xba
    dec a
    bne .L4
    bra .L3
.L5:
    plb
    ora.b #$20
    xba
    cmp.b #$20
    bne .L6
    lda.b #$50
.L6:
    tax
    stx.w menu_next_tile
    rts

; @routine C0:2985 TextHideMagicLabel
; WHAT IT DOES: On the hero's weapon skill screen, removes the label that leads to the magic skills.
; HOW: He has no magic. The label's cells on two rows are overwritten with the byte $14.
; WAITS: no.
; Entry: Y of the caller. Exit: the same, or 0 when the label was removed.
    %at($C02985, $C02D21)
TextHideMagicLabel:
    lda.w menu_screen
    cmp.b #$09
    bne .L2
    lda.l bank0(menu_character)
    bne .L2
    ldx.w #ver($0068,$006A)
    ldy.w #ver($0014,$0012)
    lda.b #$14
.L1:
    sta.w menu_tilemap,x
    sta.w menu_tilemap+64,x
    inx
    dey
    bne .L1
.L2:
    rts

; @routine C0:29A5 TextMakeMemberName
; WHAT IT DOES: Makes the tiles for a character's name on the skill screens and sends them.
; HOW: Writes the text code for a name, $57 and the character's number, as a text of
; one line and has it drawn at VRAM $6360 ($6340 in the Japanese version).
; WAITS: for a vertical blank, before the tiles are sent.
; Entry: nothing. Exit: nothing.
    %at($C029A5, $C02D41)
TextMakeMemberName:
    lda.b #$57
    sta.w window_map
    lda.l bank0(menu_character)
    sta.w window_map+1
    ldx.w #$0002
    phx
    ldx.w #ver($6360,$6340)
    stx.w text_vram_next
    ldx.w #$0180
    stx.w menu_dma_bytes
    ldx.w #$00C0
    stx.w text_draw_step
    lda.b #$01
    sta.w menu_count_inner
    plx
    jsl TextDrawLinesFar
    rtl
