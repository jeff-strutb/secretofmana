; The screen registers at the start of the game.

; @routine C2:B5E7 ScreenResetRegisters
; WHAT IT DOES: Turns the screen and the interrupts off and clears the screen registers.
; HOW: Rows of registers are cleared in loops. The one over the windows, $2123 to $212E, runs side by
; side with $4202 to $420D, the arithmetic, DMA and speed registers. Scrolling registers take two writes
; each. The matrix is left at 1 to 1, the added colour at black and the colour window at $30.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B5E7, $C2B5E7)
ScreenResetRegisters:
    sep #$30
    lda.b #$8F
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w OBSEL
    stz.w OAMADDL
    stz.w OAMADDH
    ldx.b #$00
    txa
.L1:
    sta.w BGMODE,x
    inx
    cpx.b #$08
    bne .L1
    ldx.b #$00
.L2:
    sta.w BG1HOFS,x
    sta.w BG1HOFS,x
    inx
    cpx.b #$08
    bcc .L2
    ldx.b #$80
    stx.w VMAIN
    stx.w VMADDL
    stx.w VMADDH
    sta.w CGADD
    ldx.b #$00
.L3:
    sta.w W12SEL,x
    sta.w WRMPYA,x
    inx
    cpx.b #$0C
    bcc .L3
    ldx.b #$00
    sta.w CGADSUB
    sta.w SETINI
    sta.w M7B
    sta.w M7B
    sta.w M7C
    sta.w M7C
    sta.w M7X
    sta.w M7X
    lda.b #$01
    sta.w M7A
    stx.w M7A
    sta.w M7D
    stx.w M7D
    lda.b #$30
    sta.w CGWSEL
    lda.b #$E0
    sta.w COLDATA
    lda.b #$FF
    sta.w WRIO
    rtl
