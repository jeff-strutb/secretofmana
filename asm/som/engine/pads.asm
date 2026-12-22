; The pads: reading them once a frame, and turning the buttons round to each player's liking.

; @routine C0:939F ScreenReadPadsFar
; WHAT IT DOES: Reads the pads for code in other banks.
; HOW: Sets the direct page and the data bank to 0 for the time of the call.
; WAITS: as reading the pads does.
; Entry: y only handed on. Exit: as from reading the pads.
    %at($C0939F, $C0939F)
ScreenReadPadsFar:
    php
    phd
    phb
    rep #$20
    lda.w #$0000
    tcd
    sep #$20
    pha
    plb
    jsr.w ScreenReadPads
    plb
    pld
    plp
    rts

; @routine C0:93B3 BootRestartFromPads
; WHAT IT DOES: Starts the game again after L, R, Start and Select were held together.
; HOW: Goes to the program's start and does not come back.
; WAITS: no.
; Entry: nothing. Exit: does not return.
    %at($C093B3, $C093B3)
BootRestartFromPads:
    clc
    jsl SpriteDoorRestartFirst

; @routine C0:93B9 ScreenReadPads
; WHAT IT DOES: Reads the three pads and notes which buttons have newly been pressed.
; HOW: The words are at $42, $44 and $46. One with any of its four lowest bits
; set comes from no pad and is emptied. L, R, Start and Select held on any of
; them start the game again. The buttons are turned round to each player's
; setup, packed to a byte a pad, compared with the frame before at $E9, and
; the new ones added to $CC, where they stay until somebody takes them.
; WAITS: no, except where taking a third player out of the game does.
; Entry: y only handed back. Exit: a the packed third pad with the high byte of
; its word as it was read; y as it was left by the steps before.
    %at($C093B9, $C093B9)
ScreenReadPads:
    sep #$20
    jsr.w ScreenFetchPads
    rep #$20
    lda.b pads_held
    bit.w #$000F
    beq .L1
    stz.b pads_held
.L1:
    cmp.w #$3030
    beq BootRestartFromPads
    lda.b pads_held+2
    bit.w #$000F
    beq .L2
    stz.b pads_held+2
.L2:
    cmp.w #$3030
    beq BootRestartFromPads
    lda.b pads_held+4
    bit.w #$000F
    beq .L3
    stz.b pads_held+4
.L3:
    cmp.w #$3030
    beq BootRestartFromPads
    jsr.w ScreenTurnPads
    lda.b pads_held+5
    lsr a
    lsr a
    lsr a
    lsr a
    ora.b pads_held+4
    sta.b scratch_c
    lda.b pads_held+3
    lsr a
    lsr a
    lsr a
    lsr a
    ora.b pads_held+2
    sta.b scratch_b
    lda.b pads_held+1
    lsr a
    lsr a
    lsr a
    lsr a
    ora.b pads_held
    sta.b scratch_a
    eor.b pads_held_before
    and.b scratch_a
    ora.b pads_pressed
    sta.b pads_pressed
    lda.b scratch_b
    eor.b pads_held_before+1
    and.b scratch_b
    ora.b pads_pressed+1
    sta.b pads_pressed+1
    lda.b scratch_c
    eor.b pads_held_before+2
    and.b scratch_c
    ora.b pads_pressed+2
    sta.b pads_pressed+2
    lda.b scratch_a
    sta.b pads_held_before
    lda.b scratch_b
    sta.b pads_held_before+1
    lda.b scratch_c
    sta.b pads_held_before+2
    rts

; @routine C0:9434 ScreenTurnPads
; WHAT IT DOES: Turns the buttons of the three pads round to their players' setups.
; HOW: The setups are at $EE to $F0; 0 leaves a pad as it is, and so does a pad
; with nothing held.
; WAITS: no.
; Entry: y only handed back. Exit: y the low byte of the last pad turned, or as
; given.
    %at($C09434, $C09434)
ScreenTurnPads:
    sep #$30
    ldx.b pad_layouts
    beq .L1
    lda.b pads_held+1
    ora.b pads_held
    beq .L1
    lda.b pads_held+1
    ldy.b pads_held
    jsr.w ScreenTurnPad
    sta.b pads_held+1
    sty.b pads_held
.L1:
    ldx.b pad_layouts+1
    beq .L2
    lda.b pads_held+3
    ora.b pads_held+2
    beq .L2
    lda.b pads_held+3
    ldy.b pads_held+2
    jsr.w ScreenTurnPad
    sta.b pads_held+3
    sty.b pads_held+2
.L2:
    ldx.b pad_layouts+2
    beq .L3
    lda.b pads_held+5
    ora.b pads_held+4
    beq .L3
    lda.b pads_held+5
    ldy.b pads_held+4
    jsr.w ScreenTurnPad
    sta.b pads_held+5
    sty.b pads_held+4
.L3:
    rts

; @routine C0:9476 ScreenTurnPad
; WHAT IT DOES: Exchanges buttons of one pad as a setup asks.
; HOW: The setup's bits stand for pairs that change places, one after the other:
; B with A, Y with X, B with Y, A with X, B with X, Y with A, left with right,
; up with down. A pair is exchanged by turning both bits over, if only one of
; them is set. The directions are turned over if either is held, so both held
; at once come out as neither.
; WAITS: no.
; Entry: a the pad's high byte, y its low byte, x the setup. Exit: a and y the
; two bytes turned round.
    %at($C09476, $C09476)
ScreenTurnPad:
    sta.b scratch_c
    txa
    and.b #$C0
    beq .L1
    sta.b scratch_d
    tya
    eor.b scratch_c
    and.b scratch_d
    sta.b scratch_d
    eor.b scratch_c
    sta.b scratch_c
    tya
    eor.b scratch_d
    tay
.L1:
    txa
    and.b #$30
    beq .L4
    bit.b #$20
    beq .L3
    lda.b scratch_c
    and.b #$C0
    beq .L2
    cmp.b #$C0
    beq .L2
    lda.b scratch_c
    eor.b #$C0
    sta.b scratch_c
.L2:
    txa
    bit.b #$10
    beq .L4
.L3:
    tya
    and.b #$C0
    beq .L4
    cmp.b #$C0
    beq .L4
    tya
    eor.b #$C0
    tay
.L4:
    txa
    and.b #$0C
    beq .L11
    bit.b #$08
    beq .L8
    tya
    bit.b #$40
    beq .L5
    bit.b scratch_c
    bmi .L7
    bpl .L6
.L5:
    bit.b scratch_c
    bpl .L7
.L6:
    lda.b scratch_c
    eor.b #$80
    sta.b scratch_c
    tya
    eor.b #$40
    tay
.L7:
    txa
    bit.b #$04
    beq .L11
.L8:
    lda.b scratch_c
    bit.b #$40
    beq .L9
    tya
    bmi .L11
    bpl .L10
.L9:
    tya
    bpl .L11
.L10:
    lda.b scratch_c
    eor.b #$40
    sta.b scratch_c
    tya
    eor.b #$80
    tay
.L11:
    txa
    and.b #$03
    beq .L13
    lsr a
    bcc .L12
    lda.b scratch_c
    bit.b #$03
    beq .L12
    eor.b #$03
    sta.b scratch_c
.L12:
    txa
    bit.b #$02
    beq .L13
    lda.b scratch_c
    bit.b #$0C
    beq .L13
    eor.b #$0C
    sta.b scratch_c
.L13:
    lda.b scratch_c
    rts

; @routine C0:951C ScreenFetchPads
; WHAT IT DOES: Gets the words of the pads, and takes the third player out of the game
; when there is no adapter for a third pad.
; HOW: Without the adapter a third player at $DB is dropped: his place is
; emptied and two bytes in his hero's record ($2C and $8C) are cleared. If the
; other two places are empty as well, the same is done as when the first
; player presses Start.
; WAITS: only where the call made for the first player does.
; Entry: y only handed on. Exit: y as the calls left it.
    %at($C0951C, $C0951C)
ScreenFetchPads:
    php
    jsl ScreenFetchPadWords
    plp
    and.b #$FF
    beq .L2
.L1:
    rts
.L2:
    lda.b player_hero_bits+2
    beq .L1
    stz.b player_hero_bits+2
    and.b #$06
    xba
    phb
    lda.b #$7E
    pha
    plb
    rep #$10
    lda.b #$00
    tax
    stz.w object_player,x
    stz.w object_player_waits,x
    plb
    lda.b player_hero_bits+1
    ora.b player_hero_bits
    bne .L1
    sep #$30
    ldx.b #$00
    jsl low(PartyJoinOrLeaveFar)
    rts
