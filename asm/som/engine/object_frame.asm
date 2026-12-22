; Animation: the next frame of an object, its tiles, its pieces and its hit boxes.

; @routine C0:EB02 ObjectMakeFrameFar
; WHAT IT DOES: Door for another bank to the making of a body frame.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: a the frame's address, its bank in $12, the record's offset in $14.
; Exit: nothing.
    %at($C0EB02, $C0EB02)
ObjectMakeFrameFar:
    jsr.w ObjectMakeBodyFrame
    rtl

; @routine C0:F1AE ObjectMakeHeldSecondThird
; WHAT IT DOES: Makes the held picture of the second and third hero.
; HOW: Two calls with work RAM as the data bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0F1AE, $C0F1AE)
ObjectMakeHeldSecondThird:
    sep #$20
    rep #$10
    phb
    lda.b #$7E
    pha
    plb
    ldx.w #$0200
    jsr.w ObjectMakeHeldFrame
    rep #$10
    ldx.w #$0400
    jsr.w ObjectMakeHeldFrame
    plb
    rts

; @routine C0:F1C7 ObjectMakeHeldFirst
; WHAT IT DOES: Makes the held picture of the first hero.
; HOW: One call.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0F1C7, $C0F1C7)
ObjectMakeHeldFirst:
    rep #$30
    ldx.w #$0000
    jmp.w ObjectMakeHeldFrame

; @routine C0:F1CF ObjectMakeHeldFrame
; WHAT IT DOES: Makes the frame of an object's second picture, what it holds
; or what goes with a special state: the tiles to send, the pieces and a box.
; HOW: Nothing is done unless the frame of the body is new ($0C) and the object
; is one that holds something. The data lie in bank D4, or for the special
; states of $60 in D3 or D0. First a byte: the number of pieces, 1 to 10 (0 no
; picture, more none at all), bit 4 the long form of the box, bit 5 full
; instead of halved coordinates, bit 6 a box. Then tile numbers, single ones or
; runs of one tile again and again or of tiles in a row, until each piece has
; its four. Then two bytes a piece, the top bit of each a mirror flag, shifted
; by the two digits of $25 and turned with the object. State $E0 goes on in a
; routine of its own, state $C0 with bit 7 of $05 in another. Last the box, not
; in a special state; without one its sizes are 0.
; WAITS: no.
; Entry: x the record's offset; a (high byte) and y only handed on. Exit: a
; (its high byte is wanted), x and y as the last step leaves them.
    %at($C0F1CF, $C0F1CF)
ObjectMakeHeldFrame:
    sep #$20
    rep #$10
    stx.b object_now
    lda.w object_set_animation,x
    bne .L5
    lda.w object_effect,x
    beq .L4
    bit.b map_has_fights
    bmi .L1
    cpx.w #$0600
    bcs .L3
.L1:
    cmp.b #$20
    beq .L5
    jsl low(EffectScriptStep)
    sep #$20
    lda.b #$D4
    sta.b work_c
    lda.w object_effect,x
    and.b #$E0
    bpl .L2
    dec.b work_c
    cmp.b #$C0
    bcs .L2
    lda.b #$D0
    sta.b work_c
.L2:
    lda.w object_new_frame,x
    bne .L6
.L3:
    stz.w object_new_frame,x
    rts
.L4:
    lda.w actor_condition_now+1,x
    bit.b #$C5
    bne .L5
    bit.b map_has_fights
    bpl .L3
.L5:
    lda.w object_new_frame,x
    beq .L3
    lda.b #$D4
    sta.b work_c
.L6:
    stz.w object_new_frame,x
    rep #$20
    clc
    lda.w object_held_list,x
    adc.w object_frame_offset,x
    sta.b work_a
    lda.b [work_a]
    sta.b work_a
    txa
    asl a
    asl a
    asl a
    clc
    adc.w #$2000
    sta.b scratch_k
    ldy.w object_held_tiles,x
    sep #$20
    stz.b scratch_b
    lda.b [work_a]
    inc.b work_a
    bne .L7
    inc.b work_b
.L7:
    sta.w object_held_form,x
    sta.b scratch_e
    asl a
    asl a
    sta.b scratch_f
    lda.b scratch_e
    and.b #$0F
    sta.w object_held_pieces,x
    bne .L9
    lda.w object_height,x
    and.b #$7F
    sta.b scratch_d
    lda.w object_flags,x
    and.b #$C0
    sta.b scratch_c
    brl .L37
.L8:
    stz.w object_held_pieces,x
    rts
.L9:
    cmp.b #$0B
    bcs .L8
    asl a
    asl a
    sta.b scratch_a
    rep #$20
    ldx.b scratch_a
.L10:
    lda.b [work_a]
    bit.w #$0080
    bne .L13
    inc.b work_a
    xba
    and.w #$7F00
    cmp.w #$7F00
    bne .L11
    lda.w #$CB00
    bra .L12
.L11:
    lsr a
    lsr a
    lsr a
    adc.b scratch_k
.L12:
    sta.w scratch_a,y
    iny
    iny
    dex
    bne .L10
    beq .L18
.L13:
    inc.b work_a
    inc.b work_a
    bit.w #$0040
    beq .L15
    pha
    and.w #$003F
    sta.b scratch_c
    pla
    and.w #$7F00
    lsr a
    lsr a
    lsr a
    adc.b scratch_k
.L14:
    sta.w scratch_a,y
    iny
    iny
    dex
    beq .L18
    dec.b scratch_c
    bmi .L10
    clc
    adc.w #$0020
    bra .L14
.L15:
    pha
    and.w #$003F
    sta.b scratch_c
    pla
    and.w #$7F00
    cmp.w #$7F00
    bne .L16
    lda.w #$CB00
    bra .L17
.L16:
    lsr a
    lsr a
    lsr a
    adc.b scratch_k
.L17:
    sta.w scratch_a,y
    iny
    iny
    dex
    beq .L18
    dec.b scratch_c
    bpl .L17
    bmi .L10
.L18:
    rep #$30
    ldx.b object_now
    lda.w object_held_pieces,x
    and.w #$000F
    tay
    sta.b scratch_g
    lda.w object_flags,x
    and.w #$00C0
    sta.b scratch_c
    lda.w object_held_tile,x
    sta.b scratch_m
    sep #$20
    lda.w object_body_list_made+3,x
    and.b #$30
    ora.b scratch_n
    sta.b scratch_n
    lda.w object_height,x
    and.b #$7F
    sta.b scratch_d
    lda.w object_held_shift,x
    bne .L19
    sta.b scratch_k
    bra .L21
.L19:
    pha
    and.b #$0F
    cmp.b #$08
    bcc .L20
    ora.b #$F0
.L20:
    sta.b scratch_k
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$08
    bcc .L21
    ora.b #$F0
.L21:
    sta.b scratch_k+1
    lda.w object_effect,x
    beq .L25
    pha
    lda.b #$30
    tsb.b scratch_n
    pla
    cmp.b #$E0
    bne .L24
    lda.w shot_kind,x
    cmp.b #$04
    bne .L22
    rep #$20
    txa
    lsr a
    ora.w object_free_speed_x,x
    bra .L23
.L22:
    rep #$20
    txa
    lsr a
.L23:
    tax
    brl MagicShotPieces
.L24:
    cmp.b #$C0
    bne .L25
    bit.b scratch_f
    bpl .L25
    lda.w shot_kind,x
    cmp.b #$05
    bne .L25
    jsl low(ObjectHeldChainStart)
    rts
.L25:
    rep #$20
    lda.b [work_a]
    inc.b work_a
    inc.b work_a
    sep #$20
    xba
    asl a
    ror.b scratch_b
    xba
    asl a
    ror.b scratch_b
    cmp.b #$80
    bcc .L27
    bit.b scratch_f
    bvs .L26
    ror a
.L26:
    clc
    adc.b scratch_k+1
    bit.b scratch_c
    bmi .L29
    bpl .L30
.L27:
    bit.b scratch_f
    bvs .L28
    lsr a
.L28:
    clc
    adc.b scratch_k+1
    bit.b scratch_c
    bpl .L30
.L29:
    clc
    adc.b #$0F
    eor.b #$FF
.L30:
    xba
    bpl .L32
    bit.b scratch_f
    bvs .L31
    sec
    ror a
.L31:
    clc
    adc.b scratch_k
    bit.b scratch_c
    bvs .L34
    bvc .L35
.L32:
    bit.b scratch_f
    bvs .L33
    lsr a
.L33:
    clc
    adc.b scratch_k
    bit.b scratch_c
    bvc .L35
.L34:
    clc
    adc.b #$0F
    eor.b #$FF
.L35:
    rep #$20
    sta.w object_held_list_made,x
    sep #$20
    lda.b scratch_b
    eor.b scratch_c
    and.b #$C0
    ora.b scratch_n
    sta.w object_held_list_made+3,x
    lda.b scratch_m
    sta.w object_held_list_made+2,x
    clc
    adc.b #$02
    bit.b #$10
    beq .L36
    adc.b #$10
    bcc .L36
    inc.b scratch_n
.L36:
    sta.b scratch_m
    inx
    inx
    inx
    inx
    dey
    beq .L37
    brl .L25
.L37:
    sep #$20
    ldx.b object_now
    lda.w object_effect,x
    beq .L39
    cmp.b #$C0
    bne .L38
    stz.w object_held_motion,x
    bit.b scratch_f
    bpl .L38
    jsl low(ObjectHeldStart)
    sep #$20
.L38:
    lda.b #$00
    sta.w object_weapon_size,x
    sta.w object_weapon_size+1,x
    rts
.L39:
    bit.b scratch_e
    bvc .L38
    ldy.w #$0001
    lda.b #$10
    bit.b scratch_e
    beq .L43
    lda.b [work_a]
    bit.b scratch_c
    bpl .L40
    eor.b #$FF
    inc a
.L40:
    sec
    sbc.b scratch_d
    sbc.w object_lift,x
    bvc .L41
    lda.b #$80
.L41:
    sta.w object_held_box+1,x
    lda.b [work_a],y
    bit.b scratch_c
    bvc .L42
    eor.b #$FF
    inc a
.L42:
    sta.w object_held_box,x
    iny
    lda.b [work_a],y
    bra .L49
.L43:
    lda.b [work_a]
    pha
    and.b #$0F
    cmp.b #$08
    bcc .L44
    ora.b #$F0
.L44:
    asl a
    asl a
    bit.b scratch_c
    bvc .L45
    eor.b #$FF
    inc a
.L45:
    sta.w object_held_box,x
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$08
    bcc .L46
    ora.b #$F0
.L46:
    asl a
    asl a
    bit.b scratch_c
    bpl .L47
    eor.b #$FF
    inc a
.L47:
    sec
    sbc.b scratch_d
    sbc.w object_lift,x
    bvc .L48
    lda.b #$80
.L48:
    sta.w object_held_box+1,x
    lda.b [work_a],y
.L49:
    pha
    and.b #$0F
    asl a
    asl a
    sta.w object_weapon_size,x
    pla
    lsr a
    lsr a
    and.b #$3C
    sta.w object_weapon_size+1,x
    rts

; @routine C0:F4AB ObjectAnimateParty
; WHAT IT DOES: Animates the bodies of the three heroes, then what the first
; one holds.
; HOW: Four calls with work RAM as the data bank; the other two heroes' turn
; for what they hold comes in another frame.
; WAITS: no.
; Entry: y is only handed on. Exit: nothing.
    %at($C0F4AB, $C0F4AB)
ObjectAnimateParty:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$10
    ldx.w #$0000
    jsr.w ObjectAnimate
    ldx.w #$0200
    jsr.w ObjectAnimate
    ldx.w #$0400
    jsr.w ObjectAnimate
    jsr.w ObjectMakeHeldFirst
    plb
    rts

; @routine C0:F4CB ObjectAnimate
; WHAT IT DOES: Gives one object its turn to move and act, then animates it.
; HOW: Bit 6 of $F1 stops all objects. An unused record above the heroes may be
; filled with a new object instead. A counter at $43 of the record leads to the
; same routine first, and the turn ends if the counter has changed by it. The
; counter at $41 makes the animation start anew in each frame while it runs.
; After the object's own actions, one that is not busy, stunned or in a special
; state may also choose a new action.
; WAITS: no.
; Entry: x the record's offset; a (high byte) and y only handed on. Exit: a, x
; and y as the last step leaves them.
    %at($C0F4CB, $C0F4CB)
ObjectAnimate:
    rep #$10
    stx.b object_now
    sep #$20
    bit.b hold_marks
    bvs .L1
    lda.w object_state,x
    bne .L2
    cpx.w #$0600
    bcc .L1
    jmp.w ObjectPlacesLookAhead
.L1:
    rts
.L2:
    bmi .L3
    lda.w object_asleep,x
    beq .L3
    bmi .L3
    pha
    phx
    jsr.w ObjectPlacesLookAhead
    plx
    sep #$20
    pla
    cmp.w object_asleep,x
    beq .L3
    rts
.L3:
    lda.w object_forced_time,x
    beq .L4
    dec a
    sta.w object_forced_time,x
    lda.b #$FF
    sta.w object_animated,x
.L4:
    jsl low(ObjectTurnRules)
    sep #$20
    lda.w object_effect,x
    bmi .L1
    lda.w object_player,x
    ora.w object_deed,x
    ora.w object_effect,x
    bne ObjectAnimateBody
    lda.w object_stun,x
    ora.w object_order_done,x
    ora.w object_walk_length,x
    bne ObjectAnimateBody
    jsr.w ObjectChooseDeed

; @routine C0:F52D ObjectAnimateBody
; WHAT IT DOES: Takes an object's animation one frame further, or starts the
; one it has been given.
; HOW: Facing and animation ($10, $11) are compared with those of the last time
; ($30). New ones are looked up in bank D1: 6 directions of 2 bytes for each
; animation, in the object's list at $75, or at $65 for an action ($1C) whose
; number has no bit 7. Otherwise the frame stays until the counter at $12 has
; run out. Bytes with bit 7 in the animation are commands, carried out by
; another routine, which may end this one too. A frame is two bytes: flags with
; the time (4 to 7: no time, but a shadow size), turned over for an object that
; faces the other way, and the frame's number; $40 of the record takes that
; number's place while $41 counts. Two tables give the pieces of the frame and
; how they are turned, and for the second to sixth record the shift of what is
; held.
; WAITS: no.
; Entry: x the record's offset, y and v only handed on. Exit: as the making of
; the frame leaves them, or the command that ended this routine; without a new
; frame a holds the time left and the animation in its high byte.
    %at($C0F52D, $C0F52D)
ObjectAnimateBody:
    rep #$20
    lda.w #$00D1
    sta.b scratch_c
    lda.w object_facing,x
    cmp.w object_animated,x
    sta.w object_animated,x
    sep #$20
    beq .L5
    stz.w object_steps_away,x
    stz.w object_pace,x
    stz.w object_strike_marks,x
    and.b #$0F
    sta.b scratch_d
    stz.b scratch_e
    lda.w object_deed,x
    beq .L2
    stz.w object_slant,x
    xba
    bpl .L1
    rep #$20
    and.w #$007F
    bra .L3
.L1:
    rep #$20
    and.w #$007F
    sta.b scratch_a
    asl a
    adc.b scratch_a
    adc.b scratch_d
    asl a
    adc.w object_action_list,x
    bra .L4
.L2:
    rep #$20
    xba
    and.w #$00FF
.L3:
    sta.b scratch_a
    asl a
    adc.b scratch_a
    adc.b scratch_d
    asl a
    adc.w object_animation_list,x
.L4:
    sta.b scratch_a
    lda.b [scratch_a]
    sta.w object_script_start,x
    sta.b scratch_a
    bra .L7
.L5:
    lda.w object_frame_time,x
    beq .L6
    dec a
    sta.w object_frame_time,x
    rts
.L6:
    rep #$20
    lda.w object_script_next,x
    sta.b scratch_a
.L7:
    sep #$20
    lda.b [scratch_a]
    bpl .L8
    jsr.w ObjectScriptCommand
    bcs .L7
.L8:
    rep #$20
    lda.b scratch_a
    inc a
    inc a
    sta.w object_script_next,x
    sep #$20
    inc.w object_new_frame,x
    lda.w object_facing,x
    asl a
    rep #$20
    lda.b [scratch_a]
    sep #$20
    bcc .L9
    eor.b #$20
.L9:
    pha
    asl a
    sta.w object_flags,x
    pla
    and.b #$07
    cmp.b #$04
    bcc .L10
    and.b #$03
    sta.w object_shadow_size,x
    lda.b #$00
.L10:
    sta.w object_frame_time,x
    lda.b #$D1
    sta.b scratch_f
    lda.w object_forced_time,x
    beq .L11
    lda.w object_forced_frame,x
    xba
.L11:
    xba
    rep #$20
    and.w #$00FF
    pha
    asl a
    sta.w object_frame_offset,x
    clc
    adc.w object_frame_list,x
    sta.b scratch_a
    pla
    clc
    adc.w object_shift_list,x
    sta.b scratch_d
    lda.b [scratch_a]
    pha
    xba
    and.w #$00FF
    asl a
    sta.b scratch_a
    pla
    sep #$20
    and.b #$C0
    xba
    lda.w object_forced_time,x
    cmp.b #$01
    xba
    bcs .L12
    eor.w object_flags,x
.L12:
    sta.w object_flips,x
    lda.b #$00
    cpx.w #$0000
    beq .L13
    cpx.w #$0600
    bcs .L13
    lda.b [scratch_d]
.L13:
    sta.w object_held_shift,x
    lda.w object_body_bank,x
    sta.b scratch_c
    sta.b work_c
    rep #$20
    lda.w object_body_list,x
    clc
    adc.b scratch_a
    sta.b scratch_a
    lda.b [scratch_a]

; @routine C0:F645 ObjectMakeBodyFrame
; WHAT IT DOES: Makes one frame of the current object's body: the tiles to
; send, the pieces, and the boxes where it can be hit and where it hits.
; HOW: The data are as for what is held, with other codes: first the number of
; pieces (0 counts as 1), bit 4 the long form of the boxes, bits 5 and 6 a box
; each. Tiles are words: a single one, or with bit 15 a run of up to 16, of the
; same tile or with bit 14 of tiles in a row. Coordinates are always halved.
; $8E of the record changes the priority bits, and with 1 to 3 pieces marked in
; the data go 16 up in the attribute byte. The boxes are only read when bit 7
; of $ED is set; a missing one has its sizes cleared.
; WAITS: no.
; Entry: a the frame's address, its bank in $12, the record's offset in $14.
; Exit: what the last step leaves in the registers.
    %at($C0F645, $C0F645)
ObjectMakeBodyFrame:
    rep #$20
    ldx.b object_now
    sta.b work_a
    lda.w object_body_source,x
    sta.b scratch_k
    ldy.w object_body_tiles,x
    sep #$20
    stz.b scratch_b
    lda.b [work_a]
    sta.b scratch_e
    and.b #$0F
    bne .L1
    lda.b #$01
.L1:
    sta.w object_body_pieces,x
    asl a
    asl a
    sta.b scratch_a
    rep #$20
    inc.b work_a
    ldx.b scratch_a
.L2:
    lda.b [work_a]
    bmi .L3
    inc.b work_a
    inc.b work_a
    and.w #$3FF0
    asl a
    adc.b scratch_k
    sta.w scratch_a,y
    iny
    iny
    dex
    bne .L2
    beq .L7
.L3:
    inc.b work_a
    inc.b work_a
    pha
    and.w #$000F
    sta.b scratch_c
    pla
    asl a
    bpl .L5
    and.w #$7FE0
    clc
    adc.b scratch_k
.L4:
    sta.w scratch_a,y
    iny
    iny
    dex
    beq .L7
    dec.b scratch_c
    bmi .L2
    clc
    adc.w #$0020
    bra .L4
.L5:
    and.w #$7FE0
    clc
    adc.b scratch_k
.L6:
    sta.w scratch_a,y
    iny
    iny
    dex
    beq .L7
    dec.b scratch_c
    bpl .L6
    bmi .L2
.L7:
    rep #$30
    ldx.b object_now
    lda.w object_body_pieces,x
    and.w #$000F
    tay
    sta.b scratch_g
    lda.w object_body_tile,x
    sta.b scratch_m
    sep #$20
    stz.b scratch_b
    lda.w object_priority,x
    beq .L10
    cmp.b #$04
    bcs .L8
    sec
    ror.b scratch_b
    cmp.b #$02
    beq .L10
    lda.b #$30
    bra .L9
.L8:
    and.b #$03
    asl a
    asl a
    asl a
    asl a
    eor.b #$20
.L9:
    eor.b scratch_n
    sta.b scratch_n
.L10:
    lda.w object_flips,x
    and.b #$C0
    sta.b scratch_c
    lda.w object_height,x
    and.b #$7F
    sta.b scratch_d
.L11:
    rep #$20
    lda.b [work_a]
    inc.b work_a
    inc.b work_a
    sep #$20
    xba
    asl a
    ror.b scratch_a
    xba
    asl a
    ror.b scratch_a
    cmp.b #$80
    bcc .L12
    ror a
    bit.b scratch_c
    bmi .L13
    bpl .L14
.L12:
    lsr a
    bit.b scratch_c
    bpl .L14
.L13:
    clc
    adc.b #$0F
    eor.b #$FF
.L14:
    xba
    bpl .L15
    sec
    ror a
    bit.b scratch_c
    bvs .L16
    bvc .L17
.L15:
    lsr a
    bit.b scratch_c
    bvc .L17
.L16:
    clc
    adc.b #$0F
    eor.b #$FF
.L17:
    rep #$20
    sta.w object_body_list_made,x
    sep #$20
    lda.b scratch_a
    bpl .L18
    bit.b scratch_b
    bpl .L18
    and.b #$40
    eor.b scratch_c
    ora.b scratch_n
    clc
    adc.b #$10
    bra .L19
.L18:
    and.b #$40
    eor.b scratch_c
    ora.b scratch_n
.L19:
    sta.w object_body_list_made+3,x
    lda.b scratch_m
    sta.w object_body_list_made+2,x
    clc
    adc.b #$02
    bit.b #$10
    beq .L20
    adc.b #$10
    bcc .L20
    inc.b scratch_n
.L20:
    sta.b scratch_m
    inx
    inx
    inx
    inx
    dey
    beq .L21
    brl .L11
.L21:
    sep #$20
    bit.b map_has_fights
    bmi .L22
    rts
.L22:
    ldx.b object_now
    lda.b #$60
    bit.b scratch_e
    bne .L23
    rep #$20
    lda.w #$0000
    sta.w object_box_1+2,x
    sta.w object_box_2+2,x
    rts
.L23:
    ldy.w #$0000
    lda.b #$40
    bit.b scratch_e
    beq .L34
    lda.b #$10
    bit.b scratch_e
    beq .L27
    lda.b [work_a],y
    bit.b scratch_c
    bpl .L24
    eor.b #$FF
    inc a
.L24:
    iny
    sec
    sbc.b scratch_d
    sbc.w object_lift,x
    bvc .L25
    lda.b #$80
.L25:
    sta.w object_box_1+1,x
    lda.b [work_a],y
    bit.b scratch_c
    bvc .L26
    eor.b #$FF
    inc a
.L26:
    iny
    sta.w object_box_1,x
    lda.b [work_a],y
    iny
    bra .L33
.L27:
    lda.b [work_a],y
    iny
    pha
    and.b #$0F
    cmp.b #$08
    bcc .L28
    ora.b #$F0
.L28:
    asl a
    asl a
    bit.b scratch_c
    bvc .L29
    eor.b #$FF
    inc a
.L29:
    sta.w object_box_1,x
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$08
    bcc .L30
    ora.b #$F0
.L30:
    asl a
    asl a
    bit.b scratch_c
    bpl .L31
    eor.b #$FF
    inc a
.L31:
    sec
    sbc.b scratch_d
    sbc.w object_lift,x
    bvc .L32
    lda.b #$80
.L32:
    sta.w object_box_1+1,x
    lda.b [work_a],y
    iny
.L33:
    pha
    and.b #$0F
    asl a
    asl a
    sta.w object_box_1+2,x
    pla
    lsr a
    lsr a
    and.b #$3C
    sta.w object_box_1+3,x
    bra .L35
.L34:
    lda.b #$00
    sta.w object_box_1+2,x
    sta.w object_box_1+3,x
.L35:
    lda.b #$20
    bit.b scratch_e
    bne .L36
    lda.b #$00
    sta.w object_box_2+2,x
    sta.w object_box_2+3,x
    rts
.L36:
    lda.b #$10
    bit.b scratch_e
    beq .L40
    lda.b [work_a],y
    bit.b scratch_c
    bpl .L37
    eor.b #$FF
    inc a
.L37:
    iny
    sec
    sbc.b scratch_d
    sbc.w object_lift,x
    bvc .L38
    lda.b #$80
.L38:
    sta.w object_box_2+1,x
    lda.b [work_a],y
    bit.b scratch_c
    bvc .L39
    eor.b #$FF
    inc a
.L39:
    iny
    sta.w object_box_2,x
    lda.b [work_a],y
    bra .L46
.L40:
    lda.b [work_a],y
    iny
    pha
    and.b #$0F
    cmp.b #$08
    bcc .L41
    ora.b #$F0
.L41:
    asl a
    asl a
    bit.b scratch_c
    bvc .L42
    eor.b #$FF
    inc a
.L42:
    sta.w object_box_2,x
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$08
    bcc .L43
    ora.b #$F0
.L43:
    asl a
    asl a
    bit.b scratch_c
    bpl .L44
    eor.b #$FF
    inc a
.L44:
    sec
    sbc.b scratch_d
    sbc.w object_lift,x
    bvc .L45
    lda.b #$80
.L45:
    sta.w object_box_2+1,x
    lda.b [work_a],y
.L46:
    pha
    and.b #$0F
    asl a
    asl a
    sta.w object_box_2+2,x
    pla
    lsr a
    lsr a
    and.b #$3C
    sta.w object_box_2+3,x
    rts
