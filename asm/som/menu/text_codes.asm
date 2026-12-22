; The codes in the text: names put into it, columns, and the choices the player is given.

if !JP == 0
; @routine C0:1804 TextCodeEnemyName
; WHAT IT DOES: The text code that puts an enemy's name into the text.
; HOW: Makes the accumulator wide, which it already is, and goes on.
; WAITS: no.
; Entry: Y at the enemy's number in the text, the text\'s bank in db. Exit: Y at the name.
    %at($C01804, $C01804)
TextCodeEnemyName:
    rep #$20
endif

; @routine C0:1806 TextInsertEnemyName
; WHAT IT DOES: Puts the name of an enemy into the text.
; HOW: Chooses the enemies' list for TextInsertName.
; WAITS: no.
; Entry: Y at the enemy's number in the text, the text\'s bank in db. Exit: Y at the name.
    %at($C01806, $C01B32)
TextInsertEnemyName:
    lda.w #$099E
    sta.l choice_pointer
if !JP == 0
    jsr.w TextInsertNameWide
else
    jsr.w TextInsertName
endif
    rts

if !JP == 0
; @routine C0:1811 TextCodeThingName
; WHAT IT DOES: The text code that puts the name of a weapon or a thing into the text.
; HOW: Makes the accumulator wide, which it already is, and goes on.
; WAITS: no.
; Entry: Y at the thing's number in the text, the text\'s bank in db. Exit: Y at the name.
    %at($C01811, $C01811)
TextCodeThingName:
    rep #$20
endif

; @routine C0:1813 TextInsertThingName
; WHAT IT DOES: Puts the name of a weapon or a thing into the text.
; HOW: Chooses the list that starts with the weapons for TextInsertName.
; WAITS: no.
; Entry: Y at the thing's number in the text, the text\'s bank in db. Exit: Y at the name.
    %at($C01813, $C01B3D)
TextInsertThingName:
    lda.w #$0864
    sta.l choice_pointer
if !JP == 0
    jsr.w TextInsertNameWide
else
    jsr.w TextInsertName
endif
    rts

if !JP == 0
; @routine C0:181E TextCodeSpellName
; WHAT IT DOES: The text code that puts a spell's name into the text.
; HOW: Makes the accumulator wide, which it already is, and goes on.
; WAITS: no.
; Entry: Y at the spell's number in the text, the text\'s bank in db. Exit: Y at the name.
    %at($C0181E, $C0181E)
TextCodeSpellName:
    rep #$20
endif

; @routine C0:1820 TextInsertSpellName
; WHAT IT DOES: Puts the name of a spell into the text.
; HOW: Chooses the spells' list for TextInsertName.
; WAITS: no.
; Entry: Y at the spell's number in the text, the text\'s bank in db. Exit: Y at the name.
    %at($C01820, $C01B48)
TextInsertSpellName:
    lda.w #$0800
    sta.l choice_pointer
if !JP == 0
    jsr.w TextInsertNameWide
else
    jsr.w TextInsertName
endif
    rts

if !JP == 0
; @routine C0:182B TextCodePersonName
; WHAT IT DOES: The text code that puts the name of one of the heroes into the text.
; HOW: Makes the accumulator wide, which it already is, and goes on.
; WAITS: no.
; Entry: Y at the hero's number in the text, the text\'s bank in db. Exit: Y at the name.
    %at($C0182B, $C0182B)
TextCodePersonName:
    rep #$20
endif

; @routine C0:182D TextInsertPersonName
; WHAT IT DOES: Puts the name the player gave to one of the heroes into the text.
; HOW: Keeps the place in the text, copies the 12 characters to letters_or_pad_setups with an
; end byte behind them, and lets the text go on there. The number is read
; through the data bank of the text, then the bank becomes that of work RAM.
; WAITS: no.
; Entry: Y at the hero's number in the text, the text\'s bank in db. Exit: Y at the copy.
    %at($C0182D, $C01B53)
TextInsertPersonName:
    lda.l bank0(text_pointer)+1
    sta.l text_return_or_colour+1
    tya
    sta.l text_return_or_colour
    lda.w at_pointer,y
    pha
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$20
    pla
    and.w #$00FF
    asl a
    asl a
    sta.w text_draw_step
    asl a
    clc
    adc.w text_draw_step
    tax
    lda.w #$A22F
    sta.l bank0(text_pointer)
    tay
    sep #$20
    phy
    lda.b #$0C
    ldy.w #$0000
.L1:
    xba
    lda.w names_and_pack,x
    sta.w letters_or_pad_setups,y
    inx
    iny
    xba
    dec a
    bne .L1
    sta.w letters_or_pad_setups,y
    ply
    rts

; @routine C0:1877 TextCodeNothing
; WHAT IT DOES: The text code that does nothing.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01877, $C01B9D)
TextCodeNothing:
    rts

; @routine C0:1878 TextCodeChoicesClear
; WHAT IT DOES: The text code that starts a list of choices: there are none yet.
; HOW: Clears their number.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01878, $C01B9E)
TextCodeChoicesClear:
    sep #$20
    lda.b #$00
    sta.l choice_count
    rep #$20
    rts

; @routine C0:1883 TextCodeColumnWide
; WHAT IT DOES: The text code that goes on at a given column of the line.
; HOW: The column becomes the line's character count, and the reader's place in
; the line, which it keeps at menu_scratch; both as words. A Japanese character has
; two bytes in the line.
; WAITS: no.
; Entry: Y at the column in the text, the text\'s bank in db. Exit: Y behind it.
    %at($C01883, $C01BA9)
TextCodeColumnWide:
    lda.w at_pointer,y
    iny
    and.w #$00FF
    sta.l text_line_count
if !JP
    asl a
endif
    sta.l menu_scratch
    rts

; @routine C0:1893 TextCodeColumn
; WHAT IT DOES: The text code that goes on at a given column of the line.
; HOW: Leaves it to TextSetColumn.
; WAITS: no.
; Entry: Y at the column in the text, the text\'s bank in db. Exit: Y behind it.
    %at($C01893, $C01BBA)
TextCodeColumn:
    sep #$20
    lda.w at_pointer,y
    iny
    jsr.w TextSetColumn
    rts

; @routine C0:189D TextCodeChoice
; WHAT IT DOES: The text code that starts one of the choices, at a given column.
; HOW: Goes to the column and notes it as the choice's first in choice_columns.
; WAITS: no.
; Entry: Y at the column in the text, the text\'s bank in db. Exit: Y behind it.
    %at($C0189D, $C01BC4)
TextCodeChoice:
    sep #$20
    lda.w at_pointer,y
    iny
    pha
    jsr.w TextSetColumn
    lda.b #$00
    xba
    lda.l choice_count
    tax
    inc a
    sta.l choice_count
    pla
    sta.l choice_columns,x
    rts

; @routine C0:18BA TextCodeChoicesEnd
; WHAT IT DOES: The text code that ends the list of choices and stops the text.
; HOW: Keeps the text pointer for the answer and asks for the stop with the top
; bit of text_state. The column behind the last choice goes behind the others in
; choice_columns, one less when the line's last character is the closing bracket.
; WAITS: no.
; Entry: Y behind the code in the text. Exit: nothing.
    %at($C018BA, $C01BE1)
TextCodeChoicesEnd:
    tya
    sta.l choice_pointer
    lda.l bank0(text_state)
    ora.w #$0080
    sta.l bank0(text_state)
    phx
    phy
    lda.l choice_count
    and.w #$00FF
    tay
    lda.l text_line_count
    and.w #$00FF
    pha
    dec a
if !JP
    asl a
endif
    tax
    lda.l text_line_buffer,x
if !JP == 0
    and.w #$00FF
    cmp.w #$00CC
else
    cmp.w #$00FA
endif
    beq .L1
    pla
    bra .L2
.L1:
    pla
    dec a
.L2:
    sep #$20
    tyx
    sta.l choice_columns,x
    rep #$20
    ply
    plx
    rts

; @routine C0:18FB TextSetColumn
; WHAT IT DOES: Sets the column at which the line goes on.
; HOW: The line's character count, and the low byte of the reader's place in the
; line at menu_scratch. A Japanese character has two bytes in the line.
; WAITS: no.
; Entry: A the column. Exit: nothing.
    %at($C018FB, $C01C20)
TextSetColumn:
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    sta.w text_line_count
if !JP
    asl a
endif
    sta.w menu_scratch
    plb
    rts

if !JP == 0
; @routine C0:190A TextInsertNameWide
; WHAT IT DOES: Puts a name from a list into the text.
; HOW: Makes the accumulator wide, which it already is, and goes on.
; WAITS: no.
; Entry: Y at the number in the text, the text\'s bank in db, the list at choice_pointer. Exit: Y at the name.
    %at($C0190A, $C0190A)
TextInsertNameWide:
    rep #$20
endif

; @routine C0:190C TextInsertName
; WHAT IT DOES: Lets the text go on in a name of a list, up to the name's end.
; HOW: Keeps the place in the text and takes the name's address from the list. The
; number is read through the data bank of the text; from here on that bank is
; the names' $CA.
; WAITS: no.
; Entry: Y at the number in the text, the text\'s bank in db, the list at choice_pointer. Exit: Y at the name.
    %at($C0190C, $C01C30)
TextInsertName:
    lda.l bank0(text_pointer)+1
    sta.l text_return_or_colour+1
    tya
    sta.l text_return_or_colour
    lda.w at_pointer,y
    and.w #$00FF
    asl a
    clc
    adc.l choice_pointer
    tax
    lda.l event_starts_high,x
    sta.l bank0(text_pointer)
    tay
    sep #$20
    lda.b #$CA
    pha
    plb
    rts
