; Spell effects: the stars that flash up round a target, for spells $0D and $1F.

; @routine C1:2C15 EffectStarOpenFar
; WHAT IT DOES: Far door to the start of the stars.
; HOW: A call and a far return.
; WAITS: as the start does.
; Entry: the effect's record. Exit: nothing.
    %at($C12C15, $C12C15)
EffectStarOpenFar:
    jsr.w EffectStarOpen
    rtl

; @routine C1:2C19 EffectStarOpen
; WHAT IT DOES: Starts the stars: loads their pictures and sets a pair of stars at every
; target.
; HOW: Effect number 5 is shown twice, in other colours: the first time at the actor who cast
; the spell, whatever the targets are, and a flag asks for the second time, at the targets.
; Every target of the effect's record gets the stars' record and the routines that move and
; end them; so do the pictures. With 0 targets the loop would run 256 times.
; WAITS: until the pictures are loaded, over some vertical blanks.
; Entry: the effect's record. Exit: nothing.
    %at($C12C19, $C12C19)
EffectStarOpen:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$000A
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    sty.b fp+2
    stz.b fp+10
    lda.b #$FF
    sta.b fp+9
    ldx.w #$FAFD
    lda.w effect_number,y
    cmp.b #$01
    beq .L2
    ldx.w #$FB0D
    cmp.b #$03
    beq .L2
    lda.w effect_once_more,y
    beq .L1
    ldx.w #$FB2D
    bra .L2
.L1:
    lda.b #$01
    sta.b fp+10
    lda.w effect_caster+1,y
    and.b #$1E
    lsr a
    sta.b fp+9
    ldx.w #$FB1D
.L2:
    jsl EffectDoorPicturesOpen
    stx.b fp+7
    ldy.b fp+2
    lda.b fp+10
    sta.w effect_once_more,y
    rep #$20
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
.L3:
    stx.b fp+4
    lda.b fp+9
    cmp.b #$FF
    bne .L4
    lda.w record_head,x
.L4:
    ldx.b fp+7
    jsr.w EffectStarMake
    rep #$20
    txa
    ldx.b fp+4
    sta.w record_head+2,x
    lda.w #$2C10
    sta.w record_head+4,x
    lda.w #$2C0B
    sta.w record_head+6,x
    clc
    txa
    adc.w #$0008
    tax
    sep #$20
    dec.b fp+1
    bne .L3
    plb
    rep #$20
    tsc
    clc
    adc.w #$000A
    tcs
    plp
    pld
    rts

; @routine C1:2CC7 EffectStarMake
; WHAT IT DOES: Makes the record of the two stars at one target.
; HOW: Takes $3A cleared bytes, writes the target's place into them, sets both stars to a
; frame past the last, so that they start with a new place, and takes ten sprites for each.
; WAITS: no.
; Entry: the target's number in the low byte; the record of the pictures, whose palette the
; sprites get. Exit: the stars' record.
    %at($C12CC7, $C12CC7)
EffectStarMake:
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
    ldx.w #$003A
    lda.b #$00
    jsl EffectDoorMemoryTake
    stx.b fp+2
    clc
    rep #$20
    txa
    adc.w #$0034
    tax
    sep #$20
    lda.b fp+1
    jsl EffectDoorActorPlace
    ldx.b fp+2
    lda.b #$14
    sta.w stars_flashes_left,x
    lda.b #$0A
    sta.w effect_colours_place,x
    sta.w shadow_blend_colour,x
    lda.b fp+4
    xba
    lda.b #$0A
    jsl EffectDoorSpritesTake
    rep #$20
    lda.b fp+2
    clc
    adc.w #$001A
    tax
    sep #$20
    lda.b fp+4
    xba
    lda.b #$0A
    jsl EffectDoorSpritesTake
    ldx.b fp+2
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine C1:2D34 EffectStarCloseFar
; WHAT IT DOES: Far door to the end of the stars.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the stars' record. Exit: nothing.
    %at($C12D34, $C12D34)
EffectStarCloseFar:
    jsr.w EffectStarClose
    rtl

; @routine C1:2D38 EffectStarClose
; WHAT IT DOES: Gives back the sprites and the memory of the two stars at a target.
; HOW: Ten sprites for each star, then the record.
; WAITS: no.
; Entry: the stars' record. Exit: nothing.
    %at($C12D38, $C12D38)
EffectStarClose:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    stx.b fp+1
    lda.w #$000A
    jsl EffectDoorSpritesGive
    lda.b fp+1
    clc
    adc.w #$001A
    tax
    lda.w #$000A
    jsl EffectDoorSpritesGive
    ldx.b fp+1
    jsl EffectDoorMemoryGive
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine C1:2D63 EffectStarDraw
; WHAT IT DOES: Draws one star in the frame it is at.
; HOW: A frame is a row of 20 bytes at DC:FB3D, two for each of the ten sprites.
; WAITS: no.
; Entry: the star's record. Exit: only A's high byte, as the last sprite's call leaves it.
    %at($C12D63, $C12D63)
EffectStarDraw:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    sep #$20
    lda.w effect_colours_place,x
    sta.b fp+1
    asl a
    asl a
    clc
    adc.b fp+1
    asl a
    asl a
    rep #$20
    and.w #$00FF
    clc
    adc.w #$FB3D
    sec
    sbc.w #$F800
    txy
    tax
    lda.w effect_colours_pause,y
    pha
    lda.w effect_colours_set,y
    pha
    sep #$20
    lda.b #$0A
    sta.b fp+4
.L1:
    sty.b fp+2
    jsl EffectDoorPieceDraw
    ldy.b fp+2
    iny
    iny
    dec.b fp+4
    bne .L1
    ply
    ply
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine C1:2DB0 EffectStarPlace
; WHAT IT DOES: Gives a star a new place near its target.
; HOW: Up to 32 dots to either side of the target's place, across and down, by chance. The
; star's frame is set to between 0 and minus 3, so that it waits a little before it shows.
; WAITS: no.
; Entry: the star's record, the target's place in it. Exit: only A's high byte, as the last
; random number leaves it.
    %at($C12DB0, $C12DB0)
EffectStarPlace:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    stx.b fp+1
    sty.b fp+3
    lda.w #$0040
    jsl EffectDoorRandomBelow
    sec
    sbc.w #$0020
    ldy.b fp+3
    clc
    adc.w record_head+2,y
    ldx.b fp+1
    sta.w effect_colours_set,x
    lda.w #$0040
    jsl EffectDoorRandomBelow
    sec
    sbc.w #$0020
    ldy.b fp+3
    clc
    adc.w record_head,y
    ldx.b fp+1
    sta.w effect_colours_pause,x
    sep #$20
    lda.b #$04
    jsl EffectDoorRandomBelow
    eor.b #$FF
    inc a
    ldx.b fp+1
    sta.w effect_colours_place,x
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine C1:2E02 EffectStarStepFar
; WHAT IT DOES: Far door to the step of the stars.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the stars' record. Exit: as the step's.
    %at($C12E02, $C12E02)
EffectStarStepFar:
    jsr.w EffectStarStep
    rtl

; @routine C1:2E06 EffectStarStep
; WHAT IT DOES: Moves the stars at one target on by a frame.
; HOW: The two stars take turns, one a call. A star past its last frame gets a new place, as
; long as the count of flashes allows; after that it is marked as over. A frame below 0 only
; waits.
; WAITS: no.
; Entry: the stars' record. Exit: the low byte is $FF while there is more to come, 0 at the
; end; the high byte is left over from the work and masked by the caller.
    %at($C12E06, $C12E06)
EffectStarStep:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    sep #$20
    lda.w stars_flashes_left,x
    beq .L6
    stx.b fp+1
    lda.w stars_turn,x
    eor.b #$FF
    sta.w stars_turn,x
    beq .L1
    clc
    rep #$20
    txa
    adc.w #$001A
    tax
    sep #$20
.L1:
    stx.b fp+3
.L2:
    lda.w effect_colours_place,x
    bmi .L5
    cmp.b #$0A
    bcc .L4
    ldy.b fp+1
    lda.w stars_flashes_left,y
    dec a
    sta.w stars_flashes_left,y
    cmp.b #$02
    bcc .L3
    clc
    rep #$20
    tya
    adc.w #$0034
    tay
    sep #$20
    jsr.w EffectStarPlace
    ldx.b fp+3
    bra .L2
.L3:
    lda.b #$80
    sta.w effect_colours_place,x
    bra .L5
.L4:
    jsr.w EffectStarDraw
    ldx.b fp+3
.L5:
    inc.w effect_colours_place,x
    ldx.b fp+1
    lda.w stars_flashes_left,x
    beq .L6
    lda.b #$FF
.L6:
    sta.b 4,s
    pla
    pla
    pla
    pla
    plp
    pld
    rts
