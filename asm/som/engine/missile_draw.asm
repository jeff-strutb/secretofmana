; Putting thrown and shot weapons on the screen.

; @routine C2:C3C1 WeaponMissilesDraw
; WHAT IT DOES: Draws the three missiles of an object.
; HOW: Their records lie 16 bytes apart at an eighth of the object's offset.
; WAITS: no.
; Entry: the object's record. Exit: nothing.
    %at($C2C3C1, $C2C3C1)
WeaponMissilesDraw:
    phx
    rep #$20
    txa
    lsr a
    lsr a
    lsr a
    tay
    clc
    adc.w #$0010
    pha
    jsr.w WeaponMissileDraw
    rep #$20
    pla
    tay
    clc
    adc.w #$0010
    pha
    jsr.w WeaponMissileDraw
    rep #$20
    ply
    jsr.w WeaponMissileDraw
    plx
    rtl

; @routine C2:C3E5 WeaponMissileDraw
; WHAT IT DOES: Draws one missile that is in the air or lies on the ground.
; HOW: Kind 2 is of two pieces: its sprite is copied twice to $38 of the owner's 64 bytes, the second 16
; dots below, above, right or left of the first for the ways up, down, right and left, and turned over.
; Every other kind is one sprite, at $0C of its record; kinds from 3 on turn to their next picture every
; fourth frame while they fly.
; WAITS: no.
; Entry: the missile. Exit: nothing.
    %at($C2C3E5, $C2C3E5)
WeaponMissileDraw:
    sep #$20
    lda.w missile_kind,y
    bne .L2
.L1:
    rts
.L2:
    bit.b #$F8
    bne .L1
    cmp.b #$02
    beq .L4
    lda.w missile_lies_time,y
    bne .L3
    bcc .L3
    lda.b frame_counter
    bit.b #$03
    bne .L3
    jsr.w WeaponMissileSpin
.L3:
    jsr.w WeaponMissileOnScreen
    lda.w #$0001
    sta.b scratch_c
    tya
    clc
    adc.w #$000C
    ora.w #$D000
    tax
    jsl low(SpritePutPiecesFar)
    rts
.L4:
    jsr.w WeaponMissileOnScreen
    lda.w #$0002
    sta.b scratch_c
    tya
    and.w #$03C0
    ora.w #$D038
    tax
    lda.w missile_sprite_shift,y
    sta.w scratch_a,x
    sta.w scratch_e,x
    lda.w missile_tile,y
    sta.w scratch_c,x
    sta.w scratch_g,x
    sep #$20
    lda.w missile_way,y
    and.b #$03
    beq .L7
    dec a
    beq .L8
    dec a
    beq .L5
    lda.w scratch_e,x
    sec
    sbc.b #$10
    bra .L6
.L5:
    lda.w scratch_e,x
    clc
    adc.b #$10
.L6:
    sta.w scratch_e,x
    lda.w scratch_h,x
    eor.b #$40
    sta.w scratch_h,x
    bra .L10
.L7:
    lda.w scratch_f,x
    clc
    adc.b #$10
    bra .L9
.L8:
    lda.w scratch_f,x
    sec
    sbc.b #$10
.L9:
    sta.w scratch_f,x
    lda.w scratch_h,x
    eor.b #$80
    sta.w scratch_h,x
.L10:
    jsl low(SpritePutPiecesFar)
    rts

; @routine C2:C485 WeaponMissileSpin
; WHAT IT DOES: Gives a spinning missile its picture for this moment.
; HOW: Four pictures in 16 frames out of two tiles: the first, the second upside down, the first turned
; over across, the second.
; WAITS: no.
; Entry: the missile. Exit: nothing.
    %at($C2C485, $C2C485)
WeaponMissileSpin:
    lda.w missile_tile+1,y
    xba
    lda.w missile_tile,y
    and.b #$FC
    pha
    lda.b frame_counter
    lsr a
    lsr a
    and.b #$03
    beq .L5
    dec a
    beq .L2
    dec a
    beq .L1
    pla
    rep #$20
    and.w #$3FFC
    bra .L3
.L1:
    pla
    rep #$20
    and.w #$3FFC
    ora.w #$4000
    bra .L4
.L2:
    pla
    rep #$20
    and.w #$3FFC
    ora.w #$8000
.L3:
    clc
    adc.w #$0002
.L4:
    sta.w missile_tile,y
    rts
.L5:
    pla
    rep #$20
    and.w #$3FFC
    bra .L4

; @routine C2:C4C9 WeaponMissileOnScreen
; WHAT IT DOES: Works out where on the screen a missile is.
; HOW: Its place on the map less that of the view, for the plane it flies in. The results go to $0004
; across and $0006 down.
; WAITS: no.
; Entry: the missile. Exit: the last sum; its high byte is handed on by the callers.
    %at($C2C4C9, $C2C4C9)
WeaponMissileOnScreen:
    rep #$20
    lda.w missile_way,y
    bit.w #$0080
    beq .L2
    rep #$20
    lda.w missile_x,y
    sec
    sbc.b map_second_scroll_x
    sta.b scratch_e
    bcs .L1
    adc.b map_wrap_width
    cmp.w #$0180
    bcs .L1
    sta.b scratch_e
.L1:
    lda.w missile_y,y
    sec
    sbc.b map_second_scroll_y
    sta.b scratch_g
    bcs .L4
    adc.b map_wrap_height
    cmp.w #$0140
    bcs .L4
    sta.b scratch_g
    bra .L4
.L2:
    rep #$20
    lda.w missile_x,y
    sec
    sbc.b map_scroll_x
    sta.b scratch_e
    bcs .L3
    adc.b map_wrap_width
    cmp.w #$0180
    bcs .L3
    sta.b scratch_e
.L3:
    lda.w missile_y,y
    sec
    sbc.b map_scroll_y
    sta.b scratch_g
    bcs .L4
    adc.b map_wrap_height
    cmp.w #$0140
    bcs .L4
    sta.b scratch_g
.L4:
    rts
