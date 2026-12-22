; Spell effects: the start of effect number 6, spell $28, which makes one part for every
; target.

; @routine D3:F831 EffectKind6OpenFar
; WHAT IT DOES: Far door to the start of effect number 6.
; HOW: A call and a far return.
; WAITS: as the start does.
; Entry: the effect's record. Exit: nothing.
    %at($D3F831, $D3F831)
EffectKind6OpenFar:
    jsr.w EffectKind6Open
    rtl

; @routine D3:F835 EffectKind6Open
; WHAT IT DOES: Starts effect number 6: loads its pictures and makes its part at every target.
; HOW: Every part gets the place the effect starts from and an angle, a quarter turn further
; for each; the first is a quarter turn on from the angle in the effect's record. The parts'
; records and the routines that move and end them go into the effect's record. With 0 targets
; the loop would run 256 times.
; WAITS: until the pictures are loaded, over some vertical blanks.
; Entry: the effect's record. Exit: nothing.
    %at($D3F835, $D3F835)
EffectKind6Open:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$000A
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    sty.b fp+2
    ldx.w #$FD4A
    jsl EffectDoorPicturesOpen
    stx.b fp+7
    txa
    ldx.b fp+2
    sta.w effect_pictures,x
    lda.w #$0000
    sta.w effect_frames_most,x
    lda.w #$3711
    sta.w effect_pictures_step,x
    lda.w #$345A
    sta.w effect_pictures_end,x
    sep #$20
    lda.w effect_target_count,x
    sta.b fp+1
    lda.w effect_heading,x
    sta.b fp+6
    lda.w actor_y,x
    sta.b fp+9
    lda.w actor_x,x
    sta.b fp+10
.L1:
    stx.b fp+4
    lda.b fp+6
    clc
    adc.b #$40
    sta.b fp+6
    xba
    lda.w record_head,x
    ldx.b fp+7
    ldy.b fp+9
    jsr.w EffectSparkMake
    rep #$20
    txa
    ldx.b fp+4
    sta.w record_head+2,x
    lda.w #$480B
    sta.w record_head+4,x
    lda.w #$4806
    sta.w record_head+6,x
    clc
    txa
    adc.w #$0008
    tax
    sep #$20
    dec.b fp+1
    bne .L1
    plb
    rep #$20
    tsc
    clc
    adc.w #$000A
    tcs
    plp
    pld
    rts
