; Putting an object's pieces, and its shadow, into the sprite table.

; @routine C0:E5CE SpritePutObjectBody
; WHAT IT DOES: Puts the body of the current object into the sprite table.
; HOW: An object with bit 6 of its look flags set is left out in every other
; frame, so that it flickers. The number of pieces comes from the record, whose
; pieces lie at its offset $90. The rest is done by the routine that follows.
; WAITS: no.
; Entry: the record's offset in $14. Exit: nothing.
    %at($C0E5CE, $C0E5CE)
SpritePutObjectBody:
    sep #$20
    ldx.b object_now
    lda.w object_look_flags,x
    beq .L2
    asl a
    bpl .L2
    lda.b frame_counter
    lsr a
    bcc .L2
.L1:
    rts
.L2:
    rep #$20
    lda.w object_body_pieces,x
    and.w #$000F
    sta.b scratch_c
    beq .L1
    lda.b object_now
    ora.w #$0090
    ora.w #$E000
    tay

; @routine C0:E5F5 SpritePutPiecesAtObject
; WHAT IT DOES: Puts a list of pieces into the sprite table at the place where
; the current object stands, shaking them if it is being shaken.
; HOW: The y is that of the ground less the two heights. The shake counter at
; $0D of the record goes down by 16 and stops at 0; its bit 0 then moves the
; picture 2 dots sideways and its bit 1 moves it 2 dots up or down, every
; other frame.
; WAITS: no.
; Entry: y the address of the pieces in bank 7E, their number in $02, the
; record's offset in $14. Exit: nothing.
    %at($C0E5F5, $C0E5F5)
SpritePutPiecesAtObject:
    ldx.b object_now
    lda.w object_screen_x,x
    sta.b scratch_e
    lda.w object_height,x
    and.w #$007F
    clc
    adc.w object_lift,x
    eor.w #$FFFF
    sec
    adc.w object_screen_y,x
    sta.b scratch_g
    sep #$20
    lda.w object_shake,x
    beq .L3
    sec
    sbc.b #$10
    sta.w object_shake,x
    bcs .L1
    lda.b #$00
    sta.w object_shake,x
    bra .L3
.L1:
    lsr a
    bcc .L2
    pha
    lda.b frame_counter
    and.b #$01
    asl a
    eor.b scratch_e
    sta.b scratch_e
    pla
.L2:
    lsr a
    bcc .L3
    lda.b frame_counter
    and.b #$01
    asl a
    eor.b scratch_g
    sta.b scratch_g
.L3:
    tyx

; @routine C0:E640 SpritePutPieces
; WHAT IT DOES: Puts pieces of a picture into the sprite table, those that can
; be seen.
; HOW: A piece is 4 bytes: x and y from the origin, signed, then tile and
; attributes. Off the screen by more than 16 dots it is passed over; its y may
; already have been written, but the sprite is not used up. The ninth bit of x
; is turned over in the table at $0A00. Stops when 128 sprites are in use.
; WAITS: no.
; Entry: x the address of the pieces in bank 7E, their number in $02 (counted
; down), the origin in $04 and $06; a is only handed back. Exit: a the last
; byte worked on, x the piece it stopped at.
    %at($C0E640, $C0E640)
SpritePutPieces:
    sep #$20
    ldy.b sprite_next
    cpy.w #$0200
    bcs .L2
    lda.b #$00
    xba
    lda.w scratch_b,x
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    adc.b scratch_g
    bmi .L3
    cmp.w #$00E0
    bcc .L4
    bcs .L10
.L2:
    rts
.L3:
    cmp.w #$FFF0
    bcc .L10
.L4:
    sep #$20
    sta.w sprite_table+1,y
    lda.b #$00
    xba
    lda.w scratch_a,x
    rep #$20
    bpl .L5
    ora.w #$FF00
.L5:
    clc
    adc.b scratch_e
    bmi .L6
    cmp.w #$0100
    bcc .L7
    bcs .L10
.L6:
    cmp.w #$FFF0
    bcc .L10
.L7:
    sep #$20
    sta.w sprite_table,y
    xba
    beq .L8
    lda.b #$00
    xba
    lda.b sprite_high_byte
    tay
    lda.w sprite_high_table,y
    eor.b sprite_high_bit
    sta.w sprite_high_table,y
    ldy.b sprite_next
.L8:
    rep #$20
    lda.w scratch_c,x
    sta.w sprite_table+2,y
    tya
    clc
    adc.w #$0004
    tay
    sty.b sprite_next
    sep #$20
    lda.b sprite_high_bit
    asl a
    asl a
    bcc .L9
    inc.b sprite_high_byte
    lda.b #$01
.L9:
    sta.b sprite_high_bit
.L10:
    sep #$20
    dec.b scratch_c
    beq .L11
    inx
    inx
    inx
    inx
    brl SpritePutPieces
.L11:
    rts

; @routine C0:E6CF SpritePutHeldFlipped
; WHAT IT DOES: Puts the second picture of an object in a special state into
; the sprite table, then the object itself.
; HOW: State 5 draws the pieces at $D0 of the record 96 dots above the object.
; Any other state draws at most 5 pieces, the last ones of the list, after
; turning a copy of them over in both directions; with bits 4 and 5 of the
; record's $28 set it stands at another object, the one named at $10C. The
; sums for the height of the origin take whatever carry is left over, so the
; picture stands one dot higher than elsewhere, and two at another object.
; WAITS: no.
; Entry: a the state, x the record's offset. Exit: nothing.
    %at($C0E6CF, $C0E6CF)
SpritePutHeldFlipped:
    cmp.b #$05
    bne .L1
    ldx.b object_now
    lda.w object_chain_shown,x
    and.b #$0F
    sta.b scratch_c
    rep #$20
    lda.w object_screen_x,x
    sta.b scratch_e
    lda.w object_height,x
    and.w #$007F
    clc
    adc.w #$0060
    adc.w object_lift,x
    eor.w #$FFFF
    adc.w object_screen_y,x
    sta.b scratch_g
    lda.b object_now
    ora.w #$E0D0
    tax
    jsr.w SpritePutPieces
    brl SpritePutBodyUnlessDone
.L1:
    lda.w object_chain_shown,x
    pha
    and.b #$0F
    cmp.b #$06
    bcc .L2
    lda.b #$05
.L2:
    sta.b scratch_c
    pla
    rep #$20
    bcc .L3
    and.w #$000F
    sbc.w #$0005
    asl a
    asl a
    adc.w #$00D0
    bra .L4
.L3:
    lda.w #$00D0
.L4:
    ora.b object_now
    ora.w #$E000
    tay
    lda.w object_flags,x
    and.w #$0030
    cmp.w #$0030
    bne .L5
    rep #$20
    lda.w object_spell_caster,x
    tax
.L5:
    lda.w object_screen_x,x
    sta.b scratch_e
    lda.w object_height,x
    and.w #$007F
    adc.w object_lift,x
    eor.w #$FFFF
    adc.w object_screen_y,x
    sta.b scratch_g
    ldx.b object_now
    jsl low(ObjectHeldDoubleTurned)
    jsr.w SpritePutPieces
    brl SpritePutBodyUnlessDone

; @routine C0:E760 SpritePutShadow
; WHAT IT DOES: Puts the shadow of an object into the sprite table.
; HOW: Only for an object with bit 7 of its height byte set, bit 7 of its look
; flags clear and nothing at $0F. Two bits of $CF01 leave out shadows: bit 2
; that of the led hero, bit 1 alone those of all heroes. The palette or
; priority bits come from $8E of the record, or $8B if that is 0. Four sizes:
; one sprite, two halves mirrored (two widths), or a middle and two ends.
; WAITS: no.
; Entry: x the record's offset. Exit: a the last byte worked on.
    %at($C0E760, $C0E760)
SpritePutShadow:
    sep #$20
    ldy.w #$FFF8
    sty.b scratch_e
    lda.w object_hidden,x
    beq .L2
.L1:
    rts
.L2:
    sep #$20
    lda.w event_flags+1
    bit.b #$06
    beq .L4
    bit.b #$04
    beq .L3
    cpx.b led_hero
    beq .L1
    bne .L4
.L3:
    cpx.w #$0600
    bcc .L1
.L4:
    lda.w object_look_flags,x
    bmi .L1
    lda.w object_height,x
    bpl .L1
    stz.b scratch_o
    lda.w object_priority,x
    beq .L5
    asl a
    asl a
    asl a
    asl a
    bra .L6
.L5:
    lda.w object_body_tile+1,x
.L6:
    and.b #$30
    sta.b scratch_p
    lda.w object_shadow_size,x
    and.b #$03
    beq .L7
    dec a
    beq .L8
    dec a
    beq .L9
    bra .L10
.L7:
    rep #$20
    lda.w #$0200
    ldy.w #$FFF8
    brl SpritePutOneAtObject
.L8:
    rep #$20
    lda.w #$0202
    ldy.w #$FFF0
    jsr.w SpritePutOneAtObject
    rep #$20
    lda.w #$4202
    ldy.w #$0000
    brl SpritePutOneAtObject
.L9:
    rep #$20
    lda.w #$0204
    ldy.w #$FFF0
    jsr.w SpritePutOneAtObject
    rep #$20
    lda.w #$4204
    ldy.w #$0000
    brl SpritePutOneAtObject
.L10:
    rep #$20
    lda.w #$0206
    ldy.w #$FFE8
    jsr.w SpritePutOneAtObject
    rep #$20
    lda.w #$0208
    ldy.w #$FFF8
    jsr.w SpritePutOneAtObject
    rep #$20
    lda.w #$4206
    ldy.w #$0008

; @routine C0:E807 SpritePutOneAtObject
; WHAT IT DOES: Puts one sprite into the table at an object's place on the ground.
; HOW: A place left of or above the screen is tried again on the other side of
; a map that joins up with itself, by adding the map's width or height. The
; limit on the left is 32 dots, on top 16.
; WAITS: no.
; Entry: a tile and attributes, x the record's offset, y how far right of the
; object; how far down in $04, more tile bits in $98 and $0E. Exit: a the last
; byte worked on.
    %at($C0E807, $C0E807)
SpritePutOneAtObject:
    ora.b object_tiles_flip
    sty.b scratch_c
    ora.b scratch_o
    sta.b scratch_a
    lda.b scratch_e
    clc
    adc.w object_screen_y,x
    bmi .L2
    cmp.w #$00E0
    bcc .L3
.L1:
    rts
.L2:
    cmp.w #$FFF0
    bcs .L3
    adc.b map_wrap_height
    cmp.w #$00E0
    bcs .L1
.L3:
    sep #$20
    sta.b scratch_i
    rep #$20
    lda.b scratch_c
    clc
    adc.w object_screen_x,x
    bmi .L5
    cmp.w #$0100
    bcc .L6
.L4:
    rts
.L5:
    cmp.w #$FFE0
    bcs .L6
    adc.b map_wrap_width
    cmp.w #$0100
    bcs .L4
.L6:
    sep #$20
    ldy.b sprite_next
    cpy.w #$0200
    bcs .L4
    sta.w sprite_table,y
    lda.b scratch_i
    sta.w sprite_table+1,y
    xba
    beq .L7
    lda.b #$00
    xba
    lda.b sprite_high_byte
    tay
    lda.w sprite_high_table,y
    eor.b sprite_high_bit
    sta.w sprite_high_table,y
    ldy.b sprite_next
.L7:
    rep #$20
    lda.b scratch_a
    sta.w sprite_table+2,y
    tya
    clc
    adc.w #$0004
    sta.b sprite_next
    sep #$20
    lda.b sprite_high_bit
    asl a
    asl a
    bcc .L8
    inc.b sprite_high_byte
    lda.b #$01
.L8:
    sta.b sprite_high_bit
    rts

; @routine C0:E88A SpritePutHeldParts
; WHAT IT DOES: Puts up to four separate pictures that belong to the current
; object into the sprite table, then the object itself.
; HOW: Three parts have their own records 16 bytes apart; a routine for each
; says whether it is to be drawn and where its pieces lie. A fourth picture is
; asked for after them.
; WAITS: no.
; Entry: x the record's offset, also in $14. Exit: nothing.
    %at($C0E88A, $C0E88A)
SpritePutHeldParts:
    rep #$20
    lda.w #$0000
    ora.b object_now
    tay
    jsl low(MagicShotSprites)
    bcc .L1
    jsr.w SpritePutPieces
.L1:
    rep #$20
    lda.w #$0010
    ora.b object_now
    tay
    jsl low(MagicShotSprites)
    bcc .L2
    jsr.w SpritePutPieces
.L2:
    rep #$20
    lda.w #$0020
    ora.b object_now
    tay
    jsl low(MagicShotSprites)
    bcc .L3
    jsr.w SpritePutPieces
.L3:
    jsl low(MagicGatherSpot)
    bcc SpritePutBodyUnlessDone
    jsr.w SpritePutPieces

; @routine C0:E8C6 SpritePutBodyUnlessDone
; WHAT IT DOES: Goes on to the body of the current object, but not for a
; record above the heroes when bit 7 of $5C is set.
; HOW: Such records are drawn by other code then.
; WAITS: no.
; Entry: the record's offset in $14; a is not used. Exit: nothing.
    %at($C0E8C6, $C0E8C6)
SpritePutBodyUnlessDone:
    sep #$20
    ldx.b object_now
    cpx.w #$0600
    bcc .L1
    bit.b boss_flags
    bmi .L2
.L1:
    brl SpritePutObjectBody
.L2:
    rts
