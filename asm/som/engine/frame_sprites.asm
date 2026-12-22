; The sprite table of a frame: beginning it and hiding what is left over.

; @routine C0:BCAB SpriteHideLeftOver
; WHAT IT DOES: Hides the sprites that the frame before used and this one does not.
; HOW: From the first free sprite on each gets the place 255, 224, below the
; picture, up to where the last frame ended or the table does, and that one too.
; Then the end is noted for the next frame.
; WAITS: no.
; Entry: the first free sprite in $7C. Exit: nothing.
    %at($C0BCAB, $C0BCAB)
SpriteHideLeftOver:
    rep #$30
    ldx.b sprite_next
    lda.w #$E0FF
.L1:
    cpx.w sprites_before
    bcs .L2
    sta.w sprite_table,x
    inx
    inx
    inx
    inx
    cpx.w #$01FC
    bcc .L1
.L2:
    sta.w sprite_table,x
    lda.b sprite_next
    sta.w sprites_before
    rts

; @routine C0:BCCC SpriteBeginFrame
; WHAT IT DOES: Begins the sprites of a new frame.
; HOW: Sets the counters to the first sprite and clears the table of the ninth x
; bits. While $CFF7 is not 0 another call puts its sprites in first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0BCCC, $C0BCCC)
SpriteBeginFrame:
    rep #$30
    lda.w #$0001
    sta.b sprite_high_bit
    stz.b sprite_high_byte
    stz.b sprite_next
    stz.b sprite_next+1
    ldx.w #$0200
.L1:
    stz.w sprite_table,x
    inx
    inx
    cpx.w #$0220
    bcc .L1
    sep #$20
    lda.l event_flags+247
    beq .L2
    jsl EffectDoorUpdate
.L2:
    rts
