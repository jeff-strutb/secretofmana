; The moving colours of an object: starting and stopping them.

; @routine C1:C9F1 ObjectColoursStopSpecial
; WHAT IT DOES: Ends the special movement of an object's colours, if one runs.
; HOW: With bit 3 of the flags set, only that bit is left and row $8D of the
; colour table is put into the object's palette.
; WAITS: no.
; Entry: the record's offset. Exit: nothing.
    %at($C1C9F1, $C1C9F1)
ObjectColoursStopSpecial:
    lda.w palette_cycle_flags,x
    bit.b #$08
    bne .L1
    rtl
.L1:
    lda.b #$8D
    sta.b scratch_m
    lda.b #$08
    sta.w palette_cycle_flags,x
    bra ObjectColoursPutRow

; @routine C1:CA04 ObjectColoursMarkHero
; WHAT IT DOES: Starts the moving colours that mark a hero, or puts the plain ones back.
; HOW: Without carry each of the three heroes gets three rows of the colour
; table, from $57, $5A or $5D, and the first of them at once. With carry a
; hero's movement is stopped if it is the special one; records past the heroes
; are left alone.
; WAITS: no.
; Entry: the record's offset; carry to stop; A, Y and overflow go through.
; Exit: A, Y and overflow as the palette routines leave them.
    %at($C1CA04, $C1CA04)
ObjectColoursMarkHero:
    bcc .L3
    cpx.w #$0600
    bcs .L2
    lda.w palette_cycle_flags,x
    bit.b #$08
    beq .L1
    jsr.w ObjectRestoreColours
.L1:
    sep #$20
.L2:
    rtl
.L3:
    lda.b #$57
    cpx.w #$0000
    beq .L4
    lda.b #$5A
    cpx.w #$0200
    beq .L4
    lda.b #$5D
.L4:
    sta.b scratch_m
    lda.b #$CD
    pha
    and.b #$03
    inc a
    clc
    adc.b scratch_m
    sta.w palette_cycle_last,x
    lda.b scratch_m
    sta.w palette_cycle_first,x
    inc a
    sta.w palette_cycle_now,x
    pla
    and.b #$04
    lsr a
    lsr a
    ora.b #$88
    sta.w palette_cycle_flags,x

; @routine C1:CA49 ObjectColoursPutRow
; WHAT IT DOES: Puts one row of the colour table into an object's palette.
; HOW: Calls the copying and makes the accumulator narrow again.
; WAITS: no.
; Entry: the record's offset, $0C the row. Exit: A, Y and overflow as the copying leaves them.
    %at($C1CA49, $C1CA49)
ObjectColoursPutRow:
    jsr.w ObjectShowColourSet
    sep #$20
    rtl

; @routine C1:CB12 ObjectColoursOrder
; WHAT IT DOES: Carries out an order for an object's colours, for callers in other banks.
; HOW: Sets the direct page and the data bank to those of the engine, keeps the
; order's number at $0C and calls one of two routines, below $B0 or from there on.
; WAITS: no.
; Entry: the number in the low byte, the order in the high one; the record's
; offset. Exit: A as the order leaves it.
    %at($C1CB12, $C1CB12)
ObjectColoursOrder:
    php
    phd
    phb
    rep #$20
    pha
    lda.w #$0000
    tcd
    sep #$20
    lda.b #$7E
    pha
    plb
    pla
    sta.b scratch_m
    pla
    cmp.b #$B0
    bcs .L1
    jsl low(ObjectDoShortOrder)
    bra .L2
.L1:
    jsl low(ObjectDoPairOrder)
.L2:
    plb
    pld
    plp
    rtl
