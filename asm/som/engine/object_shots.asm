; Shots that leave an object: making them. A shot has a record of 16 bytes at $7E:D000, three for each
; object, 64 bytes from one object to the next: $0 kind in the low three bits and frames to wait above
; them, $1 facing and in bit 7 the layer, $2 and $4 the place, $6 the height, $8 and $9 a phase that
; swings it, $A how fast that goes, $B its first height, $C and $D the shape's shift, $E tile and
; attributes.

; @routine C2:BF1D ObjectShoot
; WHAT IT DOES: Lets an object's shots fly, if it has a kind of shot and none under way.
; HOW: The kind is at $D030 of its records. The first shot is made and copied to the other two places. With
; a charge of 3 or more a second one starts 10 frames later, with 6 or more a third one 20 frames later.
; Those of kind 2 go through their phase faster by 2 each.
; WAITS: no.
; Entry: the high byte of a, the object's record, y, the overflow flag. Exit: with shots under way their
; number in a, y and the flag as given; else the shot's record in y, and a and the flag as the list of tiles
; left them, or 0 beside that record's high byte in a where there is no kind of shot.
    %at($C2BF1D, $C2BF1D)
ObjectShoot:
    sep #$20
    lda.w object_missiles_fly,x
    beq .L2
.L1:
    rtl
.L2:
    rep #$20
    txa
    lsr a
    lsr a
    lsr a
    tay
    sep #$20
    lda.w object_second_shape,y
    beq .L1
    stz.w object_detour_and_hits,x
    inc.w object_missiles_fly,x
    jsr.w ObjectShotMake
    jsr.w ObjectShotCopy
    sep #$20
    lda.w actor_charge,x
    cmp.b #$06
    bcc .L3
    lda.w missile_kind,y
    pha
    ora.b #$50
    sta.w second_missile,y
    pla
    ora.b #$A0
    sta.w third_missile,y
    bra .L4
.L3:
    cmp.b #$03
    bcc .L5
    lda.w missile_kind,y
    ora.b #$50
    sta.w second_missile,y
.L4:
    lda.w missile_kind,y
    and.b #$07
    cmp.b #$02
    bne .L5
    lda.w missile_time_step,y
    clc
    adc.b #$02
    sta.w second_missile+10,y
    adc.b #$02
    sta.w third_missile+10,y
.L5:
    inc.w object_held_last_block,x
    jsr.w ObjectShotTiles
    rtl

; @routine C2:BF83 ObjectShotTiles
; WHAT IT DOES: Puts the picture of the shot into the list of tiles that are sent for what the object holds.
; HOW: A shape is eight tile numbers at the end of bank D4; kinds 1 and 2 have one for up and down and one
; for the sides. A tile is 32 bytes in the object's room, which has 4096 from $2000 on; $FF stands for the
; empty tile at $CB00. The eight addresses go behind the first 64 bytes of the list at $E06C.
; WAITS: no.
; Entry: the object's record, the shot's record. Exit: a 0, the overflow flag of the last sum.
    %at($C2BF83, $C2BF83)
ObjectShotTiles:
    phx
    stx.b scratch_k
    lda.w missile_kind,y
    phy
    ldy.w object_held_tiles,x
    cmp.b #$01
    bne .L1
    lda.w object_facing,x
    ldx.w #$FFC8
    cmp.b #$02
    bcs .L3
    ldx.w #$FFD0
    bra .L3
.L1:
    cmp.b #$02
    bne .L2
    lda.w object_facing,x
    ldx.w #$FFD8
    cmp.b #$02
    bcs .L3
    ldx.w #$FFE0
    bra .L3
.L2:
    ldx.w #$FFE8
    cmp.b #$03
    beq .L3
    ldx.w #$FFF0
    cmp.b #$04
    beq .L3
    ldx.w #$FFF8
.L3:
    rep #$20
    tya
    clc
    adc.w #$0040
    tay
    lda.b scratch_k
    asl a
    asl a
    asl a
    clc
    adc.w #$2000
    sta.b scratch_k
    lda.w #$0008
.L4:
    pha
    lda.l held_picture_tiles,x
    and.w #$00FF
    cmp.w #$00FF
    bne .L5
    lda.w #$CB00
    bra .L6
.L5:
    asl a
    asl a
    asl a
    asl a
    asl a
    adc.b scratch_k
.L6:
    sta.w scratch_a,y
    iny
    iny
    inx
    pla
    dec a
    bne .L4
    ply
    plx
    rts

; @routine C2:C000 ObjectShotCopy
; WHAT IT DOES: Copies all but the kind of an object's first shot to the other two.
; HOW: The first word overlaps with the next by a byte.
; WAITS: no.
; Entry: the first shot's record. Exit: nothing.
    %at($C2C000, $C2C000)
ObjectShotCopy:
    rep #$20
    lda.w missile_way,y
    sta.w second_missile+1,y
    sta.w third_missile+1,y
    phy
    phx
    ldx.w #$0007
.L1:
    lda.w missile_x,y
    sta.w second_missile+2,y
    sta.w third_missile+2,y
    iny
    iny
    dex
    bne .L1
    plx
    ply
    rts

; @routine C2:C021 ObjectShotMake
; WHAT IT DOES: Makes the record of a shot.
; HOW: It faces as the object does; one that is turned over counts as facing left. The layer is bit 7 of
; $E00B. Place, height and phase are left to three routines.
; WAITS: no.
; Entry: the kind, the object's record, the shot's record. Exit: nothing.
    %at($C2C021, $C2C021)
ObjectShotMake:
    sta.w missile_kind,y
    lda.w object_facing,x
    bpl .L1
    lda.b #$03
.L1:
    sta.w missile_way,y
    lda.w object_plane,x
    and.b #$80
    ora.w missile_way,y
    sta.w missile_way,y
    lda.b #$00
    sta.w missile_time,y
    sta.w missile_arc,y
    jsr.w ObjectShotPlace
    jsr.w ObjectShotAddGround
    jsr.w ObjectShotPhase
    sep #$20
    rts

; @routine C2:C04D ObjectShotPlace
; WHAT IT DOES: Sets a shot where it leaves the object, turned the right way.
; HOW: The tile is the $20th after that of the held picture. The height is the object's own with what
; lifts it, and is taken off the place down, as the picture stands that much higher. To the sides
; the shot starts 10 dots further on, up and down as well; the shifts of its shape and its height depend on
; the kind. Shapes are drawn for one way and turned over for the other.
; WAITS: no.
; Entry: the object's record, the shot's record with kind and facing. Exit: nothing.
    %at($C2C04D, $C2C04D)
ObjectShotPlace:
    rep #$20
    lda.w object_body_list_made+2,x
    and.w #$3000
    ora.w object_held_tile,x
    clc
    adc.w #$0020
    sta.w missile_tile,y
    lda.w object_x,x
    sta.w missile_x,y
    lda.w object_height,x
    and.w #$007F
    clc
    adc.w object_lift,x
    sta.w missile_height,y
    eor.w #$FFFF
    sec
    adc.w object_y,x
    bpl .L1
    clc
    adc.b map_wrap_height
.L1:
    sta.w missile_y,y
    sep #$20
    lda.w missile_height,y
    sta.w missile_first_height,y
    lda.w missile_kind,y
    xba
    lda.w missile_way,y
    and.b #$03
    cmp.b #$02
    bcc .L5
    xba
    cmp.b #$01
    beq .L3
    cmp.b #$02
    beq .L2
    lda.b #$FC
    sta.w missile_sprite_shift+1,y
    lda.b #$F8
    bra .L4
.L2:
    lda.b #$F4
    sta.w missile_sprite_shift+1,y
    lda.b #$F0
    bra .L4
.L3:
    lda.b #$F8
    sta.w missile_sprite_shift+1,y
    lda.b #$00
.L4:
    pha
    eor.b #$FF
    sec
    adc.w missile_height,y
    sta.w missile_height,y
    lda.b #$F8
    sta.w missile_sprite_shift,y
    pla
    xba
    lsr a
    lda.b #$0A
    bcc .L8
    lda.w missile_tile+1,y
    eor.b #$40
    sta.w missile_tile+1,y
    lda.b #$F6
    bra .L8
.L5:
    lsr a
    lda.b #$F8
    sta.w missile_sprite_shift,y
    sta.w missile_sprite_shift+1,y
    lda.b #$F6
    bcc .L6
    lda.w missile_tile+1,y
    eor.b #$C0
    sta.w missile_tile+1,y
    lda.b #$0A
.L6:
    xba
    cmp.b #$01
    bne .L7
    lda.w missile_tile+1,y
    eor.b #$40
    sta.w missile_tile+1,y
.L7:
    lda.b #$00
.L8:
    sep #$20
    pha
    xba
    cmp.b #$80
    rep #$20
    and.w #$00FF
    bcc .L9
    ora.w #$FF00
.L9:
    clc
    adc.w missile_y,y
    bpl .L10
    adc.b map_wrap_height
    bra .L11
.L10:
    cmp.b map_wrap_height
    bcc .L11
    sbc.b map_wrap_height
.L11:
    sta.w missile_y,y
    sep #$20
    pla
    cmp.b #$80
    rep #$20
    and.w #$00FF
    bcc .L12
    ora.w #$FF00
.L12:
    clc
    adc.w missile_x,y
    bpl .L13
    adc.b map_wrap_width
    bra .L14
.L13:
    cmp.b map_wrap_width
    bcc .L14
    sbc.b map_wrap_width
.L14:
    sta.w missile_x,y
    sep #$20
    rts

; @routine C2:C148 ObjectShotPhase
; WHAT IT DOES: Sets the phase a shot starts with and how fast it goes.
; HOW: 14 less the charge a frame. The start is $50 for kind 1, $30 for kind 2 and 0 for the others.
; WAITS: no.
; Entry: the object's record, the shot's record. Exit: nothing.
    %at($C2C148, $C2C148)
ObjectShotPhase:
    sep #$20
    lda.w actor_charge,x
    eor.b #$FF
    sec
    adc.b #$0E
    sta.w missile_time_step,y
    lda.b #$00
    sta.w missile_time,y
    lda.w missile_kind,y
    dec a
    beq .L1
    dec a
    beq .L2
    lda.b #$00
    bra .L3
.L1:
    lda.b #$50
    bra .L3
.L2:
    lda.b #$30
.L3:
    sta.w missile_arc,y
    rts
