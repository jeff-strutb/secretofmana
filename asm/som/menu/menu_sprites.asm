; The menu's sprites: hiding them all, and the action grid's blinking cursors.

; @routine C0:1ED1 MenuCursorBlink
; WHAT IT DOES: Makes the cursor of the action grid screen blink, a change every ten frames.
; HOW: Turns both priority bits of its sprites over, so that they go behind the
; windows and come back in front.
; WAITS: no.
; Entry: Y of the main loop. Exit: the same, or 0 when the cursor changed.
    %at($C01ED1, $C0222E)
MenuCursorBlink:
    lda.w menu_screen
    cmp.b #$04
    bne .L2
    dec.w cursor_blink_wait
    bne .L2
    lda.b #$00
    xba
    jsr.w MenuCursorSprites
.L1:
    lda.w window_map+3,x
    eor.b #$30
    sta.w window_map+3,x
    inx
    inx
    inx
    inx
    dey
    bne .L1
    lda.b #$0A
    sta.w cursor_blink_wait
    lda.b #$04
    tsb.w menu_flags
.L2:
    rts

; @routine C0:1EFD MenuCursorShow
; WHAT IT DOES: Leaves the blinking cursor in front, before another one takes over.
; HOW: Sets both priority bits of its sprites.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C01EFD, $C0225A)
MenuCursorShow:
    lda.b #$00
    xba
    jsr.w MenuCursorSprites
.L1:
    lda.w window_map+3,x
    ora.b #$30
    sta.w window_map+3,x
    inx
    inx
    inx
    inx
    dey
    bne .L1
    lda.b #$04
    tsb.w menu_flags
    rts

; @routine C0:1F18 MenuCursorSprites
; WHAT IT DOES: Says which sprites are the cursor that blinks now.
; HOW: A table of pairs, first byte and number: one pair for each character's
; grid cursor, the fourth for the charge gauge.
; WAITS: no.
; Entry: a high byte for both results; the callers give 0.
; Exit: X the offset of the first in the sprite list, Y how many.
    %at($C01F18, $C02275)
MenuCursorSprites:
    lda.w menu_state
    bit.b #$20
    beq .L1
    lda.b #$03
    bra .L2
.L1:
    lda.l bank0(menu_character)
.L2:
    asl a
    tax
    lda.l cursor_sprites,x
    pha
    lda.l cursor_sprites+1,x
    tay
    pla
    tax
    rts

; @routine C0:1F36 MenuSpritesHideAll
; WHAT IT DOES: Empties the menu's sprite list.
; HOW: Puts all 128 below the screen at $F8,$F8 with tile and attributes 0, and
; clears the 32 bytes of their high bits.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C01F36, $C02293)
MenuSpritesHideAll:
    ldx.w #$0000
    ldy.w #$0080
    rep #$20
    lda.w #$F8F8
.L1:
    sta.w window_map,x
    inx
    inx
    stz.w window_map,x
    inx
    inx
    dey
    bne .L1
    sep #$20
    ldy.w #$0020
.L2:
    stz.w window_map,x
    inx
    dey
    bne .L2
    rts
