; Whether something is there at this point of the story.

; @routine C2:C757 EventFlagInRange
; WHAT IT DOES: Tells whether an object of the map's table is allowed by the value of an event flag.
; HOW: The first byte of the entry at $C808 is the number of the flag, the second holds the lowest value
; in its high four bits and the highest in its low four. The value and both limits are left at $0000 to
; $0002.
; WAITS: no.
; Entry: the entry's offset. Exit: the flag's value, c when it lies between the limits, both included.
    %at($C2C757, $C2C757)
EventFlagInRange:
    sep #$20
    lda.b #$00
    xba
    lda.w place_table+8,y
    phx
    tax
    lda.w event_flags,x
    plx
    sta.b scratch_a
    lda.w place_table+9,y
    pha
    and.b #$0F
    sta.b scratch_b
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_c
    lda.b scratch_a
    cmp.b scratch_c
    bcc .L2
    cmp.b scratch_b
    beq .L1
    bcs .L2
.L1:
    sec
    rtl
.L2:
    clc
    rtl
