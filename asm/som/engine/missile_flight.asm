; What a thrown or shot weapon does each frame: it flies, meets the other side, lands or comes back.

; @routine C2:C221 WeaponMissilesStep
; WHAT IT DOES: Moves the up to three missiles an object has in the air, and ends its attack when none is
; left.
; HOW: The missiles are records of 16 bytes from $D000 on, 64 bytes for each object, so an eighth of the
; object's own offset. When all three are free, or the object is under a spell (bit 7 of $E060), the
; attack is over: the charge is gone and the weapon recharges for 50 frames and half of what the agility
; lacks to 100.
; WAITS: no.
; Entry: the object's record. Exit: the record, and the offset of the missile looked at last.
    %at($C2C221, $C2C221)
WeaponMissilesStep:
    rep #$20
    txa
    lsr a
    lsr a
    lsr a
    tay
    sep #$20
    lda.w missile_kind,y
    ora.w second_missile,y
    ora.w third_missile,y
    beq .L1
    lda.w object_effect,x
    bpl .L2
.L1:
    stz.w object_missiles_fly,x
    stz.w actor_charge,x
    lda.b #$64
    sec
    sbc.w actor_agility,x
    lsr a
    clc
    adc.b #$32
    sta.w object_recharge,x
    rtl
.L2:
    rep #$20
    tya
    clc
    adc.w #$0010
    pha
    jsr.w WeaponMissileStep
    rep #$20
    pla
    tay
    clc
    adc.w #$0010
    pha
    jsr.w WeaponMissileStep
    rep #$20
    ply
    jsr.w WeaponMissileStep
    rtl

; @routine C2:C26C WeaponMissileStep
; WHAT IT DOES: One frame of one missile.
; HOW: A missile that has not started only counts down; one that lies on the ground vanishes after eight
; frames. Else it is looked whether it meets somebody or something. $D008 and $D009 are the time in the
; air, sped up by $D00A and held at 255: the first slows the missile down along a quarter of a sine wave
; from 8 dots a frame, the second gives the climb of up to 4, less at the top. A climb counts one and a
; half times and falls again in the second half. Kinds from 3 on, which come back, keep their height. On a
; map that joins up with itself the place is brought back into it. Upwards a missile goes one dot a frame
; further than the other ways, as the original has no carry there.
; WAITS: no.
; Entry: the owner's record, the missile. Exit: the owner's record.
    %at($C2C26C, $C2C26C)
WeaponMissileStep:
    sep #$20
    lda.w missile_kind,y
    bne .L1
    rts
.L1:
    bit.b #$F8
    beq .L2
    sec
    sbc.b #$08
    sta.w missile_kind,y
    rts
.L2:
    lda.w missile_lies_time,y
    beq .L4
    dec a
    sta.w missile_lies_time,y
    bne .L3
    sta.w missile_kind,y
.L3:
    rts
.L4:
    jsr.w WeaponMissileMeet
    bcs .L5
    jsr.w ObjectShotOverGround
    cmp.w missile_height,y
    bcc .L6
.L5:
    brl .L10
.L6:
    lda.w missile_time,y
    clc
    adc.w missile_time_step,y
    bcc .L7
    lda.b #$00
    sta.w missile_time_step,y
    lda.b #$FF
.L7:
    sta.w missile_time,y
    lda.w missile_arc,y
    clc
    adc.w missile_time_step,y
    bcc .L8
    lda.b #$FF
.L8:
    sta.w missile_arc,y
    phx
    rep #$20
    and.w #$00FF
    cmp.w #$0080
    bcc .L9
    eor.w #$00FF
.L9:
    asl a
    asl a
    tax
    lda.l bank0(quarter_sine),x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_a
    lda.w missile_time,y
    and.w #$00FF
    asl a
    tax
    lda.l bank0(quarter_sine),x
    plx
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    eor.b #$FF
    sec
    adc.b #$08
    sta.b scratch_b
    lda.b #$04
    sec
    sbc.b scratch_a
    sta.b scratch_a
    lda.w missile_kind,y
    cmp.b #$03
    bcs .L13
    lda.w missile_arc,y
    bpl .L11
    lda.w missile_height,y
    sec
    sbc.b scratch_a
    bcs .L12
.L10:
    lda.b #$08
    sta.w missile_lies_time,y
    lda.w missile_tile,y
    clc
    adc.b #$02
    sta.w missile_tile,y
    rts
.L11:
    lda.b scratch_a
    lsr a
    clc
    adc.b scratch_a
    sta.b scratch_a
    adc.w missile_height,y
.L12:
    sta.w missile_height,y
    bcs .L13
    lda.b scratch_a
    eor.b #$FF
    inc a
    sta.b scratch_a
.L13:
    lda.w missile_way,y
    and.b #$03
    cmp.b #$02
    bcc .L19
    lda.w missile_kind,y
    cmp.b #$03
    lda.b scratch_a
    rep #$20
    bcs .L16
    bpl .L14
    ora.w #$FF00
    clc
    adc.w missile_y,y
    bpl .L15
    adc.b map_wrap_height
    bra .L15
.L14:
    and.w #$00FF
    clc
    adc.w missile_y,y
    cmp.b map_wrap_height
    bcc .L15
    sbc.b map_wrap_height
.L15:
    sta.w missile_y,y
.L16:
    lda.w missile_way,y
    lsr a
    bcc .L17
    lda.b scratch_b
    and.w #$00FF
    eor.w #$FFFF
    adc.w missile_x,y
    bpl .L18
    adc.b map_wrap_width
    bra .L18
.L17:
    lda.b scratch_b
    and.w #$00FF
    clc
    adc.w missile_x,y
    cmp.b map_wrap_width
    bcc .L18
    sbc.b map_wrap_width
.L18:
    sta.w missile_x,y
    rts
.L19:
    lda.w missile_way,y
    lsr a
    rep #$20
    bcs .L20
    lda.b scratch_b
    and.w #$00FF
    eor.w #$FFFF
    adc.w missile_y,y
    bpl .L21
    adc.b map_wrap_height
    bra .L21
.L20:
    lda.b scratch_b
    and.w #$00FF
    clc
    adc.w missile_y,y
    cmp.b map_wrap_height
    bcc .L21
    sbc.b map_wrap_height
.L21:
    sta.w missile_y,y
    rts

; @routine C2:C526 WeaponMissileMeet
; WHAT IT DOES: Looks whether a missile meets an opponent, and brings one that comes back to its owner.
; HOW: Works out the missile's place on the screen first. A kind from 3 on whose time in the air is up is
; on its way back: it vanishes when it is within 8 dots of its owner and else flies towards him; the rest
; of the missile's step is left out then. On its way out such a missile goes on after a hit.
; WAITS: no.
; Entry: the owner's record, the missile. Exit: the owner's record; c when it has hit and is to stop; drop
; when the missile's step is over, c then as the way back leaves the carry.
    %at($C2C526, $C2C526)
WeaponMissileMeet:
    jsr.w WeaponMissileOnScreen
    sep #$20
    lda.w missile_kind,y
    cmp.b #$03
    bcc WeaponMissileFindHit
    lda.w missile_time,y
    cmp.b #$FF
    bne .L2
    pla
    pla
    jsr.w WeaponMissileAwayFromOwner
    bcs .L1
    lda.b #$00
    sta.w missile_kind,y
    rts
.L1:
    brl WeaponMissileReturn
.L2:
    jsr.w WeaponMissileFindHit
    clc
    rts

; @routine C2:C54E WeaponMissileFindHit
; WHAT IT DOES: Tries a missile on the three objects of the other side.
; HOW: Heroes aim at the objects 3 to 5, the others at the heroes. The low bits of the owner's $E02E tell
; whom this attack has met already, so nobody is struck twice; the first new one is marked there and ends
; the search.
; WAITS: no.
; Entry: a its high byte is handed on, the owner's record, the missile. Exit: the owner's record, c when
; one was hit.
    %at($C2C54E, $C2C54E)
WeaponMissileFindHit:
    stx.b scratch_a
    lda.w object_detour_and_hits,x
    cpx.w #$0600
    bcc .L5
    lsr a
    bcs .L1
    ldx.w #$0000
    pha
    jsr.w WeaponMissileTouches
    pla
    bcs .L4
.L1:
    lsr a
    bcs .L2
    ldx.w #$0200
    pha
    jsr.w WeaponMissileTouches
    pla
    bcs .L4
.L2:
    lsr a
    bcs .L3
    ldx.w #$0400
    jsr.w WeaponMissileTouches
    bcs .L4
.L3:
    ldx.b scratch_a
    clc
    rts
.L4:
    ldx.b scratch_a
    xba
    ora.w object_detour_and_hits,x
    sta.w object_detour_and_hits,x
    rts
.L5:
    lsr a
    bcs .L6
    ldx.w #$0600
    pha
    jsr.w WeaponMissileTouches
    pla
    bcs .L4
.L6:
    lsr a
    bcs .L7
    ldx.w #$0800
    pha
    jsr.w WeaponMissileTouches
    pla
    bcs .L4
.L7:
    lsr a
    bcs .L8
    ldx.w #$0A00
    jsr.w WeaponMissileTouches
    bcs .L4
.L8:
    ldx.b scratch_a
    clc
    rts

; @routine C2:C5B4 WeaponMissileTouches
; WHAT IT DOES: Tells whether a missile touches one object, and marks the object as hit by the owner.
; HOW: The object must be in play, on the missile's plane and have a box ($E0CA, half width and half
; height). The boxes meet when twice the distance is less than the box and the missile's own size
; together, 32 for the long kind and 16 for others, across and down. The owner is read from $0001, the
; high byte of his record's offset.
; WAITS: no.
; Entry: a its high byte is handed on, the object's record, the missile. Exit: a in its high byte the
; object's bit when it was hit, else what is left there; c when it was hit.
    %at($C2C5B4, $C2C5B4)
WeaponMissileTouches:
    sep #$20
    lda.w object_state,x
    beq .L1
    bpl .L2
.L1:
    sep #$20
    clc
    rts
.L2:
    lda.w object_plane,x
    eor.w missile_way,y
    bmi .L1
    lda.w missile_kind,y
    cmp.b #$02
    bne .L3
    lda.b #$20
    bra .L4
.L3:
    lda.b #$10
.L4:
    sta.b scratch_c
    sta.b scratch_d
    rep #$20
    lda.w object_box_1+2,x
    beq .L1
    clc
    adc.b scratch_c
    sta.b scratch_c
    lda.w object_screen_x,x
    sec
    sbc.b scratch_e
    bpl .L5
    eor.w #$FFFF
    inc a
.L5:
    cmp.w #$0060
    bcs .L1
    sep #$20
    asl a
    cmp.b scratch_c
    bcs .L1
    rep #$20
    lda.w object_height,x
    and.w #$007F
    clc
    adc.w object_lift,x
    eor.w #$FFFF
    clc
    adc.w object_screen_y,x
    sec
    sbc.b scratch_g
    bpl .L6
    eor.w #$FFFF
    inc a
.L6:
    cmp.w #$0060
    bcs .L1
    sep #$20
    asl a
    cmp.b scratch_d
    bcs .L1
    sep #$20
    phx
    pla
    pla
    cmp.b #$06
    bcc .L7
    sbc.b #$06
.L7:
    and.b #$0F
    bne .L8
    lda.b #$01
.L8:
    xba
    lda.b scratch_b
    cmp.b #$06
    bcc .L9
    sbc.b #$06
.L9:
    and.b #$0F
    bne .L10
    lda.b #$01
.L10:
    ora.w object_hit_by,x
    sta.w object_hit_by,x
    sec
    rts

; @routine C2:C64E WeaponMissileAwayFromOwner
; WHAT IT DOES: Tells whether a missile on its way back is still away from its owner.
; HOW: Less than 8 dots across and down is caught.
; WAITS: no.
; Entry: the owner's record. Exit: true when it is not there yet.
    %at($C2C64E, $C2C64E)
WeaponMissileAwayFromOwner:
    rep #$20
    lda.w object_screen_x,x
    sec
    sbc.b scratch_e
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    cmp.w #$0008
    bcs .L3
    lda.w object_height,x
    and.w #$007F
    clc
    adc.w object_lift,x
    eor.w #$FFFF
    clc
    adc.w object_screen_y,x
    sec
    sbc.b scratch_g
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    cmp.w #$0008
.L3:
    sep #$20
    rts

; @routine C2:C681 WeaponMissileReturn
; WHAT IT DOES: Flies a missile back towards its owner.
; HOW: Its speed $D00A, set to 0 when it turned round, grows by 8 a frame as long as it stays in a byte;
; the step is up to 8 dots along a quarter of a sine wave. Along the line it was thrown on it moves only
; backwards, even when the owner has walked past it.
; WAITS: no.
; Entry: the owner's record, the missile. Exit: the carry of the last sum.
    %at($C2C681, $C2C681)
WeaponMissileReturn:
    sep #$20
    lda.w missile_time_step,y
    clc
    adc.b #$08
    bcc .L1
    sbc.b #$08
.L1:
    sta.w missile_time_step,y
    rep #$20
    and.w #$00FF
    asl a
    phx
    tax
    lda.l bank0(quarter_sine),x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_c
    plx
    lda.w object_screen_x,x
    sec
    sbc.b scratch_e
    bpl .L2
    cmp.w #$FFF8
    bcs .L3
    lda.b scratch_c
    eor.w #$FFFF
    inc a
    bra .L3
.L2:
    cmp.w #$0008
    bcc .L3
    lda.b scratch_c
.L3:
    sta.b scratch_a
    lda.w object_height,x
    and.w #$007F
    clc
    adc.w object_lift,x
    eor.w #$FFFF
    sec
    adc.w object_screen_y,x
    sec
    sbc.b scratch_g
    bpl .L4
    cmp.w #$FFF8
    bcs .L5
    lda.b scratch_c
    eor.w #$FFFF
    inc a
    bra .L5
.L4:
    cmp.w #$0008
    bcc .L5
    lda.b scratch_c
.L5:
    sta.b scratch_c
    lda.w missile_way,y
    and.w #$0003
    beq .L7
    dec a
    beq .L8
    dec a
    beq .L6
    lda.b scratch_a
    bpl .L9
    eor.w #$FFFF
    inc a
    sta.b scratch_a
    bra .L9
.L6:
    lda.b scratch_a
    bmi .L9
    eor.w #$FFFF
    inc a
    sta.b scratch_a
    bra .L9
.L7:
    lda.b scratch_c
    bpl .L9
    eor.w #$FFFF
    inc a
    sta.b scratch_c
    bra .L9
.L8:
    lda.b scratch_c
    bmi .L9
    eor.w #$FFFF
    inc a
    sta.b scratch_c
.L9:
    lda.b scratch_c
    clc
    adc.w missile_y,y
    bpl .L10
    clc
    adc.b map_wrap_height
    bra .L11
.L10:
    cmp.b map_wrap_height
    bcc .L11
    sbc.b map_wrap_height
.L11:
    sta.w missile_y,y
    lda.b scratch_a
    clc
    adc.w missile_x,y
    bpl .L12
    clc
    adc.b map_wrap_width
    bra .L13
.L12:
    cmp.b map_wrap_width
    bcc .L13
    sbc.b map_wrap_width
.L13:
    sta.w missile_x,y
    rts
