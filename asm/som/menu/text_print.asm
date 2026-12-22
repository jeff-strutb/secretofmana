; Printing the letters of a text: the order in which the steps of a line are done.

; @routine C0:111A TextOrderLetters
; WHAT IT DOES: Text order $53, which every letter is, and the other orders without a routine of their own:
; prints the text, one step a frame.
; HOW: If the window is full the order turns into the one that clears it. Else the step in $A15D picks the
; routine from the table.
; WAITS: no.
; Entry: A (its high byte) and Y the text pointer. Exit: A (its high byte) and Y as the step leaves them.
    %at($C0111A, $C0111A)
TextOrderLetters:
    lda.l bank0(text_state)
    and.b #$40
    beq .L1
    lda.l bank0(text_state)
    and.b #$BF
    sta.l bank0(text_state)
    lda.b #$52
    sta.w text_command
    bra .L2
.L1:
    lda.b #$00
    xba
    lda.w text_step
    asl a
    tax
    jsr.w (TextPrintStepTable,x)
.L2:
    rts

; @routine C0:113F TextStepReadLine
; WHAT IT DOES: First step of a line: reads the letters of the script that go into it.
; HOW: Marks the text as running and hands over to the reader, which is another one in each version.
; WAITS: no.
; Entry: A (its high byte). Exit: A (its high byte) and Y as the reader leaves them.
    %at($C0113F, $C0113F)
TextStepReadLine:
    lda.l bank0(text_status)
    ora.b #$01
    sta.l bank0(text_status)
if !JP == 0
    jsr.w TextReadLine
else
    jsr.w TextReadLineKana
endif
    inc.w text_step
    rts

; @routine C0:1150 TextStepLoadLetters
; WHAT IT DOES: Second step of a line: fetches the pictures of its letters.
; HOW: Hands over to the routine that copies them; an empty line sets the step itself.
; WAITS: no.
; Entry: Y. Exit: A (its high byte) and Y as the copying leaves them.
    %at($C01150, $C01150)
TextStepLoadLetters:
    jsr.w TextDrawLine
    inc.w text_step
    rts

; @routine C0:1157 TextStepLoadMarks
; WHAT IT DOES: Third step of a line: in the Japanese version a second pass over the letters' pictures.
; HOW: The American version has nothing to do here and calls a routine that returns at once.
; WAITS: no.
; Entry: A and Y, handed through in the American version. Exit: A (its high byte) and Y: as the pass leaves
; them, or as they came.
    %at($C01157, $C01157)
TextStepLoadMarks:
if !JP == 0
    jsr.w TextUnpackNothing
else
    jsr.w TextUnpackRows
endif
    inc.w text_step
    rts

; @routine C0:115E TextStepFourth
; WHAT IT DOES: Fourth step of a line: works on the pictures of the letters.
; HOW: Hands over to the routine for it.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte) and Y as that routine leaves them.
    %at($C0115E, $C0115E)
TextStepFourth:
    jsr.w TextBorderUpDown
    inc.w text_step
    rts

; @routine C0:1165 TextStepFifth
; WHAT IT DOES: Fifth step of a line: ends the work on the pictures and sets the counters of the showing.
; HOW: Hands over to the routine for it, then clears the two counters.
; WAITS: no.
; Entry: the carry, clear in the game. Exit: A (its high byte) and Y as that routine leaves them.
    %at($C01165, $C01165)
TextStepFifth:
    jsr.w TextBorderSides
    ldx.w #$0000
    stx.w menu_dma_bytes
    stx.w menu_scratch
    inc.w text_step
    rts

; @routine C0:1175 TextStepShow
; WHAT IT DOES: The step that shows the letters.
; HOW: In the flight the whole line at once as sprites. In the message and money windows the whole line at
; once too. In the talk window it gets the picture of the line ready and shows the first letter.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte) and Y as the last work leaves them.
    %at($C01175, $C01175)
TextStepShow:
    lda.l bank0(text_mode)
    cmp.b #$07
    beq TextSpritesNextBlock
    lda.w window_kind
    bne TextShowWholeLine
    jsr.w TextPrepareChar
if !JP == 0
    jsr.w TextShowNextChar
else
    jsr.w TextShowNextKana
endif
    inc.w text_step

; @routine C0:118B TextStepShowMore
; WHAT IT DOES: Sees whether the line is all shown, and asks for the window to be sent.
; HOW: The routine that shows a letter has moved the step on when the line is done; if not, the step goes
; back by one and the next letter's turn comes in the next frame.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0118B, $C0118B)
TextStepShowMore:
    lda.w text_step
if !JP == 0
    cmp.b #$08
else
    cmp.b #$0C
endif
    beq TextAskWindowSend
    dec.w text_step
    bra TextAskWindowSend

; @routine C0:1197 TextShowWholeLine
; WHAT IT DOES: Shows all the letters of a line in one frame.
; HOW: The routine for one letter again and again, until it has moved the step on.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte) and Y as the last letter leaves them.
    %at($C01197, $C01197)
TextShowWholeLine:
    jsr.w TextPrepareLine
    inc.w text_step
if !JP == 0
.L1:
    jsr.w TextShowNextChar
else
.L1:
    jsr.w TextShowNextKana
endif
    lda.w text_step
if !JP == 0
    cmp.b #$08
else
    cmp.b #$0C
endif
    bne .L1
    inc.w text_step

; @routine C0:11AA TextAskWindowSend
; WHAT IT DOES: Asks the vertical blank to send the letters and the window map.
; HOW: Four bits in the flags at $1D04; then the shared return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C011AA, $C011AA)
TextAskWindowSend:
    lda.b #$66
    ora.l bank0(text_status)
    sta.l bank0(text_status)
    bra TextStepDone

; The jump table of TextOrderLetters.
    %at($C01A0C, $C01D36)
TextPrintStepTable:
if !JP
    dw lo16(TextStepReadLine)
    dw lo16(TextStepLoadLetters)
    dw lo16(TextStepLoadMarks)
    dw lo16(TextStepFourth)
    dw lo16(TextStepFifth)
    dw lo16(TextJoinKanaFirst)
    dw lo16(TextJoinKana)
    dw lo16(TextJoinKana)
    dw lo16(TextJoinKana)
    dw lo16(TextFillBackground)
    dw lo16(TextStepShow)
    dw lo16(TextStepShowMore)
    dw lo16(TextNextStep)
    dw lo16(TextPageDone)
    dw lo16(TextPageTurn)
else
    dw lo16(TextStepReadLine)
    dw lo16(TextStepLoadLetters)
    dw lo16(TextStepLoadMarks)
    dw lo16(TextStepFourth)
    dw lo16(TextStepFifth)
    dw lo16(TextFillBackground)
    dw lo16(TextStepShow)
    dw lo16(TextStepShowMore)
    dw lo16(TextNextStep)
    dw lo16(TextPageDone)
    dw lo16(TextPageTurn)
endif
