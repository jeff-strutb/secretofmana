; Walking: the heroes' steps, the ground under them, and the edges that hold the party together.

; @routine C0:D5C0 ObjectWalkParty
; WHAT IT DOES: Moves the three heroes and then the other objects by their
; speeds.
; HOW: Left out while bit 6 of $F1 is set. The three records of 512 bytes from
; $E000 on are the heroes.
; WAITS: no.
; Entry: a is not used. Exit: nothing.
    %at($C0D5C0, $C0D5C0)
ObjectWalkParty:
    sep #$20
    bit.b hold_marks
    bvc .L1
    rts
.L1:
    phb
    lda.b #$7E
    pha
    plb
    jsl low(ObjectMeetAll)
    rep #$10
    ldx.w #$0000
    jsr.w ObjectWalkHero
    rep #$10
    ldx.w #$0200
    jsr.w ObjectWalkHero
    rep #$10
    ldx.w #$0400
    jsr.w ObjectWalkHero
    jsr.w ObjectWalkOthers
    plb
    rts

; @routine C0:D5ED ObjectWalkHero
; WHAT IT DOES: Moves one hero by his speed.
; HOW: Nothing for a hero who is hidden, absent or has bit 7 in his state. With
; a pace at $36 he moves only when the count at $37 runs out. The speed upward
; at $08 changes his height unless bit 7 of $60 is set. Speeds, place, plane and
; the camera of the layer he walks on are then laid out from $12 to $1F for the
; routines that try the step.
; WAITS: no.
; Entry: x the record's offset. Exit: a the last byte worked on.
    %at($C0D5ED, $C0D5ED)
ObjectWalkHero:
    sep #$20
    rep #$10
    stx.b work_a
    lda.w object_hidden,x
    beq .L2
    bmi .L2
.L1:
    rts
.L2:
    lda.w object_state,x
    beq .L1
    bmi .L1
    lda.w object_pace,x
    beq .L4
    dec.w object_pace_count,x
    bmi .L3
    rts
.L3:
    sta.w object_pace_count,x
.L4:
    lda.w object_effect,x
    bmi .L5
    lda.w object_rise,x
    beq .L5
    jsr.w ObjectRise
.L5:
    lda.w object_speed_x,x
    sta.b work_o
    lda.w object_speed_y,x
    sta.b work_p
    ldy.b map_scroll_x
    sty.b work_g
    ldy.b map_scroll_y
    sty.b work_i
    lda.b #$0C
    sta.b work_k
    lda.w object_plane,x
    sta.b work_l
    bpl .L6
    ldy.b map_second_scroll_x
    sty.b work_g
    ldy.b map_second_scroll_y
    sty.b work_i
.L6:
    rep #$20
    lda.w object_x,x
    sta.b work_c
    lda.w object_y,x
    sta.b object_now
    jsr.w ObjectWalkOnGround
    sep #$20
    lda.b work_p
    ora.b work_o
    beq .L7
    jsr.w ObjectWalkHeroStep
.L7:
    rts

; @routine C0:D65D ObjectWalkHeroStep
; WHAT IT DOES: Tries a hero's step and carries it out, or counts how often a
; follower was held up.
; HOW: The step is first cut where it would take the party apart, then tried
; against the map. When it works out, a hero led by a player notes the number of
; a new tile, and bit 4 of the tile's second byte asks for what the tile does
; ($80 at $4A of the record); that is left out while $FF or $D0 is set or he is
; out of play. The tile's low three bits there give his priority in the
; picture. Then the place changes and the picture scrolls. When the step fails,
; a hero led by nobody and not stunned gets one more on the count at $2D.
; WAITS: no.
; Entry: the step laid out from $10 to $1F. Exit: a the last byte worked on.
    %at($C0D65D, $C0D65D)
ObjectWalkHeroStep:
    jsr.w ObjectWalkKeepTogether
    jsr.w ObjectWalkTryGround
    bcs .L4
    rep #$10
    sep #$20
    ldx.b work_a
    lda.b leave_state
    ora.b event_state
    bne .L2
    lda.w object_player,x
    beq .L2
    lda.w object_look_flags,x
    bmi .L2
    lda.b scratch_g
    cmp.w object_tile,x
    beq .L1
    sta.w object_tile_new,x
    sta.w object_tile,x
.L1:
    lda.b scratch_b
    and.b #$10
    beq .L2
    stx.b led_hero
    lda.b #$80
    sta.w object_tile_calls,x
.L2:
    lda.b #$00
    sta.w object_blocked,x
    lda.b scratch_a
    and.b #$04
    bne .L3
    lda.b scratch_b
    and.b #$07
    beq .L3
    sta.w object_priority,x
.L3:
    jsr.w ObjectWalkTakeStep
    jsr.w MapScrollAfterHero
    clc
    rts
.L4:
    rep #$10
    sep #$20
    ldx.b work_a
    lda.w object_player,x
    ora.w object_stun,x
    bne .L5
    lda.w object_blocked,x
    inc a
    sta.w object_blocked,x
.L5:
    sec
    rts

; @routine C0:D6C8 ObjectWalkKeepTogether
; WHAT IT DOES: Takes back the part of a hero's step that would scroll another
; hero off the screen.
; HOW: Across and down apart. Only a step that leaves the middle of the screen
; scrolls it; a hero whom no player leads may not take it at all, one who is led
; may when both others stay in sight. Nothing is done while $FF is set.
; WAITS: no.
; Entry: the step laid out from $10 to $1F; c is handed back where nothing
; changes it. Exit: $1E and $1F, 0 where the step is taken back; carry set after
; a refused step of a follower, or as the last hero asked for left it, which is
; set when he would have gone out on the right or below.
    %at($C0D6C8, $C0D6C8)
ObjectWalkKeepTogether:
    sep #$30
    lda.b leave_state
    beq .L1
    rts
.L1:
    lda.b work_o
    beq .L7
    jsr.w ObjectWalkWouldScrollAcross
    bcc .L7
    sep #$20
    rep #$10
    ldx.b work_a
    lda.w object_player,x
    bne .L2
    stz.b work_o
    bra .L7
.L2:
    lda.b work_b
    beq .L4
    cmp.b #$02
    beq .L3
    ldx.w #$0000
    jsr.w ObjectWalkHoldAcross
    ldx.w #$0200
    bra .L6
.L3:
    ldx.w #$0000
    jsr.w ObjectWalkHoldAcross
    bra .L5
.L4:
    ldx.w #$0200
    jsr.w ObjectWalkHoldAcross
.L5:
    ldx.w #$0400
.L6:
    jsr.w ObjectWalkHoldAcross
.L7:
    sep #$20
    lda.b work_p
    beq .L12
    jsr.w ObjectWalkWouldScrollDown
    bcc .L12
    sep #$20
    rep #$10
    ldx.b work_a
    lda.w object_player,x
    beq .L13
    lda.b work_b
    beq .L9
    cmp.b #$02
    beq .L8
    ldx.w #$0000
    jsr.w ObjectWalkHoldDown
    ldx.w #$0200
    bra .L11
.L8:
    ldx.w #$0000
    jsr.w ObjectWalkHoldDown
    bra .L10
.L9:
    ldx.w #$0200
    jsr.w ObjectWalkHoldDown
.L10:
    ldx.w #$0400
.L11:
    jmp.w ObjectWalkHoldDown
.L12:
    rts
.L13:
    stz.b work_p
    rts

; @routine C0:D74F ObjectWalkTryGround
; WHAT IT DOES: Tries an object's step against the map and reads the tile it
; comes to stand on.
; HOW: Bit 7 of the object's plane at $1B chooses the layer: its map at $7F0000
; or $7F4000 with 128 tiles a row, its tiles' properties at $7FB800 or $7FBC00,
; four bytes each. The routine that tests the walls may turn the step aside and
; says so in $1C and $1D. The tile's low three bits, when below 3, become the
; object's level; 3 and more only clear bit 3. A tile with bit 3 leads from one
; plane to the other: on entering it the plane changes and bit 3 is set, so that
; it changes only once.
; WAITS: no.
; Entry: the step laid out from $10 to $1F. Exit: carry set when the way is
; blocked; else the map offset in $08, the tile in $06, its four bytes in $00,
; $01, $04 and $05, and the plane in $1B.
    %at($C0D74F, $C0D74F)
ObjectWalkTryGround:
    sep #$20
    rep #$10
    lda.b #$7F
    sta.b scratch_p
    sta.b scratch_m
    lda.b work_l
    bmi .L1
    ldx.w #$0000
    stx.b scratch_k
    ldx.w #$B800
    stx.b scratch_n
    bra .L2
.L1:
    ldx.w #$4000
    stx.b scratch_k
    ldx.w #$BC00
    stx.b scratch_n
.L2:
    ldx.w #$0000
    stx.b work_m
    sep #$20
    lda.b work_b
    cmp.b #$06
    bcs .L5
    lda.w event_flags+1
    lsr a
    bcs .L4
    lda.b leave_state
    bit.b #$20
    beq .L3
    lda.b map_walk_way
    cmp.b #$05
    bcc .L4
.L3:
    lda.b hold_marks
    ora.b party_gathering
    bmi .L4
    lda.b event_state
    beq .L5
    lda.w object_look_flags
    ora.w girl_look_flags
    ora.w sprite_child_look_flags
    bpl .L5
.L4:
    brl .L9
.L5:
    jsl low(ObjectCheckStep)
    bcc .L7
    rts
.L6:
    rep #$20
    stz.b work_o
    sec
    rts
.L7:
    sep #$20
    lda.b work_b
    cmp.b #$06
    bcs .L9
    lda.b work_m
    beq .L8
    lda.b work_o
    beq .L9
    lda.b work_p
    sta.b work_m
    stz.b work_p
    jsr.w ObjectWalkKeepTogether
    bcs .L6
    sep #$20
    lda.b work_m
    sta.b work_p
    bra .L9
.L8:
    lda.b work_n
    beq .L9
    lda.b work_p
    beq .L9
    lda.b work_o
    sta.b work_n
    stz.b work_o
    jsr.w ObjectWalkKeepTogether
    bcs .L6
    sep #$20
    lda.b work_n
    sta.b work_o
.L9:
    sep #$20
    rep #$10
    lda.b work_o
    cmp.b #$80
    rep #$20
    and.w #$007F
    bcs .L10
    clc
    adc.b work_c
    cmp.b map_wrap_width
    bcc .L11
    sbc.b map_wrap_width
    bra .L11
.L10:
    eor.w #$FFFF
    sec
    adc.b work_c
    bpl .L11
    clc
    adc.b map_wrap_width
.L11:
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_i
    sep #$20
    lda.b work_p
    cmp.b #$80
    rep #$20
    and.w #$007F
    bcs .L12
    clc
    adc.b object_now
    cmp.b map_wrap_height
    bcc .L13
    sbc.b map_wrap_height
    bra .L13
.L12:
    eor.w #$FFFF
    sec
    adc.b object_now
    bpl .L13
    clc
    adc.b map_wrap_height
.L13:
    and.w #$0FF0
    asl a
    asl a
    asl a
    ora.b scratch_i
    sta.b scratch_i
    tay
    lda.b [scratch_k],y
    and.w #$00FF
    sta.b scratch_g
    asl a
    asl a
    tay
    lda.b [scratch_n],y
    sta.b scratch_a
    iny
    iny
    lda.b [scratch_n],y
    sta.b scratch_e
    sep #$20
    lda.b scratch_a
    and.b #$08
    beq .L14
    and.b work_l
    bne .L17
    lda.b work_l
    eor.b #$88
    and.b #$F8
    sta.b work_l
    bra .L17
.L14:
    lda.b scratch_a
    and.b #$07
    cmp.b #$03
    bcc .L15
    lda.b work_l
    and.b #$F7
    bra .L16
.L15:
    sta.b scratch_a
    lda.b work_l
    and.b #$F0
    ora.b scratch_a
.L16:
    sta.b work_l
.L17:
    clc
    rts

; @routine C0:D890 ObjectWalkTakeStep
; WHAT IT DOES: Carries out a step: the object's place, plane and tile change,
; and for a hero it is worked out how far the picture has to scroll.
; HOW: On a tile between two planes a follower takes the plane of the hero whose
; record $BA names. The tile's last two bytes are noted at $48 and $49 when the
; first of them is new. The step goes into $84 and $86 as the scrolling, which is
; cleared again unless the hero is outside the middle of the screen on the side
; he goes to. For an object that is no hero $84 is always cleared and $86 is
; left as it is.
; WAITS: no.
; Entry: x the record's offset, the step and tile as the routine before left
; them. Exit: nothing.
    %at($C0D890, $C0D890)
ObjectWalkTakeStep:
    sep #$20
    cpx.w #$0600
    bcs .L1
    lda.b work_l
    and.b #$08
    beq .L1
    lda.w object_player,x
    bne .L1
    phx
    ldx.b leader_record
    asl.b work_l
    lda.w object_plane,x
    asl a
    ror.b work_l
    plx
.L1:
    lda.b work_l
    sta.w object_plane,x
    lda.b scratch_e
    cmp.w object_ground_seen,x
    beq .L2
    sta.w object_ground_seen,x
    sta.w object_ground,x
    lda.b scratch_f
    sta.w object_ground+1,x
.L2:
    lda.b work_o
    sta.b scroll_step_x
    beq .L8
    bmi .L3
    rep #$20
    and.w #$007F
    clc
    adc.w object_x,x
    cmp.b map_wrap_width
    bcc .L4
    sbc.b map_wrap_width
    bra .L4
.L3:
    rep #$20
    and.w #$007F
    eor.w #$FFFF
    sec
    adc.w object_x,x
    bpl .L4
    clc
    adc.b map_wrap_width
.L4:
    sta.w object_x,x
    cpx.w #$0600
    bcs .L7
    sec
    sbc.b work_g
    bcs .L5
    adc.b map_wrap_width
.L5:
    bit.b work_n
    bpl .L6
    cmp.w #$0038
    bcs .L7
    bcc .L8
.L6:
    cmp.w #$00C8
    bcs .L8
.L7:
    sep #$20
    stz.b scroll_step_x
.L8:
    sep #$20
    lda.b work_p
    sta.b scroll_step_y
    beq .L14
    bmi .L9
    rep #$20
    and.w #$007F
    clc
    adc.w object_y,x
    cmp.b map_wrap_height
    bcc .L10
    sbc.b map_wrap_height
    bra .L10
.L9:
    rep #$20
    and.w #$007F
    eor.w #$FFFF
    sec
    adc.w object_y,x
    bpl .L10
    clc
    adc.b map_wrap_height
.L10:
    sta.w object_y,x
    cpx.w #$0600
    bcs .L14
    sec
    sbc.b work_i
    bcs .L11
    adc.b map_wrap_height
.L11:
    bit.b work_o
    bpl .L12
    cmp.w #$0048
    bcs .L13
    bcc .L14
.L12:
    cmp.w #$00B0
    bcs .L14
.L13:
    sep #$20
    stz.b scroll_step_y
.L14:
    rts

; @routine C0:D962 ObjectWalkWouldScrollAcross
; WHAT IT DOES: Tells whether a hero's step to the side would scroll the
; picture.
; HOW: It does when the step ends less than 56 dots from the left edge, going
; left, or 200 and more, going right.
; WAITS: no.
; Entry: the step laid out from $10 to $1F. Exit: carry set if it would, and
; then the way everything else moves on the screen in $00.
    %at($C0D962, $C0D962)
ObjectWalkWouldScrollAcross:
    sep #$30
    lda.b work_o
    cmp.b #$80
    rep #$20
    and.w #$007F
    bcs .L1
    sta.b scratch_a
    adc.b work_c
    cmp.b map_wrap_width
    bcc .L2
    sbc.b map_wrap_width
    bra .L2
.L1:
    eor.w #$FFFF
    inc a
    sta.b scratch_a
    clc
    adc.b work_c
    bpl .L2
    clc
    adc.b map_wrap_width
.L2:
    sec
    sbc.b work_g
    bcs .L3
    adc.b map_wrap_width
.L3:
    bit.b work_n
    bmi .L4
    cmp.w #$00C8
    bcs .L5
    clc
    rts
.L4:
    cmp.w #$0038
    bcc .L5
    clc
    rts
.L5:
    rep #$20
    lda.b scratch_a
    eor.w #$FFFF
    inc a
    sta.b scratch_a
    sec
    rts

; @routine C0:D9AE ObjectWalkHoldAcross
; WHAT IT DOES: Takes back a step to the side when it would push this other hero
; to the edge of the screen.
; HOW: Adds the scrolling in $00 to his place and looks whether he is still
; between 56 and 199 dots from the left. A hero who is absent has no say.
; WAITS: no.
; Entry: x the other hero's record, c handed back for an absent one. Exit: $1E
; cleared if he is in the way; carry set only if he is at the right edge.
    %at($C0D9AE, $C0D9AE)
ObjectWalkHoldAcross:
    sep #$20
    lda.w object_state,x
    beq .L4
    bmi .L4
    rep #$20
    lda.b scratch_a
    clc
    bpl .L1
    adc.w object_x,x
    bpl .L2
    clc
    adc.b map_wrap_width
    bra .L2
.L1:
    adc.w object_x,x
    cmp.b map_wrap_width
    bcc .L2
    sbc.b map_wrap_width
.L2:
    sec
    sbc.b work_g
    bcs .L3
    adc.b map_wrap_width
.L3:
    cmp.w #$0038
    bcc .L5
    cmp.w #$00C8
    bcs .L5
.L4:
    rts
.L5:
    sep #$20
    stz.b work_o
    rts

; @routine C0:D9E8 ObjectWalkWouldScrollDown
; WHAT IT DOES: Tells whether a hero's step up or down would scroll the picture.
; HOW: It does when the step ends less than 72 dots from the top, going up, or
; 176 and more, going down.
; WAITS: no.
; Entry: the step laid out from $10 to $1F. Exit: carry set if it would, and
; then the way everything else moves on the screen in $00.
    %at($C0D9E8, $C0D9E8)
ObjectWalkWouldScrollDown:
    sep #$30
    lda.b work_p
    cmp.b #$80
    rep #$20
    and.w #$007F
    bcs .L1
    sta.b scratch_a
    adc.b object_now
    cmp.b map_wrap_height
    bcc .L2
    sbc.b map_wrap_height
    bra .L2
.L1:
    eor.w #$FFFF
    inc a
    sta.b scratch_a
    clc
    adc.b object_now
    bpl .L2
    clc
    adc.b map_wrap_height
.L2:
    sec
    sbc.b work_i
    bcs .L3
    adc.b map_wrap_height
.L3:
    bit.b work_o
    bmi .L4
    cmp.w #$00B0
    bcs .L5
    clc
    rts
.L4:
    cmp.w #$0048
    bcc .L5
    clc
    rts
.L5:
    rep #$20
    lda.b scratch_a
    eor.w #$FFFF
    inc a
    sta.b scratch_a
    sec
    rts

; @routine C0:DA34 ObjectWalkHoldDown
; WHAT IT DOES: Takes back a step up or down when it would push this other hero
; to the edge of the screen.
; HOW: As for a step to the side, with 72 and 175 dots from the top.
; WAITS: no.
; Entry: x the other hero's record, c handed back for an absent one. Exit: $1F
; cleared if he is in the way; carry set only if he is at the lower edge.
    %at($C0DA34, $C0DA34)
ObjectWalkHoldDown:
    sep #$20
    lda.w object_state,x
    beq .L4
    bmi .L4
    rep #$20
    lda.b scratch_a
    clc
    bpl .L1
    adc.w object_y,x
    bpl .L2
    clc
    adc.b map_wrap_height
    bra .L2
.L1:
    adc.w object_y,x
    cmp.b map_wrap_height
    bcc .L2
    sbc.b map_wrap_height
.L2:
    sec
    sbc.b work_i
    bcs .L3
    adc.b map_wrap_height
.L3:
    cmp.w #$0048
    bcc .L5
    cmp.w #$00B0
    bcs .L5
.L4:
    rts
.L5:
    sep #$20
    stz.b work_p
    rts
