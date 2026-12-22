; Reading a line of text: the bytes of a string become the characters of one line.

if !JP
; @routine_jp C0:199F TextReadLineKana
; WHAT IT DOES: Reads text from where it stands until a line is full, the text
; ends, or a page code comes, and leaves the line as characters ready to be drawn.
; HOW: The line's 16 places are words, the character and its page of the font.
; Bytes from $80 are single kana. $5F to $67 say that the next 1 to 8 bytes are
; of page 1, $68 to $7E that the next 1 to 4 are of a page up to 7. $7F ends
; the text. $53 to $5C are codes with a routine each; any other low byte ends
; an inserted name, or stops the reading and is left for the window's program.
; TextPutChar returns past this routine when the line is full.
; WAITS: no.
; Entry: the text pointer at text_pointer. Exit: the high byte of A, and Y.
    %at($C0199F, $C0199F)
TextReadLineKana:
    rep #$20
    lda.w #$0010
    sta.w menu_scratch
    ldx.w #$0000
    lda.w #$00FF
.J1:
    sta.w text_line_buffer,x
    inx
    inx
    dec.w menu_scratch
    bne .J1
    sep #$20
    lda.w window_line_chars
    sec
    sbc.w text_line_shown
    sta.w text_places_left
    stz.w text_line_count
    lda.w text_bank
    ldy.w text_pointer
    phb
    pha
    plb
    ldx.w #$0000
.J2:
    lda.l bank0(text_state)
    and.b #$80
    beq .J3
    brl TextMarkEnd
.J3:
    lda.w at_pointer,y
    iny
    cmp.b #$7F
    bne .J4
    brl TextMarkEnd
.J4:
    cmp.b #$80
    bcs .J5
    cmp.b #$5F
    bcc .J7
    cmp.b #$68
    bcs .J6
    and.b #$07
    inc a
    sta.l text_page_run
    lda.b #$01
    sta.l text_font_page
    jsr.w TextPutRun
    bra .J2
.J5:
    jsr.w TextPutSingle
    lda.l text_page_run
    bne .J2
    lda.b #$00
    sta.l text_font_page
    inc a
    sta.l text_page_run
    bra .J2
.J6:
    pha
    and.b #$1C
    lsr a
    lsr a
    sta.l text_font_page
    pla
    and.b #$03
    inc a
    sta.l text_page_run
    jsr.w TextPutRun
    bra .J2
.J7:
    pha
    lda.l menu_state
    ora.b #$01
    sta.l menu_state
    pla
    sec
    sbc.b #$53
    bcc .J9
    cmp.b #$0A
    bcs .J9
    pha
    cmp.b #$05
    bcs .J8
    lda.l bank0(text_state)
    ora.b #$08
    sta.l bank0(text_state)
.J8:
    pla
    rep #$20
    pha
    txa
    sta.l menu_scratch
    pla
    and.w #$00FF
    asl a
    tax
    jsr.w (TextCodeTable,x)
    rep #$20
    lda.l menu_scratch
    tax
    sep #$20
    brl .J2
.J9:
    lda.l bank0(text_state)
    bit.b #$08
    beq .J10
    and.b #$F7
    sta.l bank0(text_state)
    lda.l text_bank_kept
    sta.l bank0(text_bank)
    pha
    plb
    rep #$20
    lda.l text_return_or_colour
    inc a
    sta.l bank0(text_pointer)
    tay
    sep #$20
    brl .J2
.J10:
    dey
    bra TextKeepPointer
endif

if !JP == 0
; @routine C0:16B8 TextReadLine
; WHAT IT DOES: Reads text from where it stands until a line is full, the text
; ends, or a page code comes, and leaves the line as characters ready to be drawn.
; HOW: The line starts as 33 blanks. $80 to $D2 are characters. $5F to $7E and
; $D3 to $FF stand for two characters each, from a table of pairs. $7F ends the
; text. $53 to $5C are codes with a routine each; any other low byte ends an
; inserted name, or stops the reading and is left for the window's program.
; TextPutChar returns past this routine when the line is full.
; WAITS: no.
; Entry: the text pointer at text_pointer. Exit: the high byte of A, and Y.
    %at($C016B8, $C016B8)
TextReadLine:
    ldx.w #$0000
    lda.b #$80
.L1:
    sta.w text_line_buffer,x
    inx
    cpx.w #$0021
    bne .L1
    lda.w window_line_chars
    sec
    sbc.w text_line_shown
    sta.w text_places_left
    stz.w text_line_count
    lda.w text_bank
    ldy.w text_pointer
    phb
    pha
    plb
    ldx.w #$0000
.L2:
    lda.l bank0(text_state)
    and.b #$80
    beq .L3
    brl TextMarkEnd
.L3:
    lda.w at_pointer,y
    iny
    cmp.b #$7F
    bne .L4
    brl TextMarkEnd
.L4:
    cmp.b #$D3
    bcs .L5
    cmp.b #$80
    bcs .L7
    cmp.b #$5F
    bcc .L8
    phx
    rep #$20
    and.w #$00FF
    sec
    sbc.w #$0060
    bra .L6
.L5:
    phx
    rep #$20
    and.w #$00FF
    sec
    sbc.w #$00C3
.L6:
    asl a
    tax
    lda.l letter_pairs,x
    sta.l menu_scratch
    plx
    sep #$20
    jsr.w TextPutChar
    lda.l menu_scratch+1
.L7:
    jsr.w TextPutChar
    bra .L2
.L8:
    pha
    lda.l menu_state
    ora.b #$01
    sta.l menu_state
    pla
    sec
    sbc.b #$53
    bcc .L10
    cmp.b #$0A
    bcs .L10
    pha
    cmp.b #$05
    bcs .L9
    lda.l bank0(text_state)
    ora.b #$08
    sta.l bank0(text_state)
.L9:
    pla
    rep #$20
    pha
    txa
    sta.l menu_scratch
    pla
    and.w #$00FF
    asl a
    tax
    jsr.w (TextCodeTable,x)
    rep #$20
    lda.l menu_scratch
    tax
    sep #$20
    brl .L2
.L10:
    lda.l bank0(text_state)
    bit.b #$08
    beq .L11
    and.b #$F7
    sta.l bank0(text_state)
    lda.l text_bank_kept
    sta.l bank0(text_bank)
    pha
    plb
    rep #$20
    lda.l text_return_or_colour
    inc a
    sta.l bank0(text_pointer)
    tay
    sep #$20
    brl .L2
.L11:
    dey
    bra TextKeepPointer
endif

; @routine C0:179E TextLineFull
; WHAT IT DOES: Closes a line that has no place left.
; HOW: Pulls the return address into the reader, so that the reader's caller goes
; on next. In the Japanese version a routine lies between, and two are pulled.
; When no characters of a chosen font page are still to come, the page goes back
; to the plain one and the line is marked as the text's last.
; WAITS: no.
; Entry: Y the text pointer; s1 and s2 the return addresses it pulls. Exit: the
; text pointer in A, and what was pulled in X.
    %at($C0179E, $C01AA0)
TextLineFull:
    plx
if !JP
    plx
endif
    lda.l text_page_run
    bne TextKeepPointer
    lda.b #$00
    sta.l text_font_page
    inc a
    sta.l text_page_run

; @routine C0:17B0 TextMarkEnd
; WHAT IT DOES: Marks the line as closed by the text, then puts the text pointer away.
; HOW: Sets the top bit of the line's character count.
; WAITS: no.
; Entry: Y the text pointer. Exit: the text pointer in A.
    %at($C017B0, $C01AB3)
TextMarkEnd:
    lda.l text_line_count
    ora.b #$80
    sta.l text_line_count

; @routine C0:17BA TextKeepPointer
; WHAT IT DOES: Puts the text pointer away for the next line and starts counting
; the characters shown of this one.
; HOW: The data bank its jumpers pushed, that of work RAM, is pulled first, so the
; count cleared is the one in work RAM.
; WAITS: no.
; Entry: Y the text pointer. Exit: the text pointer in A.
    %at($C017BA, $C01ABD)
TextKeepPointer:
    plb
    rep #$20
    tya
    sta.w text_pointer
    sep #$20
    stz.w text_shown_count
    rts

if !JP
; @routine_jp C0:1ACA TextPutRun
; WHAT IT DOES: Puts a run of characters of one font page into the line.
; HOW: text_page_run has how many are left and TextPutChar counts it down; then the
; page goes back to the plain one. When the line fills up on the way,
; TextPutChar returns past this routine and the reader too, and what is left of
; the run waits for the next line.
; WAITS: no.
; Entry: X the place in the line, Y the text pointer, db the text's bank. Exit:
; both moved on, and the high byte of A; drop when the line was closed.
    %at($C01ACA, $C01ACA)
TextPutRun:
    lda.w at_pointer,y
    iny
    jsr.w TextPutChar
    lda.l text_page_run
    bne TextPutRun
    lda.b #$00
    sta.l text_font_page
    inc a
    sta.l text_page_run
    rts
endif

if !JP
; @routine_jp C0:1AE3 TextPutSingle
; WHAT IT DOES: Puts one character into the line.
; HOW: A call of TextPutChar, so that a full line pulls as many return addresses
; here as in a run, and returns past this routine and the reader too.
; WAITS: no.
; Entry: A the character, X the place in the line, Y the text pointer. Exit: the
; same as TextPutChar.
    %at($C01AE3, $C01AE3)
TextPutSingle:
    jsr.w TextPutChar
    rts
endif

; @routine C0:17C7 TextPutChar
; WHAT IT DOES: Puts one character into the line; when that was the last place,
; closes the line.
; HOW: The Japanese line has the font page beside each character and counts the
; run of that page down. A full line in the middle of an inserted name drops the
; rest of the name: the text goes on behind the code.
; WAITS: no.
; Entry: A the character, X the place in the line, Y the text pointer. Exit: X
; moved on, Y the text pointer, the high byte of A; drop when the line was closed.
    %at($C017C7, $C01AE7)
TextPutChar:
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    sta.w text_line_buffer,x
    inx
if !JP
    lda.w text_font_page
    sta.w text_line_buffer,x
    inx
    dec.w text_page_run
endif
    inc.w text_line_count
    lda.w text_places_left
    dec.w text_places_left
    plb
    dec a
    bne .L1
    lda.l bank0(text_state)
    bit.b #$08
if !JP == 0
    beq TextLineFull
else
    beq .J1
endif
    ora.b #$01
    and.b #$F7
    sta.l bank0(text_state)
    rep #$20
    lda.l text_return_or_colour
    inc a
    tay
    sep #$20
    lda.l text_bank_kept
    sta.l bank0(text_bank)
if !JP == 0
    bra TextLineFull
else
    brl TextLineFull
.J1:
    brl TextLineFull
endif
.L1:
    rts

; The jump table of TextReadLine.
    %at($C01A22, $C01D64)
TextCodeTable:
if !JP
    dw lo16(TextCodeNothing)
    dw lo16(TextInsertEnemyName)
    dw lo16(TextInsertThingName)
    dw lo16(TextInsertSpellName)
    dw lo16(TextInsertPersonName)
    dw lo16(TextCodeChoicesClear)
    dw lo16(TextCodeColumnWide)
    dw lo16(TextCodeChoice)
    dw lo16(TextCodeChoicesEnd)
    dw lo16(TextCodeColumn)
else
    dw lo16(TextCodeNothing)
    dw lo16(TextCodeEnemyName)
    dw lo16(TextCodeThingName)
    dw lo16(TextCodeSpellName)
    dw lo16(TextCodePersonName)
    dw lo16(TextCodeChoicesClear)
    dw lo16(TextCodeColumnWide)
    dw lo16(TextCodeChoice)
    dw lo16(TextCodeChoicesEnd)
    dw lo16(TextCodeColumn)
endif
