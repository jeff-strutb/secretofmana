; Spell effects: number 2, spell $24, a large picture at each target that changes between two frames.

; @routine DC:F927 EffectKind2OpenFar
; WHAT IT DOES: Far door to the start of effect number 2.
; HOW: A call and a far return.
; WAITS: as the start does.
; Entry: the effect's record. Exit: nothing.
    %at($DCF927, $DCF927)
EffectKind2OpenFar:
    jsr.w EffectKind2Open
    rtl

; @routine DC:F92B EffectKind2Open
; WHAT IT DOES: Starts effect number 2: loads its pictures and sets one up at every target.
; HOW: Once in 64 times, by chance, another effect that has no number is started instead. Else the effect
; lasts 270 frames; the pictures and every target get their records and the routines that move and end them.
; With 0 targets the loop would run 256 times.
; WAITS: until the pictures are loaded, over some vertical blanks.
; Entry: the effect's record. Exit: nothing.
    %at($DCF92B, $DCF92B)
EffectKind2Open:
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
    sty.b fp+2
    lda.w #$0040
    jsl EffectDoorRandomBelow
    ldy.b fp+2
    tax
    bne .L1
    jsl EffectGustOpenFar
    bra .L3
.L1:
    ldx.w #$F8D7
    jsl EffectDoorPicturesOpen
    stx.b fp+7
    txa
    ldx.b fp+2
    sta.w effect_pictures,x
    lda.w #$010E
    sta.w effect_frames_most,x
    lda.w #$3711
    sta.w effect_pictures_step,x
    lda.w #$345A
    sta.w effect_pictures_end,x
    sep #$20
    lda.w effect_target_count,x
    sta.b fp+1
.L2:
    stx.b fp+4
    lda.w record_head,x
    ldx.b fp+7
    jsr.w EffectKind2Make
    rep #$20
    txa
    ldx.b fp+4
    sta.w record_head+2,x
    lda.w #$2C01
    sta.w record_head+4,x
    lda.w #$2BFC
    sta.w record_head+6,x
    clc
    txa
    adc.w #$0008
    tax
    sep #$20
    dec.b fp+1
    bne .L2
.L3:
    plb
    rep #$20
    tsc
    clc
    adc.w #$0008
    tcs
    plp
    pld
    rts

; @routine DC:F9B1 EffectKind2Make
; WHAT IT DOES: Makes the record of the picture at one target.
; HOW: Takes cleared work RAM, writes the target's place into it and takes 16 sprites. Targets with an odd
; number begin with the second frame, so that neighbours do not change together.
; WAITS: no.
; Entry: the target's number in the low byte; the record of the pictures, whose palette the sprites get.
; Exit: the picture's record.
    %at($DCF9B1, $DCF9B1)
EffectKind2Make:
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
    sta.b fp+1
    lda.w effect_colours_place,x
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$07
    sta.b fp+4
    ldx.w #$0026
    lda.b #$00
    jsl EffectDoorMemoryTake
    stx.b fp+2
    clc
    rep #$20
    txa
    adc.w #$0020
    tax
    sep #$20
    lda.b fp+1
    jsl EffectDoorActorPlace
    ldx.b fp+2
    lda.b fp+1
    and.b #$01
    sta.w effect_heading,x
    lda.b fp+4
    xba
    lda.b #$10
    jsl EffectDoorSpritesTake
    ldx.b fp+2
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine DC:FA04 EffectKind2CloseFar
; WHAT IT DOES: Far door to the end of effect number 2 at one target.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the picture's record. Exit: nothing.
    %at($DCFA04, $DCFA04)
EffectKind2CloseFar:
    jsr.w EffectKind2Close
    rtl

; @routine DC:FA08 EffectKind2Close
; WHAT IT DOES: Gives back the sprites and the memory of the picture at one target.
; HOW: The 16 sprites first, then the record that lists them.
; WAITS: no.
; Entry: the picture's record. Exit: nothing.
    %at($DCFA08, $DCFA08)
EffectKind2Close:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    stx.b fp+1
    lda.w #$0010
    jsl EffectDoorSpritesGive
    ldx.b fp+1
    jsl EffectDoorMemoryGive
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine DC:FA25 EffectKind2Draw
; WHAT IT DOES: Draws the picture at one target in the frame it is at.
; HOW: A frame is a row of 32 bytes at DC:F8E7, two for each of the 16 sprites. The table is reached by its
; distance from DC:F800.
; WAITS: no.
; Entry: the picture's record. Exit: only A's high byte, as the last sprite's call leaves it.
    %at($DCFA25, $DCFA25)
EffectKind2Draw:
    phd
    php
    rep #$20
    phb
    phx
    tsc
    tcd
    sep #$20
    lda.w effect_heading,x
    asl a
    asl a
    asl a
    asl a
    asl a
    rep #$20
    and.w #$00FF
    clc
    adc.w #$F8E7
    sec
    sbc.w #$F800
    txy
    tax
    lda.w actor_x,y
    pha
    lda.w actor_y,y
    pha
    sep #$20
    lda.b #$10
    sta.b fp+1
.L1:
    sty.b fp+2
    jsl EffectDoorPieceDraw
    ldy.b fp+2
    iny
    iny
    dec.b fp+1
    bne .L1
    ply
    ply
    pla
    pla
    pla
    plp
    pld
    rts

; @routine DC:FA6A EffectKind2StepFar
; WHAT IT DOES: Far door to one step of effect number 2 at one target.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the picture's record. Exit: as the step's.
    %at($DCFA6A, $DCFA6A)
EffectKind2StepFar:
    jsr.w EffectKind2Step
    rtl

; @routine DC:FA6E EffectKind2Step
; WHAT IT DOES: Does one step of the picture at one target: draws it and goes on to the other frame.
; HOW: Two frames in turn. It never ends by itself.
; WAITS: no.
; Entry: the picture's record. Exit: a low byte of $FF: the picture goes on.
    %at($DCFA6E, $DCFA6E)
EffectKind2Step:
    phd
    php
    rep #$20
    sep #$20
    phx
    jsr.w EffectKind2Draw
    plx
    lda.w effect_heading,x
    inc a
    cmp.b #$02
    bcc .L1
    lda.b #$00
.L1:
    sta.w effect_heading,x
    lda.b #$FF
    plp
    pld
    rts
