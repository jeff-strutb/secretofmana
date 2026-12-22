; Spell effects: the sprites the effects draw with.
; 
; A sprite has a record of 16 bytes:
; +0 mirroring in bits 7 and 6, size in bit 1   +1 palette   +2 line, 16 bits
; +4 place across, 16 bits   +6 tile, 9 bits   +8 not 0 while somebody has it
; +10 number in the sprite table   +11 kind, whose low two bits are the priority
; +12 the group it belongs to
; A group has one too, which starts with the addresses of its four sprites.

; @routine C1:386F EffectSpritePieceDraw
; WHAT IT DOES: Draws one sprite of a larger picture.
; HOW: Two bytes from the table say which: the tile in the low six bits, mirroring in the
; high two; then the place inside the picture in steps of 4 dots, the line in the high half
; and the place across in the low one, both from 32 dots before the middle on. Tiles are
; those of $100 and up, 16 to a row, with a row left out after $2F. A first byte of $FF hides
; the sprite.
; WAITS: no.
; Entry: the offset of the two bytes from DC:F800, the place that holds the sprite's address,
; the picture's place across and its line. Exit: the offset of the next two bytes.
    %at($C1386F, $C1386F)
EffectSpritePieceDraw:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    phx
    lda.l effect_look_tiles,x
    sta.b fp+1
    ldx.w record_head,y
    sep #$20
    lda.b fp+1
    cmp.b #$FF
    beq .L2
    rep #$20
    and.w #$003F
    cmp.w #$0030
    bcc .L1
    clc
    adc.w #$0010
.L1:
    clc
    adc.w #$0100
    sta.w record_head+6,x
    sep #$20
    lda.b fp+1
    and.b #$C0
    sta.w record_head,x
    lda.b fp+2
    lsr a
    lsr a
    rep #$20
    and.w #$003C
    sec
    sbc.w #$0020
    clc
    adc.b fp+10
    sta.w record_head+2,x
    sep #$20
    lda.b fp+2
    asl a
    asl a
    rep #$20
    and.w #$003C
    sec
    sbc.w #$0020
    clc
    adc.b fp+8
    sta.w record_head+4,x
    sep #$20
    jsr.w EffectSpriteShow
    bra .L3
.L2:
    jsr.w EffectSpriteHide
.L3:
    plx
    inx
    inx
    plb
    pla
    pla
    plp
    pld
    rts

; @routine C1:392B EffectSpritesTake
; WHAT IT DOES: Takes several sprites and gives them a palette.
; HOW: One after the other, all of kind $0F; their addresses go into a list. With no sprite
; free the palette goes to $7E:0001 and the list gets a 0. A count of 0 means 256.
; WAITS: no.
; Entry: how many in the low byte and the palette in the high one; the list. Exit: nothing.
    %at($C1392B, $C1392B)
EffectSpritesTake:
    phd
    php
    rep #$30
    pha
    tsc
    tcd
    pla
    phx
    sep #$20
    sta.b fp+1
    xba
    sta.b fp+2
.L1:
    phx
    lda.b #$0F
    jsl EffectDoorSpriteTake
    lda.b fp+2
    sta.w record_head+1,x
    rep #$20
    txa
    plx
    sta.w record_head,x
    sep #$20
    inx
    inx
    dec.b fp+1
    bne .L1
    pla
    pla
    plp
    pld
    rts

; @routine C1:395B EffectSpritesGive
; WHAT IT DOES: Gives several sprites back.
; HOW: Goes through the list of their addresses. A count of 0 means 256.
; WAITS: no.
; Entry: how many in the low byte, the list. Exit: nothing.
    %at($C1395B, $C1395B)
EffectSpritesGive:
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
    txy
.L1:
    phy
    ldx.w record_head,y
    jsl EffectDoorSpriteGive
    ply
    iny
    iny
    dec.b fp+1
    bne .L1
    pla
    plp
    pld
    rts

; @routine C1:3D8F EffectSpritesOpen
; WHAT IT DOES: Makes the 64 sprites and the 16 groups of four that the effects draw with.
; HOW: Takes $400 cleared bytes for the sprites and $100 for the groups; the copy of the
; sprite table is the one at $7E:0800. Every sprite gets its number in the table, a place
; out of sight and a quarter of the kind given, and is hidden at once. Then the groups and
; their sprites are told of each other.
; WAITS: no.
; Entry: in the low byte bit 0 for single sprites instead of groups, bit 1 to leave size and
; the ninth bit across alone; in the high byte the kind. Exit: nothing of use: the high byte
; of the address behind the last group, and the kind.
    %at($C13D8F, $C13D8F)
EffectSpritesOpen:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0002
    tcd
    tcs
    lda.b 3,s
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    pha
    and.b #$02
    sta.w effect_sprites_low_only
    pla
    and.b #$01
    sta.w effect_sprites_single
    xba
    sta.b fp+3
    stz.w effect_sprites_unread
    lda.b #$00
    ldx.w #$0400
    jsr.w EffectMemoryTakeFilled
    stx.w effect_sprites
    ldx.w #$0800
    stx.w effect_sprite_table
    lda.b #$00
    ldx.w #$0100
    jsr.w EffectMemoryTakeFilled
    stx.w effect_sprite_groups
    ldx.w effect_sprites
    lda.b #$40
    sta.b fp+1
.L1:
    phx
    rep #$20
    lda.w #$FFF0
    sta.w record_head+2,x
    stz.w record_head+4,x
    sep #$20
    lda.b #$40
    sec
    sbc.b fp+1
    sta.w record_head+10,x
    lda.b fp+3
    lsr a
    lsr a
    sta.w record_head+11,x
    stz.w record_head+8,x
    jsr.w EffectSpriteDraw
    plx
    clc
    rep #$20
    txa
    adc.w #$0010
    tax
    sep #$20
    dec.b fp+1
    bne .L1
    ldx.w effect_sprite_groups
    ldy.w effect_sprites
    rep #$20
    lda.w #$0010
    sta.b fp+1
.L2:
    tya
    sta.w record_head,x
    tay
    txa
    sta.w record_head+12,y
    clc
    tya
    adc.w #$0010
    tay
    sta.w record_head+2,x
    txa
    sta.w record_head+12,y
    clc
    tya
    adc.w #$0010
    tay
    sta.w record_head+4,x
    txa
    sta.w record_head+12,y
    clc
    tya
    adc.w #$0010
    tay
    sta.w record_head+6,x
    txa
    sta.w record_head+12,y
    clc
    tya
    adc.w #$0010
    tay
    sep #$20
    lda.b #$10
    sec
    sbc.b fp+1
    asl a
    asl a
    sta.w record_head+9,x
    asl a
    sta.w record_head+10,x
    lda.b fp+3
    sta.w record_head+11,x
    rep #$20
    clc
    txa
    adc.w #$0010
    tax
    dec.b fp+1
    bne .L2
    plb
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine C1:3E7B EffectSpritesClose
; WHAT IT DOES: Gives back the memory of the sprites and groups; nothing calls it.
; HOW: Original bug: it also gives back the sprite table's copy, which was never taken. For
; its address $0800 the memory's map is changed at block $18.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C13E7B, $C13E7B)
EffectSpritesClose:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    ldx.w effect_sprites
    jsr.w EffectMemoryGive
    ldx.w effect_sprite_groups
    jsr.w EffectMemoryGive
    ldx.w effect_sprite_table
    jsr.w EffectMemoryGive
    plb
    plp
    pld
    rts

; @routine C1:3E9C EffectSpriteDraw
; WHAT IT DOES: Writes a sprite into the copy of the sprite table.
; HOW: A sprite that nobody has, or that lies outside the screen by more than 16 dots, goes
; below the picture. Else its four bytes are put together, attributes first. Unless that is
; switched off, its size and the ninth bit of its place across then go into the two bits it
; has behind the table, at $200.
; WAITS: no.
; Entry: the sprite's record. Exit: nothing.
    %at($C13E9C, $C13E9C)
EffectSpriteDraw:
    phd
    php
    rep #$20
    phb
    phx
    tsc
    tcd
    sep #$20
    txy
    lda.w record_head+10,x
    sta.b fp+1
    rep #$20
    and.w #$00FF
    asl a
    asl a
    clc
    adc.w effect_sprite_table
    tax
    lda.w record_head+8,y
    and.w #$00FF
    beq .L1
    lda.w record_head+2,y
    clc
    adc.w #$0010
    cmp.w #$00F0
    bcs .L1
    lda.w record_head+4,y
    clc
    adc.w #$0010
    cmp.w #$0110
    bcc .L2
.L1:
    sep #$20
    lda.b #$F0
    sta.w record_head+1,x
    jmp.w .L6
.L2:
    sep #$20
    lda.w record_head+11,y
    and.b #$03
    asl a
    asl a
    asl a
    pha
    lda.w record_head+1,y
    and.b #$07
    ora.b 1,s
    asl a
    sta.b 1,s
    lda.w record_head+7,y
    and.b #$01
    ora.b 1,s
    sta.b 1,s
    lda.w record_head,y
    and.b #$C0
    ora.b 1,s
    sta.w record_head+3,x
    lda.w record_head+6,y
    sta.w record_head+2,x
    lda.w record_head+2,y
    sta.w record_head+1,x
    lda.w record_head+4,y
    sta.w record_head,x
    lda.w effect_sprites_low_only
    bne .L5
    lda.w record_head,y
    and.b #$02
    sta.b 1,s
    lda.w record_head+5,y
    and.b #$01
    ora.b 1,s
    sta.b 1,s
    lda.b fp+1
    and.b #$03
    inc a
    sta.b fp+2
    lda.b #$03
    sta.b fp+3
    pla
.L3:
    dec.b fp+2
    beq .L4
    asl a
    asl a
    asl.b fp+3
    asl.b fp+3
    bra .L3
.L4:
    pha
    lda.b fp+3
    eor.b #$FF
    sta.b fp+3
    lda.b fp+1
    lsr a
    lsr a
    rep #$20
    and.w #$001F
    clc
    adc.w effect_sprite_table
    tax
    sep #$20
    lda.w sprite_table_upper_part,x
    and.b fp+3
    ora.b 1,s
    sta.w sprite_table_upper_part,x
.L5:
    pla
.L6:
    pla
    pla
    pla
    plp
    pld
    rts
