; All colours of the screen moved together towards lighter, darker or tinted.

; @routine C2:C7DD ScreenColoursExchange
; WHAT IT DOES: Exchanges the palettes on the screen with the unmoved ones kept beside them.
; HOW: Only while a movement of colours is on ($2A). 256 colours, the last first; called a second time it
; puts everything back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C7DD, $C2C7DD)
ScreenColoursExchange:
    sep #$20
    lda.b colour_shift_mode
    bne .L1
    rtl
.L1:
    phb
    lda.b #$7E
    pha
    plb
    rep #$30
    phy
    ldy.w #$01FE
.L2:
    lda.w moved_palettes,y
    pha
    lda.w screen_palettes,y
    sta.w moved_palettes,y
    pla
    sta.w screen_palettes,y
    dey
    dey
    bpl .L2
    ply
    sep #$20
    plb
    rtl

; @routine C2:C806 ScreenColoursKeep
; WHAT IT DOES: Gets the palettes ready for a movement of all colours.
; HOW: Copies the 256 colours to $BE00, the last first. Then the colour behind everything is copied to the
; first place of the second row, so that it can be moved with the others.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C806, $C2C806)
ScreenColoursKeep:
    rep #$10
    ldx.w #$01FE
    rep #$20
.L1:
    lda.w screen_palettes,x
    sta.w moved_palettes,x
    dex
    dex
    bpl .L1
    lda.w screen_palettes
    sta.w screen_palettes+32
    sep #$30
    rtl

; @routine C2:C820 ScreenColoursStep
; WHAT IT DOES: One frame of a movement of all colours: works out the palettes and moves the shift one
; step.
; HOW: The shift at $010A is a colour whose three parts are added to those of each colour, or taken away
; when bit 15 of $010C is set. 128 colours are moved, or all 256 with bit 6 of $2A; the first row, the
; text's, is only copied, and the colour behind everything comes from the second row's first place. Then
; each part of the shift goes up by one until it is that of $010C, or with bit 7 of $2A down to 0; one
; frame after all are at 0 the movement is over and $2A is cleared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C820, $C2C820)
ScreenColoursStep:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$10
    ldx.w #$01FE
    bit.b colour_shift_mode
    bvs .L1
    ldx.w #$00FE
.L1:
    rep #$20
    lda.w colour_shift_now
    and.w #$001F
    sta.b scratch_a
    lda.w colour_shift_now
    and.w #$03E0
    sta.b scratch_c
    lda.w colour_shift_now
    and.w #$7C00
    sta.b scratch_e
    lda.w colour_shift_end
    bpl .L2
    brl .L6
.L2:
    lda.w screen_palettes,x
    pha
    sep #$20
    and.b #$1F
    clc
    adc.b scratch_a
    cmp.b #$20
    bcc .L3
    lda.b #$1F
.L3:
    xba
    and.b #$7C
    clc
    adc.b scratch_f
    bpl .L4
    lda.b #$7C
.L4:
    xba
    rep #$20
    sta.b scratch_g
    pla
    and.w #$03E0
    clc
    adc.b scratch_c
    cmp.w #$0400
    bcc .L5
    lda.w #$03E0
.L5:
    ora.b scratch_g
    sta.w moved_palettes,x
    dex
    dex
    cpx.w #$0020
    bcs .L2
    bra .L10
.L6:
    lda.w screen_palettes,x
    pha
    sep #$20
    and.b #$1F
    sec
    sbc.b scratch_a
    bpl .L7
    lda.b #$00
.L7:
    xba
    and.b #$7C
    sec
    sbc.b scratch_f
    bpl .L8
    lda.b #$00
.L8:
    xba
    rep #$20
    sta.b scratch_g
    pla
    and.w #$03E0
    sec
    sbc.b scratch_c
    bpl .L9
    lda.w #$0000
.L9:
    ora.b scratch_g
    sta.w moved_palettes,x
    dex
    dex
    cpx.w #$0020
    bcs .L6
.L10:
    lda.w screen_palettes,x
    sta.w moved_palettes,x
    dex
    dex
    bne .L10
    lda.w moved_palettes+32
    sta.w moved_palettes
    sep #$20
    bit.b colour_shift_mode
    bmi .L14
    rep #$20
    lda.w colour_shift_end
    and.w #$03E0
    beq .L11
    sta.b scratch_a
    lda.w colour_shift_now
    and.w #$03E0
    cmp.b scratch_a
    beq .L11
    lda.w colour_shift_now
    clc
    adc.w #$0020
    sta.w colour_shift_now
.L11:
    sep #$20
    lda.w colour_shift_end
    and.b #$1F
    beq .L12
    sta.b scratch_a
    lda.w colour_shift_now
    and.b #$1F
    cmp.b scratch_a
    beq .L12
    lda.w colour_shift_now
    inc a
    sta.w colour_shift_now
.L12:
    lda.w colour_shift_end+1
    and.b #$7C
    beq .L13
    sta.b scratch_a
    lda.w colour_shift_now+1
    and.b #$7C
    cmp.b scratch_a
    beq .L13
    lda.w colour_shift_now+1
    clc
    adc.b #$04
    sta.w colour_shift_now+1
.L13:
    plb
    rtl
.L14:
    sep #$20
    lda.w colour_shift_now
    ora.w colour_shift_now+1
    bne .L15
    stz.b colour_shift_mode
.L15:
    lda.w colour_shift_now
    and.b #$1F
    beq .L16
    lda.w colour_shift_now
    dec a
    sta.w colour_shift_now
.L16:
    lda.w colour_shift_now+1
    and.b #$7C
    beq .L17
    lda.w colour_shift_now+1
    sec
    sbc.b #$04
    sta.w colour_shift_now+1
.L17:
    rep #$20
    lda.w colour_shift_now
    and.w #$03E0
    beq .L18
    lda.w colour_shift_now
    sec
    sbc.w #$0020
    sta.w colour_shift_now
.L18:
    plb
    rtl
