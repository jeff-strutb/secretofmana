; The part of the map in which waiting objects come into play.

; @routine C0:E058 ObjectAreaAhead
; WHAT IT DOES: Chooses the strip outside the picture in which objects are looked
; for, on the side the party walks to.
; HOW: By the signs of the speeds of the hero whose record $BA names: a strip
; along one side, or a corner when he walks at a slant. While he stands the four
; sides take turns, each for four frames by $F4.
; WAITS: no.
; Entry: nothing. Exit: the area from $04 to $09.
    %at($C0E058, $C0E058)
ObjectAreaAhead:
    rep #$30
    ldy.b leader_record
    lda.w object_speed_x,y
    sep #$20
    xba
    bne .L1
    xba
    beq .L3
    bpl .L10
    bmi .L11
.L1:
    bpl .L2
    xba
    beq .L8
    bmi .L7
    bpl .L6
.L2:
    xba
    beq .L9
    bmi .L5
    bpl .L4
.L3:
    lda.b frame_counter
    lsr a
    lsr a
    and.b #$03
    beq .L11
    dec a
    beq .L10
    dec a
    beq .L8
    bra .L9
.L4:
    rep #$20
    lda.w #$0612
    sta.b scratch_a
    lda.w #$1008
    bra ObjectAreaAroundPicture
.L5:
    rep #$20
    lda.w #$06F8
    sta.b scratch_a
    lda.w #$1008
    bra ObjectAreaAroundPicture
.L6:
    rep #$20
    lda.w #$0612
    sta.b scratch_a
    lda.w #$10F8
    bra ObjectAreaAroundPicture
.L7:
    rep #$20
    lda.w #$06F8
    sta.b scratch_a
    lda.w #$10F8
    bra ObjectAreaAroundPicture
.L8:
    rep #$20
    lda.w #$14FE
    sta.b scratch_a
    lda.w #$06F8
    bra ObjectAreaAroundPicture
.L9:
    rep #$20
    lda.w #$14FE
    sta.b scratch_a
    lda.w #$0612
    bra ObjectAreaAroundPicture
.L10:
    rep #$20
    lda.w #$0612
    sta.b scratch_a
    lda.w #$12FE
    bra ObjectAreaAroundPicture
.L11:
    rep #$20
    lda.w #$06F8
    sta.b scratch_a
    lda.w #$12FE
    bra ObjectAreaAroundPicture

; @routine C0:E0EB ObjectAreaAtStart
; WHAT IT DOES: Chooses the area in which objects are there from the start when a
; place is entered.
; HOW: The whole map when it has less than 10 objects, or less than 4 with bit 7
; of $ED set, for then every one can have a record; else the picture and 8 tiles
; around it.
; WAITS: no.
; Entry: nothing. Exit: the area from $04 to $09.
    %at($C0E0EB, $C0E0EB)
ObjectAreaAtStart:
    sep #$20
    lda.b place_count
    bit.b map_has_fights
    bpl .L2
    cmp.b #$04
    bcs .L3
.L1:
    rep #$20
    stz.b scratch_e
    stz.b scratch_g
    lda.w #$FFFF
    sta.b scratch_i
    rts
.L2:
    cmp.b #$0A
    bcc .L1
.L3:
    rep #$20
    lda.w #$20F8
    sta.b scratch_a
    lda.w #$20F8

; @routine C0:E111 ObjectAreaAroundPicture
; WHAT IT DOES: Works out an area of the map from its offset to the picture, for
; both layers.
; HOW: The corner is the layer's place in tiles plus the offset, wrapped at that
; layer's size.
; WAITS: no.
; Entry: a the offset down in its low byte and the height in its high one, $00
; the offset across, $01 the width. Exit: the corner on the first layer in $04
; and $05, on the second in $06 and $07, width and height in $08 and $09.
    %at($C0E111, $C0E111)
ObjectAreaAroundPicture:
    sep #$20
    xba
    sta.b scratch_i+1
    lda.b scratch_b
    sta.b scratch_i
    xba
    sta.b scratch_b
    rep #$20
    lda.b map_scroll_x
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    clc
    bit.b scratch_a
    bpl .L1
    adc.b scratch_a
    bpl .L2
    adc.b layer_1_tiles_x
    bra .L2
.L1:
    adc.b scratch_a
    cmp.b layer_1_tiles_x
    bcc .L2
    sbc.b layer_1_tiles_x
.L2:
    sta.b scratch_e
    rep #$20
    lda.b map_scroll_y
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    clc
    bit.b scratch_b
    bpl .L3
    adc.b scratch_b
    bpl .L4
    adc.b layer_1_tiles_y
    bra .L4
.L3:
    adc.b scratch_b
    cmp.b layer_1_tiles_y
    bcc .L4
    sbc.b layer_1_tiles_y
.L4:
    sta.b scratch_f
    rep #$20
    lda.b map_second_scroll_x
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    clc
    bit.b scratch_a
    bpl .L5
    adc.b scratch_a
    bpl .L6
    adc.b layer_2_tiles_x
    bra .L6
.L5:
    adc.b scratch_a
    cmp.b layer_2_tiles_x
    bcc .L6
    sbc.b layer_2_tiles_x
.L6:
    sta.b scratch_g
    rep #$20
    lda.b map_second_scroll_y
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    clc
    bit.b scratch_b
    bpl .L7
    adc.b scratch_b
    bpl .L8
    adc.b layer_2_tiles_y
    bra .L8
.L7:
    adc.b scratch_b
    cmp.b layer_2_tiles_y
    bcc .L8
    sbc.b layer_2_tiles_y
.L8:
    sta.b scratch_h
    rts
