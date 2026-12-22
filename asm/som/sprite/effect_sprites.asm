; Spell effects: the records of the effects' sprites, 64 single ones and 16 groups of four.
; 
; A single sprite's record, 16 bytes:
; +0 flips and size   +1 colours   +2 line   +4 place across   +6 tile
; +8 not 0 while taken   +10 number in the sprite table   +11 layer   +12 its group
; A group's record: +0 the four addresses of its sprites, +8 and +11 as above.

; @routine C1:3F71 EffectSpriteFindSingle
; WHAT IT DOES: Finds a free record among the 64 single sprites.
; HOW: From the last record to the first: one that has the layer already, and if there is
; none, any free one.
; WAITS: no.
; Entry: the layer in A's low byte. Exit: the record; 0 if none is free or the records have no
; memory.
    %at($C13F71, $C13F71)
EffectSpriteFindSingle:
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
    ldx.w effect_sprites
    beq .L4
    sta.b fp+1
    clc
    rep #$20
    txa
    adc.w #$0400
    tax
    sep #$20
    ldy.w #$0040
.L1:
    sec
    rep #$20
    txa
    sbc.w #$0010
    tax
    sep #$20
    lda.w record_head+8,x
    bne .L2
    lda.w record_head+11,x
    cmp.b fp+1
    beq .L4
.L2:
    dey
    bne .L1
    clc
    rep #$20
    txa
    adc.w #$0400
    tax
    sep #$20
    ldy.w #$0040
.L3:
    sec
    rep #$20
    txa
    sbc.w #$0010
    tax
    sep #$20
    lda.w record_head+8,x
    beq .L4
    dey
    bne .L3
    ldx.w #$0000
.L4:
    pla
    plp
    pld
    rts

; @routine C1:3FD0 EffectSpriteFindGroup
; WHAT IT DOES: Finds a free record among the 16 groups of four sprites.
; HOW: As for the single ones.
; WAITS: no.
; Entry: the layer in A's low byte. Exit: the record; 0 if none is free or the records have no
; memory.
    %at($C13FD0, $C13FD0)
EffectSpriteFindGroup:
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
    ldx.w effect_sprite_groups
    beq .L4
    sta.b fp+1
    clc
    rep #$20
    txa
    adc.w #$0100
    tax
    sep #$20
    ldy.w #$0010
.L1:
    sec
    rep #$20
    txa
    sbc.w #$0010
    tax
    sep #$20
    lda.w record_head+8,x
    bne .L2
    lda.w record_head+11,x
    cmp.b fp+1
    beq .L4
.L2:
    dey
    bne .L1
    clc
    rep #$20
    txa
    adc.w #$0100
    tax
    sep #$20
    ldy.w #$0010
.L3:
    sec
    rep #$20
    txa
    sbc.w #$0010
    tax
    sep #$20
    lda.w record_head+8,x
    beq .L4
    dey
    bne .L3
    ldx.w #$0000
.L4:
    pla
    plp
    pld
    rts

; @routine C1:402F EffectSpriteTake
; WHAT IT DOES: Takes a sprite: a single one, or a group of four, as the effect was set up.
; HOW: Marks the record taken and writes its layer; for a group also in its four sprites.
; Original bug: after the four sprites it pulls X from the stack too early. The caller then
; gets the old data bank in X instead of the group, and everything pulled after it is off by
; two bytes: the data bank becomes the layer, the direct page the return address, and the
; return goes past the caller. The effects in the game are all set up with single sprites.
; WAITS: no.
; Entry: the layer in A's low byte; X, not used. Exit: the record, or 0 if none is free; drop
; after a group was taken.
    %at($C1402F, $C1402F)
EffectSpriteTake:
    phd
    php
    rep #$30
    pha
    tsc
    tcd
    pla
    phx
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    sta.b fp+2
    lda.w effect_sprites_single
    beq .L1
    lda.b fp+2
    jsr.w EffectSpriteFindSingle
    cpx.w #$0000
    beq .L3
    lda.b #$01
    sta.w record_head+8,x
    lda.b fp+2
    sta.w record_head+11,x
    bra .L3
.L1:
    lda.b fp+2
    jsr.w EffectSpriteFindGroup
    cpx.w #$0000
    beq .L3
    lda.b #$01
    sta.w record_head+8,x
    lda.b fp+2
    sta.w record_head+11,x
    lda.b #$04
    sta.b fp+1
.L2:
    ldy.w record_head,x
    lda.b #$01
    sta.w record_head+8,y
    lda.b fp+2
    sta.w record_head+11,y
    inx
    inx
    dec.b fp+1
    bne .L2
    plx
.L3:
    plb
    pla
    pla
    plp
    pld
    rts

; @routine C1:4090 EffectSpriteHide
; WHAT IT DOES: Moves a sprite off the screen; it stays taken.
; HOW: Line -16 in the record, and line $F0 in the copy of the sprite table.
; WAITS: no.
; Entry: the sprite's record. Exit: nothing.
    %at($C14090, $C14090)
EffectSpriteHide:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$FFF0
    sta.w record_head+2,x
    stz.w record_head+4,x
    lda.w record_head+10,x
    and.w #$00FF
    asl a
    asl a
    clc
    adc.w effect_sprite_table
    tax
    sep #$20
    lda.b #$F0
    sta.w record_head+1,x
    plb
    plp
    pld
    rts

; @routine C1:40BE EffectSpriteFreeOne
; WHAT IT DOES: Moves a sprite off the screen and frees its record.
; HOW: As EffectSpriteHide, with the mark for taken cleared as well.
; WAITS: no.
; Entry: the sprite's record. Exit: nothing.
    %at($C140BE, $C140BE)
EffectSpriteFreeOne:
    phd
    php
    rep #$20
    lda.w #$FFF0
    sta.w record_head+2,x
    stz.w record_head+4,x
    stz.w record_head+8,x
    lda.w record_head+10,x
    and.w #$00FF
    asl a
    asl a
    clc
    adc.w effect_sprite_table
    tax
    sep #$20
    lda.b #$F0
    sta.w record_head+1,x
    plp
    pld
    rts

; @routine C1:40E5 EffectSpriteFree
; WHAT IT DOES: Gives a sprite back that EffectSpriteTake handed out.
; HOW: A single one at once; a group is marked free first, then its four sprites follow.
; WAITS: no.
; Entry: the record. Exit: nothing.
    %at($C140E5, $C140E5)
EffectSpriteFree:
    phd
    php
    rep #$20
    phb
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    lda.w effect_sprites_single
    beq .L1
    jsr.w EffectSpriteFreeOne
    bra .L3
.L1:
    stz.w record_head+8,x
    txy
    lda.b #$04
    sta.b fp+1
.L2:
    phy
    ldx.w record_head,y
    jsr.w EffectSpriteFreeOne
    ply
    iny
    iny
    dec.b fp+1
    bne .L2
.L3:
    plb
    pla
    plp
    pld
    rts

; @routine C1:4118 EffectSpriteShow
; WHAT IT DOES: Writes a sprite into the copy of the sprite table.
; HOW: Calls the routine that does it.
; WAITS: no.
; Entry: the sprite's record. Exit: nothing.
    %at($C14118, $C14118)
EffectSpriteShow:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    jsr.w EffectSpriteDraw
    plb
    plp
    pld
    rts

; @routine C1:412A EffectSpriteQueueTable
; WHAT IT DOES: Puts the copy of the sprite table on the list of transfers.
; HOW: A record of kind 4 for all $220 bytes, to the table's start. The counter it names, $FF,
; is none.
; WAITS: with every transfer record taken, until the vertical blank has sent some.
; Entry: A, handed back if there is no copy. Exit: only A's high byte: that of the transfer
; record.
    %at($C1412A, $C1412A)
EffectSpriteQueueTable:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    ldx.w effect_sprite_table
    beq .L1
    lda.b #$FF
    xba
    lda.b #$04
    jsr.w EffectQueueTakeRecord
    lda.b #$7E
    sta.w record_head+4,x
    rep #$20
    lda.w effect_sprite_table
    sta.w record_head+2,x
    lda.w #$0220
    sta.w record_head+5,x
    stz.w record_head+10,x
    sep #$20
    jsr.w EffectQueueAdd
.L1:
    plb
    plp
    pld
    rts
