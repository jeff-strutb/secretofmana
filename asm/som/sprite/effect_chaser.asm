; Spell effects: the three balls with a tail that hunt their target, effect number 0, spell $0C.
; 
; The record of one chaser, $240 bytes:
; +0 ten pieces of 8 bytes: +0 the sprite, +2 line, +4 place across, +6 its size, 0 to 2,
; +7 which place of the trail it is at; $80 and more: it waits
; +$50 the trail: the last 120 places, line and place across
; +$230 the target's line   +$232 its place across
; +$234 the chaser's line, a fraction and a word   +$237 its place across, the same
; +$23A heading, 256 to the full turn   +$23B where in the trail it is
; +$23C what is left of a swing, with its sign   +$23D count of six for the pauses
; +$23E how far off the target was along the heading

; @routine D3:ED5F EffectChaserMake
; WHAT IT DOES: Makes the record of one chaser.
; HOW: Takes $240 bytes filled with $F0, so that the trail lies off the screen, and writes the
; start as the first place of the trail and as where the chaser is, the target's place and the
; ten pieces. Sizes and waits of the pieces come from two tables, read from the last entry to
; the first: the three pieces of the head do not wait, the seven of the tail follow 4 to 21
; frames behind.
; WAITS: no.
; Entry: the heading in A's low byte and the target's number in the high one; the place to
; start from, its line in the high byte; the record of the pictures, whose palette the sprites
; get. Exit: the chaser's record.
    %at($D3ED5F, $D3ED5F)
EffectChaserMake:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0007
    tcd
    tcs
    lda.b 8,s
    sep #$20
    sta.b fp+1
    xba
    sta.b fp+8
    stx.b fp+2
    lda.w effect_colours_place,y
    sta.b fp+9
    ldx.w #$0240
    lda.b #$F0
    jsl EffectDoorMemoryTake
    stx.b fp+4
    lda.b fp+1
    sta.w chaser_heading,x
    stz.w chaser_trail_number,x
    stz.w chaser_swing_left,x
    stz.w chaser_across_fraction,x
    stz.w chaser_line_fraction,x
    lda.b fp+2
    rep #$20
    and.w #$00FF
    sta.w lights_target_across,x
    sta.w chaser_across,x
    lda.b fp+3
    and.w #$00FF
    sta.w lights_target_line,x
    sta.w chaser_line,x
    clc
    txa
    adc.w #$0230
    tax
    lda.b fp+8
    jsl EffectDoorActorPlace
    lda.w #$000A
    sta.b fp+6
    sep #$20
    lda.b fp+9
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$07
    sta.b fp+9
    ldy.b fp+4
.L1:
    phy
    lda.b #$03
    jsl EffectDoorSpriteTake
    lda.b fp+9
    sta.w record_head+1,x
    lda.b #$F0
    sta.w record_head+2,x
    rep #$20
    txa
    ply
    sta.w record_head,y
    ldx.b fp+6
    dex
    sep #$20
    lda.l chaser_piece_sizes,x
    sta.w record_head+6,y
    lda.l chaser_piece_waits,x
    sta.w record_head+7,y
    clc
    rep #$20
    tya
    adc.w #$0008
    tay
    sep #$20
    dec.b fp+6
    bne .L1
    ldx.b fp+4
    rep #$20
    tsc
    clc
    adc.w #$0009
    tcs
    plp
    pld
    rts

; @routine D3:EE14 EffectChaserCloseFar
; WHAT IT DOES: Far door to the end of a chaser.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the chaser's record. Exit: nothing.
    %at($D3EE14, $D3EE14)
EffectChaserCloseFar:
    jsr.w EffectChaserClose
    rtl

; @routine D3:EE18 EffectChaserClose
; WHAT IT DOES: Gives back the sprites and the memory of a chaser.
; HOW: The ten sprites, then the record.
; WAITS: no.
; Entry: the chaser's record. Exit: nothing.
    %at($D3EE18, $D3EE18)
EffectChaserClose:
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
    lda.w #$000A
    sta.b fp+1
    txa
    clc
    adc.w #$0000
.L1:
    sta.b fp+5
    tay
    ldx.w record_head,y
    jsl EffectDoorSpriteGive
    lda.b fp+5
    clc
    adc.w #$0008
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

; @routine D3:EE5C EffectChaserOpenFar
; WHAT IT DOES: Far door to the start of the chasers.
; HOW: A call and a far return.
; WAITS: as the start does.
; Entry: the effect's record. Exit: nothing.
    %at($D3EE5C, $D3EE5C)
EffectChaserOpenFar:
    jsr.w EffectChaserOpen
    rtl

; @routine D3:EE60 EffectChaserOpen
; WHAT IT DOES: Starts the chasers: loads their pictures and sends one to every target, and at
; least three in all.
; HOW: They start in front of the caster, a quarter turn apart, the first a quarter turn back
; from the way he looks. With fewer than three targets the second and the third place of the
; effect's record get chasers of their own, with the target number that stands there: 0. The
; first three get counts of 2, 3 and 6, so that they do not pause together. The effect lasts
; $F0 frames. Original bug: the extra chasers are made with the starting place where the
; record of the pictures belongs, so their palette comes from a wrong address. With 0 targets
; the loop would run 256 times.
; WAITS: until the pictures are loaded, over some vertical blanks.
; Entry: the effect's record. Exit: nothing.
    %at($D3EE60, $D3EE60)
EffectChaserOpen:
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
    ldx.w #$F8A3
    jsl EffectDoorPicturesOpen
    stx.b fp+7
    inc.w effect_colours_wait,x
    txa
    ldx.b fp+2
    sta.w effect_pictures,x
    lda.w #$00F0
    sta.w effect_frames_most,x
    lda.w #$3711
    sta.w effect_pictures_step,x
    lda.w #$345A
    sta.w effect_pictures_end,x
    sep #$20
    lda.b #$C0
    sta.b fp+6
    lda.w effect_target_count,x
    sta.b fp+1
    clc
    rep #$20
    txa
    adc.w #$0000
    tax
    sep #$20
.L1:
    stx.b fp+4
    lda.w record_head,x
    xba
    ldx.b fp+2
    lda.w effect_heading,x
    clc
    adc.b fp+6
    tay
    lda.w actor_x,x
    xba
    lda.w actor_y,x
    rep #$20
    tax
    tya
    ldy.b fp+7
    jsr.w EffectChaserMake
    txa
    ldx.b fp+4
    sta.w record_head+2,x
    lda.w #$2BED
    sta.w record_head+4,x
    lda.w #$2BF2
    sta.w record_head+6,x
    clc
    txa
    adc.w #$0008
    tax
    sep #$20
    lda.b fp+6
    clc
    adc.b #$40
    sta.b fp+6
    dec.b fp+1
    bne .L1
    ldx.b fp+2
    ldy.w record_head+2,x
    lda.b #$02
    sta.w chaser_pause_count,y
    ldy.w record_head+10,x
    bne .L2
    lda.w actor_x,x
    xba
    lda.w actor_y,x
    tay
    lda.w record_head+8,x
    xba
    lda.w effect_heading,x
    tyx
    jsr.w EffectChaserMake
    rep #$20
    txa
    ldx.b fp+2
    sta.w record_head+10,x
    tay
    lda.w #$2BED
    sta.w record_head+12,x
    lda.w #$2BF2
    sta.w record_head+14,x
    sep #$20
.L2:
    lda.b #$03
    sta.w chaser_pause_count,y
    ldy.w effect_colours_wait,x
    bne .L3
    lda.w actor_x,x
    xba
    lda.w actor_y,x
    tay
    lda.w actor_facing,x
    xba
    lda.w effect_heading,x
    clc
    adc.b #$40
    tyx
    jsr.w EffectChaserMake
    rep #$20
    txa
    ldx.b fp+2
    sta.w effect_colours_wait,x
    tay
    lda.w #$2BED
    sta.w effect_colours_pause,x
    lda.w #$2BF2
    sta.w effect_colours_set,x
    sep #$20
.L3:
    lda.b #$06
    sta.w chaser_pause_count,y
    plb
    rep #$20
    tsc
    clc
    adc.w #$0008
    tcs
    plp
    pld
    rts

; @routine D3:EF74 EffectChaserDrawPiece
; WHAT IT DOES: Draws one piece of a chaser.
; HOW: The table at DC:F859 has three sizes, two bytes each, for each of the eight directions,
; and then for the tail.
; WAITS: no.
; Entry: the direction, 0 to 7, or 8 for the tail, in A's low byte; the piece, with its size
; and place. Exit: nothing.
    %at($D3EF74, $D3EF74)
EffectChaserDrawPiece:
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
    sta.b fp+1
    asl a
    clc
    adc.b fp+1
    clc
    adc.w record_head+6,x
    asl a
    rep #$20
    and.w #$00FF
    clc
    adc.w #$F859
    sec
    sbc.w #$F800
    txy
    tax
    lda.w record_head+2,y
    pha
    lda.w record_head+4,y
    pha
    jsl EffectDoorPieceDraw
    pla
    pla
    sep #$20
    pla
    plp
    pld
    rts

; @routine D3:EFAE EffectChaserTrailPlace
; WHAT IT DOES: Tells where a place of a chaser's trail is kept.
; HOW: Four bytes a place, from +$50 of the record.
; WAITS: no.
; Entry: the number of the place, the chaser's record. Exit: the address of the place.
    %at($D3EFAE, $D3EFAE)
EffectChaserTrailPlace:
    phd
    php
    rep #$30
    and.w #$00FF
    asl a
    asl a
    phx
    clc
    adc.b 1,s
    clc
    adc.w #$0050
    ply
    tay
    plp
    pld
    rts

; @routine D3:EFC4 EffectChaserMove
; WHAT IT DOES: Moves a chaser along its heading and draws it with its tail.
; HOW: Adds speed times cosine and sine of the heading to the place, writes the place into the
; trail, a ring of 120, and lets every piece follow the trail: a piece shows the place of the
; trail it is at and goes on by one. A piece that waits counts up to 0 first. The first seven
; pieces are the tail; the last three are the head and turn with the heading.
; WAITS: no.
; Entry: the speed in dots in A's low byte, the chaser's record. Exit: nothing.
    %at($D3EFC4, $D3EFC4)
EffectChaserMove:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$000A
    tcd
    tcs
    lda.b 11,s
    sep #$20
    stx.b fp+3
    xba
    lda.w chaser_heading,x
    rep #$20
    pha
    jsl EffectDoorSine
    sta.b fp+7
    pla
    jsl EffectDoorCosine
    sta.b fp+9
    ldx.b fp+3
    clc
    adc.w chaser_across_fraction,x
    sta.w chaser_across_fraction,x
    sep #$20
    lda.b fp+10
    and.b #$80
    beq .L1
    lda.b #$FF
.L1:
    adc.w chaser_across+1,x
    sta.w chaser_across+1,x
    rep #$20
    lda.b fp+7
    clc
    adc.w chaser_line_fraction,x
    sta.w chaser_line_fraction,x
    sep #$20
    lda.b fp+8
    and.b #$80
    beq .L2
    lda.b #$FF
.L2:
    adc.w chaser_line+1,x
    sta.w chaser_line+1,x
    lda.w chaser_heading,x
    clc
    adc.b #$10
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b fp+11
    lda.w chaser_trail_number,x
    inc a
    cmp.b #$78
    bcc .L3
    lda.b #$00
.L3:
    sta.w chaser_trail_number,x
    jsr.w EffectChaserTrailPlace
    rep #$20
    lda.w chaser_across,x
    sta.w record_head+2,y
    lda.w chaser_line,x
    sta.w record_head,y
    lda.w #$000A
    sta.b fp+1
    ldx.b fp+3
    clc
    txa
    adc.w #$0000
    tax
.L4:
    stx.b fp+5
    lda.w record_head+7,x
    and.w #$00FF
    bit.w #$0080
    bne .L7
    ldx.b fp+3
    jsr.w EffectChaserTrailPlace
    ldx.b fp+5
    lda.w record_head+2,y
    sta.w record_head+4,x
    lda.w record_head,y
    sta.w record_head+2,x
    lda.b fp+1
    cmp.w #$0004
    bcc .L5
    lda.w #$0008
    bra .L6
.L5:
    lda.b fp+11
.L6:
    jsr.w EffectChaserDrawPiece
.L7:
    ldx.b fp+5
    sep #$20
    lda.w record_head+7,x
    inc a
    cmp.b #$78
    bcc .L8
    bit.b #$80
    bne .L8
    lda.b #$00
.L8:
    sta.w record_head+7,x
    rep #$20
    clc
    txa
    adc.w #$0008
    tax
    dec.b fp+1
    bne .L4
    tsc
    clc
    adc.w #$000C
    tcs
    plp
    pld
    rts

; @routine D3:F0B1 EffectChaserLook
; WHAT IT DOES: Makes the chaser's sound and tells where the target is as seen from it: how far
; along its heading and how far to the side.
; HOW: Turns the way from the chaser to the target back by the heading, with sines and
; cosines. The way is halved and only its low byte used, so a way of 256 dots or more counts
; as short. The sound, number $52, is heard from where the chaser is.
; WAITS: as the sound program's call does.
; Entry: the chaser's record. Exit: 128 times the way along the heading, and to its side.
    %at($D3F0B1, $D3F0B1)
EffectChaserLook:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$000C
    tcd
    tcs
    sep #$20
    stx.b fp+1
    lda.w chaser_across,x
    xba
    lda.b #$52
    jsl EffectDoorSound
    rep #$20
    ldx.b fp+1
    lda.w chaser_target_line,x
    sec
    sbc.w chaser_line,x
    stz.b fp+3
    bit.w #$8000
    beq .L1
    dec.b fp+3
    eor.w #$FFFF
    inc a
.L1:
    sep #$20
    lsr a
    xba
    lda.w chaser_heading,x
    rep #$20
    pha
    jsl EffectDoorSine
    asl.b fp+3
    bcc .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b fp+5
    pla
    jsl EffectDoorCosine
    asl.b fp+3
    bcc .L3
    eor.w #$FFFF
    inc a
.L3:
    sta.b fp+7
    ldx.b fp+1
    lda.w chaser_target_across,x
    sec
    sbc.w chaser_across,x
    stz.b fp+3
    bit.w #$8000
    beq .L4
    dec.b fp+3
    eor.w #$FFFF
    inc a
.L4:
    sep #$20
    lsr a
    xba
    lda.w chaser_heading,x
    rep #$20
    pha
    jsl EffectDoorSine
    asl.b fp+3
    bcc .L5
    eor.w #$FFFF
    inc a
.L5:
    sta.b fp+9
    pla
    jsl EffectDoorCosine
    asl.b fp+3
    bcc .L6
    eor.w #$FFFF
    inc a
.L6:
    sta.b fp+11
    clc
    adc.b fp+5
    tax
    lda.b fp+7
    sec
    sbc.b fp+9
    tay
    tsc
    clc
    adc.w #$000C
    tcs
    plp
    pld
    rts

; @routine D3:F159 EffectChaserStepFar
; WHAT IT DOES: Far door to the step of a chaser.
; HOW: A call and a far return.
; WAITS: as the step does.
; Entry: the chaser's record. Exit: as the step's.
    %at($D3F159, $D3F159)
EffectChaserStepFar:
    jsr.w EffectChaserStep
    rtl

; @routine D3:F15D EffectChaserStep
; WHAT IT DOES: Steers a chaser and moves it on by a frame.
; HOW: In two of every six calls it stands still. Else the heading turns by 8, toward the side
; the target is on. If the target lies nearly along the heading, ahead or behind, the chaser
; swings to the other side instead, by $20 in four calls, in which it does not look for the
; target. Speed is 5 dots while the target comes nearer along the heading, else 2. Original
; bug: in a call that only goes on with a swing, the distance is a variable that was never set,
; so the speed, and what is kept to compare the next time, come from whatever lay in the stack
; there, which can be an earlier call's distance; the C takes 0.
; WAITS: as the sound program's call does.
; Entry: the chaser's record. Exit: always $FF in the low byte: the effect's own time ends it.
; The high byte is a piece of the stack pointer in the original, 0 here.
    %at($D3F15D, $D3F15D)
EffectChaserStep:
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
    lda.w chaser_pause_count,x
    dec a
    sta.w chaser_pause_count,x
    bne .L1
    lda.b #$06
    sta.w chaser_pause_count,x
    jmp.w .L11
.L1:
    cmp.b #$02
    bne .L2
    jmp.w .L11
.L2:
    stx.b fp+1
    lda.w chaser_swing_left,x
    bne .L6
    jsr.w EffectChaserLook
    rep #$20
    txa
    bit.w #$8000
    beq .L3
    eor.w #$FFFF
    inc a
.L3:
    sta.b fp+5
    stz.b fp+3
    tya
    bit.w #$8000
    beq .L4
    dec.b fp+3
    eor.w #$FFFF
    inc a
.L4:
    ldx.b fp+1
    sta.l WRDIVL
    sep #$20
    lda.b fp+6
    sta.l WRDIVB
    rep #$20
    pha
    pla
    pha
    pla
    lda.l RDDIVL
    cmp.w #$0020
    sep #$20
    bcs .L8
    lda.b #$20
    asl.b fp+3
    bcs .L5
    eor.b #$FF
    inc a
.L5:
    sta.w chaser_swing_left,x
.L6:
    bit.b #$80
    bne .L7
    sec
    sbc.b #$08
    sta.w chaser_swing_left,x
    lda.b #$08
    bra .L9
.L7:
    clc
    adc.b #$08
    sta.w chaser_swing_left,x
    lda.b #$F8
    bra .L9
.L8:
    lda.b #$08
    asl.b fp+3
    bcc .L9
    lda.b #$F8
.L9:
    clc
    adc.w chaser_heading,x
    sta.w chaser_heading,x
    rep #$20
    ldy.w #$0005
    lda.b fp+5
    cmp.w chaser_target_distance,x
    bcc .L10
    ldy.w #$0002
.L10:
    sta.w chaser_target_distance,x
    tya
    jsr.w EffectChaserMove
.L11:
    sep #$20
    lda.b #$FF
    plb
    rep #$20
    sta.b 5,s
    tsc
    clc
    adc.w #$0004
    tcs
    pla
    plp
    pld
    rts
