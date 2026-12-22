; The title program's sprites: 128 records, 32 groups of four, and the buffer that goes to the screen.

; @routine E0:B42B TitleSpriteInit
; WHAT IT DOES: Makes the tables of the sprites and their groups, and the buffer.
; HOW: Takes the three blocks of memory. Every sprite is free and hidden, gets its number and a quarter of
; the kind given, and is drawn once so that its place in the buffer is empty. Then the sprites are shared
; out in fours to the 32 groups, and each knows its group.
; WAITS: no.
; Entry: the kind in the high byte; in the low byte bit 0 for sprites that are taken one by one instead of
; in groups, bit 1 to leave out the bits for size and the ninth bit of the column. Exit: nothing.
    %title_at($E0B42B, $E0B42B)
TitleSpriteInit:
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
    lda.b #$7F
    pha
    plb
    pla
    pha
    and.b #$02
    sta.w title_sprites_no_extra
    pla
    and.b #$01
    sta.w title_sprites_single
    xba
    sta.b fp+3
    stz.w title_sprite_kind_changed
    lda.b #$00
    ldx.w #$0800
    jsr.w TitleMemoryTakeFilled
    stx.w title_sprites
    ldx.w #$0220
    lda.b #$00
    jsr.w TitleMemoryTakeFilled
    stx.w title_sprite_buffer
    lda.b #$00
    ldx.w #$0200
    jsr.w TitleMemoryTakeFilled
    stx.w title_sprite_groups
    ldx.w title_sprites
    lda.b #$80
    sta.b fp+1
.L1:
    phx
    rep #$20
    lda.w #$FFF0
    sta.w title_record_head+2,x
    stz.w title_record_head+4,x
    sep #$20
    lda.b #$80
    sec
    sbc.b fp+1
    sta.w title_record_head+10,x
    lda.b fp+3
    lsr a
    lsr a
    sta.w title_record_head+11,x
    stz.w title_record_head+8,x
    jsr.w TitleSpriteDrawNow
    plx
    clc
    rep #$20
    txa
    adc.w #$0010
    tax
    sep #$20
    dec.b fp+1
    bne .L1
    ldx.w title_sprite_groups
    ldy.w title_sprites
    rep #$20
    lda.w #$0020
    sta.b fp+1
.L2:
    tya
    sta.w title_record_head,x
    tay
    txa
    sta.w title_record_head+12,y
    clc
    tya
    adc.w #$0010
    tay
    sta.w title_record_head+2,x
    txa
    sta.w title_record_head+12,y
    clc
    tya
    adc.w #$0010
    tay
    sta.w title_record_head+4,x
    txa
    sta.w title_record_head+12,y
    clc
    tya
    adc.w #$0010
    tay
    sta.w title_record_head+6,x
    txa
    sta.w title_record_head+12,y
    clc
    tya
    adc.w #$0010
    tay
    sep #$20
    lda.b #$20
    sec
    sbc.b fp+1
    asl a
    asl a
    sta.w title_record_head+9,x
    asl a
    sta.w title_record_head+10,x
    lda.b fp+3
    sta.w title_record_head+11,x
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

; @routine E0:B51C TitleSpriteFreeAll
; WHAT IT DOES: Gives back the memory of the sprites, the groups and the buffer.
; HOW: The three blocks one after the other. Nothing in the program calls it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0B51C, $E0B51C)
TitleSpriteFreeAll:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_sprites
    jsr.w TitleMemoryGive
    ldx.w title_sprite_groups
    jsr.w TitleMemoryGive
    ldx.w title_sprite_buffer
    jsr.w TitleMemoryGive
    plb
    plp
    pld
    rts

; @routine E0:B53D TitleSpriteDrawNow
; WHAT IT DOES: Writes a sprite into the buffer, or hides it there.
; HOW: A sprite that is free, or wholly off the screen, only gets line 240. Else the look is put together
; from flips, kind, palette and the tile's bit 8, and the four bytes are written from the last to the first.
; Unless title_sprites_no_extra forbids it, the size and the ninth bit of the column go to their two bits at the
; buffer's end.
; WAITS: no.
; Entry: the sprite's record in bank 7F. Exit: A, of which only the high byte means anything, and the last
; address used in the buffer (that of the two bits less $0200).
    %title_at($E0B53D, $E0B53D)
TitleSpriteDrawNow:
    phd
    php
    rep #$30
    phb
    phx
    tsc
    tcd
    sep #$20
    txy
    lda.w title_record_head+10,x
    sta.b fp+1
    rep #$20
    and.w #$00FF
    asl a
    asl a
    clc
    adc.w title_sprite_buffer
    tax
    lda.w title_record_head+8,y
    and.w #$00FF
    beq .L1
    lda.w title_record_head+2,y
    clc
    adc.w #$0010
    cmp.w #$00F0
    bcs .L1
    lda.w title_record_head+4,y
    clc
    adc.w #$0010
    cmp.w #$0110
    bcc .L2
.L1:
    sep #$20
    lda.b #$F0
    sta.w title_record_head+1,x
    jmp.w .L6
.L2:
    sep #$20
    lda.w title_record_head+11,y
    and.b #$03
    asl a
    asl a
    asl a
    pha
    lda.w title_record_head+1,y
    and.b #$07
    ora.b 1,s
    asl a
    sta.b 1,s
    lda.w title_record_head+7,y
    and.b #$01
    ora.b 1,s
    sta.b 1,s
    lda.w title_record_head,y
    and.b #$C0
    ora.b 1,s
    sta.w title_record_head+3,x
    lda.w title_record_head+6,y
    sta.w title_record_head+2,x
    lda.w title_record_head+2,y
    sta.w title_record_head+1,x
    lda.w title_record_head+4,y
    sta.w title_record_head,x
    lda.w title_sprites_no_extra
    bne .L5
    lda.w title_record_head,y
    and.b #$02
    sta.b 1,s
    lda.w title_record_head+5,y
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
    adc.w title_sprite_buffer
    tax
    sep #$20
    lda.w title_page_owners+60,x
    and.b fp+3
    ora.b 1,s
    sta.w title_page_owners+60,x
.L5:
    pla
.L6:
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:B612 TitleSpriteFindFree
; WHAT IT DOES: Finds a free sprite.
; HOW: Looks back from the last record for a free one that had the same kind before, and if there is none
; for any free one.
; WAITS: no.
; Entry: the kind in the low byte. Exit: A, of which only the high byte means anything, and the sprite's
; record in bank 7F, or 0 if all are in use or the tables have not been made.
    %title_at($E0B612, $E0B612)
TitleSpriteFindFree:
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
    ldx.w title_sprites
    beq .L4
    sta.b fp+1
    clc
    rep #$20
    txa
    adc.w #$0800
    tax
    sep #$20
    ldy.w #$0080
.L1:
    sec
    rep #$20
    txa
    sbc.w #$0010
    tax
    sep #$20
    lda.w title_record_head+8,x
    bne .L2
    lda.w title_record_head+11,x
    cmp.b fp+1
    beq .L4
.L2:
    dey
    bne .L1
    clc
    rep #$20
    txa
    adc.w #$0800
    tax
    sep #$20
    ldy.w #$0080
.L3:
    sec
    rep #$20
    txa
    sbc.w #$0010
    tax
    sep #$20
    lda.w title_record_head+8,x
    beq .L4
    dey
    bne .L3
    ldx.w #$0000
.L4:
    pla
    plp
    pld
    rts

; @routine E0:B671 TitleSpriteFindFreeGroup
; WHAT IT DOES: Finds a free group of four sprites.
; HOW: As TitleSpriteFindFree, in the table of the groups.
; WAITS: no.
; Entry: the kind in the low byte. Exit: A, of which only the high byte means anything, and the group's
; record in bank 7F, or 0 if all are in use or the tables have not been made.
    %title_at($E0B671, $E0B671)
TitleSpriteFindFreeGroup:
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
    ldx.w title_sprite_groups
    beq .L4
    sta.b fp+1
    clc
    rep #$20
    txa
    adc.w #$0200
    tax
    sep #$20
    ldy.w #$0020
.L1:
    sec
    rep #$20
    txa
    sbc.w #$0010
    tax
    sep #$20
    lda.w title_record_head+8,x
    bne .L2
    lda.w title_record_head+11,x
    cmp.b fp+1
    beq .L4
.L2:
    dey
    bne .L1
    clc
    rep #$20
    txa
    adc.w #$0200
    tax
    sep #$20
    ldy.w #$0020
.L3:
    sec
    rep #$20
    txa
    sbc.w #$0010
    tax
    sep #$20
    lda.w title_record_head+8,x
    beq .L4
    dey
    bne .L3
    ldx.w #$0000
.L4:
    pla
    plp
    pld
    rts

; @routine E0:B6D0 TitleSpriteTake
; WHAT IT DOES: Takes a sprite, or a group of four, and gives it a kind.
; HOW: title_sprites_single says which of the two. For a group its four sprites are marked too. That path has a bug in
; the original: at its end it pulls two bytes more than it pushed, so the registers come back mixed up and
; it returns past its caller into whatever lies on the stack. The program always works with single sprites,
; so it never goes there. The C reports the bad return as drop.
; WAITS: no.
; Entry: the kind in the low byte; X is not used. Exit: A, of which only the high byte means anything, and
; the record's address in bank 7F, or 0 if none is free; drop is true after a group was taken.
    %title_at($E0B6D0, $E0B6D0)
TitleSpriteTake:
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
    lda.b #$7F
    pha
    plb
    pla
    sta.b fp+2
    lda.w title_sprites_single
    beq .L1
    lda.b fp+2
    jsr.w TitleSpriteFindFree
    cpx.w #$0000
    beq .L3
    lda.b #$01
    sta.w title_record_head+8,x
    lda.b fp+2
    sta.w title_record_head+11,x
    bra .L3
.L1:
    lda.b fp+2
    jsr.w TitleSpriteFindFreeGroup
    cpx.w #$0000
    beq .L3
    lda.b #$01
    sta.w title_record_head+8,x
    lda.b fp+2
    sta.w title_record_head+11,x
    lda.b #$04
    sta.b fp+1
.L2:
    ldy.w title_record_head,x
    lda.b #$01
    sta.w title_record_head+8,y
    lda.b fp+2
    sta.w title_record_head+11,y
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

; @routine E0:B731 TitleSpriteHide
; WHAT IT DOES: Takes a sprite off the screen without giving it back.
; HOW: Moves it to line -16 and column 0, and its place in the buffer to line 240. Nothing in the program
; calls it.
; WAITS: no.
; Entry: the sprite's record in bank 7F. Exit: nothing.
    %title_at($E0B731, $E0B731)
TitleSpriteHide:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.w #$FFF0
    sta.w title_record_head+2,x
    stz.w title_record_head+4,x
    lda.w title_record_head+10,x
    and.w #$00FF
    asl a
    asl a
    clc
    adc.w title_sprite_buffer
    tax
    sep #$20
    lda.b #$F0
    sta.w title_record_head+1,x
    plb
    plp
    pld
    rts

; @routine E0:B75F TitleSpriteGiveOne
; WHAT IT DOES: Gives back one sprite.
; HOW: Hides it as TitleSpriteHide does, and marks it free.
; WAITS: no.
; Entry: the sprite's record in bank 7F. Exit: A, of which only the high byte means anything: that of its
; address in the buffer.
    %title_at($E0B75F, $E0B75F)
TitleSpriteGiveOne:
    phd
    php
    rep #$30
    lda.w #$FFF0
    sta.w title_record_head+2,x
    stz.w title_record_head+4,x
    stz.w title_record_head+8,x
    lda.w title_record_head+10,x
    and.w #$00FF
    asl a
    asl a
    clc
    adc.w title_sprite_buffer
    tax
    sep #$20
    lda.b #$F0
    sta.w title_record_head+1,x
    plp
    pld
    rts

; @routine E0:B786 TitleSpriteGive
; WHAT IT DOES: Gives back what TitleSpriteTake has handed out: a sprite, or a group with its four.
; HOW: title_sprites_single says which of the two.
; WAITS: no.
; Entry: the record's address in bank 7F. Exit: A, of which only the high byte means anything.
    %title_at($E0B786, $E0B786)
TitleSpriteGive:
    phd
    php
    rep #$30
    phb
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.w title_sprites_single
    beq .L1
    jsr.w TitleSpriteGiveOne
    bra .L3
.L1:
    stz.w title_record_head+8,x
    txy
    lda.b #$04
    sta.b fp+1
.L2:
    phy
    ldx.w title_record_head,y
    jsr.w TitleSpriteGiveOne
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

; @routine E0:B7B9 TitleSpriteDraw
; WHAT IT DOES: Writes a sprite into the buffer.
; HOW: TitleSpriteDrawNow does it; this is the door for the other parts of the program.
; WAITS: no.
; Entry: the sprite's record in bank 7F. Exit: as TitleSpriteDrawNow.
    %title_at($E0B7B9, $E0B7B9)
TitleSpriteDraw:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    jsr.w TitleSpriteDrawNow
    plb
    plp
    pld
    rts

; @routine E0:B7CB TitleSpriteSetGroupKind
; WHAT IT DOES: Gives a group another kind.
; HOW: If it is not the one it has, the group gets it, its four sprites a quarter of it, and title_sprite_kind_changed is
; set. Nothing in the program calls it.
; WAITS: no.
; Entry: the kind in the low byte, the group's record in bank 7F. Exit: nothing.
    %title_at($E0B7CB, $E0B7CB)
TitleSpriteSetGroupKind:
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
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    cmp.w title_record_head+11,x
    beq .L2
    sta.w title_record_head+11,x
    xba
    lda.b #$04
    sta.b fp+1
    xba
    lsr a
    lsr a
.L1:
    ldy.w title_record_head,x
    sta.w title_record_head+11,y
    inx
    inx
    dec.b fp+1
    bne .L1
    lda.b #$01
    sta.w title_sprite_kind_changed
.L2:
    plb
    pla
    plp
    pld
    rts

; @routine E0:B804 TitleSpriteSend
; WHAT IT DOES: Has the buffer copied to the sprite memory in the next vertical blank. The interrupt calls it
; every frame.
; HOW: Takes a transfer record of kind 4, for no owner's count and without waiting for a free one, and queues
; it. Before the buffer is made, or without a free record, nothing happens.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0B804, $E0B804)
TitleSpriteSend:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_sprite_buffer
    beq .L1
    lda.b #$FF
    xba
    lda.b #$04
    jsr.w TitleTransferTake
    cpx.w #$0000
    beq .L1
    lda.b #$7F
    sta.w title_record_head+4,x
    rep #$20
    lda.w title_sprite_buffer
    sta.w title_record_head+2,x
    lda.w #$0220
    sta.w title_record_head+5,x
    stz.w title_record_head+10,x
    sep #$20
    jsr.w TitleTransferAsk
.L1:
    plb
    plp
    pld
    rts
