; Spell effects: the palettes an effect uses, and the start and end of its colours.
; 
; The effects keep a copy of all 16 palettes in work RAM and hand them out; 0 to 7 belong to
; the background, 8 to 15 to the sprites. The record of an effect's pictures and colours
; starts with the addresses of up to eight of them and goes on:
; +16 how the colours move, low half the effect's own, high half the blending
; +18 frames to the next step, +20 frames between steps   +22 picture of the colours
; +24 number that says where the changing colours lie   +26 their address in bank D1
; +30 frames to the next blending step, +32 frames between   +34 step of the flicker
; +36 the blending asked for   +38 frames to the next turn of the targets' colours

; @routine C1:30E2 EffectPalettesDrop
; WHAT IT DOES: Gives back some of the palettes of a list.
; HOW: Bit 0 stands for the first address in the list and so on. An entry of 0 is passed
; over; the others are set to 0.
; WAITS: no.
; Entry: the bits in the low byte, the list. Exit: nothing.
    %at($C130E2, $C130E2)
EffectPalettesDrop:
    phd
    php
    rep #$30
    pha
    tsc
    inc a
    tcd
    pla
    phb
    sep #$20
    sta.b fp+1
    phx
    dex
    dex
.L1:
    inx
    inx
    lsr.b fp+1
    bcc .L2
    ldy.w record_head,x
    beq .L1
    phx
    tyx
    jsr.w EffectPaletteGive
    plx
    stz.w record_head,x
    stz.w record_head+1,x
    bra .L1
.L2:
    bne .L1
    plx
    pla
    plp
    pld
    rts

; @routine C1:3113 EffectPalettesForBoss
; WHAT IT DOES: Chooses the palettes for an effect on one of the big enemies: one for the
; effect and those the enemy is drawn with.
; HOW: Takes every palette that is free, picks the effect's own and the up to four whose
; numbers stand in the target's record, and gives the rest back. The effect gets palette 8,
; or 12 for numbers from $C0 up; the only caller never gives one so high. Original bug: the
; $20 bytes for the list of all palettes are not given back; the next effect starts with
; fresh memory anyway.
; WAITS: no.
; Entry: the number in the low byte, the list of palettes to fill, the effect's record.
; Exit: nothing.
    %at($C13113, $C13113)
EffectPalettesForBoss:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$000B
    tcd
    tcs
    lda.b 12,s
    sep #$20
    sta.b fp+1
    stx.b fp+2
    sty.b fp+4
    lda.w record_head,y
    rep #$20
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    sta.b fp+8
    ldx.w #$0020
    lda.w #$0000
    jsr.w EffectMemoryTakeFilled
    stx.b fp+6
    lda.w #$0008
    sta.b fp+10
.L1:
    stx.b fp+12
    lda.w #$0000
    jsr.w EffectPaletteTake
    txa
    ldx.b fp+12
    sta.w record_head,x
    inx
    inx
    dec.b fp+10
    bne .L1
    lda.w #$0008
    sta.b fp+10
.L2:
    stx.b fp+12
    lda.w #$0008
    jsr.w EffectPaletteTake
    txa
    ldx.b fp+12
    sta.w record_head,x
    inx
    inx
    dec.b fp+10
    bne .L2
    ldx.b fp+6
    ldy.b fp+2
    lda.b fp+1
    and.w #$00FF
    cmp.w #$00C0
    bcc .L3
    lda.w effect_colours_place,x
    sta.w record_head,y
    stz.w effect_colours_place,x
    bra .L4
.L3:
    lda.w actor_facing,x
    sta.w record_head,y
    stz.w actor_facing,x
.L4:
    iny
    iny
    sty.b fp+12
    lda.w #$0004
    sta.b fp+10
.L5:
    ldx.b fp+8
    lda.w effect_colours_place,x
    inx
    stx.b fp+8
    and.w #$00FF
    beq .L6
    asl a
    clc
    adc.b fp+6
    tax
    lda.w record_head,x
    beq .L6
    sta.w record_head,y
    iny
    iny
    stz.w record_head,x
.L6:
    dec.b fp+10
    bne .L5
    ldy.b fp+6
    lda.w #$0010
    sta.b fp+10
.L7:
    ldx.w record_head,y
    beq .L8
    phy
    jsr.w EffectPaletteGive
    ply
.L8:
    iny
    iny
    dec.b fp+10
    bne .L7
    tsc
    clc
    adc.w #$000D
    tcs
    plp
    pld
    rts

; @routine C1:31E4 EffectPalettesForTargets
; WHAT IT DOES: Chooses the palettes for an effect on heroes or common enemies: one for the
; effect and one for each target that is an enemy.
; HOW: Takes all eight sprite palettes. The first stays the effect's own and those of the
; heroes, 1 to 4, go back. Palettes 5 to 7 are those of the actors 3 to 5, the enemies; the
; ones of the targets move up behind the effect's own and the rest go back. For numbers from
; $C0 up it keeps 1 to 4 instead, moved about; the only caller never gives one so high.
; WAITS: no.
; Entry: the number in the low byte, the list of palettes to fill, the effect's record.
; Exit: nothing.
    %at($C131E4, $C131E4)
EffectPalettesForTargets:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0009
    tcd
    tcs
    lda.b 10,s
    sep #$20
    stx.b fp+2
    sty.b fp+4
    sta.b fp+1
    rep #$20
    lda.w #$0008
    sta.b fp+8
.L1:
    stx.b fp+6
    lda.w #$0008
    jsr.w EffectPaletteTake
    txa
    ldx.b fp+6
    sta.w record_head,x
    inx
    inx
    dec.b fp+8
    bne .L1
    ldx.b fp+2
    lda.b fp+1
    and.w #$00FF
    cmp.w #$00C0
    bcc .L2
    lda.w #$00E1
    jsr.w EffectPalettesDrop
    lda.w record_head+8,x
    sta.w record_head,x
    lda.w record_head+2,x
    sta.w record_head+10,x
    lda.w record_head+4,x
    sta.w record_head+12,x
    lda.w record_head+6,x
    sta.w record_head+14,x
    stz.w record_head+2,x
    stz.w record_head+4,x
    stz.w record_head+6,x
    stz.w record_head+8,x
.L2:
    lda.w #$001E
    jsr.w EffectPalettesDrop
    ldy.b fp+2
    iny
    iny
    ldx.b fp+4
    lda.w effect_target_count,x
    and.w #$00FF
    sta.b fp+8
.L3:
    stx.b fp+10
    lda.w record_head,x
    and.w #$0007
    dec a
    dec a
    asl a
    clc
    adc.b fp+2
    tax
    lda.w record_head+8,x
    beq .L4
    sta.w record_head,y
    stz.w record_head+8,x
    iny
    iny
.L4:
    lda.b fp+10
    clc
    adc.w #$0008
    tax
    dec.b fp+8
    bne .L3
    ldx.b fp+2
    lda.w #$00F0
    jsr.w EffectPalettesDrop
    tsc
    clc
    adc.w #$000B
    tcs
    plp
    pld
    rts

; @routine C1:3297 EffectPalettesChoose
; WHAT IT DOES: Chooses an effect's palettes and keeps the colours they have now, to bring
; them back at the end.
; HOW: What the first target is decides the way of choosing: kinds $57 to $7F are the big
; enemies with palettes of their own. The colours are read out of the picture hardware at
; the vertical blank and then copied to where the kept ones lie.
; WAITS: for a vertical blank.
; Entry: the number in the low byte, the list of palettes to fill, the effect's record.
; Exit: nothing.
    %at($C13297, $C13297)
EffectPalettesChoose:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0005
    tcd
    tcs
    lda.b 6,s
    sep #$20
    stx.b fp+2
    sty.b fp+4
    sta.b fp+1
    lda.w record_head,y
    rep #$20
    and.w #$00FF
    xba
    asl a
    tax
    sep #$20
    lda.l object_body_kind,x
    cmp.b #$57
    bcc .L1
    cmp.b #$80
    bcs .L1
    lda.b fp+1
    ldx.b fp+2
    jsr.w EffectPalettesForBoss
    bra .L2
.L1:
    lda.b fp+1
    ldx.b fp+2
    jsr.w EffectPalettesForTargets
.L2:
    ldy.b fp+2
    lda.b #$08
    sta.b fp+6
.L3:
    ldx.w record_head,y
    beq .L4
    phy
    jsr.w EffectPaletteFetch
    ply
.L4:
    iny
    iny
    dec.b fp+6
    bne .L3
    jsr.w EffectWaitBlank
    ldy.b fp+2
    lda.b #$08
    sta.b fp+6
.L5:
    ldx.w record_head,y
    beq .L6
    phy
    jsr.w EffectPaletteKeep
    ply
.L6:
    iny
    iny
    dec.b fp+6
    bne .L5
    ldx.b fp+2
    rep #$20
    tsc
    clc
    adc.w #$0007
    tcs
    plp
    pld
    rts

; @routine C1:332C EffectColoursOpen
; WHAT IT DOES: Sets up the colours of a spell effect: the blending of the screen, the
; effect's palettes and the colours in them.
; HOW: Which five colours of a palette change goes by who casts: 5 * the actor's number + 1,
; plus $40 if bit 2 is set at +38 of the effect's record, where the start of the effect only
; ever writes bit 3. The fourth actor's number comes to 16, which is used as 0. The blending
; is set through three registers, unless this is the second showing of the effect. If the
; table gives colours for the targets, they are put in every palette but the effect's own, 15
; of them from bank C8, and are turned in the coming frames.
; WAITS: for two vertical blanks.
; Entry: the offset of the effect's table from DC:F800, the effect's record. Exit: the record
; of the colours.
    %at($C1332C, $C1332C)
EffectColoursOpen:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$000E
    tcd
    tcs
    stx.b fp+5
    sty.b fp+7
    lda.w effect_palette_flag,y
    and.w #$0004
    asl a
    asl a
    asl a
    asl a
    sta.b fp+1
    lda.w effect_caster,y
    and.w #$0600
    lsr a
    xba
    sep #$20
    xba
    lda.b #$05
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    inc a
    clc
    adc.b fp+1
    sta.b fp+1
    lda.w #$0000
    ldx.w #$0028
    jsr.w EffectMemoryTakeFilled
    stx.b fp+3
    ldx.b fp+5
    ldy.b fp+3
    sep #$20
    lda.l effect_look_blend,x
    sta.w effect_heading,y
    beq .L1
    and.b #$C0
    ora.b #$03
    sta.b fp+14
    lda.w effect_heading,y
    ora.b #$E0
    sta.b fp+13
    ldx.b fp+7
    lda.w effect_once_more,x
    bne .L1
    lda.b #$30
    jsr.w EffectRegisterTake
    lda.b #$00
    sta.w record_head+2,x
    jsr.w EffectRegisterAdd
    lda.b #$31
    jsr.w EffectRegisterTake
    lda.b fp+14
    sta.w record_head+2,x
    jsr.w EffectRegisterAdd
    lda.b #$32
    jsr.w EffectRegisterTake
    lda.b fp+13
    sta.w record_head+2,x
    jsr.w EffectRegisterAdd
.L1:
    jsr.w EffectWaitBlank
    rep #$20
    ldy.b fp+7
    ldx.b fp+3
    lda.b fp+1
    jsr.w EffectPalettesChoose
    ldx.b fp+5
    lda.l effect_look_target_colours,x
    sta.b fp+11
    ldx.b fp+7
    lda.w effect_target_count,x
    and.w #$00FF
    sta.b fp+9
    ldy.b fp+3
.L2:
    iny
    iny
    ldx.w record_head,y
    beq .L4
    phy
    ldy.b fp+11
    beq .L3
    lda.w #$C81E
    jsr.w EffectPaletteCopyColours
.L3:
    ply
    dec.b fp+9
    bne .L2
.L4:
    ldy.b fp+3
    ldx.b fp+5
    lda.l effect_look_motion,x
    and.w #$00FF
    sta.w actor_facing,y
    lda.l effect_look_colour_pause,x
    and.w #$00FF
    sta.w effect_colours_wait,y
    sta.w effect_colours_pause,y
    lda.l effect_look_blend_pause,x
    and.w #$00FF
    sta.w effect_pictures_end,y
    sta.w actor_x,y
    lda.l effect_look_colours,x
    sta.w effect_pictures,y
    lda.b fp+1
    sta.w effect_colours_place,y
    and.w #$000F
    asl a
    clc
    adc.w record_head,y
    tay
    lda.l effect_look_colours,x
    tyx
    tay
    lda.w #$D104
    jsr.w EffectPaletteCopyColours
    ldy.b fp+3
    ldx.w record_head,y
    jsr.w EffectPaletteSend
    ldx.b fp+3
    ldy.b fp+11
    beq .L5
    lda.w #$0002
    sta.w effect_palette_flag,x
.L5:
    tsc
    clc
    adc.w #$000E
    tcs
    plp
    pld
    rts

; @routine C1:345A EffectColoursClose
; WHAT IT DOES: Ends the colours of a spell effect: brings back what the palettes held, ends
; the blending and gives the memory back.
; HOW: Of the first four palettes, up to the first missing one, the kept colours are copied
; back and sent. The blending goes back to the game's own setting for the layers, which is
; at $7E:0023, unless the effect is to be shown a second time. It is reached only through
; its address in the effect's record.
; WAITS: for a vertical blank.
; Entry: the record of the colours, the effect's record. Exit: nothing.
    %at($C1345A, $C1345A)
EffectColoursClose:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0007
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    stx.b fp+4
    sty.b fp+6
    txy
    lda.b #$04
    sta.b fp+1
.L1:
    sty.b fp+2
    ldx.w record_head,y
    beq .L2
    jsr.w EffectPaletteRestore
    ldy.b fp+2
    ldx.w record_head,y
    jsr.w EffectPaletteSend
    ldy.b fp+2
    iny
    iny
    dec.b fp+1
    bne .L1
.L2:
    ldx.b fp+4
    lda.w effect_heading,x
    beq .L3
    ldx.b fp+6
    lda.w effect_once_more,x
    bne .L3
    lda.b #$30
    jsr.w EffectRegisterTake
    lda.b #$02
    sta.w record_head+2,x
    jsr.w EffectRegisterAdd
    lda.b #$31
    jsr.w EffectRegisterTake
    lda.l bank0(actor_y)+1
    sta.w record_head+2,x
    jsr.w EffectRegisterAdd
    lda.b #$32
    jsr.w EffectRegisterTake
    lda.b #$E0
    sta.w record_head+2,x
    jsr.w EffectRegisterAdd
.L3:
    jsr.w EffectWaitBlank
    lda.b #$FF
    ldx.b fp+4
    jsr.w EffectPalettesDrop
    ldx.b fp+4
    jsr.w EffectMemoryGive
    plb
    rep #$20
    tsc
    clc
    adc.w #$0007
    tcs
    plp
    pld
    rts
