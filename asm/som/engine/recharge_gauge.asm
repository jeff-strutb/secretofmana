; The number that shows how far a hero's strength has come back after a blow.

; @routine C0:EBB6 StatusRechargeStep
; WHAT IT DOES: Shows how far a hero's weapon has recharged, from 0 to 100 with
; its sign, and takes the number away a while after it is full.
; HOW: The hero's row of seven bytes at $0A50 takes tile numbers. While the
; counter runs, each hero's number is redrawn in one frame of four: the counter
; times 100, divided by the time it started from, which is half of 100 less
; the figure at $189, plus 50; the digits are what that leaves of 100. The two
; colours of the number go to one of two palettes by bit 5 of $1D04. A hero the
; player leads whose colours do not move yet gets them set moving. When the
; counter is at 0 it is held there, one round after another, while the high
; digit of $63 counts to 16; at 4 another routine is called, and at the end
; the row is cleared.
; WAITS: no.
; Entry: a the counter, x the record's offset. Exit: y the place in the row
; table, or half of it, or what the colour routine leaves.
    %at($C0EBB6, $C0EBB6)
StatusRechargeStep:
    pha
    rep #$20
    txa
    xba
    asl a
    asl a
    asl a
    tay
    lda.w #$2817
    sta.w recharge_tiles+6,y
    sep #$20
    pla
    bne .L4
    lda.w hero_run_and_figure,x
    clc
    adc.b #$10
    sta.w hero_run_and_figure,x
    and.b #$F0
    beq .L2
    inc.w object_recharge,x
    cmp.b #$40
    bne .L1
    phy
    jsl low(ObjectColoursStopSpecial)
    ply
.L1:
    lda.b #$00
    bra .L4
.L2:
    sta.w recharge_tiles,y
    sta.w recharge_tiles+1,y
    sta.w recharge_tiles+2,y
    sta.w recharge_tiles+3,y
    sta.w recharge_tiles+4,y
    sec
    jsl low(ObjectColoursMarkHero)
    lda.w object_player,x
    bne .L3
    rts
.L3:
    lda.b #$A6
    jmp.w ObjectAskSoundAtPlace
.L4:
    sta.l WRMPYA
    lda.b #$64
    sta.l WRMPYB
    rep #$20
    txa
    sep #$20
    xba
    lsr a
    sta.b scratch_a
    lda.b frame_counter
    and.b #$03
    cmp.b scratch_a
    beq .L5
    rts
.L5:
    lda.b #$64
    sec
    sbc.w actor_agility,x
    lsr a
    clc
    adc.b #$32
    sta.b scratch_a
    rep #$20
    lda.l RDMPYL
    sta.l WRDIVL
    sep #$20
    lda.b scratch_a
    sta.l WRDIVB
    lda.b #$14
    sta.w recharge_tiles,y
    inc a
    sta.w recharge_tiles+4,y
    jsr.w StatusRechargeDigits
    sep #$20
    lda.b scratch_c
    clc
    adc.b #$08
    sta.w recharge_tiles+1,y
    lda.b scratch_b
    clc
    adc.b #$08
    sta.w recharge_tiles+2,y
    lda.b scratch_a
    clc
    adc.b #$08
    sta.w recharge_tiles+3,y
    rep #$20
    tya
    lsr a
    tay
    lda.l bank0(text_status)
    bit.w #$0020
    bne .L6
    lda.l recharge_colours
    sta.w screen_palettes+12,y
    lda.l recharge_colours+2
    sta.w screen_palettes+14,y
    bra .L7
.L6:
    lda.l recharge_colours
    sta.w map_colours+12,y
    lda.l recharge_colours+2
    sta.w map_colours+14,y
.L7:
    sep #$20
    cpx.w #$0600
    bcs .L8
    lda.w object_player,x
    beq .L8
    lda.w object_recharge,x
    cmp.b #$02
    bcc .L8
    lda.w palette_cycle_flags,x
    bmi .L8
    clc
    jsl low(ObjectColoursMarkHero)
.L8:
    rts

; @routine C0:ECB1 StatusRechargeDigits
; WHAT IT DOES: Makes the digits of 101 less the quotient of the last division,
; at most 100.
; HOW: Divides by ten in hardware twice. Digits that are not needed are 11, an
; empty tile.
; WAITS: no.
; Entry: the hardware's quotient. Exit: the digits in $00 (ones), $01 and $02.
    %at($C0ECB1, $C0ECB1)
StatusRechargeDigits:
    lda.b #$0B
    sta.b scratch_a
    sta.b scratch_b
    sta.b scratch_c
    lda.b #$65
    sec
    sbc.l RDDIVL
    cmp.b #$65
    bcc .L1
    lda.b #$64
.L1:
    cmp.b #$0A
    bcs .L2
    sta.b scratch_a
    rts
.L2:
    jsr.w StatusDivideByTen
    lda.l RDMPYL
    sta.b scratch_a
    lda.l RDDIVL
    cmp.b #$0A
    bcs .L3
    sta.b scratch_b
    rts
.L3:
    jsr.w StatusDivideByTen
    lda.l RDMPYL
    sta.b scratch_b
    lda.l RDDIVL
    sta.b scratch_c
    rts

; @routine C0:ECF1 StatusDivideByTen
; WHAT IT DOES: Divides a byte by ten in hardware.
; HOW: Gives the divider its numbers and lets the time pass that it takes.
; WAITS: only the few cycles of the division.
; Entry: a the number. Exit: the quotient and the rest in the hardware.
    %at($C0ECF1, $C0ECF1)
StatusDivideByTen:
    sta.l WRDIVL
    lda.b #$00
    sta.l WRDIVH
    lda.b #$0A
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    rts
