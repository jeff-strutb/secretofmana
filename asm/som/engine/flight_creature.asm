; The flight: the flying creature, put together from sprites frame by frame.

; @routine C0:9A91 FlightSendSprites
; WHAT IT DOES: Sends the table of all sprites to the screen hardware.
; HOW: Channel 7, $0220 bytes from $0800.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C09A91, $C09A91)
FlightSendSprites:
    sep #$10
    rep #$20
    lda.w #$0000
    sta.w OAMADDL
    lda.w #$0800
    sta.w A1T7L
    lda.w #$0400
    sta.w DMAP7
    ldx.b #$00
    stx.w A1B7
    lda.w #$0220
    sta.w DAS7L
    ldx.b #$80
    stx.w MDMAEN
    rts

; @routine C0:9AB8 FlightDrawFlyer
; WHAT IT DOES: Draws whoever flies: the creature, or the heroes without it.
; HOW: The six parts of the creature move after their goals each frame, and the
; goals change with the turn at $7A. Half of the parts are drawn in even
; frames and half in odd ones; the frame that starts sets the count of sprites
; to 0 and the other hides those left over. Seen from the front the halves and
; the order are turned round.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C09AB8, $C09AB8)
FlightDrawFlyer:
    sep #$30
    lda.b second_x_tile_or_flight_show
    beq .L3
    lda.b flight_kind
    bit.b #$06
    bne .L3
    lsr a
    bcs .L1
    jmp.w FlightDrawHeroes
.L1:
    rts
.L2:
    stz.b sprite_next
    brl FlightHideRestOfSprites
.L3:
    lda.b arrival_plane_or_entering
    bne .L2
    ldx.b flight_turn
    cpx.b flight_turn_before
    beq .L4
    stx.b flight_turn_before
    jsr.w FlightAimParts
    bra .L5
.L4:
    jsr.w FlightMoveParts
.L5:
    lda.b flight_view
    bpl .L6
    jmp.w FlightDrawFromAbove
.L6:
    lda.b flight_facing_or_shake_y
    and.b #$04
    beq .L7
    bra .L13
.L7:
    lda.b flight_turn
    beq .L8
    bpl .L10
    bmi .L9
.L8:
    lda.b #$00
    bra .L11
.L9:
    lda.b #$02
    bra .L11
.L10:
    lda.b #$04
.L11:
    sta.b work_a
    lda.b frame_counter
    lsr a
    bcs .L12
    lda.b #$00
    sta.b sprite_next
    sta.b sprite_next+1
    jsr.w FlightDrawPartLast
    jsr.w FlightDrawPartFifth
    jsr.w FlightDrawPartFourth
    jmp.w FlightDrawPartThird
.L12:
    jsr.w FlightDrawPartSecond
    jsr.w FlightDrawPartFirst
    jmp.w FlightHideRestOfSprites
.L13:
    lda.b #$06
    sta.b work_a
    lda.b frame_counter
    lsr a
    bcc .L14
    lda.b #$00
    sta.b sprite_next
    sta.b sprite_next+1
    jsr.w FlightDrawPartFirst
    jmp.w FlightDrawPartSecond
.L14:
    jsr.w FlightDrawPartThird
    jsr.w FlightDrawPartFourth
    jsr.w FlightDrawPartFifth
    jsr.w FlightDrawPartLast
    jmp.w FlightHideRestOfSprites

; @routine C0:9B4B FlightDrawPartFirst
; WHAT IT DOES: Draws part 0 of the creature, seen along its flight.
; HOW: Gives its offset from the part's place and the picture for the direction.
; WAITS: no.
; Entry: the row of pictures in $10. Exit: nothing.
    %at($C09B4B, $C09B4B)
FlightDrawPartFirst:
    rep #$20
    lda.w #$F0F4
    sta.b scratch_i
    ldy.b work_a
    lda.w creature_first_part_views,y
    ldy.b #$00
    bra FlightDrawPart

; @routine C0:9B5B FlightDrawPartFourth
; WHAT IT DOES: Draws part 3 of the creature, seen along its flight.
; HOW: As for part 0.
; WAITS: no.
; Entry: the row of pictures in $10. Exit: nothing.
    %at($C09B5B, $C09B5B)
FlightDrawPartFourth:
    rep #$20
    lda.w #$F8F8
    sta.b scratch_i
    ldy.b work_a
    lda.w creature_fourth_part_views,y
    ldy.b #$03
    bra FlightDrawPart

; @routine C0:9B6B FlightDrawPartFifth
; WHAT IT DOES: Draws part 4 of the creature, seen along its flight.
; HOW: As for part 0.
; WAITS: no.
; Entry: the row of pictures in $10. Exit: nothing.
    %at($C09B6B, $C09B6B)
FlightDrawPartFifth:
    rep #$20
    lda.w #$F8F8
    sta.b scratch_i
    ldy.b work_a
    lda.w creature_fifth_part_views,y
    ldy.b #$04
    bra FlightDrawPart

; @routine C0:9B7B FlightDrawPartSecond
; WHAT IT DOES: Draws part 1 of the creature, seen along its flight.
; HOW: It has two pictures, taken in turn for four frames each. From the front
; it is a little higher.
; WAITS: no.
; Entry: the row of pictures in $10. Exit: nothing.
    %at($C09B7B, $C09B7B)
FlightDrawPartSecond:
    rep #$20
    lda.w #$F6F0
    ldx.b flight_facing_or_shake_y
    cpx.b #$04
    bne .L1
    lda.w #$F0F0
.L1:
    sta.b scratch_i
    ldy.b work_a
    lda.w creature_second_part_views,y
    ldx.b #$01
    sta.b scratch_a
    lda.b frame_counter
    lsr a
    lsr a
    bra FlightDrawPartInTurn

; @routine C0:9B9A FlightDrawPartThird
; WHAT IT DOES: Draws part 2 of the creature, seen along its flight.
; HOW: With up or down held it has two pictures, taken in turn for four frames
; each, else the second one stays.
; WAITS: no.
; Entry: the row of pictures in $10. Exit: nothing.
    %at($C09B9A, $C09B9A)
FlightDrawPartThird:
    rep #$20
    lda.w #$F0F0
    sta.b scratch_i
    ldy.b work_a
    lda.w creature_third_part_views,y
    ldx.b #$02
    sta.b scratch_a
    txy
    lda.b pads_held+1
    and.w #$000C
    beq FlightDrawPartPicture
    lda.b frame_counter
    lsr a
    lsr a

; @routine C0:9BB6 FlightDrawPartInTurn
; WHAT IT DOES: Draws a part of the creature with one of two pictures.
; HOW: Bit 1 of the count chooses.
; WAITS: no.
; Entry: a a count of frames, x the part, the list of the two pictures at $00.
; Exit: nothing.
    %at($C09BB6, $C09BB6)
FlightDrawPartInTurn:
    and.w #$0002
    tay

; @routine C0:9BBA FlightDrawPartPicture
; WHAT IT DOES: Draws a part of the creature with a picture from a list.
; HOW: Reads the picture's pointer from the list.
; WAITS: no.
; Entry: x the part, y the offset in the list at $00. Exit: nothing.
    %at($C09BBA, $C09BBA)
FlightDrawPartPicture:
    lda.b (scratch_a),y
    txy

; @routine C0:9BBD FlightDrawPart
; WHAT IT DOES: Draws a part of the creature at its place, seen along the flight.
; HOW: The part's swing gives the height by a table of 16; the lift at $CF is taken
; off. The part's place across is used as it is, or, from the front, at half
; its distance from the middle.
; WAITS: no.
; Entry: a the picture in bank 0, y the part, its offset across and down in
; $08 and $09. Exit: nothing.
    %at($C09BBD, $C09BBD)
FlightDrawPart:
    sta.b scratch_a
    sep #$20
    ldx.w creature_swings,y
    lda.w creature_part_heights,x
    clc
    adc.b #$50
    sec
    sbc.b flight_creature_lift
    clc
    adc.b scratch_i+1
    sta.b scratch_i+1
    lda.w creature_places,y
    ldx.b flight_facing_or_shake_y
    cpx.b #$04
    bne .L1
    sec
    sbc.b #$80
    cmp.b #$80
    ror a
    clc
    adc.b #$80
.L1:
    clc
    adc.b scratch_i
    sta.b scratch_i
    stz.b work_c
    jmp.w FlightPutSprites

; @routine C0:9BEE FlightDrawPartLast
; WHAT IT DOES: Draws part 5 of the creature, seen along its flight.
; HOW: It has three pictures, chosen by its own swing; the first is held higher and
; the other two at the same place.
; WAITS: no.
; Entry: the row of pictures in $10. Exit: nothing.
    %at($C09BEE, $C09BEE)
FlightDrawPartLast:
    rep #$20
    ldy.b work_a
    lda.w creature_last_part_views,y
    sta.b scratch_a
    ldx.w creature_swings+5
    lda.w creature_last_part_frames,x
    asl a
    and.w #$0007
    tay
    lda.w #$F4FC
    cpy.b #$00
    beq .L1
    lda.w #$FCFC
    cpy.b #$02
    beq .L1
    lda.w #$FCFC
.L1:
    sta.b scratch_i
    lda.b (scratch_a),y
    ldy.b #$05
    bra FlightDrawPart

; @routine C0:9C2B FlightPutSprites
; WHAT IT DOES: Adds a picture made of small sprites to the table of sprites.
; HOW: The first byte is the size, rows in the high digit and columns in the low
; one; a word of tile and look for each sprite follows, row by row, 8 dots
; apart. A picture of four columns is tilted by the number in $12: each column
; is that much lower than the one before, the last but one step counting twice,
; and the whole starts twice the number higher.
; WAITS: no.
; Entry: the picture's pointer in $00, its place in $08 and $09, the tilt in $12.
; Exit: nothing.
    %at($C09C2B, $C09C2B)
FlightPutSprites:
    sep #$30
    stz.b work_d
    ldy.b #$00
    lda.b scratch_i
    sta.b scratch_n
    lda.b scratch_i+1
    sta.b scratch_o
    lda.b (scratch_a),y
    pha
    and.b #$0F
    sta.b scratch_k
    sta.b scratch_m
    cmp.b #$04
    bne .L1
    lda.b work_c
    sta.b work_d
    asl a
    eor.b #$FF
    sec
    adc.b scratch_i+1
    sta.b scratch_i+1
    sta.b scratch_o
.L1:
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_k+1
    iny
    ldx.b sprite_next
.L2:
    rep #$20
    lda.b scratch_i
    sta.w sprite_table,x
    lda.b (scratch_a),y
    sta.w sprite_table+2,x
    inx
    inx
    inx
    inx
    sep #$20
    iny
    iny
    lda.b scratch_i
    clc
    adc.b #$08
    sta.b scratch_i
    lda.b work_d
    beq .L3
    clc
    adc.b scratch_i+1
    sta.b scratch_i+1
    lda.b scratch_m
    cmp.b #$03
    bne .L3
    lda.b work_d
    clc
    adc.b scratch_i+1
    sta.b scratch_i+1
.L3:
    dec.b scratch_m
    bne .L2
    lda.b scratch_n
    sta.b scratch_i
    lda.b scratch_k
    sta.b scratch_m
    lda.b scratch_o
    clc
    adc.b #$08
    sta.b scratch_o
    sta.b scratch_i+1
    dec.b scratch_k+1
    bne .L2
    stx.b sprite_next
    rts

; @routine C0:9CAB FlightClearSprites
; WHAT IT DOES: Hides all sprites, sends that to the screen, and puts the creature's
; parts straight to their places.
; HOW: All 128 sprites go below the screen and their high bits are cleared, with
; the 32 bytes after them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C09CAB, $C09CAB)
FlightClearSprites:
    rep #$30
    ldx.w #$0000
    lda.w #$E0FF
.L1:
    sta.w sprite_table,x
    inx
    inx
    inx
    inx
    cpx.w #$0200
    bcc .L1
    sep #$30
    ldx.b #$3F
    lda.b #$00
.L2:
    sta.w sprite_high_table,x
    dex
    bpl .L2
    jsr.w FlightSendSprites
    sep #$20
    lda.b #$00
    sta.b sprite_next
    sta.b sprite_next+1
    jmp.w FlightPlaceParts

; @routine C0:9CEF FlightCreatureSetUp
; WHAT IT DOES: Makes the creature ready at the start of a flight.
; HOW: Hides the sprites, gives the six parts their swings, one after the other so
; that a wave runs through the body, and says that it flies straight on.
; WAITS: no.
; Entry: nothing. Exit: a 0.
    %at($C09CEF, $C09CEF)
FlightCreatureSetUp:
    jsr.w FlightClearSprites
    sep #$10
    rep #$20
    ldx.b #$00
.L1:
    lda.w creature_first_swings,x
    sta.w creature_swings,x
    inx
    inx
    cpx.b #$06
    bcc .L1
    lda.w #$0000
    sta.b flight_turn
    rts

; @routine C0:9D0A FlightMoveParts
; WHAT IT DOES: Moves the creature's parts towards their goals and lets them swing.
; HOW: Each place at $0A46 goes at most 2 dots a frame to its goal at $0A4C. The
; swings go on every fourth frame with up or down held, else every sixth, which
; the hardware's division finds while the parts move: the first part's swing
; counts up, the others' down, all of them 0 to 15.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C09D0A, $C09D0A)
FlightMoveParts:
    sep #$30
    lda.b frame_counter
    sta.w WRDIVL
    stz.w WRDIVH
    ldx.b #$04
    lda.b pads_held+1
    and.b #$0C
    bne .L1
    ldx.b #$06
.L1:
    stx.w WRDIVB
    ldx.b #$05
.L2:
    lda.w creature_places,x
    cmp.w creature_goals,x
    beq .L5
    bcc .L3
    sbc.b #$02
    cmp.w creature_goals,x
    bcs .L4
    lda.w creature_goals,x
    bra .L4
.L3:
    adc.b #$02
    cmp.w creature_goals,x
    bcc .L4
    lda.w creature_goals,x
.L4:
    sta.w creature_places,x
.L5:
    dex
    bpl .L2
    lda.w RDMPYL
    beq .L6
    rts
.L6:
    lda.w creature_swings
    inc a
    and.b #$0F
    sta.w creature_swings
    ldx.b #$05
.L7:
    lda.w creature_swings,x
    dec a
    and.b #$0F
    sta.w creature_swings,x
    dex
    bne .L7
    rts

; @routine C0:9D67 FlightPlaceParts
; WHAT IT DOES: Puts the creature's parts at their goals at once.
; HOW: Looks the goals up and copies them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C09D67, $C09D67)
FlightPlaceParts:
    jsr.w FlightAimParts
    sep #$30
    ldx.b #$05
.L1:
    lda.w creature_goals,x
    sta.w creature_places,x
    dex
    bpl .L1
    rts

; @routine C0:9D78 FlightAimParts
; WHAT IT DOES: Sets the goals of the creature's parts for the turn it makes.
; HOW: A table has six places each for straight on, for one turn and for the
; other, and the same three again for the view from above, where the parts go
; there at once. Seen from the front the two turns change places.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C09D78, $C09D78)
FlightAimParts:
    sep #$30
    ldx.b flight_turn_before
    cpx.b #$00
    beq .L2
    lda.b flight_facing_or_shake_y
    and.b #$04
    cmp.b #$04
    txa
    bcc .L1
    eor.b #$FE
.L1:
    bmi .L7
    bra .L6
.L2:
    sep #$30
    ldx.b #$05
    lda.b flight_view
    bpl .L3
    ldx.b #$17
.L3:
    ldy.b #$05
.L4:
    lda.w creature_part_goals,x
    sta.w creature_goals,y
    bit.b flight_view
    bpl .L5
    sta.w creature_places,y
.L5:
    dex
    dey
    bpl .L4
    rts
.L6:
    sep #$30
    ldx.b #$0B
    lda.b flight_view
    bpl .L3
    ldx.b #$1D
    bra .L3
.L7:
    sep #$30
    ldx.b #$11
    lda.b flight_view
    bpl .L3
    ldx.b #$23
    bra .L3

; @routine C0:9DE9 FlightHideRestOfSprites
; WHAT IT DOES: Hides the sprites that were not used this time.
; HOW: From the count at $7C up to the 64th sprite, which is as far as the flight
; uses the table. With a count of 0 it hides all 64.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C09DE9, $C09DE9)
FlightHideRestOfSprites:
    rep #$20
    sep #$10
    ldx.b sprite_next
.L1:
    lda.w #$E0FF
    sta.w sprite_table,x
    inx
    inx
    inx
    inx
    bne .L1
    rts
