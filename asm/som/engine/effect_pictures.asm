; Pictures and colours of effects: opened out from ROM into the room of the held weapon.
; 
; The unpacker takes the bank of the packed tiles: $D1 for the digits, $D0 for the picture
; that goes with casting, $D4 for the others. The number of tiles goes to $08 and the
; place, counted from the start of the object's room, to $00. A packed tile has 24 bytes.

; @routine C1:859B EffectColoursLoad
; WHAT IT DOES: Copies a row of five colours to an object's part of the sprite palettes.
; HOW: The rows, 10 bytes each, are at $D1:F600; the hardware multiplies. $E0FA of the record says where
; in the palettes the five go.
; WAITS: no.
; Entry: the number of the row, the object's record. Exit: the last colour, the place in the palettes.
    %at($C1859B, $C1859B)
EffectColoursLoad:
    phx
    sta.l WRMPYA
    lda.b #$0A
    sta.l WRMPYB
    ldy.w object_few_colours_at,x
    nop
    rep #$20
    lda.l RDMPYL
    tax
    lda.l effect_colours,x
    sta.w sprite_palettes,y
    lda.l effect_colours+2,x
    sta.w sprite_palettes+2,y
    lda.l effect_colours+4,x
    sta.w sprite_palettes+4,y
    lda.l effect_colours+6,x
    sta.w sprite_palettes+6,y
    lda.l effect_colours+8,x
    sta.w sprite_palettes+8,y
    plx
    sep #$20
    rts

; @routine C1:85D8 EffectColoursOfEffect
; WHAT IT DOES: Loads the colours of the effect the current object is under.
; HOW: The row is in $E04F of the record.
; WAITS: no.
; Entry: the record at $14. Exit: the last colour, the record, the place in the palettes.
    %at($C185D8, $C185D8)
EffectColoursOfEffect:
    rep #$10
    sep #$20
    ldx.b object_now
    lda.w object_effect_colours,x
    jmp.w EffectColoursLoad

; @routine C1:85E4 EffectColoursOfWeapon
; WHAT IT DOES: Loads the colours of what the current object holds.
; HOW: The row is in $E069 of the record.
; WAITS: no.
; Entry: the record at $14. Exit: the last colour, the record, the place in the palettes.
    %at($C185E4, $C185E4)
EffectColoursOfWeapon:
    rep #$10
    sep #$20
    ldx.b object_now
    lda.w object_colours,x
    jsr.w EffectColoursLoad
    rtl

; @routine C1:85F1 EffectPictureDigits
; WHAT IT DOES: Opens out the tiles of the digits for numbers over the heads.
; HOW: 50 tiles from $D1:F100, to the second half of the object's room.
; WAITS: no.
; Entry: the object's record. Exit: nothing.
    %at($C185F1, $C185F1)
EffectPictureDigits:
    rep #$30
    stx.b object_now
    lda.w #$0032
    sta.b scratch_i
    lda.w #$0800
    sta.b scratch_a
    ldy.w #$F100
    lda.w #$00D1
    jsl low(ObjectTilesUnpack)
    rts

; @routine C1:860A EffectPictureCast
; WHAT IT DOES: Opens out the picture shown while a hero casts, and loads its colours.
; HOW: 64 tiles from $D0:DF00 on plus 48 bytes, two tiles, for each step of the byte at $01.
; WAITS: no.
; Entry: the caster's record; the number at $01. Exit: the last colour, the record, the place in the
; palettes, carry and overflow as the unpacker leaves them.
    %at($C1860A, $C1860A)
EffectPictureCast:
    rep #$30
    stx.b object_now
    lda.w #$0040
    sta.b scratch_i
    lda.b scratch_b
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b scratch_a
    asl a
    adc.b scratch_a
    adc.w #$DF00
    tay
    lda.w #$0000
    sta.b scratch_a
    lda.w #$00D0
    jsl low(ObjectTilesUnpack)
    jmp.w EffectColoursOfEffect

; @routine C1:8634 EffectPictureGather
; WHAT IT DOES: Opens out the common tiles for the gathering of power before a spell.
; HOW: 64 tiles from $D4:BA00, to the second half of the object's room.
; WAITS: no.
; Entry: the record at $14. Exit: carry and overflow as the unpacker leaves them.
    %at($C18634, $C18634)
EffectPictureGather:
    rep #$30
    ldx.b object_now
    lda.w #$0040
    sta.b scratch_i
    lda.w #$0800
    sta.b scratch_a
    ldy.w #$BA00
    lda.w #$00D4
    jsl low(ObjectTilesUnpack)
    rts

; @routine C1:864D EffectPictureGatherFar
; WHAT IT DOES: The tiles for gathering power and the colours of the effect, for code of other banks.
; HOW: EffectPictureGather, then EffectColoursOfEffect.
; WAITS: no.
; Entry: the record at $14. Exit: nothing.
    %at($C1864D, $C1864D)
EffectPictureGatherFar:
    jsr.w EffectPictureGather
    jsr.w EffectColoursOfEffect
    rtl

; @routine C1:8654 EffectPictureOfSpell
; WHAT IT DOES: Opens out the picture of a spell.
; HOW: The spell's record at $D0:2AA0, 64 bytes, has three picture words after its first word: at 2 for a
; power up to 7, at 4 for 8 and more, at 6 for the latter with bit 7, which a spell on several targets has.
; WAITS: no.
; Entry: the spell in the low byte of a, its power in the high byte; the object's record. Exit: the
; record, the overflow flag as the unpacker leaves it.
    %at($C18654, $C18654)
EffectPictureOfSpell:
    stx.b object_now
    rep #$20
    pha
    and.w #$007F
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b scratch_i
    pla
    sep #$20
    ldy.w #$0002
    xba
    sta.b scratch_k
    and.b #$0F
    cmp.b #$08
    bcc .L1
    iny
    iny
    bit.b scratch_k
    bpl .L1
    iny
    iny
.L1:
    rep #$20
    tya
    clc
    adc.b scratch_i
    tax
    lda.l spell_cast_script,x

; @routine C1:8686 EffectPictureOpen
; WHAT IT DOES: Opens out a picture by its word.
; HOW: The low eleven bits are the first of its tiles in bank $D4. With bit 11 set it has 64 tiles and the
; common ones for gathering power follow; else it has 127 of its own.
; WAITS: no.
; Entry: the word; the record at $14. Exit: the record, carry and overflow as the unpacker leaves them.
    %at($C18686, $C18686)
EffectPictureOpen:
    ldx.b object_now
    pha
    and.w #$07FF
    asl a
    asl a
    asl a
    sta.b scratch_a
    asl a
    adc.b scratch_a
    tay
    pla
    bit.w #$0800
    bne .L1
    lda.w #$007F
    sta.b scratch_i
    lda.w #$0000
    sta.b scratch_a
    lda.w #$00D4
    jsl low(ObjectTilesUnpack)
    ldx.b object_now
    rts
.L1:
    lda.w #$0040
    sta.b scratch_i
    lda.w #$0000
    sta.b scratch_a
    lda.w #$00D4
    jsl low(ObjectTilesUnpack)
    jsr.w EffectPictureGather
    ldx.b object_now
    rts

; @routine C1:86C6 EffectPictureOfItem
; WHAT IT DOES: Opens out the picture whose word stands in a record of the table at $D0:4158.
; HOW: Reads the word and goes on in EffectPictureOpen.
; WAITS: no.
; Entry: the offset in the table, the object's record. Exit: carry and overflow as the unpacker leaves them.
    %at($C186C6, $C186C6)
EffectPictureOfItem:
    rep #$20
    sty.b object_now
    lda.l item_effect_picture,x
    jmp.w EffectPictureOpen

; @routine C1:86D1 EffectSpellLookOf
; WHAT IT DOES: Finds the look of the spell an actor is casting.
; HOW: Takes spell and power from its record and goes on in EffectSpellLook.
; WAITS: no.
; Entry: the caster's record, the overflow flag. Exit: as EffectSpellLook.
    %at($C186D1, $C186D1)
EffectSpellLookOf:
    sep #$20
    lda.w object_cast_power,x
    xba
    lda.w object_cast_spell,x

; @routine C1:86DA EffectSpellLook
; WHAT IT DOES: Finds the look that belongs to a spell and its power.
; HOW: A spell's 64-byte record holds looks of 8 bytes (colours, kind of flight, list of pictures, script
; on the way, script on the target) from byte 8 on, one for each two steps of power. Power 8 on several
; targets ($88) has the one at $30.
; WAITS: no.
; Entry: the spell in the low byte of a, its power in the high byte; the overflow flag. Exit: the offset
; from $D0:2AA0; carry set and overflow untouched for $88, else both clear.
    %at($C186DA, $C186DA)
EffectSpellLook:
    rep #$20
    pha
    and.w #$007F
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b work_i
    pla
    sep #$20
    xba
    cmp.b #$88
    bne .L1
    lda.b #$30
    bra .L2
.L1:
    rep #$20
    and.w #$000E
    asl a
    asl a
    clc
    adc.w #$0008
.L2:
    rep #$20
    and.w #$003F
    ora.b work_i
    rts
