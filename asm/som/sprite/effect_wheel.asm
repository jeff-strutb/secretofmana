; Spell effects: the pairs of bubbles that go round the target, effect number 4, spell $10.
; 
; The record, $EE bytes:
; +0 eight pairs of $1C bytes: two figures of 12 bytes, each +0 its four sprites,
; +8 line, +10 place across; then +$18 frames to the next picture, +$1A the picture
; +$E0 the target's line   +$E2 its place across   +$E4 the angle of the next pair
; +$E6 what the angle grows by   +$E8 frames to the next pair   +$EA which pair is next
; +$EC how many rounds of eight the wheel has gone this way

; @routine D3:F228 EffectWheelOpenFar
; WHAT IT DOES: Far door to the start of the wheel.
; HOW: A call and a far return.
; WAITS: as the start does.
; Entry: the effect's record. Exit: nothing.
    %at($D3F228, $D3F228)
EffectWheelOpenFar:
    jsr.w EffectWheelOpen
    rtl

; @routine D3:F22C EffectWheelOpen
; WHAT IT DOES: Starts the wheel: loads its pictures and sets it round the first target.
; HOW: Only the first target of the effect's record gets one. The effect lasts $EB frames.
; WAITS: until the pictures are loaded, over some vertical blanks.
; Entry: the effect's record. Exit: nothing.
    %at($D3F22C, $D3F22C)
EffectWheelOpen:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    sty.b fp+1
    ldx.w #$FC32
    jsl EffectDoorPicturesOpen
    stx.b fp+3
    txa
    ldx.b fp+1
    sta.w effect_pictures,x
    lda.w #$00EB
    sta.w effect_frames_most,x
    lda.w #$3711
    sta.w effect_pictures_step,x
    lda.w #$345A
    sta.w effect_pictures_end,x
    lda.w record_head,x
    ldx.b fp+3
    jsr.w EffectWheelMake
    txa
    ldx.b fp+1
    sta.w record_head+2,x
    lda.w #$2EE7
    sta.w record_head+4,x
    lda.w #$2EE2
    sta.w record_head+6,x
    plb
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine D3:F287 EffectWheelMake
; WHAT IT DOES: Makes the record of the wheel.
; HOW: Takes $EE cleared bytes, writes the target's place into them and takes four sprites for
; each of the sixteen figures. Original bug: the palette of the pictures is put in the high
; byte of A and at once overwritten, because the count is loaded with 16 bits; the sprites all
; get palette 0.
; WAITS: no.
; Entry: the target's number in the low byte; the record of the pictures. Exit: the wheel's
; record.
    %at($D3F287, $D3F287)
EffectWheelMake:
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
    sta.b fp+8
    lda.w effect_colours_place,x
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$07
    sta.b fp+7
    ldx.w #$00EE
    lda.b #$00
    jsl EffectDoorMemoryTake
    stx.b fp+5
    clc
    rep #$20
    txa
    adc.w #$00E0
    tax
    sep #$20
    lda.b fp+8
    jsl EffectDoorActorPlace
    ldx.b fp+5
    rep #$20
    lda.w #$0008
    sta.b fp+3
.L1:
    phx
    lda.w #$0002
    sta.b fp+1
.L2:
    phx
    lda.b fp+7
    xba
    lda.w #$0004
    jsl EffectDoorSpritesTake
    plx
    clc
    txa
    adc.w #$000C
    tax
    dec.b fp+1
    bne .L2
    plx
    clc
    txa
    adc.w #$001C
    tax
    dec.b fp+3
    bne .L1
    ldx.b fp+5
    lda.w #$0001
    sta.w wheel_pair_wait,x
    lda.w #$0010
    sta.w wheel_angle_step,x
    tsc
    clc
    adc.w #$0008
    tcs
    plp
    pld
    rts

; @routine D3:F306 EffectWheelCloseFar
; WHAT IT DOES: Far door to the end of the wheel.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the wheel's record. Exit: nothing.
    %at($D3F306, $D3F306)
EffectWheelCloseFar:
    jsr.w EffectWheelClose
    rtl

; @routine D3:F30A EffectWheelClose
; WHAT IT DOES: Gives back the sprites and the memory of the wheel.
; HOW: Four sprites for each of the sixteen figures, then the record.
; WAITS: no.
; Entry: the wheel's record. Exit: nothing.
    %at($D3F30A, $D3F30A)
EffectWheelClose:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    stx.b fp+5
    lda.w #$0008
    sta.b fp+3
.L1:
    phx
    lda.w #$0002
    sta.b fp+1
.L2:
    phx
    lda.w #$0004
    jsl EffectDoorSpritesGive
    plx
    clc
    txa
    adc.w #$000C
    tax
    dec.b fp+1
    bne .L2
    plx
    clc
    txa
    adc.w #$001C
    tax
    dec.b fp+3
    bne .L1
    ldx.b fp+5
    jsl EffectDoorMemoryGive
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine D3:F34F EffectWheelDrawFigure
; WHAT IT DOES: Draws one figure of the wheel in one of its five pictures.
; HOW: A picture is a row of 8 bytes at DC:FC42, two for each of the four sprites; the last
; picture is empty. A picture past the fifth draws nothing.
; WAITS: no.
; Entry: the picture in A's low byte, the figure. Exit: nothing.
    %at($D3F34F, $D3F34F)
EffectWheelDrawFigure:
    phd
    php
    rep #$30
    phb
    pha
    tsc
    tcd
    pla
    phx
    and.w #$00FF
    cmp.w #$0005
    bcs .L2
    phx
    txy
    asl a
    asl a
    asl a
    clc
    adc.w #$FC42
    sec
    sbc.w #$F800
    tax
    lda.w record_head+8,y
    pha
    lda.w record_head+10,y
    pha
    sep #$20
    lda.b #$04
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
    plx
    rep #$20
.L2:
    sep #$20
    pla
    pla
    pla
    plp
    pld
    rts

; @routine D3:F398 EffectWheelNextPair
; WHAT IT DOES: Sets the next pair of figures on the wheel, at two opposite points of a circle
; round the target.
; HOW: Every five frames, eight pairs to a round. For two rounds pairs appear, $10 of the full
; turn of 256 further each time; in the third none do, and after it the wheel turns the other
; way, with a sound heard from where the target is. The circle is $30 dots wide to each side.
; WAITS: as the sound program's call does.
; Entry: the wheel's record. Exit: nothing.
    %at($D3F398, $D3F398)
EffectWheelNextPair:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0010
    tcd
    tcs
    stx.b fp+7
    lda.w #$0005
    sta.w wheel_pair_wait,x
    lda.w wheel_pair_next,x
    sta.b fp+3
    inc a
    cmp.w #$0008
    bcc .L2
    lda.w blank_wanted,x
    inc a
    cmp.w #$0003
    bcc .L1
    sep #$20
    lda.w wheel_target_across,x
    xba
    lda.b #$49
    rep #$20
    jsl EffectDoorSound
    ldx.b fp+7
    lda.w wheel_angle_step,x
    eor.w #$FFFF
    inc a
    sta.w wheel_angle_step,x
    lda.w #$0000
.L1:
    sta.w blank_wanted,x
    lda.w #$0000
.L2:
    sta.w wheel_pair_next,x
    lda.w blank_wanted,x
    cmp.w #$0002
    bcc .L3
    jmp.w .L4
.L3:
    lda.w wheel_angle,x
    sta.b fp+9
    clc
    adc.w wheel_angle_step,x
    sta.w wheel_angle,x
    lda.w wheel_target_line,x
    sta.b fp+13
    lda.w wheel_target_across,x
    sta.b fp+11
    lda.w #$001C
    sep #$20
    xba
    lda.b fp+3
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    clc
    adc.b fp+7
    sta.b fp+3
    tax
    clc
    adc.w #$000C
    sta.b fp+5
    lda.w #$0001
    sta.w effect_colours_place,x
    stz.w effect_pictures,x
    ldx.w #$0030
    lda.b fp+9
    jsl EffectDoorLongSine
    txa
    sta.b fp+15
    eor.w #$FFFF
    inc a
    clc
    adc.b fp+13
    ldx.b fp+5
    sta.w record_head+8,x
    lda.b fp+15
    clc
    adc.b fp+13
    ldx.b fp+3
    sta.w record_head+8,x
    ldx.w #$0030
    lda.b fp+9
    jsl EffectDoorLongCosine
    txa
    sta.b fp+15
    eor.w #$FFFF
    inc a
    clc
    adc.b fp+11
    ldx.b fp+5
    sta.w record_head+10,x
    lda.b fp+15
    clc
    adc.b fp+11
    ldx.b fp+3
    sta.w record_head+10,x
.L4:
    tsc
    clc
    adc.w #$0010
    tcs
    plp
    pld
    rts

; @routine D3:F47C EffectWheelDrawPair
; WHAT IT DOES: Draws a pair of figures in its next picture.
; HOW: Both figures in the same picture; the next is due in six frames.
; WAITS: no.
; Entry: the pair. Exit: nothing.
    %at($D3F47C, $D3F47C)
EffectWheelDrawPair:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    stx.b fp+1
    lda.w effect_pictures,x
    jsr.w EffectWheelDrawFigure
    ldx.b fp+1
    ldy.w effect_pictures,x
    clc
    rep #$20
    txa
    adc.w #$000C
    tax
    sep #$20
    tya
    jsr.w EffectWheelDrawFigure
    ldx.b fp+1
    inc.w effect_pictures,x
    lda.b #$06
    sta.w effect_colours_place,x
    pla
    pla
    plp
    pld
    rts

; @routine D3:F4AF EffectWheelStepFar
; WHAT IT DOES: Far door to the step of the wheel.
; HOW: A call and a far return.
; WAITS: as the step does.
; Entry: the wheel's record. Exit: as the step's.
    %at($D3F4AF, $D3F4AF)
EffectWheelStepFar:
    jsr.w EffectWheelStep
    rtl

; @routine D3:F4B3 EffectWheelStep
; WHAT IT DOES: Moves the wheel on by a frame.
; HOW: Sets a new pair when it is due, then draws every pair whose picture has run out.
; WAITS: as the sound program's call does.
; Entry: the wheel's record. Exit: always $00FF: the effect's own time ends it.
    %at($D3F4B3, $D3F4B3)
EffectWheelStep:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    stx.b fp+3
    dec.w wheel_pair_wait,x
    bne .L1
    jsr.w EffectWheelNextPair
.L1:
    lda.w #$0008
    sta.b fp+1
    ldx.b fp+3
.L2:
    dec.w effect_colours_place,x
    bne .L3
    phx
    jsr.w EffectWheelDrawPair
    plx
.L3:
    clc
    txa
    adc.w #$001C
    tax
    dec.b fp+1
    bne .L2
    lda.w #$00FF
    sep #$20
    sta.b 4,s
    pla
    pla
    pla
    pla
    plp
    pld
    rts
