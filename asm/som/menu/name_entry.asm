; The screen where a character gets a name: letters, frame, the finished name.

; @routine C7:5000 NameEntryOpen
; WHAT IT DOES: Opens the screen where a character's name is typed.
; HOW: Finds the player who leads, sets the screen kind to 3, has the common menu code build the
; screen, loads the sprite graphics, shows the character and the frame round the first letter,
; and starts the name at column $12 of row 3 with no letters. The Japanese version also lays
; out its larger table of letters.
; WAITS: in the common menu code.
; Entry: nothing. Exit: the last routine's Y.
    %at($C75000, $C75000)
NameEntryOpen:
    jsr.w MenuFindLeadingPlayer
    lda.b #$03
    sta.w help_text
    jsl MenuDrawScreenFar
    jsr.w MenuLoadSpriteGraphics
    jsl MenuSpritesHideAllFar
    jsl MenuShowMember
    ldx.w #ver($6013,$4810)
    stx.w menu_sprite_x
    jsl NameEntryPlaceFrame
if !JP
    jsr.w NameEntryLayLetters
endif
    jsl MenuSendSpritesFar
    jsl MenuFinishOpenFar
    lda.b #$12
    sta.w window_put_column
    stz.w window_put_column+1
    lda.b #$03
    sta.w window_put_row
    stz.w window_kind
    stz.w name_length
    rtl

if !JP
; @routine_jp C7:5040 NameEntryLayLetters
; WHAT IT DOES: Puts the table of letters on the screen map.
; HOW: Every letter is two tiles high, so a cell takes two tile numbers, the upper one in its
; row and the lower one in the row below. Eight lines of 21 letters with gaps after the 5th,
; 10th, 15th and 20th letter (two cells wide after the 10th), then one line of 27 with no gap that
; starts a cell further left. The tile numbers simply count up from the word at $7E:A1C7.
; WAITS: no.
; Entry: nothing. Exit: Y, the letters left to lay: 0.
    %at($C75040, $C75040)
NameEntryLayLetters:
    rep #$20
    ldx.w #$0246
    lda.w #$0008
    sta.w menu_scratch
.J1:
    lda.w menu_next_tile
    ldy.w #$0015
    phx
.J2:
    sta.w menu_tilemap,x
    inc a
    inc a
    sta.w menu_tilemap+64,x
    inc a
    inc a
    inx
    inx
    dey
    php
    cpy.w #$0010
    beq .J3
    cpy.w #$0006
    beq .J3
    cpy.w #$0001
    beq .J3
    cpy.w #$000B
    bne .J4
    inx
    inx
.J3:
    inx
    inx
.J4:
    plp
    bne .J2
    sta.w menu_next_tile
    pla
    clc
    adc.w #$0080
    tax
    dec.w menu_scratch
    bne .J1
    ldy.w #$001B
    lda.w menu_next_tile
    dex
    dex
.J5:
    sta.w menu_tilemap,x
    inc a
    inc a
    sta.w menu_tilemap+64,x
    inc a
    inc a
    inx
    inx
    dey
    bne .J5
    sep #$20
    jsl MenuSendTileMapFar
    rts
endif

; @routine C7:503D NameEntryPlaceFrame
; WHAT IT DOES: Puts the four corners of the frame round the chosen place.
; HOW: One corner tile, $21, as the first four sprites, turned over by its attribute byte: at the
; chosen point, 14 pixels right of it, 8 lines below that, and back left. Asks for the sprites
; to be sent.
; WAITS: no.
; Entry: nothing. Exit: Y, the last corner's tile and attributes: $3021.
    %at($C7503D, $C750A7)
NameEntryPlaceFrame:
    ldy.w menu_sprite_x
    sty.w menu_scratch
    ldx.w #$0000
    ldy.w #$B021
    jsr.w NameEntryPutSprite
    lda.w menu_scratch
    clc
    adc.b #$0E
    sta.w menu_scratch
    ldy.w #$F021
    jsr.w NameEntryPutSprite
    lda.w menu_scratch+1
    clc
    adc.b #$08
    sta.w menu_scratch+1
    ldy.w #$7021
    jsr.w NameEntryPutSprite
    lda.w menu_scratch
    sec
    sbc.b #$0E
    sta.w menu_scratch
    ldy.w #$3021
    jsr.w NameEntryPutSprite
    lda.b #$04
    tsb.w menu_flags
    rtl

; @routine C7:507F NameEntryStoreName
; WHAT IT DOES: Turns the letters on the screen into the character's stored name.
; HOW: Clears the twelve bytes of the name, then reads the tiles of the name line, turns each
; tile number into a letter's place in the table and stores the letter's code. In the Japanese
; version the table is packed: a byte below $7E is a count (its low three bits plus one) of
; letters that follow and take the page byte $60 before them, $7F is skipped, any other byte is a
; letter by itself and $F3 is the last one. It is unpacked to $7E:9E20 first, and an empty tile
; becomes the blank $FF. The length is counted down in place as 16 bits and put back. Last,
; the character's name is handed to the field code.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C7507F, $C750E9)
NameEntryStoreName:
    lda.w name_length
    pha
    rep #$20
    lda.w menu_member
    asl a
    asl a
    sta.w menu_scratch
    asl a
    clc
    adc.w menu_scratch
    tax
    phx
    sep #$20
    lda.b #$0C
.L1:
    stz.w names_and_pack,x
    inx
    dec a
    bne .L1
    stz.w letter_bytes_left
if !JP
    ldx.w #$0000
    ldy.w #$0000
.J1:
    lda.l name_letters_packed,x
    inx
    cmp.b #$7E
    bcc .J2
    cmp.b #$7F
    beq .J1
    pha
    lda.b #$00
    sta.w window_map+545,y
    pla
    sta.w window_map+544,y
    iny
    iny
    cmp.b #$F3
    bne .J1
    bra .L2
.J2:
    and.b #$07
    inc a
.J3:
    xba
    lda.l name_letters_packed,x
    inx
    sta.w window_map+544,y
    lda.b #$60
    sta.w window_map+545,y
    iny
    iny
    xba
    dec a
    bne .J3
    bra .J1
endif
.L2:
    ply
    rep #$20
    ldx.w #$00D2
.L3:
    lda.w menu_tilemap,x
    phx
if !JP
    bne .L4
    lda.w #$00FF
    bra .L5
endif
.L4:
    sec
    sbc.w #ver($2058,$2050)
    lsr a
    tax
if !JP == 0
    sep #$20
    lda.l name_letter_table,x
else
    lda.w window_map+544,x
endif
.L5:
    sta.w names_and_pack,y
if !JP == 0
    rep #$20
else
    cmp.w #$0100
    bcc .L6
    xba
    sta.w names_and_pack,y
    iny
endif
.L6:
    iny
    plx
    inx
    inx
    dec.w name_length
    bne .L3
    sep #$20
    pla
    sta.w name_length
    rep #$20
    lda.w menu_member
    and.w #$00FF
    xba
    asl a
    tax
    sep #$20
    php
    jsl StatusDoorActorBuild
    plp
    rtl

; @routine C7:50E0 NameEntryPickLetter
; WHAT IT DOES: Finds the letter under the frame.
; HOW: The frame's line, from $48 down in steps of 8, times 64, and its column, from $10 on, give
; the place in the screen map. The upper tile is kept with the lower one, which is always two
; further on.
; WAITS: no.
; Entry: nothing. Exit: true when the place is empty; else the two tiles are at $7E:A1A0.
    %at($C750E0, $C75194)
NameEntryPickLetter:
    lda.b #$00
    xba
    lda.w menu_sprite_y
    sec
    sbc.b #$48
    and.b #$F8
    rep #$20
    asl a
    asl a
    asl a
    sta.w menu_scratch
    lda.w menu_sprite_x
    and.w #$00FF
    sec
    sbc.w #$0010
    and.w #$00F8
    lsr a
    lsr a
    clc
    adc.w menu_scratch
    tax
    lda.w menu_tilemap+582,x
    sec
    beq .L1
    sta.w menu_second_work_word
    inc a
    inc a
    sta.w menu_third_work_word
    clc
.L1:
    sep #$20
    rtl

; @routine C7:5119 NameEntryEraseLetter
; WHAT IT DOES: Takes the letter at the writing place off the screen.
; HOW: Draws an empty letter there.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C75119, $C751CD)
NameEntryEraseLetter:
    rep #$20
    lda.w #$0000
    sta.w menu_second_work_word
    sta.w menu_third_work_word

; @routine C7:5124 NameEntryDrawLetter
; WHAT IT DOES: Draws the letter picked at the writing place.
; HOW: Row times 64 plus the column's byte offset is the place in the screen map; the upper tile
; goes there and the lower one a row below. Asks for the map to be sent.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C75124, $C751D8)
NameEntryDrawLetter:
    rep #$20
    lda.w window_put_row
    and.w #$00FF
    xba
    lsr a
    lsr a
    clc
    adc.w window_put_column
    tax
    lda.w menu_second_work_word
    sta.w menu_tilemap,x
    lda.w menu_third_work_word
    sta.w menu_tilemap+64,x
    sep #$20
    lda.b #$02
    tsb.w menu_flags
    rtl

; @routine C7:5148 NameEntryPutSprite
; WHAT IT DOES: Writes one sprite of the frame.
; HOW: Column and line from the scratch word, then tile and attributes.
; WAITS: no.
; Entry: the sprite's place in the list; tile (low) and attributes (high). Exit: the next place.
    %at($C75148, $C751FC)
NameEntryPutSprite:
    phy
    lda.w menu_scratch
    sta.w window_map,x
    inx
    lda.w menu_scratch+1
    sta.w window_map,x
    inx
    pla
    sta.w window_map,x
    inx
    pla
    sta.w window_map,x
    inx
    rts

; @routine C7:5162 NameEntryCheckUnique
; WHAT IT DOES: Sees whether another character has the name just typed.
; HOW: Compares with the characters 2, 1 and 0, leaving out the one being named, and stops at the
; first that has the same name.
; WAITS: no.
; Entry: nothing. Exit: the byte at $7E:A171 is 0 when a name is the same, 1 when they differ.
    %at($C75162, $C75216)
NameEntryCheckUnique:
    lda.b #$03
    sta.w menu_count_rows
.L1:
    lda.w menu_count_rows
    dec a
    cmp.w menu_member
    beq .L2
    stz.w menu_count_inner
    jsr.w NameEntryCompareNames
    lda.w menu_count_inner
    beq .L3
.L2:
    dec.w menu_count_rows
    bne .L1
.L3:
    rtl

; @routine C7:5181 NameEntryCompareNames
; WHAT IT DOES: Compares the name just typed with one other name.
; HOW: All twelve bytes are looked at; each that differs sets the mark.
; WAITS: no.
; Entry: the other character plus one at $7E:A175. Exit: $7E:A171 is 1 when the names differ.
    %at($C75181, $C75235)
NameEntryCompareNames:
    rep #$20
    lda.w menu_member
    and.w #$00FF
    asl a
    asl a
    sta.w menu_scratch
    asl a
    clc
    adc.w menu_scratch
    tax
    lda.w menu_count_rows
    and.w #$00FF
    dec a
    asl a
    asl a
    sta.w menu_scratch
    asl a
    clc
    adc.w menu_scratch
    tay
    sep #$20
    lda.b #$0C
    sta.w text_shown_count
.L1:
    lda.w names_and_pack,y
    cmp.w names_and_pack,x
    beq .L2
    lda.b #$01
    sta.w menu_count_inner
.L2:
    inx
    iny
    dec.w text_shown_count
    bne .L1
    rts
