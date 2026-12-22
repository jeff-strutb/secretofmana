; What the pad does while a ring menu stands still.

; @routine C0:66F3 RingTurn
; WHAT IT DOES: Left and right: sets the ring turning by one icon.
; HOW: $1806 is the direction, -1 for right and 1 for left. A ring at rest
; waits 30 frames before it goes on turning by itself; the other direction may
; be taken up at once. When the pad is let go and the turn is done, the
; direction is cleared, the place is remembered and bit 2 of $1802 asks for the
; icon's name to be shown.
; WAITS: no.
; Entry: only the high byte of the word means anything. Exit: the same.
    %at($C066F3, $C066F3)
RingTurn:
    sep #$30
    lda.w ring_step
    bne .L5
    lda.w ring_pad_high
    ldx.b #$FF
    bit.b #$01
    bne .L1
    ldx.b #$01
    bit.b #$02
    bne .L1
    lda.w ring_turning
    bne .L5
    lda.w ring_turn
    beq .L4
    lda.b #$04
    tsb.w ring_flags
    stz.w ring_turn
    jsl RingRemember
    rts
.L1:
    lda.w ring_turn
    beq .L2
    cpx.w ring_turn
    beq .L4
    lda.w ring_turning
    bne .L4
    bra .L3
.L2:
    lda.b #$1E
    sta.w ring_turn_delay
.L3:
    txa
    sta.w ring_turn
.L4:
    lda.b #$04
    trb.w ring_flags
.L5:
    rts

; @routine C0:6740 RingUpDown
; WHAT IT DOES: Up and down: goes to the ring before or after.
; HOW: Starts movement 2 with step 1 for up, 4 with step -1 for down. Not while
; the ring turns nor while a chosen thing is shown (top bit of $1803).
; WAITS: no.
; Entry: a register that is handed on. Exit: the same, or 2 or 4 once the pad
; was looked at.
    %at($C06740, $C06740)
RingUpDown:
    sep #$30
    lda.w ring_turn
    bne .L2
    lda.w ring_pick_flags
    bit.b #$80
    bne .L2
    rep #$10
    lda.w ring_pad_high
    ldx.w #$0001
    ldy.w #$0002
    bit.b #$08
    bne .L1
    ldx.w #$FFFF
    ldy.w #$0004
    bit.b #$04
    beq .L2
.L1:
    tya
    sta.w ring_motion
    txa
    sta.w ring_step
    lda.b #$40
    trb.w ring_pick_flags
.L2:
    rts

; @routine C0:6775 RingButtonsMember
; WHAT IT DOES: The buttons in a character's menu: one goes on to the next
; character's menu, the others are as in every menu.
; HOW: If there is another character to go to, his ring is made and flies in,
; and the button must be let go before anything else counts.
; WAITS: for the vertical blank, until the button is let go.
; Entry: only the high byte of the word means anything; a register handed on.
; Exit: the same two.
    %at($C06775, $C06775)
RingButtonsMember:
    sep #$30
    lda.w ring_motion
    bne RingButtons
    lda.w ring_pad
    bit.b #$40
    beq RingButtons
    jsl RingRemember
    jsr.w RingNextMember
    beq RingButtons
    jsr.w RingRecallRing
    jsr.w RingMakePlain
    sep #$20
    lda.b #$48
    trb.w ring_pick_flags
.L1:
    jsr.w RingFrame
    jsr.w RingMove
    sep #$20
    lda.w ring_pad
    and.b #$40
    bne .L1

; @routine C0:67A8 RingButtons
; WHAT IT DOES: The two buttons every ring menu has: one goes back a step, the
; other chooses the icon at the top.
; HOW: Going back undoes, in this order: a thing marked for a change (bit 6 of
; $1803), a ring opened by a choice (bits 7 and 3), another character's menu;
; with none of these the ring flies out and the menu ends. The button has to be
; let go in between, and one held since the menu opened does not count. Choosing
; works when the ring is at rest: in ring 1 the first press opens the chosen
; icon's own ring, any other press carries the choice out. Entered with 16-bit
; registers it does the same; only the ring made by a first press in ring 1 is
; then made through the entries for 8-bit index registers.
; WAITS: for the vertical blank, until rings have moved and buttons are let go.
; Entry: only the high byte of the word means anything; a register handed on.
; Exit: the same two.
    %at($C067A8, $C067A8)
RingButtons:
    sep #$20
    lda.w ring_end_flags
    bit.b #$08
    beq .L1
    lda.w ring_pad_high
    bit.b #$40
    bne .L4
    lda.b #$08
    trb.w ring_end_flags
.L1:
    rep #$30
    lda.w ring_pad
    bit.w #$4000
    beq .L4
    jsl RingRemember
    sep #$20
    lda.b #$40
    bit.w ring_pick_flags
    beq .L2
    trb.w ring_pick_flags
    jsr.w RingStopBlinking
    rep #$20
    stz.w ring_pad
    jsr.w RingMove
    bra .L6
.L2:
    sep #$20
    lda.w ring_pick_flags
    bit.b #$88
    beq .L5
    jsl RingRemember
    sep #$20
    lda.w ring_pick_flags
    bit.b #$08
    beq .L3
    lda.b #$C8
    trb.w ring_pick_flags
    lda.b #$02
    sta.w ring_kind
.L3:
    jsr.w RingMakePlain
    jsr.w RingRunToRest
    jsr.w RingWaitButtonsUp
.L4:
    bra .L8
.L5:
    lda.w ring_opener
    cmp.w ring_character
    beq .L7
    sta.w ring_character
    jsr.w RingRecallRing
    jsr.w RingMake
    jsr.w RingRunToRest
.L6:
    rep #$20
    jsr.w RingFrame
    and.w #$4000
    bne .L6
    bra .L8
.L7:
    rep #$20
    jsl RingSoundOpen
    lda.w #$0006
    sta.w ring_motion
    lda.w #$0001
    sta.w ring_step
    jsr.w RingRunToRest
    stz.w ring_stays_open
.L8:
    sep #$20
    lda.w ring_turn
    bne RingButtonsDoneNear
    lda.w ring_motion
    bne RingButtonsDoneNear
    rep #$20
    lda.w ring_pad
    bit.w #$8000
    beq RingButtonsDoneNear
    jsl RingRemember
    sep #$20
    lda.w ring_kind
    dec a
    bne RingChoose
    lda.b #$80
    bit.w ring_pick_flags
    bne RingChoose
    tsb.w ring_pick_flags
    bra RingShowNew

; @routine C0:6875 RingShowChosen
; WHAT IT DOES: Shows the ring a choice has led to.
; HOW: If the call finds the bags empty of armor, there may be no ring to show:
; the menu goes to ring 2 and bits 1, 3, 6 and 7 of $1803 are cleared. Either
; way the ring now chosen is made.
; WAITS: for the vertical blank, until the buttons are let go.
; Entry: nothing. Exit: only the high byte of the word means anything; a
; register handed on.
    %at($C06875, $C06875)
RingShowChosen:
    jsl RingAreBagsEmpty
    bne RingShowNew
    sep #$20
    lda.b #$02
    sta.w ring_kind
    lda.b #$CA
    trb.w ring_pick_flags

; @routine C0:6887 RingShowNew
; WHAT IT DOES: Makes the ring now chosen, sets it flying in and waits for the
; buttons to be let go.
; HOW: Bit 2 of $1802 asks for the icon's name to be shown. Entered with 8-bit
; index registers it makes the ring through the entry for those.
; WAITS: for the vertical blank, until the buttons are let go.
; Entry: nothing. Exit: only the high byte of the word means anything; a
; register handed on.
    %at($C06887, $C06887)
RingShowNew:
    jsr.w RingMake
    sep #$20
    lda.b #$04
    tsb.w ring_flags
    jsr.w RingWaitButtonsUp

; @routine C0:6894 RingButtonsDoneNear
; WHAT IT DOES: A step to the end of the buttons, within a branch's reach.
; HOW: A branch.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06894, $C06894)
RingButtonsDoneNear:
    bra RingButtonsDone

; @routine C0:6896 RingWaitButtonsUp
; WHAT IT DOES: Lets the menu go on moving until both buttons are let go.
; HOW: Reads the pad and moves the ring once a frame. The entries at other
; widths differ only in the entry of the wait they call.
; WAITS: for the vertical blank, until the buttons are let go.
; Entry: a register that is handed on. Exit: 0; that register.
    %at($C06896, $C06896)
RingWaitButtonsUp:
    jsr.w RingFrame
    jsr.w RingMove
    rep #$20
    lda.w ring_pad
    and.w #$C000
    bne RingWaitButtonsUp
    rts

; @routine C0:68A7 RingChoose
; WHAT IT DOES: Carries out the choice of the icon at the top.
; HOW: The call does what the icon stands for. If the menu is to end, the
; small pictures are taken off the screen. Else bits left in $1804 and $1803 say
; what is to be shown now: bit 6 of $1804 nothing new; bit 4 of it or bit 6 of
; $1803 the same ring, once the buttons are up, unless a window menu follows;
; bit 1 of $1803 the same; none of them a new ring. The call can also say that
; all is done, and then this routine ends at once.
; WAITS: for the vertical blank, until the buttons are let go.
; Entry: a register that is handed on. Exit: only the high byte of the word
; means anything; that register.
    %at($C068A7, $C068A7)
RingChoose:
    jsr.w RingPress
    sep #$30
    lda.w ring_stays_open
    bne .L1
    jsl RingHideSprites
    rts
.L1:
    lda.b #$40
    bit.w ring_end_flags
    bne RingButtonsDone
    lda.b #$10
    bit.w ring_end_flags
    bne .L2
    lda.w ring_pick_flags
    bit.b #$40
    bne .L2
    bit.b #$02
    beq RingShowChosen
    jsr.w RingWaitButtonsUp
    bra RingButtonsDone
.L2:
    sep #$20
    lda.w menu_action
    cmp.b #$C0
    beq RingButtonsDone
    jsr.w RingWaitButtonsUp

; @routine C0:68E0 RingButtonsDone
; WHAT IT DOES: The end of the buttons' work for this frame.
; HOW: Clears bit 1 of $1803.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C068E0, $C068E0)
RingButtonsDone:
    sep #$20
    lda.b #$02
    trb.w ring_pick_flags
    rep #$30
    rts
