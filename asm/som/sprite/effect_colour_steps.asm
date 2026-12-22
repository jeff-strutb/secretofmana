; Spell effects: the colours while the effect runs. The effect's own colours change or turn,
; the blending of the screen fades or flickers, and the targets' colours turn.
; 
; Each step gets the record of the effect's colours, or takes the colour now blended in from
; the copy the effects keep of the picture registers. In that colour the low five bits are
; the strength and bits 7 to 5 say for blue, green and red whether they get it.

; @routine C1:34E1 EffectColoursNextOfFive
; WHAT IT DOES: Shows the next of five sets of the effect's own colours.
; HOW: Counts the set up, back to 0 after the fifth, and copies its five colours from bank D1
; to the place in the palette that belongs to the caster.
; WAITS: no.
; Entry: X, of which nothing is used; the record of the colours. Exit: nothing.
    %at($C134E1, $C134E1)
EffectColoursNextOfFive:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sty.b fp+1
    tyx
    lda.w effect_colours_set,x
    inc a
    cmp.w #$0005
    bcc .L1
    lda.w #$0000
.L1:
    sta.w effect_colours_set,x
    asl a
    asl a
    clc
    adc.w effect_colours_set,x
    asl a
    clc
    adc.w effect_pictures,x
    tay
    lda.w effect_colours_place,x
    and.w #$000F
    asl a
    clc
    adc.w record_head,x
    tax
    lda.w #$D104
    jsr.w EffectPaletteCopyColours
    ldy.b fp+1
    ldx.w record_head,y
    jsr.w EffectPaletteSend
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine C1:3527 EffectColoursNextOfThree
; WHAT IT DOES: Shows the next of three sets of the effect's own colours.
; HOW: As with five, but back to 0 after the third.
; WAITS: no.
; Entry: X, of which nothing is used; the record of the colours. Exit: nothing.
    %at($C13527, $C13527)
EffectColoursNextOfThree:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sty.b fp+1
    tyx
    lda.w effect_colours_set,x
    inc a
    cmp.w #$0003
    bcc .L1
    lda.w #$0000
.L1:
    sta.w effect_colours_set,x
    asl a
    asl a
    clc
    adc.w effect_colours_set,x
    asl a
    clc
    adc.w effect_pictures,x
    tay
    lda.w effect_colours_place,x
    and.w #$000F
    asl a
    clc
    adc.w record_head,x
    tax
    lda.w #$D104
    jsr.w EffectPaletteCopyColours
    ldy.b fp+1
    ldx.w record_head,y
    jsr.w EffectPaletteSend
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine C1:356D EffectColoursTurn
; WHAT IT DOES: Turns the effect's own five colours round by one.
; HOW: From the first colour, the low half of the number that belongs to the caster, to the
; fourth after it. The whole byte goes along as the first colour, so with the number's bit 6
; set the first would lie behind the last and nothing would turn.
; WAITS: no.
; Entry: X, of which nothing is used; the record of the colours. Exit: nothing.
    %at($C1356D, $C1356D)
EffectColoursTurn:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    sty.b fp+1
    lda.w effect_colours_place,y
    and.b #$0F
    clc
    adc.b #$04
    xba
    lda.w effect_colours_place,y
    ldx.w record_head,y
    jsr.w EffectPaletteTurnUp
    ldy.b fp+1
    ldx.w record_head,y
    jsr.w EffectPaletteSend
    pla
    pla
    plp
    pld
    rts

; @routine C1:3597 EffectBlendFlicker
; WHAT IT DOES: Lets the red that is blended in swing between nothing and strength 20.
; HOW: Ten steps; the strength is four times the distance from the fifth.
; WAITS: no.
; Entry: X, of which nothing is used; the record of the colours. Exit: nothing.
    %at($C13597, $C13597)
EffectBlendFlicker:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    sty.b fp+1
    lda.b #$32
    jsr.w EffectRegisterTake
    ldy.b fp+1
    lda.w actor_y,y
    inc a
    cmp.b #$0A
    bcc .L1
    lda.b #$00
.L1:
    sta.w actor_y,y
    sec
    sbc.b #$05
    bcs .L2
    eor.b #$FF
    inc a
.L2:
    asl a
    asl a
    ora.b #$20
    sta.w record_head+2,x
    jsr.w EffectRegisterAdd
    pla
    pla
    plp
    pld
    rts

; @routine C1:35CD EffectBlendRiseBlueGreen
; WHAT IT DOES: Makes the blue and green that are blended in one step stronger.
; HOW: Up to strength 23, then nothing more.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C135CD, $C135CD)
EffectBlendRiseBlueGreen:
    phd
    php
    rep #$20
    sep #$20
    jsr.w EffectRegistersShadow
    lda.w shadow_blend_colour,x
    and.b #$1F
    cmp.b #$17
    bcs .L1
    inc a
    ora.b #$C0
    pha
    lda.b #$32
    jsr.w EffectRegisterTake
    pla
    sta.w record_head+2,x
    jsr.w EffectRegisterAdd
.L1:
    plp
    pld
    rts

; @routine C1:35F2 EffectBlendFullBlueGreen
; WHAT IT DOES: Blends in blue and green at strength 23 at once.
; HOW: Only if the strength is below that now.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C135F2, $C135F2)
EffectBlendFullBlueGreen:
    phd
    php
    rep #$20
    sep #$20
    jsr.w EffectRegistersShadow
    lda.w shadow_blend_colour,x
    and.b #$1F
    cmp.b #$17
    bcs .L1
    lda.b #$32
    jsr.w EffectRegisterTake
    lda.b #$D7
    sta.w record_head+2,x
    jsr.w EffectRegisterAdd
.L1:
    plp
    pld
    rts

; @routine C1:3614 EffectBlendRise
; WHAT IT DOES: Makes the grey that is blended in one step stronger.
; HOW: All three colours, up to strength 23.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C13614, $C13614)
EffectBlendRise:
    phd
    php
    rep #$20
    sep #$20
    jsr.w EffectRegistersShadow
    lda.w shadow_blend_colour,x
    ora.b #$E0
    cmp.b #$F7
    bcs .L1
    inc a
    pha
    lda.b #$32
    jsr.w EffectRegisterTake
    pla
    sta.w record_head+2,x
    jsr.w EffectRegisterAdd
.L1:
    plp
    pld
    rts

; @routine C1:3637 EffectBlendRiseThenFall
; WHAT IT DOES: Makes the grey that is blended in one step stronger, and once it is full lets
; it fade.
; HOW: At strength 23 it waits 120 frames and changes the way of blending in the record to
; number 3, which goes down.
; WAITS: no.
; Entry: the record of the colours. Exit: nothing.
    %at($C13637, $C13637)
EffectBlendRiseThenFall:
    phd
    php
    rep #$20
    sep #$20
    phy
    jsr.w EffectRegistersShadow
    ply
    lda.w shadow_blend_colour,x
    ora.b #$E0
    cmp.b #$F7
    bcc .L1
    lda.b #$78
    sta.w effect_pictures_end,y
    lda.w actor_facing,y
    and.b #$0F
    ora.b #$30
    sta.w actor_facing,y
    bra .L2
.L1:
    inc a
    pha
    lda.b #$32
    jsr.w EffectRegisterTake
    pla
    sta.w record_head+2,x
    jsr.w EffectRegisterAdd
.L2:
    plp
    pld
    rts

; @routine C1:366D EffectBlendRiseHalf
; WHAT IT DOES: Makes the grey that is blended in one step stronger, but not above half.
; HOW: All three colours, up to strength 11.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1366D, $C1366D)
EffectBlendRiseHalf:
    phd
    php
    rep #$20
    sep #$20
    jsr.w EffectRegistersShadow
    lda.w shadow_blend_colour,x
    ora.b #$E0
    cmp.b #$EB
    bcs .L1
    inc a
    pha
    lda.b #$32
    jsr.w EffectRegisterTake
    pla
    sta.w record_head+2,x
    jsr.w EffectRegisterAdd
.L1:
    plp
    pld
    rts

; @routine C1:3690 EffectBlendFall
; WHAT IT DOES: Makes the grey that is blended in one step weaker.
; HOW: All three colours, down to strength 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C13690, $C13690)
EffectBlendFall:
    phd
    php
    rep #$20
    sep #$20
    jsr.w EffectRegistersShadow
    lda.w shadow_blend_colour,x
    ora.b #$E0
    cmp.b #$E0
    beq .L1
    dec a
    pha
    lda.b #$32
    jsr.w EffectRegisterTake
    pla
    sta.w record_head+2,x
    jsr.w EffectRegisterAdd
.L1:
    plp
    pld
    rts

; @routine C1:36B3 EffectColoursStay
; WHAT IT DOES: Nothing: the step for colours, or a blending, that do not change.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C136B3, $C136B3)
EffectColoursStay:
    phd
    php
    rep #$20
    sep #$20
    plp
    pld
    rts

; @routine C1:36D4 EffectTargetColoursTurn
; WHAT IT DOES: Turns the 15 colours of every target's palette round by one.
; HOW: Goes through the palettes behind the effect's own up to the first missing one, at most
; seven, and sends each. Next time in two frames.
; WAITS: no.
; Entry: the record of the colours. Exit: nothing.
    %at($C136D4, $C136D4)
EffectTargetColoursTurn:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    lda.w #$0002
    sta.w effect_palette_flag,x
    txy
    lda.w #$0007
    sta.b fp+1
.L1:
    iny
    iny
    sty.b fp+3
    ldx.w record_head,y
    beq .L2
    lda.w #$0F01
    jsr.w EffectPaletteTurnUp
    ldy.b fp+3
    ldx.w record_head,y
    jsr.w EffectPaletteSend
    ldy.b fp+3
    dec.b fp+1
    bne .L1
.L2:
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine C1:3711 EffectColoursStep
; WHAT IT DOES: Moves the colours of a spell effect on by a frame.
; HOW: Three counts run down side by side: one for the effect's own colours and one for the
; blending, each with its way of changing in a half of the byte at +16, and one for the
; targets' colours. Without colours for the targets that last count starts from 0 and would
; need 65536 frames. It is reached only through its address in the effect's record. What the
; loop over the effect's parts takes for its answer is the high byte of the record's address,
; left in A by the end of the routine; as that is never $FF or a bar to the others, the
; effect ends when its other parts are over.
; WAITS: no.
; Entry: the record of the colours. Exit: the high byte of its address, not meant.
    %at($C13711, $C13711)
EffectColoursStep:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    stx.b fp+1
    dec.w effect_colours_wait,x
    bne .L1
    lda.w effect_colours_pause,x
    sta.w effect_colours_wait,x
    txy
    lda.w actor_facing,y
    and.w #$000F
    asl a
    tax
    jsr.w (EffectColoursChangeTable,x)
    ldx.b fp+1
.L1:
    dec.w effect_pictures_end,x
    bne .L2
    lda.w actor_x,x
    sta.w effect_pictures_end,x
    txy
    lda.w actor_facing,y
    and.w #$00F0
    lsr a
    lsr a
    lsr a
    tax
    jsr.w (EffectBlendChangeTable,x)
    ldx.b fp+1
.L2:
    dec.w effect_palette_flag,x
    bne .L3
    jsr.w EffectTargetColoursTurn
.L3:
    lda.w #$0000
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts

; The jump table of EffectColoursStep.
    %at($C136BC, $C136BC)
EffectColoursChangeTable:
    dw lo16(EffectColoursStay)
    dw lo16(EffectColoursNextOfFive)
    dw lo16(EffectColoursTurn)
    dw lo16(EffectColoursNextOfThree)

; The jump table of EffectColoursStep.
    %at($C136C4, $C136C4)
EffectBlendChangeTable:
    dw lo16(EffectColoursStay)
    dw lo16(EffectBlendFlicker)
    dw lo16(EffectBlendRise)
    dw lo16(EffectBlendFall)
    dw lo16(EffectBlendRiseHalf)
    dw lo16(EffectBlendRiseThenFall)
    dw lo16(EffectBlendRiseBlueGreen)
    dw lo16(EffectBlendFullBlueGreen)
