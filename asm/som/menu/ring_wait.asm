; Frames of a ring menu: waiting for the vertical blank, reading the pad, and
; letting a movement of the ring run to its end.

; @routine C0:68EA RingMakeAndSettle
; WHAT IT DOES: Makes the ring now chosen and lets it fly in to the end.
; HOW: Two calls, for the code of bank D0.
; WAITS: for the vertical blank, until the ring stands still.
; Entry: nothing. Exit: 0, and two registers the last frame left.
    %at($C068EA, $C068EA)
RingMakeAndSettle:
    jsr.w RingMake
    jsr.w RingRunToRest
    rtl

; @routine C0:68F1 RingRunToRest
; WHAT IT DOES: Lets the ring's movement run to its end.
; HOW: One step a frame until $1812 is 0. The pad is not read.
; WAITS: for the vertical blank, until the ring stands still.
; Entry: only the high byte of the word means anything; a register handed on.
; Exit: 0, and two registers the last frame left.
    %at($C068F1, $C068F1)
RingRunToRest:
    jsr.w RingWaitFrame
    jsr.w RingMove
    rep #$30
    lda.w ring_motion
    bne RingRunToRest
    rts

; @routine C0:68FF RingMakePlain
; WHAT IT DOES: Makes the ring now chosen, no longer as one opened by a choice.
; HOW: Clears the top bit of $1803 first.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: only the high byte of the word means anything; a
; register the ring's making left.
    %at($C068FF, $C068FF)
RingMakePlain:
    sep #$20
    lda.b #$80
    trb.w ring_pick_flags

; @routine C0:6906 RingMake
; WHAT IT DOES: Makes the ring now chosen and sets it flying in.
; HOW: Movement 1 with step 1. Entered with 8-bit index registers it goes on
; through the entry for those.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: only the high byte of the word means anything; a
; register the ring's making left.
    %at($C06906, $C06906)
RingMake:
    rep #$20
    lda.w #$0001
    sta.w ring_motion
    sta.w ring_step
    jmp.w RingOpenSame

; @routine C0:6914 RingRecallRing
; WHAT IT DOES: Takes up the ring the character now shown had open last.
; HOW: A byte for each character from $1870 on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06914, $C06914)
RingRecallRing:
    sep #$30
    ldx.w ring_character
    lda.w ring_remembered,x
    sta.w ring_kind
    rep #$30
    rts

; @routine C0:6922 RingWaitBackUp
; WHAT IT DOES: Waits until the button that goes back is let go.
; HOW: Reads the pad once a frame. Nothing found calls it.
; WAITS: for the vertical blank, until the button is let go.
; Entry: only the high byte of the word means anything; a register handed on.
; Exit: nothing.
    %at($C06922, $C06922)
RingWaitBackUp:
    rep #$20
    jsr.w RingFrame
    and.w #$4000
    bne RingWaitBackUp
    rts

; @routine C0:692D RingClearResult
; WHAT IT DOES: Says that the menu goes on and that nothing is chosen yet.
; HOW: 1 at $1826 and $80 in each of the four bytes of the result.
; WAITS: no.
; Entry: nothing. Exit: $8080.
    %at($C0692D, $C0692D)
RingClearResult:
    rep #$20
    lda.w #$0001
    sta.w ring_stays_open
    lda.w #$8080
    sta.w menu_action
    sta.w menu_action_who
    rts

; @routine C0:693F RingWaitFrameFar
; WHAT IT DOES: Waits for the next frame, for the code of bank D0.
; HOW: A call. The entries at other widths call the wait's entry of their width.
; WAITS: for the vertical blank.
; Entry: only the high byte means anything. Exit: the same.
    %at($C0693F, $C0693F)
RingWaitFrameFar:
    jsr.w RingWaitFrame
    rtl

; @routine C0:6943 RingWaitFrame
; WHAT IT DOES: Waits for the next frame and shows the icon's name if asked to.
; HOW: Lets a blank already begun pass, so that each call is a frame of its
; own. Bit 3 of $EC is set for the interrupt. The call into bank D0
; writes the name window. At other widths it does the same, through the entry
; for 16-bit index registers.
; WAITS: for the start of the vertical blank.
; Entry: only the high byte means anything. Exit: only the high bytes mean
; anything; that of the second is 0.
    %at($C06943, $C06943)
RingWaitFrame:
    sep #$20
.L1:
    lda.w HVBJOY
    bmi .L1
.L2:
    lda.w HVBJOY
    bpl .L2
    lda.b #$08
    tsb.b blank_wanted
    jsl RingCaptionFrame
    rep #$20
    rts

; @routine C0:695A RingFrameFar
; WHAT IT DOES: Waits for the next frame and reads the pad, for the code of
; bank D0.
; HOW: A call, at either width.
; WAITS: for the vertical blank.
; Entry: a register that is handed on. Exit: that register.
    %at($C0695A, $C0695A)
RingFrameFar:
    jsr.w RingFrame
    rtl

; @routine C0:695E RingFrame
; WHAT IT DOES: Waits for the next frame and reads the pad.
; HOW: The wait, then on into the next routine. At other widths the wait's entry
; of that width.
; WAITS: for the vertical blank.
; Entry: a register that is handed on. Exit: the pad's word, twice the pad's
; number, and that register.
    %at($C0695E, $C0695E)
RingFrame:
    jsr.w RingWaitFrame

; @routine C0:6961 RingReadPad
; WHAT IT DOES: Reads the pads and keeps the one that guides the menu.
; HOW: A call reads them all; $1836 is the number of the menu's pad, and the
; words of the pads lie from $42 on.
; WAITS: no.
; Entry: a register that is handed on. Exit: the pad's word, twice the pad's
; number, and that register.
    %at($C06961, $C06961)
RingReadPad:
    rep #$30
    jsl low(MenuReadPadsDoor)
    lda.w ring_pad_number
    and.w #$00FF
    asl a
    tax
    lda.l bank0(pads_held),x
    sta.w ring_pad
    rts

; @routine C0:6977 RingLoadNewIcons
; WHAT IT DOES: Loads the icons of a new ring, spread over two frames.
; HOW: Wait, draw the icons, wait, send their colors. Entered with 8-bit index
; registers it waits through the other entry.
; WAITS: for the vertical blank, twice.
; Entry: only the high byte means anything. Exit: nothing.
    %at($C06977, $C06977)
RingLoadNewIcons:
    jsr.w RingWaitFrame
    jsl RingSendIcons
    jsr.w RingWaitFrame
    jsl RingColors
    rts
