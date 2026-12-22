; The ring menus from opening to closing: a character's own, a shop's and the smith's.
; $1847 says which: 0 a character's, 1 buying, 2 selling, 3 the smith's.

; @routine C0:6594 RingOpenMember
; WHAT IT DOES: Opens a character's ring menu and stays in it until it closes.
; HOW: Keeps the stack pointer at $19CE, from where a choice deep in the menu
; can leave all at once. A dead character has no menu. Else the menu is put
; together, run frame by frame, and what was chosen is carried out.
; WAITS: for the vertical blank, over and over, until the menu closes.
; Entry: a number noted at $1820, and the records of the character and of the
; one whose pad opens the menu. Exit: nothing.
    %at($C06594, $C06594)
RingOpenMember:
    php
    phb
    phd
    rep #$20
    sta.w ring_scratch_word
    tsc
    sta.w ring_stack
    lda.w ring_scratch_word
    sep #$20
    stz.w ring_menu_kind
    jsr.w RingStart
    jsr.w RingFindMember
    bne RingCloseReturn
    jsl MenuShowPlace
    jsr.w RingOpen
    jsr.w RingRunMember
    jsl RingSwapFly

; @routine C0:65BE RingClose
; WHAT IT DOES: What follows every ring menu once it has closed.
; HOW: After a character's own menu the characters' poses are looked over.
; Unless the menu went over into a window, the text program is reset.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C065BE, $C065BE)
RingClose:
    sep #$20
    lda.w ring_menu_kind
    bne .L1
    jsl ActorDoorMarkGone
.L1:
    lda.w menu_action
    cmp.b #$C0
    beq RingCloseReturn
    jsl TextDoorReset

; @routine C0:65D4 RingCloseReturn
; WHAT IT DOES: A step to the common way out, within a branch's reach.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C065D4, $C065D4)
RingCloseReturn:
    jmp.w RingFarReturn

; @routine C0:65D7 RingRunMember
; WHAT IT DOES: Runs a character's ring menu until something is chosen or it
; is closed.
; HOW: Each frame: wait and read the pad, move the ring one step, and when it
; stands still look at the pad: up and down for the ring, left and right for
; the icon, then the buttons. Ends when $1826 is 0 or when the choice opens a
; window menu; if that one has said it is done (top bit of $19F1), the colors
; stay as they are. Entered with 16-bit registers for the first frame, it
; does the same.
; WAITS: for the vertical blank, once a frame.
; Entry: a register that is handed on. Exit: only the high byte of the word
; means anything; that register.
    %at($C065D7, $C065D7)
RingRunMember:
    jsr.w RingFrame
    jsr.w RingMove
    sep #$30
    lda.w ring_motion
    bne .L1
    jsr.w RingUpDown
    jsr.w RingTurn
    jsr.w RingButtonsMember
.L1:
    sep #$20
    lda.w menu_action
    cmp.b #$C0
    beq .L2
    lda.w ring_stays_open
    beq RingRestoreScreen
    bra RingRunMember
.L2:
    lda.w menu_action_what
    bmi RingForgetPad
    jsr.w RingClearResult
    stz.w ring_stays_open

; @routine C0:6608 RingRestoreScreen
; WHAT IT DOES: Takes the menu off the screen.
; HOW: Closes the name window and brings the saved colors back.
; WAITS: for the vertical blank.
; Entry: only the high byte of the word means anything; a register handed on.
; Exit: the same two.
    %at($C06608, $C06608)
RingRestoreScreen:
    jsl RingCloseWindow
    jsl RingLightenScreen

; @routine C0:6610 RingForgetPad
; WHAT IT DOES: Clears the three bytes at $CC, so that a button still down does
; nothing in the field.
; HOW: Two word writes, one byte apart.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06610, $C06610)
RingForgetPad:
    rep #$20
    stz.b pads_pressed
    stz.b pads_pressed+1
    rts

; @routine C0:6617 RingShopBuy
; WHAT IT DOES: The ring menu of a shop where the party buys.
; HOW: Sets the menu's kind to 1 and runs it as a shop's.
; WAITS: for the vertical blank, over and over, until the menu closes.
; Entry: a number noted at $1820, a word kept at $183E and the shop's number.
; Exit: nothing.
    %at($C06617, $C06617)
RingShopBuy:
    php
    phb
    phd
    jsr.w RingStart
    sep #$20
    lda.b #$01
    sta.w ring_menu_kind

; @routine C0:6624 RingShopRun
; WHAT IT DOES: Finds who guides the shop's menu and what is sold, and runs it.
; HOW: One call and on into the next routine.
; WAITS: for the vertical blank, over and over, until the menu closes.
; Entry: nothing. Exit: nothing.
    %at($C06624, $C06624)
RingShopRun:
    jsr.w ShopRingFindCustomer

; @routine C0:6627 RingShopOpenAndRun
; WHAT IT DOES: Opens a shop's menu and runs it until it closes.
; HOW: The same opening as a character's menu, then the shop's own loop.
; WAITS: for the vertical blank, over and over, until the menu closes.
; Entry: nothing. Exit: nothing.
    %at($C06627, $C06627)
RingShopOpenAndRun:
    jsr.w RingOpen
    jsr.w RingRunShop

; @routine C0:662D RingShopClose
; WHAT IT DOES: Ends a shop's menu.
; HOW: Puts back the four bytes that remember which ring each character had
; open, which the shop's menu has used for itself.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0662D, $C0662D)
RingShopClose:
    rep #$30
    lda.w ring_remembered_kept
    sta.w ring_remembered
    lda.w ring_remembered_kept+2
    sta.w ring_remembered+2
    jmp.w RingClose

; @routine C0:663E RingShopSell
; WHAT IT DOES: The ring menu of a shop where the party sells.
; HOW: Looks first whether the bags hold anything; if not, it only closes
; again. The remembered rings are then put back from a copy not made this
; time. Else the menu's kind is 2 and it runs as a shop's.
; WAITS: for the vertical blank, over and over, until the menu closes.
; Entry: a number noted at $1820, a word kept at $183E and the shop's number.
; Exit: nothing.
    %at($C0663E, $C0663E)
RingShopSell:
    php
    phb
    phd
    jsr.w RingStart
    jsl RingAreBagsEmpty
    beq RingShopClose
    sep #$20
    lda.b #$02
    sta.w ring_menu_kind
    bra RingShopRun

; @routine C0:6653 RingForge
; WHAT IT DOES: The ring menu of the smith who tempers weapons.
; HOW: The menu's kind is 3 and its ring the one of the weapons.
; WAITS: for the vertical blank, over and over, until the menu closes.
; Entry: a number noted at $1820, a word kept at $183E and the shop's number.
; Exit: nothing.
    %at($C06653, $C06653)
RingForge:
    php
    phb
    phd
    jsr.w RingStart
    sep #$20
    lda.b #$03
    sta.w ring_menu_kind
    stz.w ring_element
    jsr.w ShopRingFindCustomer
    sep #$20
    lda.b #$03
    sta.w ring_kind
    bra RingShopOpenAndRun

; @routine C0:666F RingRunShop
; WHAT IT DOES: Runs a shop's or the smith's ring menu until it is closed.
; HOW: Each frame: wait and read the pad, move the ring one step, and when it
; stands still look at the pad. Only when selling is there more than one ring
; to go up and down through. Ends when $1826 is 0.
; WAITS: for the vertical blank, once a frame.
; Entry: only the high byte of the word means anything; a register that is
; handed on. Exit: that register.
    %at($C0666F, $C0666F)
RingRunShop:
    jsr.w RingFrame
    jsr.w RingMove
    sep #$30
    lda.w ring_motion
    bne .L2
    lda.w ring_menu_kind
    cmp.b #$02
    bne .L1
    jsr.w RingUpDown
.L1:
    jsr.w RingTurn
    jsr.w RingButtons
.L2:
    rep #$30
    lda.w ring_stays_open
    bne RingRunShop
    jmp.w RingRestoreScreen

; @routine C0:6696 RingStart
; WHAT IT DOES: What every ring menu begins with.
; HOW: Notes the three values given and clears the three bytes of flags and the
; word that says the menu goes on.
; WAITS: no.
; Entry: a number (its low byte is noted) and two words. Exit: nothing.
    %at($C06696, $C06696)
RingStart:
    jsl RingSetBanks
    sep #$20
    sta.w ring_scratch_word
    stz.w ring_flags
    stz.w ring_pick_flags
    stz.w ring_end_flags
    jsr.w RingClearResult
    stz.w ring_stays_open
    stx.w ring_owner_record
    sty.w ring_opener_record
    rts

; @routine C0:66B5 RingOpen
; WHAT IT DOES: Puts a menu on the screen and sets the ring flying in.
; HOW: Saves the colors, opens the name window, loads the small pictures, reads
; the pad once, and starts movement 5 with step -1. If the button of bit 14 is
; already down, bit 3 of $1804 has it left alone until it is let go. The
; remembered rings are copied, for shops use them for themselves.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: only the high byte of the word means anything; a
; register the ring's making left.
    %at($C066B5, $C066B5)
RingOpen:
    jsl RingShopkeeperAndDarken
    jsl RingOpenWindow
    jsl RingSendFrameTiles
    jsr.w RingClearResult
    jsr.w RingReadPad
    sep #$20
    xba
    bit.b #$40
    beq .L1
    lda.b #$08
    tsb.w ring_end_flags
.L1:
    rep #$30
    lda.w #$0005
    sta.w ring_motion
    lda.w #$FFFF
    sta.w ring_step
    stz.w ring_unread_word
    lda.w ring_remembered
    sta.w ring_remembered_kept
    lda.w ring_remembered+2
    sta.w ring_remembered_kept+2
    jmp.w RingOpenSame
