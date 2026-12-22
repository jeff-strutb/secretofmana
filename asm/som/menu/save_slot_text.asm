; The words and numbers about a save slot, made ready in the text buffer.

; @routine C7:530C SaveTextMember
; WHAT IT DOES: Puts together the lines about one character: name, level, HP and MP.
; HOW: Three lines in all: name and level, HP, MP. A character who is not in the party, and any in
; an empty slot, gets three empty lines. The level stands at a column of its own; the US version
; counts columns in units twice as wide and goes through the routine that doubles the number.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C7530C, $C753C0)
SaveTextMember:
    phx
    rep #$20
    jsr.w SaveFindShownSlot
    stx.w menu_count_inner
    lda.w save_member_shown
    and.w #$00FF
    asl a
    sta.w menu_scratch
    asl a
    clc
    adc.w menu_scratch
    clc
    adc.w menu_count_inner
    tax
    sep #$20
    lda.l save_memory+643,x
    plx
    cmp.b #$01
    bne .L1
    lda.w save_bad_copies_shifted
    and.b #$03
    cmp.b #$03
    beq .L1
    jsr.w SaveTextMemberName
    lda.b #$07
if !JP == 0
    jsr.w TextPutColumnDouble
else
    jsr.w TextPutColumn
endif
if !JP == 0
    jsr.w SaveTextMemberLevel
else
    jsr.w SaveTextMemberLevelJp
endif
    jsr.w TextPutLineEnd
    jsr.w TextPutTwoBlanks
if !JP == 0
    jsr.w SaveTextMemberHp
else
    jsr.w SaveTextMemberHpJp
endif
    jsr.w TextPutLineEnd
    jsr.w TextPutTwoBlanks
    jsr.w SaveTextMemberMp
    jsr.w TextPutLineEnd
    bra .L2
.L1:
    jsr.w TextPutLineEnd
    jsr.w TextPutLineEnd
    jsr.w TextPutLineEnd
.L2:
    rts

; @routine C7:5386 TextPutTwoBlanks
; WHAT IT DOES: Adds two blanks to the text.
; HOW: The routine for one blank, twice.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C75386, $C7543A)
TextPutTwoBlanks:
if !JP == 0
    jsr.w TextPutBlank
else
    jsr.w TextPutBlankJp
endif

if !JP
; @routine_jp C7:543D TextPutBlankJp
; WHAT IT DOES: Adds a blank to the text.
; HOW: Code $FF.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C7543D, $C7543D)
TextPutBlankJp:
    lda.b #$FF
    bra TextPutCode
endif

if !JP == 0
; @routine C7:5389 TextPutBlank
; WHAT IT DOES: Adds a blank to the text.
; HOW: Code $80.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C75389, $C75389)
TextPutBlank:
    lda.b #$80
    bra TextPutCode
endif

; @routine C7:538D TextPutLineEnd
; WHAT IT DOES: Ends the line in the text.
; HOW: Code $7F.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C7538D, $C75441)
TextPutLineEnd:
    lda.b #$7F

; @routine C7:538F TextPutCode
; WHAT IT DOES: Adds one byte to the text.
; HOW: Stores it and moves on.
; WAITS: no.
; Entry: the byte; the place in the text. Exit: the next place.
    %at($C7538F, $C75443)
TextPutCode:
    sta.w window_map,x
    inx
    rts

; @routine C7:5394 SaveTextMemberName
; WHAT IT DOES: Adds a character's name from the save slot.
; HOW: Twelve bytes a name; stops early at a 0, which is stored but not counted.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C75394, $C75448)
SaveTextMemberName:
    txy
    rep #$20
    jsr.w SaveFindShownSlot
    stx.w menu_count_inner
    lda.w save_member_shown
    and.w #$00FF
    asl a
    asl a
    sta.w menu_scratch
    asl a
    clc
    adc.w menu_scratch
    clc
    adc.w menu_count_inner
    tax
    sep #$20
    lda.b #$0C
.L1:
    xba
    lda.l save_memory+3,x
    sta.w window_map,y
    beq .L2
    inx
    iny
    xba
    dec a
    bne .L1
.L2:
    tyx
    rts

if !JP
; @routine_jp C7:547C SaveTextMemberLevelJp
; WHAT IT DOES: Adds a character's level, after an L.
; HOW: Two blanks are put down, one step is taken back, and the routine for the number, which
; steps on once itself, follows them.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C7547C, $C7547C)
SaveTextMemberLevelJp:
    lda.b #$E5
    sta.w window_map,x
    inx
    jsr.w TextPutTwoBlanks
    dex
    jsr.w SaveTextLevelNumber
    rts
endif

if !JP
; @routine_jp C7:548A SaveTextMemberHpJp
; WHAT IT DOES: Adds a character's HP, now and most.
; HOW: The letters HP, a blank and the two numbers.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C7548A, $C7548A)
SaveTextMemberHpJp:
    lda.b #$E1
    sta.w window_map,x
    inx
    lda.b #$E9
    sta.w window_map,x
    inx
    jsr.w TextPutBlankJp
    jsr.w SaveTextHpNumbers
    rts
endif

if !JP == 0
; @routine C7:53C8 SaveTextMemberLevel
; WHAT IT DOES: Adds a character's level, after an L.
; HOW: Two blanks are put down, one step is taken back, and the routine for the number, which
; steps on once itself, follows them.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C753C8, $C753C8)
SaveTextMemberLevel:
    lda.b #$A6
    sta.w window_map,x
    inx
    jsr.w TextPutTwoBlanks
    dex
    jsr.w SaveTextLevelNumber
    rts
endif

if !JP == 0
; @routine C7:53D6 SaveTextMemberHp
; WHAT IT DOES: Adds a character's HP, now and most.
; HOW: The letters HP, column 6 and the two numbers.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C753D6, $C753D6)
SaveTextMemberHp:
    lda.b #$A2
    sta.w window_map,x
    inx
    lda.b #$AA
    sta.w window_map,x
    inx
    lda.b #$06
    jsr.w TextPutColumnDouble
    jsr.w SaveTextHpNumbers
    rts
endif

; @routine C7:53EB SaveTextMemberMp
; WHAT IT DOES: Adds a character's MP, now and most.
; HOW: The letters MP and the two numbers. Nothing for the first character, who has no magic.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C753EB, $C7549D)
SaveTextMemberMp:
    lda.w save_member_shown
    beq .L1
if !JP == 0
    lda.b #$A7
else
    lda.b #$E6
endif
    sta.w window_map,x
    inx
if !JP == 0
    lda.b #$AA
else
    lda.b #$E9
endif
    sta.w window_map,x
    inx
if !JP == 0
    lda.b #$06
    jsr.w TextPutColumnDouble
    jsr.w TextPutBlank
else
    jsr.w TextPutTwoBlanks
endif
    jsr.w SaveTextMpNumbers
.L1:
    rts

; @routine C7:5408 SaveTextMpNumbers
; WHAT IT DOES: Adds the two MP numbers with a slash between them.
; HOW: Two digits each.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C75408, $C754B5)
SaveTextMpNumbers:
    jsr.w SaveGetMp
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
    jsr.w SaveGetMpMost
    jsr.w TextPutSmallNumber
    rts

; @routine C7:5464 SaveTextManaCount
; WHAT IT DOES: Makes the text of the slot's Mana power, one digit.
; HOW: Counts the eight Mana Seeds of the slot that are sealed.
; WAITS: no.
; Entry: nothing. Exit: the next place in the text.
    %at($C75464, $C75511)
SaveTextManaCount:
    ldx.w #$0000
    jsr.w SaveCountManaFlags
if !JP
    lda.b #$60
    sta.w window_map,x
    inx
endif
    tya
    clc
if !JP == 0
    adc.b #$B5
else
    adc.b #$80
endif
    sta.w window_map,x
    inx
    rts

; @routine C7:5473 SaveTextMoney
; WHAT IT DOES: Makes the text of the slot's money.
; HOW: Copies the number out of the slot, turns it into digits and adds it; the US version
; has eight blanks before it and a G after it.
; WAITS: no.
; Entry: nothing. Exit: the next place in the text.
    %at($C75473, $C75526)
SaveTextMoney:
    rep #$20
    jsr.w SaveFindShownSlot
    txa
    clc
    adc.w #$006D
    tax
    sep #$20
    ldy.w #$0000
    lda.b #$04
.L1:
    xba
    lda.l save_memory,x
    sta.w number_digits,y
    inx
    iny
    xba
    dec a
    bne .L1
    jsl TextMakeDigits
    ldx.w #$0000
if !JP == 0
    ldy.w #$0008
    lda.b #$80
.L2:
    sta.w window_map,x
    inx
    dey
    bne .L2
endif
    jsr.w TextPutLongNumber
if !JP == 0
    lda.b #$A1
    sta.w window_map,x
    inx
endif
    rts

; @routine C7:54B0 TextPutLongNumber
; WHAT IT DOES: Adds a number of seven digits to the text, blanks for its leading zeros.
; HOW: The digits lie at $7E:A136, one a byte; the last one is written even if it is 0.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C754B0, $C75551)
TextPutLongNumber:
    ldy.w #$0000
    lda.b #$06
.L1:
    xba
    lda.w number_digits,y
    iny
    cmp.b #$00
    bne .L2
if !JP == 0
    jsr.w TextPutBlank
else
    jsr.w TextPutBlankJp
endif
    xba
    dec a
    bne .L1
    iny
    xba
.L2:
    xba
    dey
    inc a
.L3:
    xba
if !JP
    lda.b #$60
    sta.w window_map,x
    inx
endif
    lda.w number_digits,y
    iny
    clc
if !JP == 0
    adc.b #$B5
else
    adc.b #$80
endif
    sta.w window_map,x
    inx
    xba
    dec a
    bne .L3
    rts

; @routine C7:54DB TextMakeDigits
; WHAT IT DOES: Turns a number of three bytes into decimal digits.
; HOW: Bit by bit from the top: doubles a decimal number of four bytes at $7E:A146 and adds the
; bit that falls out of the number at $7E:A136. Then the digits go to $7E:A136, one a byte: the top
; byte as it is, the other three split in two. That is seven digits; from ten million on the
; first one is more than 9.
; WAITS: no.
; Entry: nothing; the number is at $7E:A136. Exit: nothing.
    %at($C754DB, $C75582)
TextMakeDigits:
    ldy.w #$0000
    lda.b #$04
.L1:
    xba
    lda.b #$00
    sta.w number_decimal,y
    iny
    xba
    dec a
    bne .L1
    ldy.w #$0018
    sta.w menu_count_rows
    sed
.L2:
    lda.b #$04
    ldx.w #$0000
    clc
.L3:
    xba
    lda.w number_decimal,x
    adc.w number_decimal,x
    sta.w number_decimal,x
    inx
    xba
    dec a
    bne .L3
    asl.w number_digits
    rol.w number_digits+1
    rol.w number_digits+2
    lda.b #$00
    adc.w number_decimal
    sta.w number_decimal
    dey
    bne .L2
    cld
    ldx.w #$0001
    ldy.w #$0003
    lda.w number_decimal+3
    sta.w number_digits
.L4:
    lda.w number_decimal_from_one,y
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w number_digits,x
    inx
    pla
    and.b #$0F
    sta.w number_digits,x
    inx
    dey
    bne .L4
    rtl

if !JP == 0
; @routine C7:59E0 TextPutColumnDouble
; WHAT IT DOES: Adds the code that moves on to a column, the column counted in twos.
; HOW: Doubles the number and goes on into the plain routine.
; WAITS: no.
; Entry: the column; the place in the text. Exit: the next place.
    %at($C759E0, $C759E0)
TextPutColumnDouble:
    asl a
endif

; @routine C7:59E1 TextPutColumn
; WHAT IT DOES: Adds the code that moves on to a column.
; HOW: $5C and the number, the number stored first.
; WAITS: no.
; Entry: the column; the place in the text. Exit: the next place.
    %at($C759E1, $C75A7E)
TextPutColumn:
    sta.w window_map+1,x
    lda.b #$5C
    sta.w window_map,x
    inx
    inx
    rts

; @routine C7:59EC SaveTextStart
; WHAT IT DOES: Starts a slot's text with the first character's level.
; HOW: Nothing for an empty slot.
; WAITS: no.
; Entry: nothing. Exit: the next place in the text.
    %at($C759EC, $C75A89)
SaveTextStart:
    ldx.w #$0000
    lda.w save_bad_copies_shifted
    and.b #$03
    cmp.b #$03
    beq .L1
    jsr.w SaveTextFirstLevel
.L1:
    rts

; @routine C7:59FC SaveTextHpNumbers
; WHAT IT DOES: Adds the two HP numbers of a character with a slash between them.
; HOW: Three digits each. Nothing for an empty slot.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C759FC, $C75A99)
SaveTextHpNumbers:
    lda.w save_bad_copies_shifted
    and.b #$03
    cmp.b #$03
    beq .L1
    jsr.w SaveGetHp
    jsr.w TextMakeNumber
    jsr.w TextPutThreeDigits
if !JP == 0
    lda.b #$C1
else
    lda.b #$F8
endif
    sta.w window_map,x
    inx
    jsr.w SaveGetHpMost
    jsr.w TextMakeNumber
    jsr.w TextPutThreeDigits
.L1:
    rts

; @routine C7:5A1E TextPutThreeDigits
; WHAT IT DOES: Adds the last three digits of a number that has been made ready.
; HOW: The hundreds, or a blank for a leading zero, then the routine for the last two.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C75A1E, $C75ABB)
TextPutThreeDigits:
    lda.w pad_setups_kept
    bne .L1
if !JP == 0
    lda.b #$80
else
    lda.b #$FF
endif
    sta.w window_map,x
    bra .L2
if !JP == 0
.L1:
    sta.w window_map,x
else
.L1:
    sta.w window_map+1,x
    lda.b #$60
    sta.w window_map,x
    inx
endif
.L2:
    inx
    jsr.w TextPutLastTwoDigits
    rts

; @routine C7:5A32 SaveTextPlace
; WHAT IT DOES: Adds the name of the place where the slot was saved, if there is one.
; HOW: Nothing for an empty slot.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C75A32, $C75AD5)
SaveTextPlace:
    lda.w save_bad_copies_shifted
    and.b #$03
    cmp.b #$03
    beq SaveTextNothing

; @routine C7:5A3B SaveTextPlaceName
; WHAT IT DOES: Adds the name of the place where the slot was saved.
; HOW: The place's number is in the event flags $FD and $FE, four bits each. The names lie in bank CA
; behind a table of pointers and end with a 0. The index is doubled as a byte, so numbers from
; 128 on would start over. The US version puts a blank before the name.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C75A3B, $C75ADE)
SaveTextPlaceName:
    phx
    rep #$20
    jsr.w SaveFindShownSlot
    sep #$20
    lda.b #$00
    xba
    lda.l save_memory+257,x
    and.b #$0F
    asl a
    asl a
    asl a
    asl a
    sta.w menu_scratch
    lda.l save_memory+258,x
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.w menu_scratch
    asl a
    tay
    plx
    phb
    lda.b #$CA
    pha
    plb
    rep #$20
    lda.w place_name_pointers,y
    tay
    sep #$20
if !JP == 0
    lda.b #$80
    sta.l window_map,x
    inx
endif
.L1:
    lda.w event_starts_high,y
    beq .L2
    sta.l window_map,x
    inx
    iny
    bra .L1
.L2:
    plb

; @routine C7:5A86 SaveTextNothing
; WHAT IT DOES: Nothing.
; HOW: The return the two routines before it share.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C75A86, $C75B22)
SaveTextNothing:
    rts

; @routine C7:5A87 SaveTextNumberAlone
; WHAT IT DOES: Makes a text of the save number alone.
; HOW: Starts at the front of the text.
; WAITS: no.
; Entry: nothing. Exit: the next place in the text.
    %at($C75A87, $C75B23)
SaveTextNumberAlone:
    ldx.w #$0000

; @routine C7:5A8A SaveTextNumber
; WHAT IT DOES: Adds the slot's own save number.
; HOW: The low seven bits, as two digits; a blank before it in the US version. Nothing for an
; empty slot.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C75A8A, $C75B26)
SaveTextNumber:
    lda.w save_bad_copies_shifted
    and.b #$03
    cmp.b #$03
    beq .L1
    phx
    rep #$20
    jsr.w SaveFindShownSlot
    lda.l save_memory+695,x
    and.w #$007F
    tay
    sep #$20
    plx
if !JP == 0
    jsr.w TextPutBlank
else
    jsr.w TextPutSmallNumber
endif
if !JP == 0
    jsr.w TextPutSmallNumber
endif
.L1:
    rts

; @routine C7:5AAB SaveTextFirstName
; WHAT IT DOES: Adds the first character's name, or the word for an empty slot.
; HOW: At column 5. The word has five letters; a name ends at a 0 or after twelve bytes.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C75AAB, $C75B44)
SaveTextFirstName:
    lda.b #$05
if !JP == 0
    jsr.w TextPutColumnDouble
else
    jsr.w TextPutColumn
endif
    lda.w save_bad_copies_shifted
    and.b #$03
    cmp.b #$03
    bne .L2
    txy
    ldx.w #$0000
    lda.b #$05
.L1:
    xba
    lda.l save_empty_word,x
    sta.w window_map,y
    iny
    inx
    xba
    dec a
    bne .L1
    tyx
    bra .L5
.L2:
    rep #$20
    phx
    jsr.w SaveFindShownSlot
    sep #$20
    ply
    lda.b #$0C
.L3:
    xba
    lda.l save_memory+3,x
    beq .L4
    sta.w window_map,y
    inx
    iny
    xba
    dec a
    bne .L3
.L4:
    tyx
.L5:
    rts

; @routine C7:5AED SaveTextFirstLevel
; WHAT IT DOES: Adds the first character's level, with a blank and an L before it.
; HOW: Makes character 0 the one shown and goes on with the number.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C75AED, $C75B86)
SaveTextFirstLevel:
if !JP == 0
    jsr.w TextPutBlank
else
    jsr.w TextPutBlankJp
endif
if !JP == 0
    lda.b #$A6
else
    lda.b #$E5
endif
    sta.w window_map,x
    stz.w save_member_shown

; @routine C7:5AF8 SaveTextLevelNumber
; WHAT IT DOES: Adds the level of the character shown.
; HOW: Steps over the letter before it first.
; WAITS: no.
; Entry: the place of the letter before it. Exit: the next place.
    %at($C75AF8, $C75B91)
SaveTextLevelNumber:
    inx
    jsr.w SaveGetLevel

; @routine C7:5AFC TextPutSmallNumber
; WHAT IT DOES: Adds a number of up to two digits.
; HOW: Makes the digits, then adds the last two.
; WAITS: no.
; Entry: the place in the text; the number. Exit: the next place.
    %at($C75AFC, $C75B95)
TextPutSmallNumber:
    jsr.w TextMakeNumber

; @routine C7:5AFF TextPutLastTwoDigits
; WHAT IT DOES: Adds the last two digits of a number that has been made ready.
; HOW: The tens, or a blank for a leading zero, and the ones. In the Japanese version each has
; its page byte, the last one from the place the number routine keeps it.
; WAITS: no.
; Entry: the place in the text. Exit: the next place.
    %at($C75AFF, $C75B98)
TextPutLastTwoDigits:
if !JP == 0
    lda.w pad_setups_kept+1
else
    lda.w pad_setups_kept+2
endif
if !JP == 0
    bne .L1
else
    bne .J1
endif
if !JP == 0
    lda.b #$80
else
    lda.b #$FF
endif
    sta.w window_map,x
if !JP == 0
    bra .L2
else
    bra .J2
.J1:
    sta.w window_map+1,x
    lda.b #$60
    sta.w window_map,x
    inx
.J2:
    inx
    lda.w number_last_page_byte
endif
.L1:
    sta.w window_map,x
.L2:
    inx
if !JP == 0
    lda.w pad_setups_kept+2
else
    lda.w pad_setups_kept+4
endif
    sta.w window_map,x
    inx
    rts

; @routine C7:5B17 SaveCountManaFlags
; WHAT IT DOES: Counts the Mana Seeds sealed in the slot shown.
; HOW: Finds the slot; the counting is done in bank C0.
; WAITS: no.
; Entry: nothing. Exit: the number, 0 to 8.
    %at($C75B17, $C75BBD)
SaveCountManaFlags:
    rep #$20
    phx
    jsr.w SaveFindShownSlot
    sep #$20
    jsl SaveCountMana
    plx
    rts

; @routine C7:5B25 SaveGetLevel
; WHAT IT DOES: Gives the level of the character shown.
; HOW: It is stored one less than it is shown; the sum is cut to a byte.
; WAITS: no.
; Entry: nothing. Exit: the level.
    %at($C75B25, $C75BCB)
SaveGetLevel:
    rep #$20
    phx
    jsr.w SaveFindShownSlot
    stx.w menu_count_inner
    lda.w save_member_shown
    and.w #$00FF
    xba
    lsr a
    clc
    adc.w menu_count_inner
    tax
    lda.l save_memory+260,x
    inc a
    and.w #$00FF
    plx
    tay
    sep #$20
    rts

; @routine C7:5B48 SaveGetHp
; WHAT IT DOES: Gives the hit points the character shown has.
; HOW: A word in the slot.
; WAITS: no.
; Entry: nothing. Exit: the number.
    %at($C75B48, $C75BEE)
SaveGetHp:
    rep #$20
    phx
    jsr.w SaveFindShownSlot
    stx.w menu_count_inner
    lda.w save_member_shown
    and.w #$00FF
    xba
    lsr a
    clc
    adc.w menu_count_inner
    tax
    lda.l save_memory+261,x
    plx
    tay
    sep #$20
    rts

; @routine C7:5B67 SaveGetHpMost
; WHAT IT DOES: Gives the most hit points the character shown can have.
; HOW: A word in the slot.
; WAITS: no.
; Entry: nothing. Exit: the number.
    %at($C75B67, $C75C0D)
SaveGetHpMost:
    rep #$20
    phx
    jsr.w SaveFindShownSlot
    stx.w menu_count_inner
    lda.w save_member_shown
    and.w #$00FF
    xba
    lsr a
    clc
    adc.w menu_count_inner
    tax
    lda.l save_memory+263,x
    plx
    tay
    sep #$20
    rts

; @routine C7:5B86 SaveGetMp
; WHAT IT DOES: Gives the magic points the character shown has.
; HOW: A byte in the slot, read as a word.
; WAITS: no.
; Entry: nothing. Exit: the number.
    %at($C75B86, $C75C2C)
SaveGetMp:
    rep #$20
    phx
    jsr.w SaveFindShownSlot
    stx.w menu_count_inner
    lda.w save_member_shown
    and.w #$00FF
    xba
    lsr a
    clc
    adc.w menu_count_inner
    tax
    lda.l save_memory+265,x
    and.w #$00FF
    plx
    tay
    sep #$20
    rts

; @routine C7:5BA8 SaveGetMpMost
; WHAT IT DOES: Gives the most magic points the character shown can have.
; HOW: A byte in the slot, read as a word.
; WAITS: no.
; Entry: nothing. Exit: the number.
    %at($C75BA8, $C75C4E)
SaveGetMpMost:
    rep #$20
    phx
    jsr.w SaveFindShownSlot
    stx.w menu_count_inner
    lda.w save_member_shown
    and.w #$00FF
    xba
    lsr a
    clc
    adc.w menu_count_inner
    tax
    lda.l save_memory+266,x
    and.w #$00FF
    plx
    tay
    sep #$20
    rts

; @routine C7:5D17 TextMakeNumber
; WHAT IT DOES: Turns a number into up to five letters, with 0 for each leading zero.
; HOW: Clears 13 bytes, then divides by ten with the hardware, last digit first, and stops when
; nothing is left. A number of 0 gets its one digit. The Japanese version keeps a page byte
; before each letter; it is written before the test, so one stands before the first digit too.
; WAITS: no; the divider has had its time when the result is read.
; Entry: the number. Exit: nothing; the last digit is at $7E:A239 (JP $7E:A23B).
    %at($C75D17, $C75DBD)
TextMakeNumber:
    phx
    ldx.w #$0000
    lda.b #$0D
.L1:
    stz.w letters_or_pad_setups,x
    inx
    dec a
    bne .L1
    phb
    lda.b #$00
    pha
    plb
    cpy.w #$0000
if !JP == 0
    beq .L3
else
    beq .J1
endif
    ldx.w #$000B
    lda.b #$05
.L2:
    xba
    sty.w WRDIVL
    lda.b #$0A
    sta.w WRDIVB
if !JP
    lda.b #$60
    sta.l letters_or_pad_setups,x
endif
    dex
if !JP == 0
    lda.b #$B5
else
    dex
    lda.b #$80
endif
    cpy.w #$0000
    beq .L4
if !JP == 0
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
endif
    clc
    adc.w RDMPYL
if !JP == 0
    sta.l letters_or_pad_setups,x
else
    sta.l letters_or_pad_setups+3,x
endif
    ldy.w RDDIVL
    xba
    dec a
    bne .L2
    bra .L4
if !JP == 0
.L3:
    lda.b #$B5
else
.J1:
    lda.b #$60
    sta.l number_last_page_byte
    lda.b #$80
endif
if !JP == 0
    sta.l pad_setups_kept+2
else
    sta.l pad_setups_kept+4
endif
.L4:
    plb
    plx
    rts
