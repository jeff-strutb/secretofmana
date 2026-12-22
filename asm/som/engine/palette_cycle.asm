; Moving colours: objects that glow or shimmer.

; @routine C0:ED08 EffectCyclePalette
; WHAT IT DOES: Moves the colours of an object's whole palette one step on,
; every fourth frame.
; HOW: The record has flags at $100, the first and last row at $101 and $102
; and the row now at $103. The rows are palettes of 15 colours at C8:1000. With
; bit 5 of the flags the colours already in the palette turn round instead,
; between two places counted from colour 0.
; WAITS: no.
; Entry: a the flags, x the record's offset, y only handed back. Exit: y the
; place after the last colour written, or as given.
    %at($C0ED08, $C0ED08)
EffectCyclePalette:
    sep #$20
    sta.b scratch_a
    lda.b frame_counter
    and.b #$03
    beq .L1
    rts
.L1:
    lda.b scratch_a
    bit.b #$20
    beq .L2
    lda.w palette_cycle_now,x
    xba
    lda.w palette_cycle_first,x
    ldy.w object_colours_at,x
    dey
    dey
    brl EffectRotateColours
.L2:
    bit.b #$40
    bne .L5
    lda.w palette_cycle_now,x
    cmp.w palette_cycle_last,x
    bcc .L4
    lsr.b scratch_a
    bcs .L3
    lda.w palette_cycle_first,x
    sta.w palette_cycle_now,x
    bra .L8
.L3:
    dec a
    sta.w palette_cycle_now,x
    pha
    lda.w palette_cycle_flags,x
    eor.b #$40
    sta.w palette_cycle_flags,x
    pla
    bra .L8
.L4:
    inc a
    sta.w palette_cycle_now,x
    bra .L8
.L5:
    lda.w palette_cycle_now,x
    cmp.w palette_cycle_first,x
    beq .L6
    bcs .L7
.L6:
    inc a
    sta.w palette_cycle_now,x
    pha
    lda.w palette_cycle_flags,x
    eor.b #$40
    sta.w palette_cycle_flags,x
    pla
    bra .L8
.L7:
    dec a
    sta.w palette_cycle_now,x
.L8:
    ldy.w object_colours_at,x
    sta.l WRMPYA
    lda.b #$1E
    sta.l WRMPYB
    lda.b #$C8
    sta.b scratch_p
    rep #$20
    lda.w #$1000
    clc
    adc.l RDMPYL
    sta.b scratch_n
    lda.w #$000F
    sta.b scratch_k
.L9:
    lda.b [scratch_n]
    sta.w sprite_palettes,y
    inc.b scratch_n
    inc.b scratch_n
    iny
    iny
    dec.b scratch_k
    bne .L9
    sep #$20
    rts

; @routine C0:EDA8 EffectRotateColours
; WHAT IT DOES: Turns a stretch of colours round by one place.
; HOW: Every colour takes the next one's value and the last takes the first
; one's. A stretch of only one colour changes places with the colour after it.
; WAITS: no.
; Entry: a the first colour in the low byte and the last in the high byte, 0
; to 15; y the palette's place at $0700. Exit: y the last colour's place.
    %at($C0EDA8, $C0EDA8)
EffectRotateColours:
    sty.b scratch_o
    rep #$20
    pha
    and.w #$000F
    asl a
    clc
    adc.b scratch_o
    tay
    pla
    xba
    and.w #$000F
    asl a
    clc
    adc.b scratch_o
    sta.b scratch_o
    lda.w sprite_palettes,y
    pha
.L1:
    lda.w sprite_palettes+2,y
    sta.w sprite_palettes,y
    iny
    iny
    cpy.b scratch_o
    bcc .L1
    pla
    sta.w sprite_palettes,y
    sep #$20
    rts

; @routine C0:EDD7 EffectCyclePart
; WHAT IT DOES: Moves a few colours of an object's palette one step on, at a
; speed of their own.
; HOW: As the cycle of a whole palette, with the flags and rows from $104 on,
; rows of 5 colours at D1:F600 and the place in $FA of the record. The high
; digit of $47 is the number of frames to let pass, the low digit counts them
; and is filled from the high one again.
; WAITS: no.
; Entry: a the flags, x the record's offset, y only handed back. Exit: y the
; place after the last colour written, or as given.
    %at($C0EDD7, $C0EDD7)
EffectCyclePart:
    sep #$20
    sta.b scratch_a
    lda.w object_colour_pace,x
    bit.b #$F0
    beq .L2
    pha
    and.b #$0F
    dec a
    bmi .L1
    pla
    dec a
    sta.w object_colour_pace,x
    rts
.L1:
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    ora.w object_colour_pace,x
    sta.w object_colour_pace,x
.L2:
    lda.b scratch_a
    bit.b #$20
    beq .L3
    lda.w part_cycle_now,x
    xba
    lda.w part_cycle_first,x
    ldy.w object_few_colours_at,x
    brl EffectRotateColours
.L3:
    bit.b #$40
    bne .L6
    lda.w part_cycle_now,x
    cmp.w part_cycle_last,x
    bcc .L5
    lsr.b scratch_a
    bcs .L4
    lda.w part_cycle_first,x
    sta.w part_cycle_now,x
    bra .L9
.L4:
    dec a
    sta.w part_cycle_now,x
    pha
    lda.w part_cycle_flags,x
    eor.b #$40
    sta.w part_cycle_flags,x
    pla
    bra .L9
.L5:
    inc a
    sta.w part_cycle_now,x
    bra .L9
.L6:
    lda.w part_cycle_now,x
    cmp.w part_cycle_first,x
    beq .L7
    bcs .L8
.L7:
    inc a
    sta.w part_cycle_now,x
    pha
    lda.w part_cycle_flags,x
    eor.b #$40
    sta.w part_cycle_flags,x
    pla
    bra .L9
.L8:
    dec a
    sta.w part_cycle_now,x
.L9:
    ldy.w object_few_colours_at,x
    sta.l WRMPYA
    lda.b #$0A
    sta.l WRMPYB
    lda.b #$D1
    sta.b scratch_p
    rep #$20
    lda.w #$F600
    clc
    adc.l RDMPYL
    sta.b scratch_n
    lda.w #$0005
    sta.b scratch_k
.L10:
    lda.b [scratch_n]
    sta.w sprite_palettes,y
    inc.b scratch_n
    inc.b scratch_n
    iny
    iny
    dec.b scratch_k
    bne .L10
    sep #$20
    rts
