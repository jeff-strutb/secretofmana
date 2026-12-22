; What the buttons do on the screen where the buttons are assigned.

; @routine C0:300C MenuControllerCancel
; WHAT IT DOES: Select on the controller screen: undoes a change of the shoulder buttons, or leaves.
; HOW: If the mark for a change is set it is taken away, the cancel sound plays, the three setups are
; put back from the copy made when the screen opened, and the picture is drawn anew. Without the mark
; it is the plain way out.
; WAITS: no.
; Entry: Y, handed through. Exit: Y as the last routine leaves it.
    %at($C0300C, $C033A8)
MenuControllerCancel:
    lda.b #$80
    bit.w menu_state
    beq MenuPlainLeave
    trb.w menu_state
    jsr.w MenuSoundCancel
    jsl MenuRestoreSetups
    jsl MenuShowButtonOrders
    jsl MenuDrawShoulders
    jsl MenuKeepOrders
    lda.b #$02
    tsb.w menu_flags
    rts

; @routine C0:302F MenuControllerSet
; WHAT IT DOES: Start on the controller screen: keeps the setups and leaves.
; HOW: The setups go to where the pads are read and to the party's data each time; only a fresh press
; leaves the screen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0302F, $C033CB)
MenuControllerSet:
    jsl MenuKeepSetups
    jsr.w MenuPadSameAsBefore
    beq .L1
    lda.b #$01
    tsb.w menu_flags
    lda.b #$20
    trb.w menu_state
.L1:
    rts

; @routine C0:3078 MenuControllerHoldA
; WHAT IT DOES: A on the controller screen: picks the A button, number 3.
; HOW: Only while X, B and Y are not held.
; WAITS: no.
; Entry: Y, handed through. Exit: Y.
    %at($C03078, $C03414)
MenuControllerHoldA:
    jsr.w MenuPadOffset
    lda.b pads_held,x
    and.b #$C0
    cmp.b #$80
    bne MenuControllerNothing
    lda.b pads_held+1,x
    and.b #$C0
    bne MenuControllerNothing
    lda.b #$03
    bra MenuControllerHoldButton

; @routine C0:308D MenuControllerHoldB
; WHAT IT DOES: B on the controller screen: picks the B button, number 2.
; HOW: Only while A, X and Y are not held.
; WAITS: no.
; Entry: Y, handed through. Exit: Y.
    %at($C0308D, $C03429)
MenuControllerHoldB:
    jsr.w MenuPadOffset
    lda.b pads_held,x
    and.b #$C0
    bne MenuControllerNothing
    lda.b pads_held+1,x
    and.b #$C0
    cmp.b #$80
    bne MenuControllerNothing
    lda.b #$02
    bra MenuControllerHoldButton

; @routine C0:30A2 MenuControllerHoldX
; WHAT IT DOES: X on the controller screen: picks the X button, number 1.
; HOW: Only while A, B and Y are not held.
; WAITS: no.
; Entry: Y, handed through. Exit: Y.
    %at($C030A2, $C0343E)
MenuControllerHoldX:
    jsr.w MenuPadOffset
    lda.b pads_held,x
    and.b #$C0
    cmp.b #$40
    bne MenuControllerNothing
    lda.b pads_held+1,x
    and.b #$C0
    bne MenuControllerNothing
    lda.b #$01
    bra MenuControllerHoldButton

; @routine C0:30B7 MenuControllerHoldY
; WHAT IT DOES: Y on the controller screen: picks the Y button, number 0.
; HOW: Only while A, X and B are not held.
; WAITS: no.
; Entry: Y, handed through. Exit: Y.
    %at($C030B7, $C03453)
MenuControllerHoldY:
    jsr.w MenuPadOffset
    lda.b pads_held,x
    and.b #$C0
    bne MenuControllerNothing
    lda.b pads_held+1,x
    and.b #$C0
    cmp.b #$40
    bne MenuControllerNothing
    lda.b #$00

; @routine C0:30CA MenuControllerHoldButton
; WHAT IT DOES: Lights the window of a held button and lets left and right turn the setup.
; HOW: The first button held is remembered, and until all are let go no other one counts. The first
; time round the cursor goes to it with a sound. Then the window is lit and the directions are looked at.
; WAITS: no.
; Entry: the button, 0 Y, 1 X, 2 B, 3 A, and Y, handed through. Exit: Y.
    %at($C030CA, $C03466)
MenuControllerHoldButton:
    pha
    xba
    lda.w choice_columns+1
    cmp.b #$04
    bne .L1
    xba
    sta.w choice_columns+1
.L1:
    pla
    sta.w choice_columns
    cmp.w choice_columns+1
    bne MenuControllerNothing
    sta.w choice_columns+1
    pha
    lda.b #$40
    bit.w menu_state
    bne .L2
    tsb.w menu_state
    jsr.w MenuSoundCursor
    pla
    sta.w menu_choice
    pha
.L2:
    pla
    jsl MenuMarkChoice
    jsr.w MenuControllerTurn

; @routine C0:30FE MenuControllerNothing
; WHAT IT DOES: The common return of the button routines.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C030FE, $C0349A)
MenuControllerNothing:
    rts

; @routine C0:30FF MenuControllerRelease
; WHAT IT DOES: On the controller screen with no button held: ends the choice of a button.
; HOW: Only at the first look after A, X, B or Y was let go: plays the taking sound, darkens the window,
; lets the picture of the buttons turn to its new place and draws it, and forgets the button.
; WAITS: as the turning picture does.
; Entry: Y, handed through. Exit: Y as the last routine leaves it.
    %at($C030FF, $C0349B)
MenuControllerRelease:
    jsr.w MenuPadOffset
    lda.b pads_held,x
    ora.b pads_held+1,x
    bne .L1
    lda.w menu_pads_held_before,x
    ora.w menu_pads_held_before+1,x
    and.b #$C0
    beq .L1
    jsr.w MenuSoundConfirm
    jsl MenuUnmarkChoice
    jsl MenuFindSetup
    jsl MenuShowButtonOrders
    stz.w text_line
    lda.b #$04
    sta.w choice_columns+1
    lda.b #$02
    tsb.w menu_flags
    lda.b #$40
    trb.w menu_state
.L1:
    rts

; @routine C0:3134 MenuControllerShoulder
; WHAT IT DOES: L or R on the controller screen: exchanges what the shoulder buttons do.
; HOW: On a fresh press plays the taking sound, turns the two low bits of the member's setup over, draws
; them, and marks that Select has something to undo.
; WAITS: no.
; Entry: Y, handed through. Exit: Y as the last routine leaves it.
    %at($C03134, $C034D0)
MenuControllerShoulder:
    jsr.w MenuPadOffset
    lda.b pads_held,x
    cmp.w menu_pads_held_before,x
    beq .L1
    jsr.w MenuSoundConfirm
    jsl MenuExchangeShoulders
    lda.b #$80
    tsb.w menu_state
.L1:
    rts

; @routine C0:314B MenuControllerTurn
; WHAT IT DOES: Left or right while a round button is held: turns what the four buttons do by one place.
; HOW: Needs a change on the pad since the last look and nothing counts without one of the four buttons.
; Bit 0 turns one way and bit 1 the other, each with the cursor's sound. Once past these tests the
; original pulls a word too many from the stack and so returns past its caller; the caller had
; nothing left to do.
; WAITS: no.
; Entry: Y, handed through. Exit: Y; drop is true when the caller's return was pulled.
    %at($C0314B, $C034E7)
MenuControllerTurn:
    jsr.w MenuPadOffset
    phx
    lda.b pads_held+1,x
    cmp.w menu_pads_held_before+1,x
    beq .L2
    ora.b pads_held,x
    and.b #$C0
    beq .L2
    lda.b pads_held+1,x
    bit.b #$01
    beq .L1
    jsl MenuTurnOrderOn
    jsr.w MenuSoundCursor
.L1:
    plx
    lda.b pads_held+1,x
    cmp.w menu_pads_held_before+1,x
    beq .L2
    bit.b #$02
    beq .L2
    jsl MenuTurnOrderBack
    jsr.w MenuSoundCursor
.L2:
    plx
    rts
