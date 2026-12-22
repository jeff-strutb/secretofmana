; The status screen's lines: name, level, points, experience, Mana power, money and ailments.

; @routine C7:6890 StatusDrawLines
; WHAT IT DOES: Writes and draws the lines of the status screen.
; HOW: Name, level, hit points, Mana points, experience and what is missing for the next level. A healthy
; character has Mana power and money after them, nine lines in all; one with ailments has their names,
; and ten lines.
; WAITS: in the sending of the tiles.
; Entry: nothing. Exit: nothing.
    %at($C76890, $C7691F)
StatusDrawLines:
    ldx.w #$0000
    jsr.w StatusPutName
    jsr.w StatusPutLevel
    jsr.w StatusPutHp
    jsr.w StatusPutMp
    jsr.w StatusPutExperience
    jsr.w StatusPutNextLevel
    rep #$20
    jsr.w StatusGetAilments
    sep #$20
    bne .L1
    jsr.w StatusPutManaPower
    jsr.w TextPutLineEnd
    jsr.w StatusPutMoney
    bra .L2
.L1:
    jsr.w StatusPutAilments
.L2:
    phx
    ldx.w #$6C20
    stx.w text_vram_next
    ldx.w #$0380
    stx.w menu_dma_bytes
    ldx.w #$01C0
    stx.w text_draw_step
    plx
    lda.b #$09
    sta.w menu_count_inner
    rep #$20
    jsr.w StatusGetAilments
    sep #$20
    beq .L3
    lda.b #$0A
    sta.w menu_count_inner
.L3:
    jsr.w TextDrawLines
    rts

; @routine C7:68E7 StatusPutAilments
; WHAT IT DOES: Adds the names of the character's ailments to the text, a line each.
; HOW: Goes through the 16 bits from the top and takes the names from a table. $7E:A169 was meant to count
; the lines so that four are made, but nothing adds to it: there is no limit, and four line ends always
; follow.
; WAITS: no.
; Entry: the ailments' bits, the place in the text. Exit: the next place.
    %at($C768E7, $C76976)
StatusPutAilments:
    rep #$20
    sta.w window_bottom
    lda.w #$0010
    ldy.w #$0000
    sty.w ailment_lines
.L1:
    pha
    asl.w window_bottom
    bcc .L2
    phy
    phx
    tya
    asl a
    tax
    lda.l ailment_name_pointers,x
    tay
    plx
    sep #$20
    jsr.w TextPutMenuText
    jsr.w TextPutLineEnd
    rep #$20
    ply
.L2:
    lda.w ailment_lines
    cmp.w #$0004
    beq .L4
    pla
    iny
    dec a
    bne .L1
    ldy.w ailment_lines
.L3:
    sep #$20
    jsr.w TextPutLineEnd
    rep #$20
    iny
    cpy.w #$0004
    bne .L3
    pha
.L4:
    pla
    sep #$20
    rts

; @routine C7:6933 StatusPutExperience
; WHAT IT DOES: Adds the line with the character's experience to the text.
; HOW: The number has three bytes; a fourth is copied along to $7E:A136 and not used.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C76933, $C769C2)
StatusPutExperience:
    ldy.w #ver($7B39,$779D)
    jsr.w TextPutMenuText
    phx
    jsr.w StatusFindRecord
    ldx.w #$0000
    lda.b #$04
.L1:
    xba
    lda.w actor_experience,y
    sta.w number_digits,x
    inx
    iny
    xba
    dec a
    bne .L1
    jsl TextMakeDigits
    plx
    jsr.w TextPutLongNumber
    jsr.w TextPutLineEnd
    rts

; @routine C7:695B StatusPutNextLevel
; WHAT IT DOES: Adds the line with the experience missing for the next level to the text.
; HOW: Only below level 99; at 99 the line stays empty.
; WAITS: no.
; Entry: the place in the text; the level at $7E:A16E. Exit: the next place.
    %at($C7695B, $C769EA)
StatusPutNextLevel:
    lda.w status_level_shown
    cmp.b #$63
    beq .L1
    ldy.w #ver($7B41,$77A5)
    jsr.w TextPutMenuText
    phx
    jsr.w StatusFindMissingExperience
    jsl TextMakeDigits
    plx
    jsr.w TextPutLongNumber
.L1:
    jsr.w TextPutLineEnd
    rts

; @routine C7:6978 StatusPutManaPower
; WHAT IT DOES: Adds the line with the Mana power to the text.
; HOW: The number of Mana Seeds counted, one digit.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C76978, $C76A07)
StatusPutManaPower:
    ldy.w #ver($7B53,$77AF)
    jsr.w TextPutMenuText
    jsl StatusCountMana
    jsr.w StatusPutDigit
    rts

; @routine C7:6986 StatusPutDigit
; WHAT IT DOES: Adds one digit and a line end to the text.
; HOW: The digit is stored first, then the blank before it, or the page byte in the Japanese version.
; WAITS: no.
; Entry: the digit's value, the place in the text. Exit: the next place.
    %at($C76986, $C76A15)
StatusPutDigit:
    clc
if !JP == 0
    adc.b #$B5
else
    adc.b #$80
endif
    sta.w window_map+1,x
if !JP == 0
    lda.b #$80
else
    lda.b #$60
endif
    sta.w window_map,x
    inx
    inx
    jsr.w TextPutLineEnd
    rts

; @routine C7:6997 StatusPutMoney
; WHAT IT DOES: Adds the line with the party's money to the text.
; HOW: The number has three bytes; the one after it is copied along and not used. GP follows it. The text
; ends here, so no line end.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C76997, $C76A26)
StatusPutMoney:
    ldy.w #ver($7B61,$77BC)
    jsr.w TextPutMenuText
    phx
    ldy.w #$0000
    lda.b #$04
    ldx.w #$0000
.L1:
    xba
    lda.w party_money,x
    sta.w number_digits,y
    inx
    iny
    xba
    dec a
    bne .L1
    jsl TextMakeDigits
    plx
    jsr.w TextPutLongNumber
    ldy.w #ver($7B6A,$77C2)
    jsr.w TextPutMenuText
    rts

; @routine C7:69C2 StatusPutHp
; WHAT IT DOES: Adds the line with the hit points to the text: what is left, a stroke, the most.
; HOW: Three digits each.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C769C2, $C76A51)
StatusPutHp:
    lda.b #$04
if !JP == 0
    jsr.w TextPutColumnDouble
else
    jsr.w TextPutColumn
endif
if !JP == 0
    ldy.w #$7B2D
else
    ldy.w #$7794
endif
    jsr.w TextPutMenuText
    jsr.w StatusFindRecord
    phy
    rep #$20
    lda.w object_hit_points,y
    tay
    sep #$20
    jsr.w TextMakeNumber
    jsr.w TextPutThreeDigits
if !JP == 0
    lda.b #$C1
else
    lda.b #$F8
endif
    sta.w window_map,x
    inx
    ply
    rep #$20
    lda.w object_hit_points_most,y
    tay
    sep #$20
    jsr.w TextMakeNumber
    jsr.w TextPutThreeDigits
    jsr.w TextPutLineEnd
    rts

; @routine C7:69F8 StatusPutMp
; WHAT IT DOES: Adds the line with the Mana points to the text: what is left, a stroke, the most.
; HOW: Two digits each. The first character has none, so his line stays empty.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C769F8, $C76A87)
StatusPutMp:
    lda.l bank0(menu_character)
    beq .L1
    lda.b #$04
if !JP == 0
    jsr.w TextPutColumnDouble
else
    jsr.w TextPutColumn
endif
if !JP == 0
    ldy.w #$7B33
else
    ldy.w #$7798
endif
    jsr.w TextPutMenuText
    jsr.w StatusFindRecord
    phy
    lda.b #$00
    xba
    lda.w object_magic_points,y
    tay
    jsr.w TextPutSmallNumber
if !JP == 0
    lda.b #$C1
else
    lda.b #$F8
endif
    sta.w window_map,x
    inx
if !JP == 0
    jsr.w TextPutBlank
else
    jsr.w TextPutBlankJp
endif
    ply
    lda.b #$00
    xba
    lda.w object_magic_points_most,y
    tay
    jsr.w TextPutSmallNumber
.L1:
    jsr.w TextPutLineEnd
    rts

; @routine C7:6A2F StatusPutLevel
; WHAT IT DOES: Adds the line with the character's level to the text.
; HOW: The level is stored one less than shown; the shown one is kept at $7E:A16E for the line about the
; next level.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C76A2F, $C76ABE)
StatusPutLevel:
    lda.b #$04
if !JP == 0
    jsr.w TextPutColumnDouble
else
    jsr.w TextPutColumn
endif
if !JP == 0
    ldy.w #$7B24
else
    ldy.w #$778B
endif
    jsr.w TextPutMenuText
    jsr.w StatusFindRecord
    lda.b #$00
    xba
    lda.w actor_level,y
    inc a
    sta.w status_level_shown
    tay
    jsr.w TextPutSmallNumber
    jsr.w TextPutLineEnd
    rts

; @routine C7:6A4F StatusPutName
; WHAT IT DOES: Adds the line with the character's name to the text.
; HOW: Up to twelve bytes, or to the first zero.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C76A4F, $C76ADE)
StatusPutName:
    lda.b #$04
if !JP == 0
    jsr.w TextPutColumnDouble
else
    jsr.w TextPutColumn
endif
    lda.b #$00
    xba
    lda.l bank0(menu_character)
    asl a
    asl a
    sta.w menu_scratch
    asl a
    clc
    adc.w menu_scratch
    tay
    lda.b #$0C
.L1:
    xba
    lda.w names_and_pack,y
    beq .L2
    sta.w window_map,x
    inx
    iny
    xba
    dec a
    bne .L1
.L2:
    jsr.w TextPutLineEnd
    rts

; @routine C7:6A7B StatusFindMissingExperience
; WHAT IT DOES: Works out how much experience is missing for the next level.
; HOW: Three bytes: the number at $7E:E17D of the record less the experience at $E18D.
; WAITS: no.
; Entry: nothing. Exit: nothing; the difference is at $7E:A136.
    %at($C76A7B, $C76B0A)
StatusFindMissingExperience:
    jsr.w StatusFindRecord
    lda.b #$03
    ldx.w #$0000
    sec
.L1:
    xba
    lda.w actor_next_level_at,y
    sbc.w actor_experience,y
    sta.w number_digits,x
    iny
    inx
    xba
    dec a
    bne .L1
    rts

; @routine C7:6A95 StatusFindRecord
; WHAT IT DOES: Works out where the record of the character on the screen starts.
; HOW: 512 bytes a character.
; WAITS: no.
; Entry: nothing. Exit: Y, the offset.
    %at($C76A95, $C76B24)
StatusFindRecord:
    rep #$20
    lda.l bank0(menu_character)
    and.w #$00FF
    xba
    asl a
    tay
    sep #$20
    rts

; @routine C7:6AA4 StatusGetAilments
; WHAT IT DOES: Fetches the ailments of the character on the screen.
; HOW: A word of the record without its two lowest bits.
; WAITS: no.
; Entry: nothing. Exit: the bits, and whether there are none.
    %at($C76AA4, $C76B33)
StatusGetAilments:
    phx
    lda.l bank0(menu_character)
    xba
    and.w #$FF00
    asl a
    tax
    lda.w actor_condition_now,x
    plx
    and.w #$FFFC
    rts

; @routine C7:6AB7 TextPutDescription
; WHAT IT DOES: Adds a text from bank CA, a weapon's or a spell's description.
; HOW: Sets the data bank and goes on into the copying.
; WAITS: no.
; Entry: the place in the text, the text's address. Exit: the next place; the address of the text's end.
    %at($C76AB7, $C76B46)
TextPutDescription:
    phb
    lda.b #$CA
    pha
    plb
    bra TextCopyToMenu

; @routine C7:6ABE TextPutMenuText
; WHAT IT DOES: Adds a text from bank C7, one of the menus' own.
; HOW: The same copying as for descriptions, with this bank as the data bank.
; WAITS: no.
; Entry: the place in the text, the text's address. Exit: the next place.
    %at($C76ABE, $C76B4D)
TextPutMenuText:
    phb
    lda.b #$C7
    pha
    plb

; @routine C7:6AC3 TextCopyToMenu
; WHAT IT DOES: Copies a text up to its zero, which is not copied.
; HOW: Reads by the data bank its two ways in have set, and puts it back at the end.
; WAITS: no.
; Entry: the place in the text, the text's address and bank. Exit: the next place; the address of the text's end.
    %at($C76AC3, $C76B52)
TextCopyToMenu:
    lda.w event_starts_high,y
    beq .L1
    sta.l window_map,x
    inx
    iny
    bra TextCopyToMenu
.L1:
    plb
    rts

; @routine C7:6BCF TextPutSixLineEnds
; WHAT IT DOES: Starts the text with six empty lines.
; HOW: Six line ends.
; WAITS: no.
; Entry: nothing. Exit: the next place in the text.
    %at($C76BCF, $C76C5E)
TextPutSixLineEnds:
    ldx.w #$0000
    lda.b #$06
.L1:
    xba
    jsr.w TextPutLineEnd
    xba
    dec a
    bne .L1
    rts
