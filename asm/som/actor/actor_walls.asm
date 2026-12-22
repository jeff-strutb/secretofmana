; What stands in an actor's way: the walls of the map and the three characters.

; @routine C2:125B ActorStopHeroes
; WHAT IT DOES: Tells each of the three characters whether he is walking into this actor.
; HOW: Only for an actor that is solid, less than 64 dots high in the air and with a body size other than 0.
; Its middle and half sizes are put down once and compared with each character.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C2125B, $C21230)
ActorStopHeroes:
    lda.w actor_look,x
    bit.w #$0010
    beq .L2
    lda.w actor_altitude,x
    cmp.w #$0040
    bcs .L2
    lda.w actor_map_x,x
    sta.b multiply_a
    lda.w actor_map_y,x
    clc
    adc.w actor_feet,x
    sta.b multiply_b
    lda.w actor_body_size,x
    beq .L2
    asl a
    tax
    lda.l actor_half_sizes,x
    and.w #$00FF
    sta.b multiply_a_high
    lda.l actor_half_sizes+1,x
    and.w #$00FF
    sta.b multiply_b_high
    ldy.w #$0000
.L1:
    jsr.w ActorStopHero
    iny
    cpy.w #$0003
    bne .L1
    ldx.b actor_now
.L2:
    clc
    rts

; @routine C2:12A2 ActorStopHero
; WHAT IT DOES: Tells one character whether he is walking into the actor put down before.
; HOW: Leaves a character alone who is not in play. Puts his place, his speeds and the half sizes of his body
; down and compares them.
; WAITS: no.
; Entry: number, 0 to 2; the actor's middle in multiply_a and multiply_b, its half sizes in multiply_a_high and
; multiply_b_high.
; Exit: nothing.
    %at($C212A2, $C21277)
ActorStopHero:
    tya
    xba
    asl a
    clc
    adc.w #$E000
    sta.b actor_scratch_1
    tax
    lda.w actor_in_use,x
    cmp.w #$0001
    bne .L1
    lda.w hero_x,x
    sta.b product_low
    lda.w hero_y,x
    sta.b remainder
    lda.w hero_speed_x,x
    sta.b product_word_2
    lda.w actor_picture_shift+1,x
    and.w #$0003
    inc a
    asl a
    tax
    lda.l actor_half_sizes,x
    and.w #$00FF
    sta.b product_word_1
    lda.l actor_half_sizes+1,x
    and.w #$00FF
    sta.b remainder_high
    jsr.w ActorBarHero
.L1:
    rts

; @routine C2:12E2 ActorBarHero
; WHAT IT DOES: If a character's body overlaps the actor's, notes which of his two speeds lead further in.
; HOW: A speed counts when its sign agrees with that of the way from the character to the actor. The speeds
; are bytes that lie in the high half of the words read at (product_word_1 + 1) and product_word_2. Bit 0 is across and bit 1
; down; they are added to the character's byte at $29, also when both are 0.
; WAITS: no.
; Entry: the middles, half sizes and speeds put down before; actor_scratch_1 the character's record. Exit: nothing.
    %at($C212E2, $C212B7)
ActorBarHero:
    stz.b body_half_width
    lda.b multiply_a
    sec
    sbc.b product_low
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b guard_half_width
    lda.b multiply_a_high
    clc
    adc.b product_word_1
    cmp.b guard_half_width
    bcc .L4
    lda.b multiply_b
    sec
    sbc.b remainder
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b guard_half_width
    lda.b multiply_b_high
    clc
    adc.b remainder_high
    cmp.b guard_half_width
    bcc .L4
    lda.b multiply_a
    sec
    sbc.b product_low
    eor.b product_word_1+1
    bmi .L3
    lda.w #$0001
    ora.b body_half_width
    sta.b body_half_width
.L3:
    lda.b multiply_b
    sec
    sbc.b remainder
    eor.b product_word_2
    bmi .L4
    lda.w #$0002
    ora.b body_half_width
    sta.b body_half_width
.L4:
    sep #$20
    ldx.b actor_scratch_1
    lda.b body_half_width
    ora.w actor_x_part,x
    sta.w actor_x_part,x
    rep #$20
    rts

; @routine C2:152B ActorSlideDown
; WHAT IT DOES: Lets an actor that is barred across slip two dots along what bars it, down or up.
; HOW: Up if it was last barred from below, else down. If that is barred too, it stays.
; WAITS: no.
; Entry: self, the actor's record. Exit: the actor's record.
    %at($C2152B, $C21500)
ActorSlideDown:
    lda.w actor_barred_side,x
    bit.w #$0002
    bne .L3
    lda.w actor_map_y,x
    clc
    adc.w #$0002
    sta.w actor_map_y,x
    jsr.w ActorTouchesWall
    bcs .L1
    jsr.w ActorTouchesHero
    bcc .L2
.L1:
    lda.w actor_map_y,x
    sec
    sbc.w #$0002
    sta.w actor_map_y,x
.L2:
    rts
.L3:
    lda.w actor_map_y,x
    clc
    adc.w #$FFFE
    sta.w actor_map_y,x
    jsr.w ActorTouchesWall
    bcs .L4
    jsr.w ActorTouchesHero
    bcc .L5
.L4:
    lda.w actor_map_y,x
    sec
    sbc.w #$FFFE
    sta.w actor_map_y,x
.L5:
    rts

; @routine C2:1571 ActorSlideAcross
; WHAT IT DOES: Lets an actor that is barred up or down slip two dots along what bars it, right or left.
; HOW: Left if it was last barred on the right, else right. If that is barred too, it stays.
; WAITS: no.
; Entry: self, the actor's record. Exit: the actor's record.
    %at($C21571, $C21546)
ActorSlideAcross:
    lda.w actor_barred_side,x
    bit.w #$0001
    bne .L3
    lda.w actor_map_x,x
    clc
    adc.w #$0002
    sta.w actor_map_x,x
    jsr.w ActorTouchesWall
    bcs .L1
    jsr.w ActorTouchesHero
    bcc .L2
.L1:
    lda.w actor_map_x,x
    sec
    sbc.w #$0002
    sta.w actor_map_x,x
.L2:
    rts
.L3:
    lda.w actor_map_x,x
    clc
    adc.w #$FFFE
    sta.w actor_map_x,x
    jsr.w ActorTouchesWall
    bcs .L4
    jsr.w ActorTouchesHero
    bcc .L5
.L4:
    lda.w actor_map_x,x
    sec
    sbc.w #$FFFE
    sta.w actor_map_x,x
.L5:
    rts

; @routine C2:15B7 ActorTouchesWall
; WHAT IT DOES: Tells whether an actor would stand outside the map or in a wall, and which side is barred.
; HOW: Outside the map's width and height is barred at once. The map's squares lie at 7F:0000 and what they
; are made of at 7F:B800; the second layer, $4000 and $0400 on, is taken for actors with bit 1 of their look
; and when the top bit of the word at $E00B is set, so with both the pointers go two layers on. The square
; under the middle is noted in the record. An actor with bit 10 of its look is then tried on its right, left,
; lower and upper edge, the half sizes from a table; the first edge in a wall ends the search.
; WAITS: no.
; Entry: self, the actor's record. Exit: its record, and whether it is barred.
    %at($C215B7, $C2158C)
ActorTouchesWall:
    lda.w actor_look,x
    sta.b actor_now_look
    lda.w actor_map_x,x
    cmp.w actor_strike_box
    bcs .L1
    sta.b wall_middle_x
    lda.w actor_map_y,x
    clc
    adc.w actor_feet,x
    cmp.w actor_strike_box+2
    bcc .L2
.L1:
    rts
.L2:
    sta.b wall_middle_y
    lda.w actor_body_size,x
    asl a
    tax
    lda.l wall_half_sizes,x
    and.w #$00FF
    sta.b wall_half_width
    lda.l wall_half_sizes+1,x
    and.w #$00FF
    sta.b wall_half_height
    lda.w #$7F00
    sta.b actor_source+1
    sta.b actor_target+1
    lda.w #$0000
    sta.b actor_source
    lda.w #$B800
    sta.b actor_target
    lda.b actor_now_look
    bit.w #$0002
    beq .L3
    lda.w #$4000
    clc
    adc.b actor_source
    sta.b actor_source
    lda.w #$0400
    clc
    adc.b actor_target
    sta.b actor_target
.L3:
    lda.w object_plane
    bpl .L4
    lda.b actor_source
    clc
    adc.w #$4000
    sta.b actor_source
    lda.b actor_target
    clc
    adc.w #$0400
    sta.b actor_target
.L4:
    ldx.b actor_now
    jsr.w ActorNoteSquare
    clc
    lda.b actor_now_look
    bit.w #$0400
    beq .L5
    lda.w #$0001
    sta.b picture_scratch_5
    lda.b wall_middle_x
    clc
    adc.b wall_half_width
    sta.b picture_scratch_3
    lda.b wall_middle_y
    sta.b picture_scratch_4
    jsr.w ActorTryWall
    bcs .L5
    lda.w #$0004
    sta.b picture_scratch_5
    lda.b wall_middle_x
    sec
    sbc.b wall_half_width
    sta.b picture_scratch_3
    jsr.w ActorTryWall
    bcs .L5
    lda.w #$0002
    sta.b picture_scratch_5
    lda.b wall_middle_x
    sta.b picture_scratch_3
    lda.b wall_middle_y
    clc
    adc.b wall_half_height
    sta.b picture_scratch_4
    jsr.w ActorTryWall
    bcs .L5
    lda.w #$0008
    sta.b picture_scratch_5
    lda.b wall_middle_y
    sec
    sbc.b wall_half_height
    sta.b picture_scratch_4
    jsr.w ActorTryWall
.L5:
    ldx.b actor_now
    rts

; @routine C2:1683 ActorNoteSquare
; WHAT IT DOES: Notes in an actor's record what the map square under its middle is: the two low bits.
; HOW: Looks the square up by its place and takes the bits from its first byte.
; WAITS: no.
; Entry: self, the actor's record; the middle in wall_middle_x and wall_middle_y, the map pointers in actor_source and
; actor_target. Exit: nothing.
    %at($C21683, $C21658)
ActorNoteSquare:
    lda.b wall_middle_y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b multiply_a
    lda.w #$0080
    sta.b multiply_b
    sep #$20
    jsr.w ActorMultiplyBytes
    rep #$20
    lda.b wall_middle_x
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b product_low
    tay
    lda.b [actor_source],y
    and.w #$00FF
    asl a
    asl a
    tay
    lda.b [actor_target],y
    and.w #$0003
    sep #$20
    sta.w actor_plane,x
    rep #$20
    rts

; @routine C2:16B6 ActorTryWall
; WHAT IT DOES: Tells whether one edge of an actor lies in a wall, and notes the side if so.
; HOW: The two low bits of the square's first byte and of the actor's own square together must not make 3: a
; square of the other level is a wall, as is one with both bits. A high digit of 1 in its third byte is one
; too.
; WAITS: no.
; Entry: self, the actor's record; the edge in picture_scratch_3 and picture_scratch_4, its side's bit in picture_scratch_5. Exit: the
; record, and whether there is a wall.
    %at($C216B6, $C2168B)
ActorTryWall:
    lda.b picture_scratch_4
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b multiply_a
    lda.w #$0080
    sta.b multiply_b
    sep #$20
    jsr.w ActorMultiplyBytes
    rep #$20
    lda.b picture_scratch_3
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b product_low
    tay
    lda.b [actor_source],y
    and.w #$00FF
    asl a
    asl a
    tay
    lda.b [actor_target],y
    ora.w actor_plane,x
    and.w #$0003
    cmp.w #$0003
    beq .L1
    iny
    iny
    lda.b [actor_target],y
    and.w #$00F0
    cmp.w #$0010
    beq .L1
    clc
    rts
.L1:
    lda.b picture_scratch_5
    ora.w actor_touches,x
    sta.w actor_touches,x
    jsr.w ActorNoteBarredSide
    ldx.b actor_now
    sec
    rts

; @routine C2:1706 ActorNoteBarredSide
; WHAT IT DOES: Notes the side on which an actor was last barred.
; HOW: A table's mask for the side takes bits out of the byte at $4E of the record, then the side's bit is
; added. The index into the table is 16 bits wide and its high byte is whatever the caller had there: the
; record's byte at $5C, which nothing here sets.
; WAITS: no.
; Entry: junk, whose high byte goes into the index; picture_scratch_5 the side's bit. Exit: nothing.
    %at($C21706, $C216DB)
ActorNoteBarredSide:
    sep #$20
    lda.b picture_scratch_5
    lsr a
    tax
    lda.l barred_side_keep,x
    ldx.b actor_now
    and.w actor_barred_side,x
    sta.w actor_barred_side,x
    rep #$20
    lda.b picture_scratch_5
    ora.w actor_barred_side,x
    sta.w actor_barred_side,x
    rts

; @routine C2:1723 ActorTouchesHero
; WHAT IT DOES: Tells whether an actor would stand in one of the three characters.
; HOW: Only for an actor that is solid and less than 64 dots high in the air. Characters not in play and
; those with the top bit of their condition set are passed over. The first one met ends the search.
; WAITS: no.
; Entry: self, the actor's record. Exit: its record, and whether a character is there.
    %at($C21723, $C216F8)
ActorTouchesHero:
    lda.w actor_look,x
    bit.w #$0010
    beq .L3
    lda.w actor_altitude,x
    cmp.w #$0040
    bcs .L3
    lda.w actor_map_x,x
    sta.b multiply_a
    lda.w actor_map_y,x
    clc
    adc.w actor_feet,x
    sta.b multiply_b
    lda.w actor_body_size,x
    asl a
    tax
    lda.l actor_half_sizes,x
    and.w #$00FF
    sta.b multiply_a_high
    lda.l actor_half_sizes+1,x
    and.w #$00FF
    sta.b multiply_b_high
    ldy.w #$0000
.L1:
    tya
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w actor_in_use,x
    cmp.w #$0001
    bne .L2
    lda.w actor_conditions,x
    bit.w #$8000
    bne .L2
    lda.w hero_x,x
    sta.b product_low
    lda.w hero_y,x
    sta.b remainder
    lda.w actor_picture_shift+1,x
    and.w #$0003
    inc a
    asl a
    tax
    lda.l actor_half_sizes,x
    and.w #$00FF
    sta.b product_word_1
    lda.l actor_half_sizes+1,x
    and.w #$00FF
    sta.b remainder_high
    jsr.w ActorMeetsHero
    bcc .L2
    sec
    rts
.L2:
    iny
    cpy.w #$0003
    bne .L1
    ldx.b actor_now
.L3:
    clc
    rts

; @routine C2:17A9 ActorMeetsHero
; WHAT IT DOES: Tells whether the two bodies put down before overlap, and notes the character's number in the
; actor's record if so.
; HOW: The distance of the middles against the half sizes together, across and then down. The number, times
; 16, is added to the bits at $5B of the record.
; WAITS: no.
; Entry: junk, handed back when they do not meet; number, the character's. Exit: the actor's record if they
; meet, else what came in; and whether they do.
    %at($C217A9, $C2177E)
ActorMeetsHero:
    lda.b multiply_a
    sec
    sbc.b product_low
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b guard_half_width
    lda.b multiply_a_high
    clc
    adc.b product_word_1
    cmp.b guard_half_width
    bcc .L3
    lda.b multiply_b
    sec
    sbc.b remainder
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b guard_half_width
    lda.b multiply_b_high
    clc
    adc.b remainder_high
    cmp.b guard_half_width
    bcc .L3
    ldx.b actor_now
    tya
    asl a
    asl a
    asl a
    asl a
    ora.w actor_touches,x
    sta.w actor_touches,x
    sec
.L3:
    rts
