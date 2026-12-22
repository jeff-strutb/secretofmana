; The pictures of a spell's shots: which sprites a shot shows, the copies turned over for the eight ways it can
; fly, the sparks while power gathers, and the movement of a spell that has landed.
; 
; Three shots share a record, at $E110, $E120 and $E130: 0 kind, 2 heading, 3 speed, 4 frames to wait, 8 and $0A
; place from the object. The finished sprites of an object (x, y, tile and attributes, four bytes each) lie at
; $C000 plus half its record's offset.

; @routine C1:9017 MagicGatherSpot
; WHAT IT DOES: While all three shots of a spell are still to leave, sets out the sparks in front of the caster.
; HOW: Only when the three kinds put together are 3. The three sprites at $60 of the caster's list get the place
; of the spare one at $6C, and the origin in $04 and $06 becomes the point 24 dots from the caster the way he
; faces, less his height. MagicGatherSpark then moves the sprite of each shot that has started slowly and counts
; it in $02.
; WAITS: no.
; Entry: the caster's record in $14. Exit: carry set if there are sparks to draw; x their list, a and $02 how many.
; Without them x is the record and a the kinds.
    %at($C19017, $C19017)
MagicGatherSpot:
    sep #$20
    ldx.b object_now
    lda.w shot_kind,x
    ora.w second_shot_kind,x
    ora.w third_shot_kind,x
    cmp.b #$03
    beq .L1
    clc
    rtl
.L1:
    rep #$20
    txa
    lsr a
    tay
    lda.w gather_spark_place,y
    sta.w object_shot_lists,y
    sta.w object_shot_lists+4,y
    sta.w object_shot_lists+8,y
    lda.w #$0000
    sep #$20
    lda.w object_facing,x
    rep #$20
    beq .L5
    bmi .L2
    dec a
    beq .L4
    lda.w #$0018
    bra .L3
.L2:
    lda.w #$FFE8
.L3:
    ldy.w #$0000
    bra .L7
.L4:
    ldy.w #$0018
    bra .L6
.L5:
    ldy.w #$FFE8
.L6:
    lda.w #$0000
.L7:
    clc
    adc.w object_screen_x,x
    sta.b scratch_e
    sty.b scratch_g
    lda.w object_height,x
    and.w #$007F
    clc
    adc.w object_lift,x
    eor.w #$FFFF
    sec
    adc.b scratch_g
    clc
    adc.w object_screen_y,x
    sta.b scratch_g
    rep #$20
    stz.b scratch_c
    lda.b object_now
    lsr a
    ora.w #$0060
    tax
    ldy.b object_now
    jsr.w MagicGatherSpark
    rep #$20
    lda.b object_now
    ora.w #$0010
    tay
    jsr.w MagicGatherSpark
    rep #$20
    lda.b object_now
    ora.w #$0020
    tay
    jsr.w MagicGatherSpark
    rep #$20
    lda.b object_now
    lsr a
    ora.w #$C060
    tax
    lda.b scratch_c
    cmp.w #$0001
    rtl

; @routine C1:90B7 MagicGatherSpark
; WHAT IT DOES: Puts one spark into the list if its shot is on its way and still slow.
; HOW: The first shot's spark is moved 8 dots up, the second's 8 right and 5 down, the third's 8 left and 8 down;
; the low byte of the shot's offset tells which it is. A shot that waits, is of another kind or has a speed of
; $50 or more shows none.
; WAITS: no.
; Entry: x the sprite's offset from $C000, y the shot's offset from the first record. Exit: x behind the sprite if
; it was used; $02 has gone up by one then.
    %at($C190B7, $C190B7)
MagicGatherSpark:
    sep #$20
    lda.w object_held_motion,y
    bne .L1
    lda.w shot_kind,y
    cmp.b #$03
    beq .L2
.L1:
    rts
.L2:
    lda.w shot_speed,y
    cmp.b #$50
    bcs .L1
    tya
    beq .L4
    cmp.b #$10
    beq .L3
    lda.w object_held_sprites,x
    sec
    sbc.b #$08
    sta.w object_held_sprites,x
    lda.w object_held_sprites+1,x
    clc
    adc.b #$08
    bra .L5
.L3:
    lda.w object_held_sprites,x
    clc
    adc.b #$08
    sta.w object_held_sprites,x
    lda.w object_held_sprites+1,x
    clc
    adc.b #$05
    bra .L5
.L4:
    lda.w object_held_sprites+1,x
    sec
    sbc.b #$08
.L5:
    sta.w object_held_sprites+1,x
    inc.b scratch_c
    inx
    inx
    inx
    inx
    rts

; @routine C1:9106 MagicShotSprites
; WHAT IT DOES: Finds the sprites that show one shot of a spell, and the point they are drawn from.
; HOW: Kind 0, and kinds 1 to 3 while the shot waits, show nothing. The origin is the shot's own place seen from
; the object, less the object's height; the carry of the first sum goes into the second. Kind 1 shows the
; object's whole held picture, 2 and 3 three sprites for the heading, 4 the sprites the show has reached: their
; offset is at $0C of the shot and their number, times four, at 3. Others show nothing.
; WAITS: no.
; Entry: x whatever is to come back when there is nothing, y the shot's offset from the first record; the object's
; record in $14. Exit: carry set if there is something to draw, x its list, $02 how many sprites.
    %at($C19106, $C19106)
MagicShotSprites:
    sep #$20
    lda.w shot_kind,y
    beq .L1
    cmp.b #$04
    bcs .L2
    lda.w object_held_motion,y
    beq .L2
.L1:
    clc
    rtl
.L2:
    rep #$20
    ldx.b object_now
    lda.w object_held_pieces,x
    and.w #$000F
    sta.b scratch_c
    lda.w object_free_x,y
    clc
    adc.w object_screen_x,x
    sta.b scratch_e
    lda.w object_height,x
    and.w #$007F
    clc
    adc.w object_lift,x
    eor.w #$FFFF
    sec
    adc.w object_free_y,y
    adc.w object_screen_y,x
    sta.b scratch_g
    lda.b object_now
    lsr a
    ora.w #$C000
    tax
    sep #$20
    lda.w shot_kind,y
    cmp.b #$01
    bne .L4
    lda.b scratch_c
    beq .L3
    sec
    rtl
.L3:
    clc
    rtl
.L4:
    cmp.b #$04
    bcs .L5
    lda.b #$03
    sta.b scratch_c
    lda.w shot_heading,y
    jsr.w MagicShotHeading
    sec
    rtl
.L5:
    bne .L7
    rep #$20
    lda.b object_now
    lsr a
    ora.w object_free_speed_x,y
    ora.w #$C000
    tax
    sep #$20
    lda.w shot_speed,y
    lsr a
    lsr a
    sta.b scratch_c
    beq .L6
    sec
    rtl
.L6:
    clc
    rtl
.L7:
    clc
    rtl

; @routine C1:918A MagicShotHeading
; WHAT IT DOES: Picks the three sprites that show a shot flying in a direction.
; HOW: The heading, 256 steps a circle, is rounded to one of eight ways. Each has three sprites in the list, as
; MagicShotTurnPictures laid them out; the way around $C0 is the first of them and needs no offset, so $00 is
; not written for it.
; WAITS: no.
; Entry: a the heading, x the object's list. Exit: x the three sprites; $00 their offset in the list.
    %at($C1918A, $C1918A)
MagicShotHeading:
    cmp.b #$10
    bcs .L1
    bra .L8
.L1:
    cmp.b #$30
    bcs .L2
    bra .L9
.L2:
    cmp.b #$50
    bcs .L3
    bra .L10
.L3:
    cmp.b #$70
    bcs .L4
    bra .L11
.L4:
    cmp.b #$90
    bcs .L5
    bra .L12
.L5:
    cmp.b #$B0
    bcs .L6
    bra .L13
.L6:
    cmp.b #$D0
    bcs .L7
    bra .L14
.L7:
    cmp.b #$F0
    bcs .L8
    bra .L15
.L8:
    lda.b #$18
    bra .L16
.L9:
    lda.b #$48
    bra .L16
.L10:
    lda.b #$24
    bra .L16
.L11:
    lda.b #$54
    bra .L16
.L12:
    lda.b #$3C
    bra .L16
.L13:
    lda.b #$30
    bra .L16
.L14:
    rts
.L15:
    lda.b #$0C
.L16:
    rep #$20
    and.w #$00FF
    sta.b scratch_a
    txa
    ora.b scratch_a
    tax
    rts

; @routine C1:91E1 MagicLandedMove
; WHAT IT DOES: One frame of the picture of a spell that has landed: it moves, and what is special to it goes on.
; HOW: $E11C and $E11D are speeds across and down for the place at $E118 and $E11A, bit 7 the other way. With a
; pause in $E11E it moves only when the count in $E11F has run below 0. Bit 7 of $E114 has the sprites move one
; by one in C2:A407. Bit 6 is a trail in C2:ACA8 for a show of kind 5; for others $E116 counts the frames.
; WAITS: no.
; Entry: x the object's record, y. Exit: y, or what the routines in bank C2 leave there.
    %at($C191E1, $C191E1)
MagicLandedMove:
    lda.w object_free_pause,x
    beq .L1
    dec.w object_free_pause_left,x
    bpl .L7
    sta.w object_free_pause_left,x
.L1:
    lda.w object_free_speed_x,x
    beq .L4
    cmp.b #$80
    rep #$20
    bcc .L2
    and.w #$007F
    eor.w #$FFFF
    inc a
    bra .L3
.L2:
    and.w #$007F
.L3:
    clc
    adc.w object_free_x,x
    sta.w object_free_x,x
.L4:
    sep #$20
    lda.w object_free_speed_y,x
    beq .L7
    cmp.b #$80
    rep #$20
    bcc .L5
    and.w #$007F
    eor.w #$FFFF
    inc a
    bra .L6
.L5:
    and.w #$007F
.L6:
    clc
    adc.w object_free_y,x
    sta.w object_free_y,x
.L7:
    sep #$20
    lda.w object_held_motion,x
    bpl .L8
    jsl low(ObjectHeldGlideStep)
    rts
.L8:
    bit.b #$40
    beq .L9
    lda.w shot_kind,x
    cmp.b #$05
    beq .L10
    inc.w object_chain_shown,x
.L9:
    rts
.L10:
    jsl low(ObjectHeldChainStepFar)
    rts

; @routine C1:924C MagicShotTurnPictures
; WHAT IT DOES: Makes the pictures of a shot for all eight ways it can fly from the three that are drawn.
; HOW: The list begins with three pictures of three sprites: straight up, at a slant, and level. Behind them come
; straight ones upside down ($24), the slanted turned left to right ($30), the level turned left to right ($3C),
; the slanted upside down ($48) and the slanted turned both ways ($54). A place is turned by adding 15 and
; inverting, the tile word by its two top bits. The tenth sprite, which is overwritten, is first kept for the
; sparks: its tile at $62, $66 and $6A, its place at $6C.
; WAITS: no.
; Entry: x the object's record. Exit: a the last tile word, x the low byte of half the record's offset.
    %at($C1924C, $C1924C)
MagicShotTurnPictures:
    rep #$20
    txa
    lsr a
    tax
    lda.w object_held_sprites+38,x
    sta.w object_shot_lists+2,x
    sta.w object_shot_lists+6,x
    sta.w object_shot_lists+10,x
    lda.w object_held_sprites+36,x
    sta.w gather_spark_place,x
    lda.w object_held_sprites,x
    clc
    adc.w #$0F00
    eor.w #$FF00
    sta.w object_held_sprites+36,x
    lda.w held_glide_sums,x
    eor.w #$8000
    sta.w object_held_sprites+38,x
    lda.w object_held_sprites+4,x
    clc
    adc.w #$0F00
    eor.w #$FF00
    sta.w object_held_sprites+40,x
    lda.w object_held_sprites+6,x
    eor.w #$8000
    sta.w object_held_sprites+42,x
    lda.w object_held_sprites+8,x
    clc
    adc.w #$0F00
    eor.w #$FF00
    sta.w object_held_sprites+44,x
    lda.w object_held_sprites+10,x
    eor.w #$8000
    sta.w object_held_sprites+46,x
    lda.w object_held_sprites+12,x
    pha
    clc
    adc.w #$0F00
    eor.w #$FF00
    sta.w object_held_sprites+72,x
    pla
    sep #$20
    clc
    adc.b #$0F
    eor.b #$FF
    rep #$20
    sta.w held_glide_ways,x
    clc
    adc.w #$0F00
    eor.w #$FF00
    sta.w object_held_sprites+84,x
    lda.w object_held_sprites+14,x
    eor.w #$4000
    sta.w held_glide_parts,x
    eor.w #$C000
    sta.w object_held_sprites+74,x
    eor.w #$4000
    sta.w object_held_sprites+86,x
    lda.w object_held_sprites+16,x
    pha
    clc
    adc.w #$0F00
    eor.w #$FF00
    sta.w object_held_sprites+76,x
    pla
    sep #$20
    clc
    adc.b #$0F
    eor.b #$FF
    rep #$20
    sta.w object_held_sprites+52,x
    clc
    adc.w #$0F00
    eor.w #$FF00
    sta.w object_held_sprites+88,x
    lda.w object_held_sprites+18,x
    eor.w #$4000
    sta.w object_held_sprites+54,x
    eor.w #$C000
    sta.w object_held_sprites+78,x
    eor.w #$4000
    sta.w object_held_sprites+90,x
    lda.w object_held_sprites+20,x
    pha
    clc
    adc.w #$0F00
    eor.w #$FF00
    sta.w object_held_sprites+80,x
    pla
    sep #$20
    clc
    adc.b #$0F
    eor.b #$FF
    rep #$20
    sta.w object_held_sprites+56,x
    clc
    adc.w #$0F00
    eor.w #$FF00
    sta.w object_held_sprites+92,x
    lda.w object_held_sprites+22,x
    eor.w #$4000
    sta.w object_held_sprites+58,x
    eor.w #$C000
    sta.w object_held_sprites+82,x
    eor.w #$4000
    sta.w object_held_sprites+94,x
    lda.w object_held_sprites+24,x
    sep #$20
    clc
    adc.b #$0F
    eor.b #$FF
    rep #$20
    sta.w object_held_sprites+60,x
    lda.w object_held_sprites+26,x
    eor.w #$4000
    sta.w object_held_sprites+62,x
    lda.w object_held_sprites+28,x
    sep #$20
    clc
    adc.b #$0F
    eor.b #$FF
    rep #$20
    sta.w object_held_sprites+64,x
    lda.w object_held_sprites+30,x
    eor.w #$4000
    sta.w object_held_sprites+66,x
    lda.w object_held_sprites+32,x
    sep #$20
    clc
    adc.b #$0F
    eor.b #$FF
    rep #$20
    sta.w object_held_sprites+68,x
    lda.w object_held_sprites+34,x
    eor.w #$4000
    sta.w object_held_sprites+70,x
    rtl
