; Running the text script: one order or letter a frame, and the change to the money window and back.

; @routine C0:0113 TextMessageFrame
; WHAT IT DOES: One frame of the text in the message window, the two lines at the top of the screen.
; HOW: Chooses the message window, unless the money window has the turn, and runs the script.
; WAITS: no.
; Entry: Y, handed through. Exit: A (its high byte) and Y as the script leaves them.
    %at($C00113, $C00113)
TextMessageFrame:
    php
    sep #$20
    rep #$10
    lda.l window_kind
    cmp.b #$02
    beq TextScriptFrame
    lda.b #$01
    sta.l window_kind
    sta.l bank0(message_text_flags)
    bra TextScriptFrame

; @routine C0:012C TextTalkFrame
; WHAT IT DOES: One frame of the text in the talk window.
; HOW: A message that still holds the screen is dropped first, if it is being closed or its request to
; be shown is still open. Then the talk window is chosen, unless the money window has the turn, and the
; script runs.
; WAITS: no.
; Entry: Y, handed through. Exit: Y as the script leaves it.
    %at($C0012C, $C0012C)
TextTalkFrame:
    php
    sep #$20
    rep #$10
    lda.l window_kind
    cmp.b #$02
    beq TextScriptFrame
    lda.b #$02
    sta.l bank0(text_caller)
    lda.l bank0(message_text_flags)
    bit.b #$01
    beq .L2
    lda.b #$00
    sta.l bank0(message_text_flags)
    lda.l text_command
    cmp.b #$51
    beq .L1
    lda.w text_send_wanted
    bit.b #$20
    beq .L2
.L1:
    jsr.w TextRestartAsTalk
.L2:
    lda.b #$00
    sta.l window_kind

; @routine C0:0165 TextScriptFrame
; WHAT IT DOES: The heart of the text engine: does one frame's work of the text script.
; HOW: An order that takes several frames stays in $A170 and goes on there; else the next byte of the
; text at $1D01 is looked at. $50 to $5F are orders, each with a routine in the table; $7D is the choice,
; whose code lies in another bank; $60 and up are letters, which share order $53; below $50 the text ends.
; In the flight the message window is always used. While the screen still has a window change to send
; nothing is done.
; WAITS: no.
; Entry: Y, handed through. Exit: A (its high byte) and Y (its low byte) as the last routine leaves them.
    %at($C00165, $C00165)
TextScriptFrame:
    phb
    phd
    ldx.w #$0000
    phx
    pld
    lda.b #$00
    pha
    plb
    lda.b map_screen_mode
    and.b #$07
    sta.w text_mode
    cmp.b #$07
    bne .L1
    lda.b #$01
    sta.l window_kind
.L1:
    lda.b #$00
    xba
    lda.w text_status
    and.b #$02
    beq .L2
    brl .L8
.L2:
    lda.b #$01
    tsb.w text_status
    lda.w text_bank
    ldy.w text_pointer
    pha
    plb
    lda.l text_command
    cmp.b #$7D
    bne .L3
    jsl TextRollFrame
    bra .L8
.L3:
    cmp.b #$00
    bne .L5
    lda.w at_pointer,y
    cmp.b #$7D
    bne .L4
    jsl TextRollFrame
    bra .L8
.L4:
    cmp.b #$50
    bcc .L6
    cmp.b #$60
    bcc .L5
    lda.b #$53
.L5:
    pha
    sec
    sbc.b #$50
    asl a
    tax
    lda.b #$7E
    pha
    plb
    pla
    sta.w text_command
    jsr.w (TextOrderTable,x)
    bra .L8
.L6:
    lda.b #$00
    pha
    plb
    lda.w text_status
    and.b #$80
    beq .L7
    rep #$20
    lda.l choice_pointer
    sta.w text_pointer
    sep #$20
.L7:
    lda.b #$00
    sta.l text_step
    lda.b #$01
    trb.w text_status
    lda.b #$04
    trb.w text_state
    lda.b #$80
    bit.w text_state
    beq .L8
    trb.w text_state
    trb.w text_status
    lda.l money_window_open
    bit.b #$01
    bne .L8
    lda.b #$20
    trb.w text_status
    trb.w text_send_wanted
    lda.b #$01
    trb.w message_text_flags
.L8:
    lda.b #$00
    sta.l bank0(text_caller)
    pld
    plb
    plp
    rtl

; @routine C0:0D8B WindowLoadPlace
; WHAT IT DOES: Takes the place and size of the current window from the tables.
; HOW: Each of the three windows has two bytes a table. The place of the frame is handed back, that of
; the text inside is stored, and the size is stored twice: one copy counts down as the window is drawn.
; While a window is closed ($51) its opening place, one tile further out, is handed back and the place
; of the text is left alone. The money window has its own number of the text's speed.
; WAITS: no.
; Entry: nothing. Exit: A the row (high) and column of the frame; Y the rows (high) and columns inside.
    %at($C00D8B, $C00D8B)
WindowLoadPlace:
    phb
    lda.b #$C7
    pha
    plb
    lda.b #$00
    xba
    lda.l window_kind
    asl a
    tax
    lda.w window_size,x
    xba
    lda.w window_size+1,x
    tay
    lda.w window_map_sizes,x
    sta.l bank0(window_map_bytes)
    lda.w window_map_sizes+1,x
    sta.l bank0(window_map_bytes)+1
    lda.l window_kind
    cmp.b #$02
    bne .L1
    rep #$20
    lda.w #$0500
    sta.l bank0(window_map_bytes)
    sep #$20
.L1:
    lda.l text_command
    cmp.b #$51
    beq .L2
    rep #$20
    lda.w window_text_size,x
    sta.l ailment_lines
    lda.w window_text_place,x
    sta.l text_top_row
    sep #$20
    lda.w window_open_place,x
    xba
    lda.w window_open_place+1,x
    bra .L3
.L2:
    lda.w window_close_place,x
    xba
    lda.w window_close_place+1,x
.L3:
    plb
    rep #$20
    pha
    tya
    xba
    sta.w window_rows_left
    sta.w window_rows
    pla
    sep #$20
    rts

; @routine C0:0F08 TextKeepPlace
; WHAT IT DOES: Keeps the place in the text behind the current order, and the window, while the money
; window has the turn.
; HOW: Nothing if the money window already has it.
; WAITS: no.
; Entry: A (its high byte). Exit: A (its high byte), that of the kept place if one was kept.
    %at($C00F08, $C00F08)
TextKeepPlace:
    lda.l window_kind
    cmp.b #$02
    beq .L1
    rep #$20
    lda.l bank0(text_pointer)
    inc a
    sta.w text_return_or_colour
    sep #$20
    lda.l bank0(text_bank)
    sta.w text_bank_kept
    lda.l window_kind
    sta.l window_kind_kept
.L1:
    rts

; @routine C0:0F2C TextGoBackToPlace
; WHAT IT DOES: Ends the turn of the money window: the text goes on in the window and at the place kept.
; HOW: Nothing if another window has the turn.
; WAITS: no.
; Entry: A (its high byte) and Y. Exit: the same, or what the routines on the way leave there.
    %at($C00F2C, $C00F2C)
TextGoBackToPlace:
    phb
    lda.b #$7E
    pha
    plb
    lda.w window_kind
    cmp.b #$02
    bne .L1
    lda.w window_kind_kept
    sta.l window_kind
    jsr.w WindowLoadPlace
    jsr.w TextStartPage
    rep #$20
    lda.w text_return_or_colour
    sta.l bank0(text_pointer)
    sep #$20
    lda.w text_bank_kept
    sta.l bank0(text_bank)
.L1:
    plb
    rts

; @routine C0:0F59 TextOrderCloseMoney
; WHAT IT DOES: Text order $5E: closes the money window.
; HOW: Becomes the order to close a window, with the money window in turn. If it is not open the closing
; starts at its last step, which only goes on in the text.
; WAITS: no.
; Entry: A (its high byte). Exit: A (its high byte).
    %at($C00F59, $C00F59)
TextOrderCloseMoney:
    lda.b #$51
    sta.w text_command
    lda.w money_window_open
    and.b #$01
    bne TextTurnToMoney
    lda.b #$04
    sta.w window_close_step
    bra TextTurnReturn

; @routine C0:0F6C TextOrderOpenMoney
; WHAT IT DOES: Text order $5D: opens the money window.
; HOW: Becomes the order to open a window, with the money window in turn. If that is open already the
; window of the text itself is opened again.
; WAITS: no.
; Entry: A (its high byte). Exit: A (its high byte).
    %at($C00F6C, $C00F6C)
TextOrderOpenMoney:
    lda.b #$50
    sta.w text_command
    lda.w money_window_open
    and.b #$01
    bne TextTurnReturn
    lda.b #$01
    tsb.w money_window_open

; @routine C0:0F7D TextTurnToMoney
; WHAT IT DOES: Gives the money window the turn, with the place in the text kept.
; HOW: Keeps the place, then changes the number of the window.
; WAITS: no.
; Entry: A (its high byte). Exit: A (its high byte).
    %at($C00F7D, $C00F7D)
TextTurnToMoney:
    jsr.w TextKeepPlace
    lda.b #$02
    sta.l window_kind

; @routine C0:0F86 TextTurnReturn
; WHAT IT DOES: Nothing: the shared return of the money orders.
; HOW: A return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00F86, $C00F86)
TextTurnReturn:
    rts

; @routine C0:0F87 TextOrderPrintMoney
; WHAT IT DOES: Text order $5F: writes the party's money in the money window.
; HOW: Keeps the place in the text, gives the money window the turn, makes the amount into a small text
; of its own, which the text pointer then points to, and goes on as if letters were being printed.
; WAITS: no.
; Entry: nothing. Exit: A (its high byte) and Y as the window's place leaves them.
    %at($C00F87, $C00F87)
TextOrderPrintMoney:
    jsr.w TextKeepPlace
    lda.b #$02
    sta.w window_kind
    jsr.w TextPrepareMoney
    jsr.w WindowLoadPlace
    jsr.w TextStartPage
    lda.b #$53
    sta.w text_command
    lda.l bank0(text_state)
    ora.b #$04
    and.b #$BF
    sta.l bank0(text_state)
    rts

; @routine C0:0FFA TextAskScreenUpdate
; WHAT IT DOES: Marks parts of the window to be sent to the screen.
; HOW: The bits always go to $1D12. They go to $1D04, which the vertical blank looks at, in the flight,
; while the money window is open, and for every window but the message window; that one is sent when the
; fighting code says so.
; WAITS: no.
; Entry: the bits. Exit: A (its high byte), the last thing looked at or, for the message window, the bits.
    %at($C00FFA, $C00FFA)
TextAskScreenUpdate:
    phb
    xba
    lda.b #$00
    pha
    plb
    xba
    pha
    tsb.w text_send_wanted
    pla
    xba
    lda.w text_mode
    cmp.b #$07
    beq .L1
    lda.l money_window_open
    bit.b #$01
    bne .L1
    lda.l window_kind
    cmp.b #$01
    beq .L2
.L1:
    xba
    tsb.w text_status
.L2:
    plb
    rts

; The jump table of TextScriptFrame.
    %at($C010DA, $C010DA)
TextOrderTable:
    dw lo16(TextOrderOpenWindow)
    dw lo16(TextOrderCloseWindow)
    dw lo16(TextPageTurn)
    dw lo16(TextOrderLetters)
    dw lo16(TextOrderLetters)
    dw lo16(TextOrderLetters)
    dw lo16(TextOrderLetters)
    dw lo16(TextOrderLetters)
    dw lo16(TextOrderLetters)
    dw lo16(TextOrderLetters)
    dw lo16(ChoiceRunStep)
    dw lo16(TextOrderLetters)
    dw lo16(TextOrderLetters)
    dw lo16(TextOrderOpenMoney)
    dw lo16(TextOrderCloseMoney)
    dw lo16(TextOrderPrintMoney)
