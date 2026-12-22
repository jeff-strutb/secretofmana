; The shopkeeper's texts and the answers to them.

; @routine C0:7E30 ShopAsk
; WHAT IT DOES: Asks whether the chosen thing is really meant, and waits for yes or no.
; HOW: The entry blinks while the question at D9:FEEC (Japan D9:FE9F) stands. Only one of the two buttons
; alone counts. After a no the ring's text is written again.
; WAITS: for the answer.
; Entry: nothing. Exit: what the last frame leaves; `z` for yes.
    %at($C07E30, $C07E30)
ShopAsk:
    sep #$20
    lda.b #$40
    tsb.w ring_pick_flags
    jsr.w RingPickEntry
    sep #$20
    lda.b #$80
    tsb.w ring_end_flags
    rep #$30
    ldx.w #ver($FEEC,$FE9F)
    jsr.w ShopSay
    sep #$20
    lda.b #$80
    trb.w ring_end_flags
.L1:
    sep #$20
    lda.w ring_pad_high
    cmp.b #$80
    beq .L3
    cmp.b #$40
    beq .L2
    jsr.w ShopFrame
    bra .L1
.L2:
    sep #$20
    lda.b #$02
    tsb.w ring_pick_flags
    jsr.w ShopRingText
    sep #$20
    lda.b #$01
.L3:
    php
    jsr.w RingStopBlinking
    jsr.w ShopFrame
    sep #$20
    lda.b #$40
    trb.w ring_pick_flags
    plp
    rts

; @routine C0:7E80 ShopFrame
; WHAT IT DOES: Lets a frame pass while a text or a question stands, and reads the buttons.
; HOW: The ring is drawn on only while an entry of it blinks.
; WAITS: for the vertical blank.
; Entry: a value of which the high byte is handed on, a value for the drawing. Exit: the buttons; what the
; drawing leaves.
    %at($C07E80, $C07E80)
ShopFrame:
    jsr.w RingFrame
    sep #$20
    lda.b #$40
    bit.w ring_pick_flags
    beq .L1
    jsr.w RingMove
.L1:
    rep #$20
    lda.w ring_pad
    rts

; @routine C0:7E95 ShopShowText
; WHAT IT DOES: Shows a text of the shopkeeper and waits until a button is pressed for it.
; HOW: A text that still stands is closed first. The address goes to $1D01 and the bank, D9, to $1D03. The
; buttons must all be up once before a press counts. Then the ring's own text comes back, unless the
; shopkeeper's is to stay.
; WAITS: while the text is written, and for a button.
; Entry: the text's address in D9, a value for the text routines. Exit: A (its high byte) as the last
; routine leaves it, and Y as the last frame left it.
    %at($C07E95, $C07E95)
ShopShowText:
    rep #$30
    sep #$20
    lda.b #$01
    bit.w text_status
    beq .L1
    phx
    jsl TextDoorReset
    plx
.L1:
    lda.b #$D9
    sta.w text_bank
    stx.w text_pointer
    jsl TextDoorMessageFrame
    jsl RingWaitTextEnd
.L2:
    rep #$30
    jsl RingWaitTextEnd
    jsr.w ShopFrame
    bit.w #$CFC0
    bne .L2
.L3:
    jsr.w ShopFrame
    bit.w #$CFC0
    beq .L3
    sep #$20
    lda.b #$80
    bit.w ring_end_flags
    bne ShopTalkReturn

; @routine C0:7ED5 ShopRingText
; WHAT IT DOES: Has the ring's own text written again, and waits until it is.
; HOW: Bit 2 of $1802 asks for it.
; WAITS: while the text is written.
; Entry: a value of which the high byte is handed on. Exit: A (its high byte) as the waiting leaves it. Y is
; left as it was.
    %at($C07ED5, $C07ED5)
ShopRingText:
    lda.b #$04
    tsb.w ring_flags
    jsl RingWaitTextEnd

; @routine C0:7EDE ShopTalkReturn
; WHAT IT DOES: Nothing.
; HOW: The return that two routines share.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C07EDE, $C07EDE)
ShopTalkReturn:
    rts
