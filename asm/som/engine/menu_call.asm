; From the field into the ring menu and back: palettes and sprite colours kept meanwhile.

; @routine C1:CAE7 ScreenRunEffect
; WHAT IT DOES: Runs the effect program for an object while the field stands still.
; HOW: Makes the sprite list once more without the first sprites, waits for the
; vertical blank, runs the program, clears the sprite list and asks the vertical
; blank for the second part. Nothing found calls it.
; WAITS: for the vertical blank, twice: bit 0 of $EC, then bit 1.
; Entry: the record's offset. Exit: nothing.
    %at($C1CAE7, $C1CAE7)
ScreenRunEffect:
    phb
    phy
    phx
    jsl low(ObjectDrawForMenuFar)
    sep #$20
    lda.b #$01
    sta.b blank_wanted
.L1:
    bit.b blank_wanted
    bne .L1
    rep #$20
    plx
    ply
    phx
    jsl SpriteDoorRunParts
    plx
    jsl low(SpriteTableClearFar)
    plb
    sep #$20
    lda.b #$02
    sta.b blank_wanted
.L2:
    bit.b blank_wanted
    bne .L2
    rts

; @routine C1:CB38 MenuOpenRing
; WHAT IT DOES: Opens the ring menu from the field and carries out what was chosen there.
; HOW: Keeps the palettes and moves the sprites to plain colours, waits for the
; vertical blank, and runs the menu for the player whose number is at $99. The
; exchanged palette block that $2A tells of is put back for the menu's time and
; brought in again behind it. The palettes come back and the choice is dealt with.
; WAITS: for the vertical blank before and after (bits of $EC), and as the menu does.
; Entry: the two values the menu is given, kept at $10 and $12. Exit: nothing.
    %at($C1CB38, $C1CB38)
MenuOpenRing:
    rep #$20
    stx.b work_a
    sty.b work_c
    phb
    jsr.w ScreenKeepColoursFar
    sep #$20
    lda.b #$01
    sta.b blank_wanted
.L1:
    bit.b blank_wanted
    bne .L1
    lda.b colour_shift_mode
    pha
    jsl low(ScreenColoursExchange)
    stz.b colour_shift_mode
    rep #$10
    ldx.b work_a
    ldy.b work_c
    lda.b #$00
    xba
    lda.b object_tiles_flip+1
    jsl RingDoorOpen
    sep #$20
    stz.b blank_wanted
    pla
    sta.b colour_shift_mode
    jsl low(ScreenColoursExchange)
    jsl low(ScreenSpriteColoursBack)
    jsr.w MenuActionStart
    plb
    sep #$20
    lda.b #$06
    sta.b blank_wanted
.L2:
    bit.b blank_wanted
    bne .L2
    rtl

; @routine C1:CB82 ScreenKeepColoursFar
; WHAT IT DOES: Keeps the sprite palettes before a menu, for a caller with another data bank.
; HOW: Sets the data bank to that of work RAM and goes on into ScreenKeepColours.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CB82, $C1CB82)
ScreenKeepColoursFar:
    sep #$20
    lda.b #$7E
    pha
    plb

; @routine C1:CB88 ScreenKeepColours
; WHAT IT DOES: Keeps the sprite palettes and gives the sprites on the screen the ones the menu leaves alone.
; HOW: Goes through sprites 64 to 127 of the list. Bit 3 of $99, moved to the
; top of the word at $00, says which half is wanted: with it set, sprites with
; palettes 0 to 3 get 4; without it, those with 4 to 7 get 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CB88, $C1CB88)
ScreenKeepColours:
    jsl low(ScreenSpriteColoursKeep)
    rep #$30
    ldy.w #$0100
    lda.b object_tiles_flip
    asl a
    asl a
    asl a
    asl a
    sta.b scratch_a
.L1:
    lda.w sprite_table+2,y
    and.w #$0E00
    bit.b scratch_a
    bpl .L2
    cmp.w #$0800
    bcs .L4
    lda.w sprite_table+2,y
    and.w #$F1FF
    ora.w #$0800
    bra .L3
.L2:
    cmp.w #$0800
    bcc .L4
    lda.w sprite_table+2,y
    and.w #$F1FF
.L3:
    sta.w sprite_table+2,y
.L4:
    iny
    iny
    iny
    iny
    cpy.w #$0200
    bcc .L1
    rts
