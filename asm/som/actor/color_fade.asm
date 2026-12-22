; Fading colors: an actor without a picture that turns a set of colors, or a single one, into another.
; 
; Its record: $94 the state, $9A steps still to go, $9C the number of the colors to reach, $9E which
; set (low four bits) and, when bit 15 is set, which single color of it (bits 8 to 11); $29 where the
; colors are in work RAM, $A0 where the colors as they are now stand and $A3 where what each step adds,
; both split into blue, green and red with 8 bits of fraction, in the record itself.

; @routine C2:272D EffectFadeStart
; WHAT IT DOES: Starts a fade of a set of colors, or of one color, to others.
; HOW: Brings an actor into play whose state routine is EffectFadeUpdate and gives it the three numbers.
; WAITS: no.
; Entry: steps, frames it takes, 0 for at once; colors, the number of the list to reach; target, the set,
; with bit 15 and a color's number in bits 8 to 11 for a single color.
; Exit: the new record's address, or colors as it came when all records are taken.
    %at($C2272D, $C2270A)
EffectFadeStart:
    pha
    phx
    phy
    ldx.w #lo16(EffectFadeUpdate)
    ldy.w #$6000
    jsr.w ActorMake
    bcs .L1
    pla
    sta.w actor_animation_runs,x
    pla
    sta.w actor_animation_at,x
    pla
    sta.w actor_animation,x
    rts
.L1:
    ply
    plx
    pla
    rts

; @routine C2:274C EffectFadeUpdate
; WHAT IT DOES: State routine of a fade: carries it on by one frame.
; HOW: With no steps to go the colors are copied at once and the actor is done. Otherwise the state
; number picks the routine, from one table for a whole set and another for a single color.
; WAITS: no.
; Entry: actor, its record. Exit: true when the fade is over.
    %at($C2274C, $C22729)
EffectFadeUpdate:
    lda.w actor_animation,x
    beq .L1
    jmp.w .L4
.L1:
    lda.w actor_animation_runs,x
    bpl .L2
    and.w #$0F00
    xba
    asl a
    sta.b actor_count_scratch
    lda.w actor_animation_at,x
    asl a
    tax
    lda.b actor_count_scratch
    clc
    adc.l color_lists,x
    sta.b actor_script
    ldx.b actor_now
    lda.w actor_animation_runs,x
    and.w #$000F
    xba
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$0600
    adc.b actor_count_scratch
    sta.b actor_source
    sep #$20
    lda.b #$C2
    sta.b actor_script+2
    rep #$20
    lda.b [actor_script]
    sta.b (actor_source)
    sec
    rts
.L2:
    and.w #$000F
    xba
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$0600
    sta.b actor_script
    lda.w actor_animation_at,x
    asl a
    tax
    lda.w #$C200
    sta.b actor_source+1
    lda.l color_lists,x
    sta.b actor_source
    ldy.w #$0000
.L3:
    lda.b [actor_source],y
    sta.b (actor_script),y
    iny
    iny
    cpy.w #$0020
    bne .L3
    ldx.b actor_now
    rep #$20
    sec
    rts
.L4:
    lda.w actor_animation_runs,x
    bmi .L5
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EffectFadeSetStateTable,x)
    %at($C227DC, $C227B9)
.L5:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EffectFadeColorStateTable,x)

; @routine C2:27F2 EffectFadeSetSplit
; WHAT IT DOES: State 0 of a set's fade: splits the 16 colors of now and the 16 to reach.
; HOW: The first go to $100 of the record, the second, by way of a copy at $0295, to $160.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C227F2, $C227CF)
EffectFadeSetSplit:
    ldx.b actor_now
    lda.w #$0001
    sta.w actor_state,x
    lda.w actor_animation_runs,x
    xba
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$0600
    sta.b actor_script
    sta.w actor_x_part,x
    lda.b actor_now
    clc
    adc.w #$0100
    sta.b actor_source
    sta.w actor_picture,x
    lda.w #$0020
    sta.b actor_count_scratch
    jsr.w EffectColorsSplit
    ldx.b actor_now
    lda.w #$C200
    sta.b actor_script+1
    lda.w actor_animation_at,x
    asl a
    tax
    lda.l color_lists,x
    sta.b actor_script
    ldx.b word_zero
    txy
.L1:
    lda.b [actor_script],y
    sta.b actor_scratch_1,x
    iny
    iny
    inx
    inx
    cpx.w #$0020
    bcc .L1
    ldx.b actor_now
    lda.w #$0295
    sta.b actor_script
    lda.b actor_now
    clc
    adc.w #$0160
    sta.b actor_source
    sta.w actor_tile_and_palette,x
    lda.w #$0020
    sta.b actor_count_scratch
    jsr.w EffectColorsSplit
    clc
    rts

; @routine C2:285B EffectFadeColorSplit
; WHAT IT DOES: State 0 of a single color's fade: splits the color of now and the one to reach.
; HOW: The first goes to $30 of the record, the second, by way of a copy at $0295, to $36.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C2285B, $C22838)
EffectFadeColorSplit:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w actor_animation_runs,x
    and.w #$0F00
    xba
    asl a
    sta.b picture_scratch_1
    lda.w actor_animation_runs,x
    and.w #$000F
    xba
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$0600
    adc.b picture_scratch_1
    sta.b actor_script
    sta.w actor_x_part,x
    lda.b actor_now
    clc
    adc.w #$0030
    sta.b actor_source
    sta.w actor_picture,x
    lda.w #$0002
    sta.b actor_count_scratch
    jsr.w EffectColorsSplit
    ldx.b actor_now
    lda.w actor_animation_at,x
    asl a
    tax
    lda.b picture_scratch_1
    clc
    adc.l color_lists,x
    tax
    ldy.w #$0295
    lda.w #$0001
    mvn $7E,$C2
    ldx.b actor_now
    lda.w #$0295
    sta.b actor_script
    lda.b actor_now
    clc
    adc.w #$0036
    sta.b actor_source
    sta.w actor_tile_and_palette,x
    lda.w #$0002
    sta.b actor_count_scratch
    jsr.w EffectColorsSplit
    clc
    rts

; @routine C2:28C6 EffectColorsSplit
; WHAT IT DOES: Splits colors into blue, green and red, a word each, the five bits at the bottom of the
; high byte.
; HOW: From where $0276 points to where $0279 points, which moves on; the count of bytes is in $0266.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C228C6, $C228A3)
EffectColorsSplit:
    sep #$10
    ldy.b word_zero
.L1:
    lda.w #$7C00
    and.b (actor_script),y
    lsr a
    lsr a
    sta.b (actor_source)
    inc.b actor_source
    inc.b actor_source
    lda.w #$03E0
    and.b (actor_script),y
    asl a
    asl a
    asl a
    sta.b (actor_source)
    inc.b actor_source
    inc.b actor_source
    lda.w #$001F
    and.b (actor_script),y
    xba
    sta.b (actor_source)
    inc.b actor_source
    inc.b actor_source
    iny
    iny
    cpy.b actor_count_scratch
    bne .L1
    rep #$10
    rts

; @routine C2:28FA EffectFadeSetDivideFirst
; WHAT IT DOES: State 1 of a set's fade: works out the steps of colors 0 to 3.
; HOW: A quarter of the set each frame, as every part needs a division.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C228FA, $C228D7)
EffectFadeSetDivideFirst:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w actor_picture,x
    sta.b actor_script
    lda.w actor_tile_and_palette,x
    sta.b actor_source
    lda.w #$0018
    sta.b actor_count_scratch
    jsr.w EffectFadeDivide
    clc
    rts

; @routine C2:2913 EffectFadeSetDivideSecond
; WHAT IT DOES: State 2 of a set's fade: works out the steps of colors 4 to 7.
; HOW: As state 1, $18 bytes further.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C22913, $C228F0)
EffectFadeSetDivideSecond:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w actor_picture,x
    clc
    adc.w #$0018
    sta.b actor_script
    lda.w actor_tile_and_palette,x
    clc
    adc.w #$0018
    sta.b actor_source
    lda.w #$0018
    sta.b actor_count_scratch
    jsr.w EffectFadeDivide
    clc
    rts

; @routine C2:2934 EffectFadeSetDivideThird
; WHAT IT DOES: State 3 of a set's fade: works out the steps of colors 8 to 11.
; HOW: As state 1, $30 bytes further.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C22934, $C22911)
EffectFadeSetDivideThird:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w actor_picture,x
    clc
    adc.w #$0030
    sta.b actor_script
    lda.w actor_tile_and_palette,x
    clc
    adc.w #$0030
    sta.b actor_source
    lda.w #$0018
    sta.b actor_count_scratch
    jsr.w EffectFadeDivide
    clc
    rts

; @routine C2:2955 EffectFadeSetDivideFourth
; WHAT IT DOES: State 4 of a set's fade: works out the steps of colors 12 to 15.
; HOW: As state 1, $48 bytes further.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C22955, $C22932)
EffectFadeSetDivideFourth:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w actor_picture,x
    clc
    adc.w #$0048
    sta.b actor_script
    lda.w actor_tile_and_palette,x
    clc
    adc.w #$0048
    sta.b actor_source
    lda.w #$0018
    sta.b actor_count_scratch
    jsr.w EffectFadeDivide
    clc
    rts

; @routine C2:2976 EffectFadeColorDivide
; WHAT IT DOES: State 1 of a single color's fade: works out the step of its three parts.
; HOW: As the states of a whole set do.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C22976, $C22953)
EffectFadeColorDivide:
    ldx.b actor_now
    lda.w #$0002
    sta.w actor_state,x
    lda.w actor_picture,x
    sta.b actor_script
    lda.w actor_tile_and_palette,x
    sta.b actor_source
    lda.w #$0006
    sta.b actor_count_scratch
    jsr.w EffectFadeDivide
    clc
    rts

; @routine C2:2992 EffectFadeColorWait
; WHAT IT DOES: States 2 to 4 of a single color's fade: nothing, for three frames.
; HOW: Goes to the next state, so that it keeps time with a fade of a whole set.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C22992, $C2296F)
EffectFadeColorWait:
    ldx.b actor_now
    inc.w actor_state,x
    clc
    rts

; @routine C2:2999 EffectFadeDivide
; WHAT IT DOES: Turns split colors to reach into what each step has to add.
; HOW: (To reach less now) divided by the steps, with sign, for the words where $0279 and $0276 point.
; WAITS: no.
; Entry: actor, its record; the count of bytes in $0266. Exit: nothing.
    %at($C22999, $C22976)
EffectFadeDivide:
    lda.w actor_animation,x
    sta.b picture_scratch_1
    sep #$10
    ldy.b word_zero
.L1:
    lda.b (actor_source),y
    sec
    sbc.b (actor_script),y
    sta.b multiply_a
    lda.b picture_scratch_1
    sta.b multiply_b
    jsr.w ActorDivideSignedWords
    lda.b product_low
    sta.b (actor_source),y
    iny
    iny
    cpy.b actor_count_scratch
    bne .L1
    rep #$10
    rts

; @routine C2:29BD EffectFadeSetStep
; WHAT IT DOES: State 5 of a set's fade: one step nearer.
; HOW: Adds the steps, puts the colors together, and goes to the last state when no steps are left.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C229BD, $C2299A)
EffectFadeSetStep:
    ldx.b actor_now
    lda.w actor_picture,x
    sta.b actor_script
    lda.w actor_tile_and_palette,x
    sta.b actor_source
    lda.w #$0060
    sta.b actor_count_scratch
    jsr.w EffectColorsAdd
    lda.w actor_x_part,x
    sta.b actor_source
    lda.w #$0060
    sta.b actor_count_scratch
    jsr.w EffectColorsJoin
    ldx.b actor_now
    dec.w actor_animation,x
    bne .L1
    inc.w actor_state,x
.L1:
    clc
    rts

; @routine C2:29EA EffectFadeColorStep
; WHAT IT DOES: State 5 of a single color's fade: one step nearer.
; HOW: As for a whole set, with six bytes of split color.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C229EA, $C229C7)
EffectFadeColorStep:
    ldx.b actor_now
    lda.w actor_picture,x
    sta.b actor_script
    lda.w actor_tile_and_palette,x
    sta.b actor_source
    lda.w #$0006
    sta.b actor_count_scratch
    jsr.w EffectColorsAdd
    lda.w actor_x_part,x
    sta.b actor_source
    lda.w #$0006
    sta.b actor_count_scratch
    jsr.w EffectColorsJoin
    ldx.b actor_now
    dec.w actor_animation,x
    bne .L1
    inc.w actor_state,x
.L1:
    clc
    rts

; @routine C2:2A17 EffectColorsAdd
; WHAT IT DOES: Adds one step to split colors.
; HOW: Word by word, those at $0279 to those at $0276; the count of bytes is in $0266.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22A17, $C229F4)
EffectColorsAdd:
    ldy.b word_zero
.L1:
    clc
    lda.b (actor_script),y
    adc.b (actor_source),y
    sta.b (actor_script),y
    iny
    iny
    cpy.b actor_count_scratch
    bne .L1
    rts

; @routine C2:2A27 EffectColorsJoin
; WHAT IT DOES: Puts split colors together again as the screen wants them.
; HOW: Takes the five bits at the bottom of each high byte; from where $0276 points to where $0279
; points, which moves on. The count of bytes read is in $0266.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing.
    %at($C22A27, $C22A04)
EffectColorsJoin:
    ldy.b word_zero
.L1:
    lda.b (actor_script),y
    iny
    iny
    and.w #$1F00
    asl a
    asl a
    sta.b picture_scratch_1
    lda.b (actor_script),y
    iny
    iny
    and.w #$1F00
    lsr a
    lsr a
    lsr a
    ora.b picture_scratch_1
    sta.b picture_scratch_1
    lda.b (actor_script),y
    iny
    iny
    and.w #$1F00
    xba
    ora.b picture_scratch_1
    sta.b (actor_source)
    inc.b actor_source
    inc.b actor_source
    cpy.b actor_count_scratch
    bne .L1
    rts

; @routine C2:2A57 EffectFadeEnd
; WHAT IT DOES: Last state of both kinds of fade: the actor is done.
; HOW: Says so to the routine that runs the actors.
; WAITS: no.
; Entry: nothing. Exit: true.
    %at($C22A57, $C22A34)
EffectFadeEnd:
    sec
    rts

; The jump table of EffectFadeUpdate.
    %at($C227CE, $C227AB)
EffectFadeSetStateTable:
    dw lo16(EffectFadeSetSplit)
    dw lo16(EffectFadeSetDivideFirst)
    dw lo16(EffectFadeSetDivideSecond)
    dw lo16(EffectFadeSetDivideThird)
    dw lo16(EffectFadeSetDivideFourth)
    dw lo16(EffectFadeSetStep)
    dw lo16(EffectFadeEnd)

; The jump table of EffectFadeUpdate.
    %at($C227E4, $C227C1)
EffectFadeColorStateTable:
    dw lo16(EffectFadeColorSplit)
    dw lo16(EffectFadeColorDivide)
    dw lo16(EffectFadeColorWait)
    dw lo16(EffectFadeColorWait)
    dw lo16(EffectFadeColorWait)
    dw lo16(EffectFadeColorStep)
    dw lo16(EffectFadeEnd)
