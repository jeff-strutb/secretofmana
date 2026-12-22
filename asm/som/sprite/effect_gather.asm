; Spell effects: the five lights that close in on a target, effect number 3, spell $25.
; 
; The record of the lights at one target, $58 bytes: five pieces of 16 bytes, then
; +$50 the target's line   +$52 its place across   +$54 how many flights are left
; +$56 number of the target, counted down
; A piece:
; +0 its sprite   +2 line, a fraction and a word   +5 place across, the same
; +8 pace of the line, 24 bits   +11 pace across, 24 bits
; +14 frame of the flight; below 0 it waits

; @routine D3:EA00 EffectGatherOpenFar
; WHAT IT DOES: Far door to the start of the lights that close in.
; HOW: A call and a far return.
; WAITS: as the start does.
; Entry: the effect's record. Exit: nothing.
    %at($D3EA00, $D3EA00)
EffectGatherOpenFar:
    jsr.w EffectGatherOpen
    rtl

; @routine D3:EA04 EffectGatherOpen
; WHAT IT DOES: Starts the lights that close in on every target; when the effect is shown the
; second time, starts the stars in their place.
; HOW: The first time it loads the pictures, sets the flag that asks for a second showing and
; makes a record for every target, with the routines that move and end it. Each record is given
; the number of targets still to come, itself included. The second time it clears the flag
; after the stars are set. With 0 targets the loop would run 256 times.
; WAITS: until the pictures are loaded, over some vertical blanks.
; Entry: the effect's record. Exit: nothing.
    %at($D3EA04, $D3EA04)
EffectGatherOpen:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0007
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w effect_once_more,y
    beq .L1
    phy
    jsl EffectStarOpenFar
    plx
    stz.w effect_once_more,x
    bra .L3
.L1:
    sty.b fp+2
    ldx.w #$F81E
    jsl EffectDoorPicturesOpen
    stx.b fp+6
    txa
    ldx.b fp+2
    sta.w effect_pictures,x
    lda.w #$0001
    sta.w effect_once_more,x
    lda.w #$0000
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
    ldx.b fp+6
    jsr.w EffectGatherMake
    lda.b fp+1
    sta.w lights_targets_left,x
    rep #$20
    txa
    ldx.b fp+4
    sta.w record_head+2,x
    lda.w #$2805
    sta.w record_head+4,x
    lda.w #$280A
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
    adc.w #$0007
    tcs
    plp
    pld
    rts

; @routine D3:EA93 EffectGatherLaunch
; WHAT IT DOES: Sends one light on a new flight to the target, from a random side.
; HOW: The start is one of 16 points on a circle of $60 dots round the target. In the frame n
; of its flight, counted from 1, a light goes n steps, so 20 frames are 210 steps: the way is
; divided by 210, with a fraction of 8 bits. With no flights left the light is set to wait for
; good.
; WAITS: no.
; Entry: the record of the lights, the piece in it. Exit: nothing.
    %at($D3EA93, $D3EA93)
EffectGatherLaunch:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$000B
    tcd
    tcs
    lda.w lights_flights_left,x
    bne .L1
    lda.w #$8000
    sta.w record_head+14,y
    jmp.w .L10
.L1:
    dec a
    sta.w lights_flights_left,x
    sty.b fp+1
    stx.b fp+8
    lda.w lights_target_across,x
    sta.b fp+3
    lda.w lights_target_line,x
    sta.b fp+5
    lda.w #$0000
    sta.w record_head+14,y
    sep #$20
    jsl EffectDoorRandomBelow
    and.b #$F0
    sta.b fp+7
    ldx.w #$0060
    lda.b fp+7
    jsl EffectDoorLongSine
    rep #$20
    txa
    clc
    adc.b fp+5
    ldy.b fp+1
    sta.w record_head+3,y
    ldx.w #$0060
    lda.b fp+7
    jsl EffectDoorLongCosine
    txa
    clc
    adc.b fp+3
    ldy.b fp+1
    sta.w record_head+6,y
    ldx.b fp+8
    lda.w lights_target_line,x
    stz.b fp+10
    sec
    sbc.w record_head+3,y
    bmi .L2
    bvc .L4
    bra .L3
.L2:
    bvs .L4
.L3:
    dec.b fp+10
    eor.w #$FFFF
    inc a
.L4:
    xba
    sta.l WRDIVL
    sep #$20
    lda.b #$D2
    sta.l WRDIVB
    rep #$20
    pha
    pla
    pha
    pla
    lda.l RDDIVL
    lsr.b fp+10
    bcc .L5
    eor.w #$FFFF
    inc a
.L5:
    sta.w record_head+8,y
    sep #$20
    lda.b fp+10
    sta.w record_head+10,y
    rep #$20
    lda.w lights_target_across,x
    stz.b fp+10
    sec
    sbc.w record_head+6,y
    bmi .L6
    bvc .L8
    bra .L7
.L6:
    bvs .L8
.L7:
    dec.b fp+10
    eor.w #$FFFF
    inc a
.L8:
    xba
    sta.l WRDIVL
    sep #$20
    lda.b #$D2
    sta.l WRDIVB
    rep #$20
    pha
    pla
    pha
    pla
    lda.l RDDIVL
    lsr.b fp+10
    bcc .L9
    eor.w #$FFFF
    inc a
.L9:
    sta.w record_head+11,y
    sep #$20
    lda.b fp+10
    sta.w record_head+13,y
    rep #$20
.L10:
    tsc
    clc
    adc.w #$000B
    tcs
    plp
    pld
    rts

; @routine D3:EB83 EffectGatherMake
; WHAT IT DOES: Makes the record of the five lights at one target.
; HOW: Takes $58 cleared bytes, writes the target's place into them, takes five sprites and
; sends each on its first flight, with a random wait of up to 127 frames before it. The number
; of the pictures' palette is worked out and never used: the sprites keep the one their records
; have.
; WAITS: no.
; Entry: the target's number in the low byte; the record of the pictures. Exit: the lights'
; record.
    %at($D3EB83, $D3EB83)
EffectGatherMake:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    lda.b 7,s
    sep #$20
    sta.b fp+1
    lda.w effect_colours_place,x
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$07
    sta.b fp+6
    ldx.w #$0058
    lda.b #$00
    jsl EffectDoorMemoryTake
    stx.b fp+2
    rep #$20
    lda.w #$0032
    sta.w lights_flights_left,x
    clc
    txa
    adc.w #$0050
    tax
    lda.b fp+1
    jsl EffectDoorActorPlace
    ldx.b fp+2
    lda.w #$0005
    sta.b fp+7
.L1:
    stx.b fp+4
    lda.w #$000F
    jsl EffectDoorSpriteTake
    txa
    ldy.b fp+4
    sta.w record_head,y
    ldx.b fp+2
    jsr.w EffectGatherLaunch
    lda.w #$0080
    jsl EffectDoorRandomBelow
    eor.w #$FFFF
    inc a
    ldx.b fp+4
    sta.w record_head+14,x
    clc
    txa
    adc.w #$0010
    tax
    dec.b fp+7
    bne .L1
    ldx.b fp+2
    tsc
    clc
    adc.w #$0008
    tcs
    plp
    pld
    rts

; @routine D3:EBFF EffectGatherCloseFar
; WHAT IT DOES: Far door to the end of the lights at one target.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the lights' record. Exit: nothing.
    %at($D3EBFF, $D3EBFF)
EffectGatherCloseFar:
    jsr.w EffectGatherClose
    rtl

; @routine D3:EC03 EffectGatherClose
; WHAT IT DOES: Gives back the sprites and the memory of the lights at one target.
; HOW: The five sprites, then the record.
; WAITS: no.
; Entry: the lights' record. Exit: nothing.
    %at($D3EC03, $D3EC03)
EffectGatherClose:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    stx.b fp+3
    txy
    lda.w #$0005
    sta.b fp+1
.L1:
    sty.b fp+5
    ldx.w record_head,y
    jsl EffectDoorSpriteGive
    ldy.b fp+5
    clc
    tya
    adc.w #$0010
    tay
    dec.b fp+1
    bne .L1
    ldx.b fp+3
    jsl EffectDoorMemoryGive
    plb
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine D3:EC44 EffectGatherMovePiece
; WHAT IT DOES: Moves one light on by a frame and draws it.
; HOW: A light that waits is hidden and its wait counted up to 0. One in flight goes one step
; more than in the frame before, so it falls faster and faster into the target. Its picture is
; one of five, chosen by the square of the frame divided by 37. After 20 frames it is sent out
; again.
; WAITS: no.
; Entry: the record of the lights, the piece in it. Exit: $FF if the light was in flight, 0 if
; it waited.
    %at($D3EC44, $D3EC44)
EffectGatherMovePiece:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    lda.w record_head+14,y
    bpl .L1
    inc a
    sta.w record_head+14,y
    ldx.w record_head,y
    jsl EffectDoorSpriteHide
    lda.w #$0000
    jmp.w .L5
.L1:
    stx.b fp+3
    sty.b fp+5
    inc a
    sta.b fp+1
.L2:
    sep #$20
    lda.w record_head+2,y
    clc
    adc.w record_head+8,y
    sta.w record_head+2,y
    rep #$20
    lda.w record_head+3,y
    adc.w record_head+9,y
    sta.w record_head+3,y
    dec.b fp+1
    bne .L2
    pha
    lda.w record_head+14,y
    inc a
    sta.b fp+1
.L3:
    sep #$20
    lda.w record_head+5,y
    clc
    adc.w record_head+11,y
    sta.w record_head+5,y
    rep #$20
    lda.w record_head+6,y
    adc.w record_head+12,y
    sta.w record_head+6,y
    dec.b fp+1
    bne .L3
    pha
    lda.w record_head+14,y
    sep #$20
    xba
    lda.w record_head+14,y
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    sta.l WRDIVL
    sep #$20
    lda.b #$25
    sta.l WRDIVB
    rep #$20
    pha
    pla
    pha
    pla
    lda.l RDDIVL
    and.w #$FFFE
    clc
    adc.w #$F82E
    sec
    sbc.w #$F800
    tax
    jsl EffectDoorPieceDraw
    pla
    pla
    ldy.b fp+5
    lda.w record_head+14,y
    inc a
    sta.w record_head+14,y
    cmp.w #$0014
    bcc .L4
    ldx.b fp+3
    jsr.w EffectGatherLaunch
.L4:
    lda.w #$FFFF
.L5:
    sta.b 5,s
    tsc
    clc
    adc.w #$0004
    tcs
    pla
    plp
    pld
    rts

; @routine D3:ED09 EffectGatherStepFar
; WHAT IT DOES: Far door to the step of the lights at one target.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the lights' record. Exit: as the step's.
    %at($D3ED09, $D3ED09)
EffectGatherStepFar:
    jsr.w EffectGatherStep
    rtl

; @routine D3:ED0D EffectGatherStep
; WHAT IT DOES: Moves the five lights at one target on by a frame.
; HOW: One piece after the other. It is over when all of them wait and no flight is left.
; WAITS: no.
; Entry: the lights' record. Exit: the low byte is $FF while there is more to come, 0 at the
; end; the high byte is left over from the address behind the last piece.
    %at($D3ED0D, $D3ED0D)
EffectGatherStep:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0007
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    stx.b fp+4
    txy
    lda.b #$05
    sta.b fp+1
    stz.b fp+2
.L1:
    sty.b fp+6
    ldx.b fp+4
    jsr.w EffectGatherMovePiece
    cmp.b #$00
    beq .L2
    inc.b fp+2
.L2:
    ldy.b fp+6
    clc
    rep #$20
    tya
    adc.w #$0010
    tay
    sep #$20
    dec.b fp+1
    bne .L1
    ldx.b fp+4
    lda.w lights_flights_left,x
    ora.b fp+2
    beq .L3
    lda.b #$FF
.L3:
    plb
    rep #$20
    sta.b 6,s
    tsc
    clc
    adc.w #$0005
    tcs
    pla
    plp
    pld
    rts
