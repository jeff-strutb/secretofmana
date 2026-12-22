; Waiting for the picture in the show of Flammie's coming, which runs without interrupts.

; @routine C6:459C FlightFlammieWaitFrame
; WHAT IT DOES: Waits for the start of the next vertical blank.
; HOW: If a blank is on, lets it pass first.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C6459C, $C6459C)
FlightFlammieWaitFrame:
    lda.b #$80
.L1:
    bit.w HVBJOY
    bne .L1
.L2:
    bit.w HVBJOY
    beq .L2
    rts

; @routine C6:45A9 FlightFlammieWaitColors
; WHAT IT DOES: Waits for the start of the next vertical blank, before the colors are sent.
; HOW: The same as the routine at C6:459C.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C645A9, $C645A9)
FlightFlammieWaitColors:
    lda.l HVBJOY
    bit.b #$80
    bne FlightFlammieWaitColors
.L1:
    lda.l HVBJOY
    bit.b #$80
    beq .L1
    rts
