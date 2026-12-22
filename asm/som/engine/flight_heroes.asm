; The flight without the creature: the heroes thrown through the air.

; @routine C0:9DFC FlightDrawHeroes
; WHAT IT DOES: Draws the heroes tumbling through the air.
; HOW: Four sets of pictures at $7E:E700 follow each other, a new one every fourth
; frame; $9C is the pointer to the set. The heroes are the only sprites.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C09DFC, $C09DFC)
FlightDrawHeroes:
    rep #$10
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    lda.b frame_counter
    and.b #$03
    bne .L2
    lda.b layer_1_tiles_x
    clc
    adc.b #$30
    cmp.b #$C0
    bcc .L1
    lda.b #$00
.L1:
    sta.b layer_1_tiles_x
.L2:
    lda.b #$E7
    sta.b layer_1_tiles_y
    stz.b sprite_next
    stz.b sprite_next+1
    jsr.w FlightDrawHeroesPresent
    plb
    rts

; @routine C0:9E25 FlightDrawHeroesPresent
; WHAT IT DOES: Draws one, two or three heroes, as many as are with the party.
; HOW: A hero alone is drawn in the middle, two one under the other, three in a
; triangle. If none is there the third one is drawn all the same.
; WAITS: no.
; Entry: the set of pictures at $9C. Exit: nothing.
    %at($C09E25, $C09E25)
FlightDrawHeroesPresent:
    lda.w object_state
    beq .L2
    bmi .L2
    lda.w girl_state
    beq .L1
    bmi .L1
    lda.w sprite_child_state
    beq .L6
    bmi .L6
    bra .L9
.L1:
    lda.w sprite_child_state
    beq .L3
    bmi .L3
    bra .L7
.L2:
    lda.w girl_state
    beq .L5
    bmi .L5
    lda.w sprite_child_state
    beq .L4
    bmi .L4
    bra .L8
.L3:
    lda.b #$00
    bra FlightDrawHeroMiddle
.L4:
    lda.b #$10
    bra FlightDrawHeroMiddle
.L5:
    lda.b #$20
    bra FlightDrawHeroMiddle
.L6:
    lda.b #$10
    xba
    lda.b #$00
    bra .L10
.L7:
    lda.b #$20
    xba
    lda.b #$00
    bra .L10
.L8:
    lda.b #$20
    xba
    lda.b #$10
    bra .L10
.L9:
    bra FlightDrawHeroesThree
.L10:
    rep #$20
    pha
    jsr.w FlightDrawHeroMiddle
    rep #$20
    pla
    xba
    and.w #$00FF
    clc
    adc.b layer_1_tiles_x
    ldx.w #$0080
    ldy.w #$0090
    jsr.w FlightPutHero
    sep #$20
    lda.w sprite_high_table+1
    ora.b #$AA
    sta.w sprite_high_table+1
    rts

; @routine C0:9E9C FlightDrawHeroMiddle
; WHAT IT DOES: Draws one hero in the middle of the screen.
; HOW: Four sprites at 128 across and 112 down, made large in the table of high bits.
; WAITS: no.
; Entry: a which hero's picture, 0, $10 or $20. Exit: nothing.
    %at($C09E9C, $C09E9C)
FlightDrawHeroMiddle:
    rep #$20
    and.w #$00FF
    clc
    adc.b layer_1_tiles_x
    ldx.w #$0080
    ldy.w #$0070
    jsr.w FlightPutHero
    sep #$20
    lda.w sprite_high_table
    ora.b #$AA
    sta.w sprite_high_table
    rts

; @routine C0:9EB8 FlightDrawHeroesThree
; WHAT IT DOES: Draws all three heroes in a triangle.
; HOW: The first in the middle, the others 16 dots lower and 32 to the left and right.
; WAITS: no.
; Entry: the set of pictures at $9C. Exit: nothing.
    %at($C09EB8, $C09EB8)
FlightDrawHeroesThree:
    rep #$20
    lda.w #$0000
    jsr.w FlightDrawHeroMiddle
    rep #$20
    lda.b layer_1_tiles_x
    clc
    adc.w #$0010
    ldx.w #$0060
    ldy.w #$0080
    jsr.w FlightPutHero
    rep #$20
    lda.b layer_1_tiles_x
    clc
    adc.w #$0020
    ldx.w #$00A0
    ldy.w #$0080
    jsr.w FlightPutHero
    sep #$20
    lda.w sprite_high_table+1
    ora.b #$AA
    sta.w sprite_high_table+1
    lda.w sprite_high_table+2
    ora.b #$AA
    sta.w sprite_high_table+2
    rts

; @routine C0:9EF5 FlightPutHero
; WHAT IT DOES: Adds the four sprites of a hero to the table of sprites.
; HOW: Leaves the place and the number of sprites where the common routine wants
; them and goes on there.
; WAITS: no.
; Entry: a the picture in bank $7E, x and y the place on the screen. Exit: nothing.
    %at($C09EF5, $C09EF5)
FlightPutHero:
    stx.b scratch_e
    sty.b scratch_g
    tax
    lda.w #$0004
    sta.b scratch_c
    jmp.w SpritePutPieces
