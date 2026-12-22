; What a weapon touches: the map's fields that it changes, and the boxes of two objects.

; @routine C1:D285 ObjectAskSound
; WHAT IT DOES: Asks for the sound of something an object did, heard from the side it stands on.
; HOW: The number goes to $95 and the side is worked out from the object's place on the screen. An
; asked number of $80 and more is not replaced.
; WAITS: no.
; Entry: a the number of the sound, x the object's record. Exit: nothing.
    %at($C1D285, $C1D285)
ObjectAskSound:
    bit.b object_sound
    bmi .L1
    sta.b object_sound
    brl ObjectSoundSideOwn
.L1:
    rts

; @routine C1:D28F ObjectAskSoundFar
; WHAT IT DOES: Door for other banks to asking for an object's sound.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: a the number of the sound, x the object's record. Exit: nothing.
    %at($C1D28F, $C1D28F)
ObjectAskSoundFar:
    jsr.w ObjectAskSound
    rtl

; @routine C1:D293 MapStrikeField
; WHAT IT DOES: Looks at the field of the map a hero's weapon reaches. A field that this weapon can
; change becomes another one, and a field with a door's number behind it asks for that door.
; HOW: The middle of the weapon's box ($0C0 of the record) is moved by 8 dots to one of its corners, the
; low four bits of $56 saying which; with 3 nothing is looked at. That place gives the field, 128 to a
; line, in the map of the object's plane at $7F0000 or $7F4000. Each kind of field has four bytes at
; $7FB800 or $7FBC00. Of the second word the low byte is what a weapon does there: $C0 to $CB the field
; changes into the one in the high byte, if the weapon's shape fits; $F0 to $FF with the high byte make a
; number of 12 bits, which goes to $0E with bit 15 set, if a player leads the hero and none is there
; yet. For a changed field $82 keeps the plane (1 or $80) and $83 the line on the screen, so that it is
; drawn again, and there is a sound, except for the field $C1. Otherwise $82 is cleared.
; WAITS: no.
; Entry: x the hero's record. Exit: nothing.
    %at($C1D293, $C1D293)
MapStrikeField:
    rep #$30
    lda.w object_held_box,x
    sta.b scratch_e
    lda.w #$1010
    sta.b scratch_g
    lda.b frame_turn
    and.w #$000F
    beq .L2
    dec a
    beq .L3
    dec a
    beq .L4
    dec a
    beq .L1
    lda.b scratch_g
    sep #$20
    lsr a
    xba
    lsr a
    bra .L5
.L1:
    rts
.L2:
    lda.b scratch_g
    sep #$20
    lsr a
    eor.b #$FF
    inc a
    xba
    lsr a
    eor.b #$FF
    inc a
    bra .L5
.L3:
    lda.b scratch_g
    sep #$20
    lsr a
    xba
    lsr a
    eor.b #$FF
    inc a
    bra .L5
.L4:
    lda.b scratch_g
    sep #$20
    lsr a
    eor.b #$FF
    inc a
    xba
    lsr a
.L5:
    clc
    adc.b scratch_f
    sta.b scratch_f
    xba
    clc
    adc.b scratch_e
    sta.b scratch_e
    lda.b #$7F
    sta.b scratch_c
    sta.b scratch_i
    lda.b #$01
    sta.b changed_field_layer
    lda.w object_plane,x
    ldy.w #$B800
    sty.b scratch_g
    ldy.w #$0000
    asl a
    bcc .L6
    lda.b #$80
    sta.b changed_field_layer
    ldy.w #$BC00
    sty.b scratch_g
    ldy.w #$4000
.L6:
    sty.b scratch_a
    lda.b scratch_e
    bmi .L7
    rep #$20
    and.w #$00FF
    clc
    adc.w object_x,x
    cmp.b map_wrap_width
    bcc .L8
    sbc.b map_wrap_width
    bra .L8
.L7:
    rep #$20
    ora.w #$FF00
    clc
    adc.w object_x,x
    bpl .L8
    clc
    adc.b map_wrap_width
.L8:
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_k
    sep #$20
    lda.b scratch_f
    bmi .L9
    rep #$20
    and.w #$00FF
    clc
    adc.w object_y,x
    cmp.b map_wrap_height
    bcc .L10
    sbc.b map_wrap_height
    bra .L10
.L9:
    rep #$20
    ora.w #$FF00
    clc
    adc.w object_y,x
    bpl .L10
    clc
    adc.b map_wrap_height
.L10:
    sta.b scratch_e
    and.w #$0FF0
    asl a
    asl a
    asl a
    ora.b scratch_k
    clc
    adc.b scratch_a
    sta.b scratch_a
    lda.b [scratch_a]
    and.w #$00FF
    asl a
    asl a
    tay
    iny
    iny
    lda.b [scratch_g],y
    sep #$20
    sta.b scratch_k
    and.b #$F0
    cmp.b #$C0
    beq .L13
    cmp.b #$F0
    beq .L12
.L11:
    brl .L23
.L12:
    lda.w object_player,x
    beq .L11
    lda.b scratch_o
    ora.b scratch_p
    bne .L11
    lda.b scratch_k
    asl a
    asl a
    asl a
    asl a
    rep #$20
    lsr a
    lsr a
    lsr a
    lsr a
    ora.w #$8000
    sta.b scratch_o
    stx.b work_m
    stz.b work_o
    bra .L23
.L13:
    lda.b scratch_k
    and.b #$0F
    cmp.b #$08
    bcc .L18
    beq .L14
    cmp.b #$09
    beq .L15
    cmp.b #$0A
    beq .L16
    cmp.b #$0B
    beq .L17
    bra .L23
.L14:
    lda.w object_shape,x
    cmp.b #$01
    beq .L19
    cmp.b #$02
    beq .L19
    bne .L23
.L15:
    lda.w object_shape,x
    cmp.b #$03
    beq .L19
    cmp.b #$04
    beq .L19
    bne .L23
.L16:
    lda.w object_shape,x
    cmp.b #$05
    bcs .L19
    bcc .L23
.L17:
    lda.w object_shape,x
    cmp.b #$03
    bcc .L19
    bcs .L23
.L18:
    cmp.w object_shape,x
    bne .L23
.L19:
    xba
    sta.b [scratch_a]
    pha
    lda.b changed_field_layer
    asl a
    rep #$20
    lda.b scratch_e
    bcc .L20
    sec
    sbc.b map_second_scroll_y
    bcs .L21
    adc.b second_wrap_or_hover_drift
    bra .L21
.L20:
    sec
    sbc.b map_scroll_y
    bcs .L21
    adc.b second_wrap_or_hover_drift
.L21:
    sep #$20
    sta.b changed_field_line
    pla
    cmp.b #$C1
    beq .L22
    lda.b scratch_k
    and.b #$0F
    clc
    adc.b #$D8
    jsr.w ObjectAskSound
.L22:
    rts
.L23:
    sep #$20
    stz.b changed_field_layer
    rts

; @routine C1:D42A ObjectBoxesApart
; WHAT IT DOES: Whether a box of one object and a box of another do not touch.
; HOW: Half the sum of the two sizes is the reach, left in $12 and $13. Across and then down, the
; distance of the two middles, turned round by bit 7 of $06 or $07, is added to the distance of the two
; objects and compared with the reach. All of it in single bytes.
; WAITS: no.
; Entry: $10 and $11 the middle of the one box, across and down, $12 and $13 its size, $14 to $17 the
; same of the other box, $0A and $0B the distance of the objects. Exit: true if they are apart.
    %at($C1D42A, $C1D42A)
ObjectBoxesApart:
    sep #$20
    lda.b work_c
    clc
    adc.b work_g
    lsr a
    sta.b work_c
    lda.b work_d
    clc
    adc.b work_h
    lsr a
    sta.b work_d
    bit.b scratch_g
    bmi .L1
    lda.b work_a
    eor.b #$FF
    sec
    adc.b object_now
    bra .L2
.L1:
    lda.b object_now
    eor.b #$FF
    sec
    adc.b work_a
.L2:
    bmi .L4
    clc
    adc.b scratch_k
    cmp.b work_c
    bcc .L6
.L3:
    rts
.L4:
    clc
    adc.b scratch_k
    bpl .L5
    eor.b #$FF
    inc a
.L5:
    cmp.b work_c
    bcs .L3
.L6:
    bit.b scratch_h
    bmi .L7
    lda.b work_b
    eor.b #$FF
    sec
    adc.b work_f
    bra .L8
.L7:
    lda.b work_f
    eor.b #$FF
    sec
    adc.b work_b
.L8:
    bmi .L9
    clc
    adc.b scratch_k+1
    cmp.b work_d
    rts
.L9:
    clc
    adc.b scratch_k+1
    bpl .L10
    eor.b #$FF
    inc a
.L10:
    cmp.b work_d
    rts
