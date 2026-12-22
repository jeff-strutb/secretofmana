; Event orders for the game's flags: setting them, counting them and choosing by them.

; @routine C1:EC46 EventOrderFlagUp
; WHAT IT DOES: Event order $29: counts a flag up by one, at most to 15.
; HOW: The byte behind the order is the flag. The first flag, the beginning of the game, is special:
; while it is 0 and bit 7 of $ED is clear, that bit is set, the presses are forgotten and the flag stays
; 0; with the bit set the flag becomes 1, the game's data are made ready and the status line is shown.
; WAITS: for the vertical blank when the status line is shown.
; Entry: y handed through. Exit: nothing.
    %at($C1EC46, $C1EC46)
EventOrderFlagUp:
    ldx.b scratch_f
    beq .L3
    lda.w event_flags,x
.L1:
    inc a
    and.b #$0F
    bne .L2
    lda.b #$0F
.L2:
    sta.b scratch_a
    bra EventSetFlagAndRun
.L3:
    lda.w event_flags,x
    bne .L1
    lda.b map_has_fights
    bmi .L4
    eor.b #$80
    sta.b map_has_fights
    stz.b pads_pressed
    stz.b pads_pressed+1
    stz.b pads_pressed+2
    stz.b scratch_a
    bra EventSetFlagAndRun
.L4:
    inc.w event_flags,x
    rep #$20
    inc.b event_pointer
    inc.b event_pointer
    jsl low(EffectLightRing)
    jmp.w ScreenHealthRebuildShown

; @routine C1:EC7F EventOrderFlagDown
; WHAT IT DOES: Event order $2A: counts a flag down by one, at least to 0.
; HOW: The byte behind the order is the flag.
; WAITS: no.
; Entry: y handed through. Exit: nothing.
    %at($C1EC7F, $C1EC7F)
EventOrderFlagDown:
    ldx.b scratch_f
    lda.w event_flags,x
    and.b #$0F
    dec a
    bpl .L1
    lda.b #$00
.L1:
    sta.b scratch_a

; @routine C1:EC8D EventSetFlagAndRun
; WHAT IT DOES: Gives a flag a new value and goes on with the event.
; HOW: The high four bits of the flag's byte stay. The order is two bytes long.
; WAITS: no.
; Entry: x the flag, y handed through, $0000 the value. Exit: nothing.
    %at($C1EC8D, $C1EC8D)
EventSetFlagAndRun:
    lda.w event_flags,x
    and.b #$F0
    ora.b scratch_a
    sta.w event_flags,x
    rep #$20
    inc.b event_pointer
    inc.b event_pointer
    brl EventRun

; @routine C1:EE8C EventOrderFlagSet
; WHAT IT DOES: Event order $30: gives a flag a value.
; HOW: The flag and the value stand behind the order. The high four bits of the flag's byte stay. The
; event's turn ends.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EE8C, $C1EE8C)
EventOrderFlagSet:
    ldy.b #$02
    lda.b [event_pointer],y
    sta.b scratch_a
    ldx.b scratch_f
    lda.w event_flags,x
    and.b #$F0
    ora.b scratch_a
    sta.w event_flags,x
    rep #$20
    lda.b event_pointer
    clc
    adc.w #$0003
    sta.b event_pointer
    rts

; @routine C1:F140 EventOrderIfFlag
; WHAT IT DOES: Event order $42: does the next order only if a flag lies in a span.
; HOW: The flag and one byte with the least value (high digit) and the greatest (low digit) stand behind
; the order. Outside the span two bytes more are passed. The whole byte of the flag is compared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F140, $C1F140)
EventOrderIfFlag:
    ldy.b #$02
    lda.b [event_pointer],y
    sta.b scratch_b
    and.b #$0F
    sta.b scratch_a
    lda.b scratch_b
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_b
    ldx.b scratch_f
    rep #$10
    ldy.b event_pointer
    iny
    iny
    iny
    lda.w event_flags,x
    cmp.b scratch_b
    bcc .L1
    cmp.b scratch_a
    beq .L2
    bcc .L2
.L1:
    iny
    iny
.L2:
    sty.b event_pointer
    brl EventRun

; @routine C1:F16F EventOrderFlagBits
; WHAT IT DOES: Event order $43: works on a flag with a number and looks at the result.
; HOW: The first byte behind the order is the way and the number, the second the flag; the common
; routine does the rest.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F16F, $C1F16F)
EventOrderFlagBits:
    ldy.b #$02
    lda.b [event_pointer],y
    sta.b scratch_e

; @routine C1:F175 EventFlagBits
; WHAT IT DOES: Joins a flag's value and a number, and goes on with the event only if the result is not 0.
; HOW: The way is in the high digit: bit 4 or else bit 5 sets the number's bits, else bit 6 turns them
; over, else the value stays; bit 7 puts the result back into the flag. The first two do the same. With
; a result of 0 the order is not passed, so it is done again in every frame until something else changes
; the flag.
; WAITS: no; it looks once a frame.
; Entry: y handed through, $0004 the flag, $0005 the way and the number. Exit: nothing.
    %at($C1F175, $C1F175)
EventFlagBits:
    ldx.b scratch_e
    lda.w event_flags,x
    and.b #$0F
    sta.b scratch_c
    lda.b scratch_f
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    bcs .L2
    lsr a
    bcs .L1
    lsr a
    bcc .L4
    lda.b scratch_f
    eor.b scratch_c
    bra .L3
.L1:
    lda.b scratch_f
    ora.b scratch_c
    bra .L3
.L2:
    lda.b scratch_f
    ora.b scratch_c
.L3:
    and.b #$0F
    sta.b scratch_c
.L4:
    lda.b scratch_f
    bpl .L5
    lda.w event_flags,x
    and.b #$F0
    ora.b scratch_c
    sta.w event_flags,x
.L5:
    lda.b scratch_c
    beq .L6
    rep #$20
    lda.b event_pointer
    clc
    adc.w #$0003
    bra EventGoOnAt
.L6:
    rts

; @routine C1:F1BE EventPassFive
; WHAT IT DOES: Passes an order of five bytes and goes on. Nothing calls it.
; HOW: Runs into the next routine.
; WAITS: no.
; Entry: y handed through. Exit: nothing.
    %at($C1F1BE, $C1F1BE)
EventPassFive:
    rep #$20
    lda.b event_pointer
    clc
    adc.w #$0005

; @routine C1:F1C6 EventGoOnAt
; WHAT IT DOES: Goes on with the event at another place in the same bank.
; HOW: Sets the pointer and runs the next order.
; WAITS: no.
; Entry: a the place, y handed through. Exit: nothing.
    %at($C1F1C6, $C1F1C6)
EventGoOnAt:
    sta.b event_pointer
    brl EventRun

; @routine C1:F1CF EventOrderTwoFlags
; WHAT IT DOES: Event order $48: works on a flag with the value of another flag.
; HOW: Behind the order stand the way, the flag and the other flag. Its value takes the number's place,
; the pointer is counted up by one for the longer order, and the routine for one flag does the rest. If
; that ends with 0 the pointer is left one byte too far.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F1CF, $C1F1CF)
EventOrderTwoFlags:
    ldy.b #$02
    lda.b [event_pointer],y
    sta.b scratch_e
    iny
    lda.b [event_pointer],y
    tax
    lda.b scratch_f
    and.b #$F0
    sta.b scratch_f
    lda.w event_flags,x
    and.b #$0F
    ora.b scratch_f
    sta.b scratch_f
    rep #$20
    inc.b event_pointer
    sep #$20
    brl EventFlagBits
