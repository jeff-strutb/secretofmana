; Spell effects: the pieces that fly past the target from the right, an effect without a number:
; its start and its end. Effect code in bank DC starts it in place of its own, one time in 64.
; 
; The record of the pieces at one target, $14A bytes: 20 pieces of 16 bytes:
; +0 its sprite   +2 line   +4 place across   +6 fraction of that
; +8 speed to the right, a word below 0   +10 fraction of the speed
; +12 its picture, 0 to 3; $FFFF: not under way   +14 frames until the next picture
; then
; +$140 the target's line   +$142 its place across
; +$144 the piece that was sent last   +$146 how many are still to be sent
; +$148 frames until the next one

; @routine D3:FD3F EffectGustOpenFar
; WHAT IT DOES: Far door to the start of the pieces that fly past.
; HOW: A call and a far return.
; WAITS: as the start does.
; Entry: the effect's record. Exit: nothing.
    %at($D3FD3F, $D3FD3F)
EffectGustOpenFar:
    jsr.w EffectGustOpen
    rtl

; @routine D3:FD43 EffectGustOpen
; WHAT IT DOES: Starts the effect: loads its pictures and makes the pieces for every target.
; HOW: The parts' records and the routines that move and end them go into the effect's record,
; and so do those of the pictures. The distance the last pieces start further off begins
; at 1. With 0 targets the loop would run 256 times.
; WAITS: until the pictures are loaded, over some vertical blanks.
; Entry: the effect's record. Exit: nothing.
    %at($D3FD43, $D3FD43)
EffectGustOpen:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0008
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$0001
    sta.w gust_last_distance
    sty.b fp+2
    ldx.w #$FE72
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
.L1:
    stx.b fp+4
    lda.w record_head,x
    ldx.b fp+7
    jsr.w EffectGustMake
    rep #$20
    txa
    ldx.b fp+4
    sta.w record_head+2,x
    lda.w #$481A
    sta.w record_head+4,x
    lda.w #$4815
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
    adc.w #$0008
    tcs
    plp
    pld
    rts

; @routine D3:FDBD EffectGustMake
; WHAT IT DOES: Makes the record of the pieces that fly past one target.
; HOW: Takes $14A cleared bytes, reads where the target stands, and gives each of the 20 pieces a
; sprite in the colours of the effect's pictures. None is under way; the first is due at once.
; WAITS: no.
; Entry: the target's number in A's low byte, the record of the pictures. Exit: the record.
    %at($D3FDBD, $D3FDBD)
EffectGustMake:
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
    sta.b fp+3
    lda.w effect_colours_place,x
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$07
    sta.b fp+6
    ldx.w #$014A
    lda.b #$00
    jsl EffectDoorMemoryTake
    stx.b fp+4
    clc
    rep #$20
    txa
    adc.w #$0140
    tax
    sep #$20
    lda.b fp+3
    jsl EffectDoorActorPlace
    ldx.b fp+4
    stz.b fp+7
    rep #$20
    lda.w #$0014
    sta.b fp+1
.L1:
    phx
    lda.w #$000F
    jsl EffectDoorSpriteTake
    lda.b fp+6
    sta.w record_head+1,x
    txa
    plx
    sta.w record_head,x
    lda.w #$FFFF
    sta.w record_head+12,x
    clc
    txa
    adc.w #$0010
    tax
    dec.b fp+1
    bne .L1
    ldx.b fp+4
    lda.w #$0001
    sta.w actor_kept_x,x
    lda.w #$0014
    sta.w actor_script_counters,x
    tsc
    clc
    adc.w #$0007
    tcs
    plp
    pld
    rts

; @routine D3:FE39 EffectGustCloseFar
; WHAT IT DOES: Far door to the end of the pieces that fly past.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the record of the pieces. Exit: nothing.
    %at($D3FE39, $D3FE39)
EffectGustCloseFar:
    jsr.w EffectGustClose
    rtl

; @routine D3:FE3D EffectGustClose
; WHAT IT DOES: Gives back all that the pieces at one target had taken.
; HOW: Their 20 sprites, then the record.
; WAITS: no.
; Entry: the record of the pieces. Exit: nothing.
    %at($D3FE3D, $D3FE3D)
EffectGustClose:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    stx.b fp+3
    txy
    lda.w #$0014
    sta.b fp+1
.L1:
    ldx.w record_head,y
    phy
    jsl EffectDoorSpriteGive
    pla
    clc
    adc.w #$0010
    tay
    dec.b fp+1
    bne .L1
    ldx.b fp+3
    jsl EffectDoorMemoryGive
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts
