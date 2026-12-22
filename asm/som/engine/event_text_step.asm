; The events' share of a frame: reading orders or writing text.

; @routine C2:C786 EventTextStep
; WHAT IT DOES: One frame of whatever the running event does: its next text, or the text being written.
; HOW: While the text reader works for the event ($48) it gets its turn, and when bit 0 of $1D04 is clear
; afterwards the text is over and $48 goes to 0. Otherwise, when no event runs ($D0), the bank 0 routine
; for a frame without an event is called. Two places are read and not used: the led hero's record at $D4
; and the number of the door at $010E, whose test leads to the same place either way.
; WAITS: as the text reader does.
; Entry: y handed through. Exit: y as the called routine leaves it.
    %at($C2C786, $C2C786)
EventTextStep:
    sep #$20
    rep #$10
    lda.b event_text_runs
    bne .L2
    lda.b event_state
    bne .L1
    jsl StatusDoorMessageFrame
.L1:
    rtl
.L2:
    ldx.b led_hero
    phb
    jsl TextDoorTalkFrame
    plb
    rep #$20
    lda.w door_number
    bne .L3
.L3:
    sep #$20
    lda.w text_status
    lsr a
    bcc .L4
    rtl
.L4:
    stz.b event_text_runs
    rtl
