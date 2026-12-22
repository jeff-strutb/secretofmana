; What an object looks like: its shape, its frame lists and its colours.

; @routine C0:E9F4 ObjectLoadLookFar
; WHAT IT DOES: Door for other banks to the loading of an object's look.
; HOW: A near call and a far return.
; WAITS: as the loading does.
; Entry: x the record's offset. Exit: as that routine's.
    %at($C0E9F4, $C0E9F4)
ObjectLoadLookFar:
    jsr.w ObjectLoadLook
    rtl

; @routine C0:E9F8 ObjectLoadPartyLooks
; WHAT IT DOES: Loads the looks of the three heroes.
; HOW: One after the other, record by record.
; WAITS: as the loading does.
; Entry: nothing. Exit: the low byte of y as the last loading leaves it.
    %at($C0E9F8, $C0E9F8)
ObjectLoadPartyLooks:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$10
    ldx.w #$0000
    jsr.w ObjectLoadLook
    rep #$10
    ldx.w #$0200
    jsr.w ObjectLoadLook
    rep #$10
    ldx.w #$0400
    jsr.w ObjectLoadLook
    plb
    rts

; @routine C0:EA19 ObjectLoadLook
; WHAT IT DOES: Sets an object's look anew: the shape from its kind, then the
; graphics or colours that go with the shape.
; HOW: Makes the object current, forgets what it held, looks up the shape, has
; 64 bytes (the length in $08) fetched from bank D4 at the place the shape
; gives, and lets the object's colours be set.
; WAITS: as the routines it calls do.
; Entry: x the record's offset. Exit: a and y from the last call, the flags
; from the one before.
    %at($C0EA19, $C0EA19)
ObjectLoadLook:
    stx.b object_now
    sep #$20
    stz.w object_held_pieces,x
    stz.w object_new_frame,x
    jsr.w ObjectSetShape
    rep #$20
    lda.w #$0040
    sta.b scratch_i
    ldy.b scratch_a
    stz.b scratch_a
    lda.w #$00D4
    jsl low(ObjectTilesUnpack)
    jsl low(EffectColoursOfWeapon)
    rts

; @routine C0:EA3D ObjectSetShapeFar
; WHAT IT DOES: Door for other banks to the looking up of an object's shape.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: x the record's offset. Exit: as that routine's.
    %at($C0EA3D, $C0EA3D)
ObjectSetShapeFar:
    jsr.w ObjectSetShape
    rtl

; @routine C0:EA41 ObjectSetShape
; WHAT IT DOES: Fills in what depends on an object's kind: its colours, its
; shape number, its frame lists and where its tiles are.
; HOW: The table at D0:1000 has 12 bytes a kind: the shape, a second number at
; 3 (kept at $D030 too) and a colour number at 4, taken only if the record has
; none yet. A second number of 4 or more, plus 18, stands for the shape from
; here on. Four bytes at D4:C000 give a place (in units of 24 bytes, handed
; back in $00) and the list of what is held. A hero also gets the address of
; his own animations, 240 bytes a shape, his tile base and a frame list by the
; shape; others have the frame list in their record, one of two by the top bit
; of the kind.
; WAITS: no.
; Entry: x the record's offset. Exit: a the frame list's address (its high
; byte is wanted), x as given, v from the last sum.
    %at($C0EA41, $C0EA41)
ObjectSetShape:
    phy
    txy
    rep #$20
    lda.w actor_weapon_in_hand,x
    and.w #$00FF
    asl a
    asl a
    sta.b scratch_a
    asl a
    asl a
    sec
    sbc.b scratch_a
    tax
    sep #$20
    lda.w object_colours,y
    bne .L1
    lda.l weapon_colours,x
    sta.w object_colours,y
.L1:
    lda.l kind_look_table,x
    sta.w object_shape,y
    xba
    lda.l kind_look_table+3,x
    rep #$20
    pha
    tya
    lsr a
    lsr a
    lsr a
    tax
    pla
    sep #$20
    sta.w object_second_shape,x
    cmp.b #$04
    bcc .L2
    clc
    adc.b #$12
    xba
.L2:
    xba
    rep #$20
    and.w #$00FF
    cpy.w #$0600
    bcs .L3
    pha
    lda.w object_shape,y
    xba
    and.w #$FF00
    sta.b scratch_a
    xba
    asl a
    asl a
    asl a
    asl a
    eor.w #$FFFF
    inc a
    clc
    adc.b scratch_a
    clc
    adc.w object_kind_action_list,y
    sta.w object_action_list,y
    pla
.L3:
    pha
    asl a
    asl a
    tax
    lda.l shape_held_table,x
    asl a
    asl a
    asl a
    sta.b scratch_a
    asl a
    clc
    adc.b scratch_a
    sta.b scratch_a
    lda.l shape_held_table+2,x
    sta.w object_held_list,y
    pla
    cpy.w #$0600
    bcc .L4
    lda.w actor_weapon_in_hand,y
    asl a
    lda.w object_frame_list_first,y
    bcc .L7
    lda.w object_frame_list_second,y
    bra .L7
.L4:
    pha
    cmp.w #$0008
    bcc .L5
    lda.w #$0000
.L5:
    xba
    cpy.w #$0400
    bcc .L6
    clc
    adc.w #$0800
.L6:
    adc.w #$1040
    sta.w object_shift_list,y
    pla
    asl a
    tax
    lda.l shape_frame_lists,x
.L7:
    tyx
    sta.w object_frame_list,x
    ply
    rts
