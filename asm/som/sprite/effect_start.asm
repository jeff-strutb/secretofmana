; Spell effects: bringing in an effect's pictures, its sound, and where an actor stands.

; @routine C1:3312 EffectScreenColoursKeep
; WHAT IT DOES: Calls the common code that saves the screen's colours; nothing calls it.
; HOW: A far call.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C13312, $C13312)
EffectScreenColoursKeep:
    phd
    php
    rep #$20
    sep #$20
    jsl RingScreenPutAwayDoor
    plp
    pld
    rts

; @routine C1:331F EffectScreenColoursRestore
; WHAT IT DOES: Calls the common code that brings the screen's colours back; nothing calls it.
; HOW: A far call.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1331F, $C1331F)
EffectScreenColoursRestore:
    phd
    php
    rep #$20
    sep #$20
    jsl RingScreenBringBackDoor
    plp
    pld
    rts

; @routine C1:376A EffectSoundPlay
; WHAT IT DOES: Plays a sound of a spell effect.
; HOW: Fills in the order for the sound program: 2, the sound, 0, and the side it is heard
; from. The side is the place across in sixteenths of the screen, rounded, from 1 to 15, and
; stands in both halves of the byte. Sound 0 is none.
; WAITS: as the sound program's call does.
; Entry: the sound in the low byte, the place across in the high one. Exit: nothing.
    %at($C1376A, $C1376A)
EffectSoundPlay:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$00
    pha
    plb
    pla
    cmp.b #$00
    beq .L3
    sta.w sound_order+1
    lda.b #$02
    sta.w sound_order
    lda.b #$00
    sta.w sound_order+2
    xba
    clc
    adc.b #$08
    bcc .L1
    lda.b #$FF
.L1:
    lsr a
    lsr a
    lsr a
    lsr a
    bne .L2
    lda.b #$01
.L2:
    sta.w sound_order+3
    asl a
    asl a
    asl a
    asl a
    ora.w sound_order+3
    sta.w sound_order+3
    jsl SoundOrderDoor
.L3:
    plb
    plp
    pld
    rts

; @routine C1:37AD EffectSoundStart
; WHAT IT DOES: Plays the sound that belongs to an effect's pictures.
; HOW: It is heard from where the first target stands, or from where the effect starts, as
; the table says.
; WAITS: as the sound program's call does.
; Entry: the sound in the low byte, 0 for none, and in the high one 0 for the effect's start
; and anything else for the target; the effect's record. Exit: nothing.
    %at($C137AD, $C137AD)
EffectSoundStart:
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
    cmp.b #$00
    beq .L3
    xba
    cmp.b #$00
    beq .L1
    xba
    pha
    lda.w record_head,x
    asl a
    ora.b #$E0
    xba
    lda.b #$00
    tax
    lda.w actor_x,x
    xba
    pla
    bra .L2
.L1:
    lda.w actor_y,x
    xba
.L2:
    jsr.w EffectSoundPlay
.L3:
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine C1:37E7 EffectPicturesOpen
; WHAT IT DOES: Brings in what a spell effect is drawn with: sprites, pictures and colours,
; and plays its sound.
; HOW: Makes the sprites, unpacks the pictures into work RAM, puts them on the list of
; transfers to video memory in the blocks the table names, starts the sound and sets up the
; colours. The memory of the unpacked pictures is not given back; the next effect starts with
; fresh memory.
; WAITS: for the vertical blanks of the steps, three in all, and longer if the list of
; transfers is full.
; Entry: the address of the table in bank DC, the effect's record. Exit: the record of the
; colours.
    %at($C137E7, $C137E7)
EffectPicturesOpen:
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
    stx.b fp+5
    sty.b fp+1
    lda.b #$0F
    xba
    lda.b #$01
    jsr.w EffectSpritesOpen
    rep #$20
    lda.b fp+5
    sec
    sbc.w #$F800
    sta.b fp+5
    tax
    lda.l effect_look_tiles,x
    and.w #$00FF
    sta.b fp+7
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    jsr.w EffectMemoryTake
    stx.b fp+3
    ldx.b fp+5
    lda.l effect_look_packed,x
    tay
    sep #$20
    ldx.b fp+1
    lda.w effect_caster+1,x
    sec
    sbc.b #$E0
    lsr a
    xba
    lda.b fp+7
    ldx.b fp+3
    jsr.w EffectUnpackPictures
    jsr.w EffectWaitBlank
    ldx.b fp+5
    rep #$20
    lda.l effect_look_block_list,x
    tay
    lda.l effect_look_blocks,x
    ldx.b fp+3
    jsr.w EffectSendPictures
    ldx.b fp+5
    lda.l effect_look_sound,x
    ldx.b fp+1
    jsr.w EffectSoundStart
    ldy.b fp+1
    ldx.b fp+5
    jsr.w EffectColoursOpen
    plb
    tsc
    clc
    adc.w #$0008
    tcs
    plp
    pld
    rts

; @routine C1:38EA EffectActorPlace
; WHAT IT DOES: Reads where an actor stands on the screen, for an effect to be drawn there.
; HOW: The place across as it is; the line less the actor's height over the ground and 8 dots.
; WAITS: no.
; Entry: the actor's number in the low byte, where to write the line and, behind it, the place
; across. Exit: the high byte of the line, above a 0; the actor's record, counted from $E000.
    %at($C138EA, $C138EA)
EffectActorPlace:
    phd
    php
    rep #$30
    pha
    tsc
    tcd
    pla
    phx
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    and.w #$00FF
    asl a
    xba
    txy
    tax
    lda.l object_lift,x
    and.w #$00FF
    sta.b fp+1
    lda.l object_screen_x,x
    sta.w record_head+2,y
    lda.l object_screen_y,x
    sec
    sbc.b fp+1
    sec
    sbc.w #$0008
    sta.w record_head,y
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts
