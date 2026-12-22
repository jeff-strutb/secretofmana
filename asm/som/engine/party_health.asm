; The line at the bottom of the screen with each hero's hit points, and what is behind it.

; @routine C1:E2BC ScreenHealthClearUnled
; WHAT IT DOES: Meant to clear the status line for heroes that no player leads. Nothing calls it.
; HOW: Meant to look at each hero's record, but the loop never puts the raised offset back into the
; index, so it looks at the first hero for ever; the second time round it does so in 16 bits. It also
; runs with work RAM as its bank, where the registers the clearing writes to are not to be found.
; WAITS: it never ends.
; Entry: nothing. Exit: none.
    %at($C1E2BC, $C1E2BC)
ScreenHealthClearUnled:
    sep #$20
    rep #$10
    phb
    lda.b #$7E
    pha
    plb
    ldx.w #$0000
.L1:
    lda.w object_state,x
    beq .L2
    bmi .L2
    lda.w object_player,x
    bne .L2
    jsr.w ScreenHealthClearLine
.L2:
    rep #$20
    txa
    clc
    adc.w #$0200
    cmp.w #$0600
    bcc .L1
    plb
    rts

; @routine C1:E2E5 ScreenHealthClearLine
; WHAT IT DOES: Empties the status line in video memory.
; HOW: Three rows of 32 cells of tile 0 from $5B20.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1E2E5, $C1E2E5)
ScreenHealthClearLine:
    sep #$20
    lda.b #$80
    sta.w VMAIN
    rep #$30
    lda.w #$5B20
    sta.w VMADDL
    ldy.w #$0060
.L1:
    stz.w VMDATAL
    dey
    bne .L1
    rts

; @routine C1:E2FE ScreenHealthResetGauges
; WHAT IT DOES: Sets up the three heroes' entries of 16 bytes for the status line afresh.
; HOW: Clears $30 bytes from the last down, one word at each byte, then gives every entry its first
; tile and attributes ($2817).
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1E2FE, $C1E2FE)
ScreenHealthResetGauges:
    sep #$10
    rep #$20
    ldx.b #$2E
    lda.w #$0000
.L1:
    sta.w recharge_tiles,x
    dex
    bpl .L1
    sep #$20
    lda.b #$17
    sta.w recharge_tiles+6
    sta.w recharge_tiles+22
    sta.w recharge_tiles+38
    lda.b #$28
    sta.w recharge_tiles+7
    sta.w recharge_tiles+23
    sta.w recharge_tiles+39
    rts

; @routine C1:E326 ScreenHealthShow
; WHAT IT DOES: Writes the hit points of the heroes on the screen at the next chance.
; HOW: Waits for the vertical blank, then writes them.
; WAITS: for the vertical blank.
; Entry: a and y are only handed through. Exit: a and y as the writing left them, v its overflow.
    %at($C1E326, $C1E326)
ScreenHealthShow:
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    jsr.w ScreenAwaitBlank
    jsr.w ScreenHealthWrite
    plb
    rts

; @routine C1:E335 ScreenHealthWriteFar
; WHAT IT DOES: Writes the hit points of the heroes. Nothing calls it.
; HOW: A far door to the routine that follows.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1E335, $C1E335)
ScreenHealthWriteFar:
    jsr.w ScreenHealthWrite
    rtl

; @routine C1:E339 ScreenHealthWrite
; WHAT IT DOES: Writes "hit points / most hit points" for every hero that has a place in the status line.
; HOW: Nothing happens before the first flag of the game is set. A hero's place is a byte in his entry,
; the low byte of the address in video memory; 0 means he is not there. Only the tile numbers are
; written, so the address goes up after each low byte.
; WAITS: no; the caller sees to the vertical blank.
; Entry: a, y and v are handed back where no hero is shown. Exit: a's high byte that of the last value
; read, y the rest of it by ten, v bit 6 of the flag at $0008.
    %at($C1E339, $C1E339)
ScreenHealthWrite:
    sep #$20
    lda.l event_flags
    bne .L1
    rts
.L1:
    rep #$10
    stz.w VMAIN
    lda.w status_line_place
    beq .L2
    ldx.w #$0000
    jsr.w ScreenHealthWriteHero
.L2:
    lda.w recharge_tiles+21
    beq .L3
    ldx.w #$0200
    jsr.w ScreenHealthWriteHero
.L3:
    lda.w recharge_tiles+37
    beq .L4
    ldx.w #$0400
    jsr.w ScreenHealthWriteHero
.L4:
    rts

; @routine C1:E369 ScreenHealthWriteHero
; WHAT IT DOES: Writes one hero's hit points, a stroke and his most hit points.
; HOW: $0008 is 0 for the first number, whose blanks stand in front, and $FF for the second, whose
; blanks are counted in $0009 and put behind it.
; WAITS: no.
; Entry: a the place in the status line, x the hero's record. Exit: a's high byte that of the most hit
; points, y that number by ten, v set.
    %at($C1E369, $C1E369)
ScreenHealthWriteHero:
    rep #$20
    stz.b scratch_i
    and.w #$00FF
    ora.w #$5B00
    sec
    sbc.w #$0020
    sta.w VMADDL
    lda.l object_hit_points,x
    jsr.w ScreenHealthNumber
    lda.b #$12
    sta.w VMDATAL
    dec.b scratch_i
    stz.b scratch_i+1
    rep #$20
    lda.l object_hit_points_most,x

; @routine C1:E390 ScreenHealthNumber
; WHAT IT DOES: Writes a number of up to three digits into the status line.
; HOW: Divides by ten twice. Zeros in front are blanks, put in front of a first number ($0008 = 0) or
; behind a second one ($0008 = $FF), so that both stand close to the stroke. $0000 is not 0 once a
; digit was shown.
; WAITS: no.
; Entry: a the number. Exit: y the number by ten, v bit 6 of $0008.
    %at($C1E390, $C1E390)
ScreenHealthNumber:
    tay
    sep #$20
    jsr.w ScreenDivideByTen
    sta.b scratch_b
    stz.b scratch_a
    ldy.w RDDIVL
    jsr.w ScreenDivideByTen
    sta.b scratch_c
    lda.w RDDIVL
    bne .L2
    bit.b scratch_i
    bpl .L1
    inc.b scratch_i+1
    bra .L3
.L1:
    lda.b #$13
    sta.w VMDATAL
    bra .L3
.L2:
    clc
    adc.b #$08
    sta.w VMDATAL
    dec.b scratch_a
.L3:
    lda.b scratch_c
    bne .L5
    bit.b scratch_a
    bmi .L5
    bit.b scratch_i
    bpl .L4
    inc.b scratch_i+1
    bra .L6
.L4:
    lda.b #$13
    sta.w VMDATAL
    bra .L6
.L5:
    clc
    adc.b #$08
    sta.w VMDATAL
    dec.b scratch_a
.L6:
    lda.b scratch_b
    clc
    adc.b #$08
    sta.w VMDATAL
    bit.b scratch_i
    bpl .L7
    lda.b #$13
    dec.b scratch_i+1
    bmi .L7
    sta.w VMDATAL
    dec.b scratch_i+1
    bmi .L7
    sta.w VMDATAL
.L7:
    rts

; @routine C1:E3FA ScreenDivideByTen
; WHAT IT DOES: Divides a number by ten.
; HOW: The hardware divider, with eight idle steps for it to finish.
; WAITS: no.
; Entry: y the number. Exit: a the rest; the quotient stays in the divider's register.
    %at($C1E3FA, $C1E3FA)
ScreenDivideByTen:
    sty.w WRDIVL
    lda.b #$0A
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDMPYL
    rts
