; The player chooses between the answers in the text.

; @routine C0:1A46 ChoiceRunStep
; WHAT IT DOES: Runs the step the choosing is at: start, choose, end.
; HOW: A table of three routines.
; WAITS: no.
; Entry: Y is handed on. Exit: the high byte of A, and Y.
    %at($C01A46, $C01D88)
ChoiceRunStep:
    lda.b #$00
    xba
    lda.w choice_step
    asl a
    tax
    jsr.w (ChoiceStepTable,x)
    rts

; @routine C0:1A52 ChoiceStart
; WHAT IT DOES: Finds out whose pad chooses, and marks the first answer.
; HOW: The last of the three heroes with the top bit set at $D9, the first one if none
; has it; twice its number goes to window_pattern_from for reading the pad.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A, and Y.
    %at($C01A52, $C01D94)
ChoiceStart:
    ldx.w #$0003
.L1:
    lda.b player_hero_bits_from_one,x
    and.b #$80
    bne .L2
    dex
    bne .L1
    inx
.L2:
    dex
    lda.b #$00
    xba
    txa
    asl a
    tax
    stx.w window_pattern_from
    stz.w menu_choice_count
    jsr.w ChoiceTurnMark
    stz.w menu_pad_wait
    inc.w choice_step
    rts

; @routine C0:1A76 ChoiceWait
; WHAT IT DOES: The step in which the player chooses.
; HOW: Reads the pad once.
; WAITS: no.
; Entry: Y is handed on. Exit: the high byte of A, and Y.
    %at($C01A76, $C01DB8)
ChoiceWait:
    jsr.w ChoiceReadPad
    rts

; @routine C0:1A7A ChoiceEnd
; WHAT IT DOES: Ends the choosing; the text goes on where the answer said.
; HOW: Tells the text's main routine with bit 7 of text_status to take the new text
; pointer, and leaves it the command that closes the page.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01A7A, $C01DBC)
ChoiceEnd:
    phb
    lda.b #$00
    pha
    plb
    lda.b #$80
    tsb.w text_status
    plb
    lda.b #$02
    trb.w money_window_open
    stz.w choice_step
    stz.w text_command
    lda.b #$51
    sta.w text_command
    rts

; @routine C0:1A96 ChoiceReadPad
; WHAT IT DOES: Reads the choosing player's pad and does what the button says.
; HOW: Only one button at a time counts, and only after the pad was let go. The four
; buttons' routines are called one after the other, each with the answer
; whether it is its button.
; WAITS: no.
; Entry: Y is handed to the pad reader. Exit: the high byte of A, and Y.
    %at($C01A96, $C01DD8)
ChoiceReadPad:
    sep #$10
    jsl low(MenuReadPadsDoor)
    rep #$10
    ldx.w window_pattern_from
    lda.b pads_held+1,x
    bne .L1
    lda.b #$02
    trb.w money_window_open
    bra .L2
.L1:
    xba
    lda.w money_window_open
    bit.b #$02
    bne .L2
    xba
    cmp.b #$80
    jsr.w ChoiceConfirm
    cmp.b #$40
    jsr.w ChoiceCancel
    cmp.b #$02
    jsr.w ChoiceLeft
    cmp.b #$01
    jsr.w ChoiceRight
    lda.b #$02
    tsb.w money_window_open
.L2:
    rts

; @routine C0:1ACF ChoiceConfirm
; WHAT IT DOES: Takes the marked answer: the text goes on at its part.
; HOW: Behind the choices in the text stand words, one for cancelling and then one for
; each answer; the text pointer is set to the answer's word.
; WAITS: no.
; Entry: z when it is this button; A and Y are handed on. Exit: A's low byte as it
; was, its high byte, and Y.
    %at($C01ACF, $C01E11)
ChoiceConfirm:
    bne .L1
    pha
    rep #$20
    lda.w menu_choice_count
    and.w #$00FF
    inc a
    asl a
    clc
    adc.w choice_pointer
    sta.w choice_pointer
    sta.l bank0(text_pointer)
    sep #$20
    inc.w choice_step
    jsr.w MenuSoundConfirm
    pla
.L1:
    rts

; @routine C0:1AF1 ChoiceCancel
; WHAT IT DOES: Leaves the choosing without an answer, where the text allows it.
; HOW: The word for cancelling, read in the text's bank, must not be 0; the text goes on at it.
; WAITS: no.
; Entry: z when it is this button; A and Y are handed on. Exit: A's low byte as it
; was, its high byte, and Y.
    %at($C01AF1, $C01E33)
ChoiceCancel:
    bne .L2
    pha
    ldx.w choice_pointer
    phb
    lda.w text_bank
    pha
    plb
    lda.w at_pointer,x
    ora.w at_pointer+1,x
    beq .L1
    rep #$20
    lda.l choice_pointer
    sta.l bank0(text_pointer)
    sep #$20
    lda.l choice_step
    inc a
    sta.l choice_step
    jsr.w MenuSoundCancel
.L1:
    plb
    pla
.L2:
    rts

; @routine C0:1B20 ChoiceLeft
; WHAT IT DOES: Marks the answer before the marked one.
; HOW: Before the first comes the last.
; WAITS: no.
; Entry: z when it is this button; A and Y are handed on. Exit: A's low byte as it
; was, its high byte, and Y.
    %at($C01B20, $C01E62)
ChoiceLeft:
    bne .L2
    pha
    jsr.w ChoiceTurnMark
    lda.w menu_choice_count
    dec a
    cmp.b #$FF
    bne .L1
    lda.w choice_count
    dec a
.L1:
    sta.w menu_choice_count
    tay
    jsr.w ChoiceTurnMark
    pla
.L2:
    rts

; @routine C0:1B3B ChoiceRight
; WHAT IT DOES: Marks the answer behind the marked one.
; HOW: Behind the last comes the first.
; WAITS: no.
; Entry: z when it is this button; A and Y are handed on. Exit: A's low byte as it
; was, its high byte, and Y.
    %at($C01B3B, $C01E7D)
ChoiceRight:
    bne .L2
    pha
    jsr.w ChoiceTurnMark
    lda.w menu_choice_count
    inc a
    cmp.w choice_count
    bcc .L1
    lda.b #$00
.L1:
    sta.w menu_choice_count
    tay
    jsr.w ChoiceTurnMark
    pla
.L2:
    rts

; @routine C0:1B55 ChoiceTurnMark
; WHAT IT DOES: Turns the colour of the marked answer round, with the sound of a cursor.
; HOW: Bit 3 of the high byte of each of its tiles, two rows, from its first column to the
; next answer's. A Japanese column of characters is turned into a column of tiles
; by a table, as four characters take seven. An answer of no width would turn 65536 tiles.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A, and Y, which is 0.
    %at($C01B55, $C01E97)
ChoiceTurnMark:
    jsr.w MenuSoundCursor
    lda.b #$00
    xba
    lda.w menu_choice_count
    tax
    lda.w choice_columns,x
if !JP
    phx
    tax
    lda.l kana_column_tiles,x
endif
    sta.w menu_scratch
if !JP
    plx
endif
    lda.w choice_columns+1,x
if !JP
    tax
    lda.l kana_column_tiles,x
endif
    sec
    sbc.w menu_scratch
    tay
    stz.w menu_scratch+1
    lda.w text_line
    rep #$20
    xba
    lsr a
    clc
    adc.w #ver($0044,$0040)
    clc
    adc.w menu_scratch
    adc.w menu_scratch
    tax
    sep #$20
.L1:
    lda.w window_map+1,x
    eor.b #$08
    sta.w window_map+1,x
    lda.w window_map+65,x
    eor.b #$08
    sta.w window_map+65,x
    inx
    inx
    dey
    bne .L1
    lda.l bank0(text_status)
    ora.b #$44
    sta.l bank0(text_status)
    rts

; @routine C0:1BA5 MenuSoundConfirm
; WHAT IT DOES: Plays the sound of a choice made.
; HOW: Number 6 of the menus' sounds.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A, and Y.
    %at($C01BA5, $C01EF3)
MenuSoundConfirm:
    pha
    lda.b #$06
    bra MenuSoundPlay

; @routine C0:1BAA MenuSoundCursor
; WHAT IT DOES: Plays the sound of a cursor that moves.
; HOW: Number 4 of the menus' sounds.
; WAITS: no.
; Entry: nothing. Exit: Y.
    %at($C01BAA, $C01EF8)
MenuSoundCursor:
    pha
    lda.b #$04
    bra MenuSoundPlay

; @routine C0:1BAF MenuSoundCancel
; WHAT IT DOES: Plays the sound of going back.
; HOW: Number 5 of the menus' sounds.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A, and Y.
    %at($C01BAF, $C01EFD)
MenuSoundCancel:
    pha
    lda.b #$05

; @routine C0:1BB2 MenuSoundPlay
; WHAT IT DOES: Plays one of the menus' sounds and keeps the low byte of A.
; HOW: The sound's number goes to the routine that plays it; what the jumping routine
; pushed comes back as the low byte of A.
; WAITS: no.
; Entry: A the number, s1 the low byte to bring back. Exit: A and Y.
    %at($C01BB2, $C01F00)
MenuSoundPlay:
    jsr.w MenuSound
    pla
    rts

; The jump table of ChoiceRunStep.
    %at($C01BB7, $C01F05)
ChoiceStepTable:
    dw lo16(ChoiceStart)
    dw lo16(ChoiceWait)
    dw lo16(ChoiceEnd)
