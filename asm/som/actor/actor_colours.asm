; Orders that change an actor's palettes: loading, recolouring, turning and flashing.

; @routine C2:10D2 ActorColourOrder
; WHAT IT DOES: Carries out one order for an actor's palettes.
; HOW: $80 loads each of the actor's palettes again with the set noted for it at $033F; $B0 puts other
; colours in the first half of each. Both then clear the order. $B4, $C0 and $C1 have routines of their own.
; Any other order does nothing.
; WAITS: no.
; Entry: order, the order in the low byte and its number in the high byte; self, the actor's record;
; order_at, the record plus the offset of the order (0 or 2). Exit: the actor's record.
    %at($C210D2, $C210A7)
ActorColourOrder:
    cmp.b #$80
    bne .L1
    jmp.w .L6
.L1:
    cmp.b #$B0
    bne .L2
    jmp.w .L9
.L2:
    cmp.b #$B4
    bne .L3
    jmp.w ActorTurnColours
.L3:
    cmp.b #$C0
    bne .L4
    jmp.w ActorColourFlashStart
.L4:
    cmp.b #$C1
    bne .L5
    jmp.w ActorColourFlashEnd
.L5:
    rts
.L6:
    phy
.L7:
    lda.w actor_palettes,x
    beq .L8
    rep #$20
    phx
    and.w #$00FF
    tax
    lda.w colour_row_palettes,x
    and.w #$00FF
    jsr.w EffectColorsSet
    plx
    sep #$20
    inx
    txa
    and.b #$04
    beq .L7
.L8:
    plx
    stz.w actor_colour_order,x
    ldx.b actor_now
    rts
.L9:
    phy
    xba
    sta.b multiply_a
.L10:
    lda.w actor_palettes,x
    beq .L11
    jsr.w ActorRecolourPalette
    inx
    txa
    and.b #$04
    beq .L10
.L11:
    plx
    stz.w actor_colour_order,x
    ldx.b actor_now
    rts

; @routine C2:1135 ActorRecolourPalette
; WHAT IT DOES: Puts seven other colours into one sprite palette, from its second colour on.
; HOW: The colours lie in bank C8 from $1000, 30 bytes a set. The set number is multiplied as 32 times less
; 2 times; that subtraction starts with a borrow, which the addition after it gives back through the carry.
; For set 0 nothing is given back, and the colours are read from $0FFF, one byte early.
; WAITS: no.
; Entry: palette, its number; multiply_a the set. Exit: nothing.
    %at($C21135, $C2110A)
ActorRecolourPalette:
    phx
    sta.b multiply_b
    lda.b #$C8
    sta.b actor_script+2
    rep #$20
    lda.b multiply_b
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda.b multiply_a
    and.w #$00FF
    asl a
    sta.b multiply_b
    asl a
    asl a
    asl a
    asl a
    sbc.b multiply_b
    adc.w #$1000
    sta.b actor_script
    ldy.w #$0000
.L1:
    lda.b [actor_script],y
    sta.w screen_palettes+2,x
    inx
    inx
    iny
    iny
    cpy.w #$000E
    bne .L1
    sep #$20
    plx
    rts

; @routine C2:1171 ActorTurnColours
; WHAT IT DOES: Turns a run of colours by one place in each of the actor's palettes.
; HOW: Goes through the list of palettes; the order stays, so it goes on every frame.
; WAITS: no.
; Entry: order, whose high byte is the run: first colour in the high digit, last in the low one; self, the
; actor's record. Exit: the actor's record.
    %at($C21171, $C21146)
ActorTurnColours:
    xba
    sta.b multiply_a
.L1:
    lda.w actor_palettes,x
    beq .L2
    phx
    jsr.w ActorTurnPalette
    plx
    inx
    txa
    and.b #$04
    beq .L1
.L2:
    ldx.b actor_now
    rts

; @routine C2:1187 ActorTurnPalette
; WHAT IT DOES: Turns a run of colours in one palette: each moves up a place, the last becomes the first.
; HOW: Keeps the last colour aside and copies downwards from the end until the first place is reached. The
; first must be below the last, or the loop runs on through memory until it meets it.
; WAITS: no.
; Entry: palette, its number; multiply_a the run, first colour in the high digit and last in the low one.
; Exit: nothing.
    %at($C21187, $C2115C)
ActorTurnPalette:
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b product_low
    lda.b multiply_a
    and.w #$00F0
    lsr a
    lsr a
    lsr a
    adc.b product_low
    sta.b remainder
    lda.b multiply_a
    and.w #$000F
    asl a
    adc.b product_low
    tay
    sec
    sbc.w #$0002
    tax
    lda.w screen_palettes,y
    sta.b actor_scratch_1
.L1:
    lda.w screen_palettes,x
    sta.w screen_palettes,y
    txy
    dex
    dex
    cpy.b remainder
    bne .L1
    lda.b actor_scratch_1
    sta.w screen_palettes,y
    sep #$20
    rts

; @routine C2:11C7 ActorColourFlashStart
; WHAT IT DOES: Shows an actor in the colours of palette set 1 for a frame, as when it is hit.
; HOW: Loads set 1 into each of its palettes without noting it as theirs, and leaves the order $C1, which
; brings the old colours back.
; WAITS: no.
; Entry: self, the actor's record; order_at, the record plus the offset of the order. Exit: the actor's
; record.
    %at($C211C7, $C2119C)
ActorColourFlashStart:
    phy
.L1:
    lda.w actor_palettes,x
    beq .L2
    rep #$20
    phx
    and.w #$00FF
    tax
    lda.w #$0001
    jsr.w EffectColorsCopy
    plx
    sep #$20
    inx
    txa
    and.b #$04
    beq .L1
.L2:
    plx
    lda.b #$C1
    sta.w actor_colour_order,x
    ldx.b actor_now
    rts

; @routine C2:11EC ActorColourFlashEnd
; WHAT IT DOES: Ends a flash: the actor's own palettes are to be loaded again at the next turn.
; HOW: Writes the order $80 in the record's first order, also when the flash came from its second.
; WAITS: no.
; Entry: nothing. Exit: the actor's record.
    %at($C211EC, $C211C1)
ActorColourFlashEnd:
    ldx.b actor_now
    lda.b #$80
    sta.w actor_colour_order,x
    rts
