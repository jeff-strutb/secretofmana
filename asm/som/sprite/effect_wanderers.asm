; Small sprites that wander over the screen, up to 24 of them, drawn over the game's own. They
; use the sprites and the memory of the spell effects.

; @routine C1:481F EffectWanderersOpen
; WHAT IT DOES: Gets everything ready for the wandering sprites.
; HOW: Clears the effects' variables and the memory they share out, opens the sprite records
; (single sprites, layer 3, the table of high bits left alone) and makes the wanderers' record,
; whose address it keeps.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1481F, $C1481F)
EffectWanderersOpen:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$8438
    sec
    sbc.w #$8200
    tax
    jsr.w EffectMemoryOpen
    lda.w #$0F03
    jsr.w EffectSpritesOpen
    jsl EffectWanderersMake
    stx.w effect_wanderers
    plb
    plp
    pld
    rts

; @routine C1:4848 EffectWanderersReserve
; WHAT IT DOES: Sets the first 24 sprites of the table aside for the wanderers.
; HOW: Moves them off the screen with $F0 in their $60 bytes, clears their high bits, and has
; the game's own sprites begin behind them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C14848, $C14848)
EffectWanderersReserve:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    rep #$20
    lda.w #$F0F0
    sta.w sprite_table
    ldx.w #$0800
    ldy.w #$0801
    lda.w #$005E
    mvn $00,$00
    lda.w #$0000
    sta.w sprite_high_table
    ldx.w #$0A00
    ldy.w #$0A01
    lda.w #$0004
    mvn $00,$00
    lda.w #$0060
    sta.l bank0(sprite_next)
    lda.w #$0006
    sta.l bank0(sprite_high_byte)
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine C1:4892 EffectWanderersUpdate
; WHAT IT DOES: Moves and draws the wandering sprites, if there are to be any.
; HOW: The low four bits of $CFF7 tell how lively they are, 0 for none: the table at DC:FE8A
; has the time between two new ones. A shorter time cuts the wait that is running short. Bit 3
; of the flags for the vertical blank asks for the sprites to be sent.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C14892, $C14892)
EffectWanderersUpdate:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    lda.l wanderer_rate
    and.w #$000F
    beq .L2
    dec a
    asl a
    tax
    lda.l wanderer_intervals,x
    ldx.w effect_wanderers
    sta.w wanderer_interval,x
    cmp.w wanderer_wait,x
    bcs .L1
    sta.w wanderer_wait,x
.L1:
    sep #$20
    jsr.w EffectWanderersReserve
    ldx.w effect_wanderers
    jsl EffectWanderersStep
    lda.l bank0(blank_wanted)
    ora.b #$08
    sta.l bank0(blank_wanted)
.L2:
    plb
    plp
    pld
    rts
