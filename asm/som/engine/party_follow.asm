; The two heroes that are not led: walking after the leader, and gathering on him.

; @routine C0:EE8C ObjectFollowLeader
; WHAT IT DOES: Makes the heroes that nobody leads walk after the one ahead.
; HOW: The leader is the hero of $D5 while the party gathers, else the first
; player's, else the second's, else the third's ($D9 to $DB, a bit for each
; hero); with none, or with $F1 set, nobody follows. The leader's place and
; speeds go to $1C and $16. A follower keeps 64 half dots off on each axis, but
; comes closer on the one the leader does not walk along, and stands on him
; while gathering or if bit 3 of the leader's $0B is set; the second follower
; keeps twice the distance. Blocked six times ($2D), a follower gets a way
; round looked for. One who is led, busy, in a special state, down or stunned
; is passed over.
; WAITS: no.
; Entry: y is only handed back. Exit: a the last byte worked on, y the last
; hero's record.
    %at($C0EE8C, $C0EE8C)
ObjectFollowLeader:
    sep #$20
    lda.b party_gathering
    beq .L1
    lda.b led_hero+1
    and.b #$07
    beq .L6
    cmp.b #$02
    beq .L7
    bra .L8
.L1:
    lda.b hold_marks
    beq .L2
    rts
.L2:
    lda.b player_hero_bits
    and.b #$0F
    beq .L3
    lsr a
    bcs .L6
    lsr a
    bcs .L7
    bra .L8
.L3:
    lda.b player_hero_bits+1
    and.b #$0F
    beq .L4
    lsr a
    bcs .L6
    lsr a
    bcs .L7
    bra .L8
.L4:
    lda.b player_hero_bits+2
    and.b #$0F
    beq .L5
    lsr a
    bcs .L6
    lsr a
    bcs .L7
    bra .L8
.L5:
    rts
.L6:
    rep #$30
    ldx.w #$0000
    ldy.w #$0200
    sty.b object_now
    ldy.w #$0400
    lda.w #$0000
    bra .L9
.L7:
    rep #$30
    ldx.w #$0200
    ldy.w #$0400
    sty.b object_now
    ldy.w #$0000
    lda.w #$0200
    bra .L9
.L8:
    rep #$30
    ldx.w #$0400
    ldy.w #$0200
    sty.b object_now
    ldy.w #$0000
    lda.w #$0400
.L9:
    sta.b leader_record
    stx.b work_c
    lda.w object_x,x
    sta.b work_m
    lda.w object_y,x
    sta.b work_o
    lda.w object_speed_x,x
    and.w #$7F7F
    sta.b work_g
    lda.b party_gathering
    bne .L10
    lda.w object_plane,x
    and.w #$0008
    beq .L11
.L10:
    stz.b work_i
    stz.b work_k
    bra .L13
.L11:
    lda.w #$0040
    sta.b work_i
    lda.w #$0040
    sta.b work_k
    lda.b work_g
    beq .L13
    and.w #$007F
    beq .L12
    lda.b work_g
    and.w #$7F00
    bne .L13
    stz.b work_k
    bra .L13
.L12:
    lda.b work_g
    and.w #$7F00
    beq .L13
    stz.b work_i
.L13:
    sep #$20
    lda.b hold_marks
    and.b party_gathering
    bmi .L14
    lda.w object_player,y
    ora.w object_deed,y
    ora.w object_effect,y
    ora.w object_walking,y
    bne .L19
.L14:
    lda.w object_state,y
    beq .L19
    bmi .L19
    lda.w object_stun,y
    bne .L19
    rep #$20
    lda.w object_x,y
    sta.b scratch_m
    lda.w object_y,y
    sta.b scratch_o
    phy
    jsr.w ObjectSpeedToLeader
    rep #$30
    ply
    lda.b scratch_g
    bne .L15
    sta.w object_speed_x,y
    sep #$20
    sta.w object_blocked,y
    bra .L17
.L15:
    sep #$20
    lda.w object_blocked,y
    cmp.b #$06
    bcc .L16
    lda.b #$00
    sta.w object_blocked,y
    jsl low(ObjectFindDetour)
    bra .L17
.L16:
    rep #$20
    lda.b scratch_g
    sta.w object_speed_x,y
.L17:
    rep #$20
    lda.b work_i
    beq .L18
    lda.w #$0080
    sta.b work_i
.L18:
    lda.b work_k
    beq .L19
    lda.w #$0080
    sta.b work_k
.L19:
    rep #$30
    ldy.b object_now
    sep #$20
    lda.b hold_marks
    and.b party_gathering
    bmi .L20
    lda.w object_player,y
    ora.w object_deed,y
    ora.w object_effect,y
    ora.w object_walking,y
    bne .L23
.L20:
    lda.w object_state,y
    beq .L23
    bmi .L23
    lda.w object_stun,y
    bne .L23
    rep #$20
    lda.w object_x,y
    sta.b scratch_m
    lda.w object_y,y
    sta.b scratch_o
    phy
    jsr.w ObjectSpeedToLeader
    rep #$30
    ply
    lda.b scratch_g
    bne .L21
    sta.w object_speed_x,y
    sep #$20
    sta.w object_blocked,y
    bra .L23
.L21:
    sep #$20
    lda.w object_blocked,y
    cmp.b #$06
    bcc .L22
    lda.b #$00
    sta.w object_blocked,y
    jsl low(ObjectFindDetour)
    rts
.L22:
    rep #$20
    lda.b scratch_g
    sta.w object_speed_x,y
.L23:
    rts

; @routine C0:F025 ObjectGatherParty
; WHAT IT DOES: Sees whether the two followers have come to the leader's spot,
; and if so ends the gathering and makes all three alike.
; HOW: Two of six small routines compare the places. One that finds a hero
; still away drops its return address, so that this routine ends there. Then
; $4E is cleared and all three take the leader's facing, level and colour bits;
; unless $FF is set all three stand still.
; WAITS: no.
; Entry: the leader's number times two in $D5, his record in $D4. Exit: nothing.
    %at($C0F025, $C0F025)
ObjectGatherParty:
    stz.w object_walking
    stz.w girl_walking
    stz.w sprite_child_walking
    lda.b led_hero+1
    bne .L5
    bit.b hold_marks
    bmi .L1
    lda.w girl_player
    bne .L2
.L1:
    jsr.w ObjectGatherFirstWaitsSecond
.L2:
    bit.b hold_marks
    bmi .L3
    lda.w sprite_child_player
    bne .L4
.L3:
    jsr.w ObjectGatherFirstWaitsThird
.L4:
    stz.b party_gathering
    bra .L15
.L5:
    cmp.b #$02
    bne .L10
    bit.b hold_marks
    bmi .L6
    lda.w object_player
    bne .L7
.L6:
    jsr.w ObjectGatherSecondWaitsFirst
.L7:
    bit.b hold_marks
    bmi .L8
    lda.w sprite_child_player
    bne .L9
.L8:
    jsr.w ObjectGatherSecondWaitsThird
.L9:
    stz.b party_gathering
    bra .L15
.L10:
    bit.b hold_marks
    bmi .L11
    lda.w object_player
    bne .L12
.L11:
    jsr.w ObjectGatherThirdWaitsFirst
.L12:
    bit.b hold_marks
    bmi .L13
    lda.w girl_player
    bne .L14
.L13:
    jsr.w ObjectGatherThirdWaitsSecond
.L14:
    stz.b party_gathering
.L15:
    ldx.b led_hero
    lda.w object_facing,x
    sta.w object_facing
    sta.w girl_facing
    sta.w sprite_child_facing
    lda.w object_plane,x
    sta.w object_plane
    sta.w girl_plane
    sta.w sprite_child_plane
    lda.w object_priority,x
    sta.w object_priority
    sta.w girl_priority
    sta.w sprite_child_priority
    lda.b leave_state
    bne .L16
    rep #$20
    stz.w sprite_child_speed_x
    stz.w girl_speed_x
    stz.w object_speed_x
.L16:
    rts

; @routine C0:F0BE ObjectGatherSecondWaitsFirst
; WHAT IT DOES: Ends its caller if the first hero is in play and not yet on the
; second one's spot.
; HOW: Goes on into the compare of the two, which drops the return address when
; they are apart.
; WAITS: no.
; Entry: nothing. Exit: a the last byte worked on; drop when they are apart.
    %at($C0F0BE, $C0F0BE)
ObjectGatherSecondWaitsFirst:
    lda.w object_state
    beq .L1
    bpl ObjectCompareFirstSecond
.L1:
    rts

; @routine C0:F0C6 ObjectGatherFirstWaitsSecond
; WHAT IT DOES: Ends its caller if the second hero is in play and not yet on
; the first one's spot.
; HOW: Runs on into the compare of the two, which drops the return address when
; they are apart.
; WAITS: no.
; Entry: nothing. Exit: a the last byte worked on; drop when they are apart.
    %at($C0F0C6, $C0F0C6)
ObjectGatherFirstWaitsSecond:
    lda.w girl_state
    beq ObjectCompareFirstSecondEnd
    bmi ObjectCompareFirstSecondEnd

; @routine C0:F0CD ObjectCompareFirstSecond
; WHAT IT DOES: Compares the places of the first and second hero.
; HOW: Only the low bytes. When they differ it pulls the two bytes of the
; return address, so that the routine which asked ends.
; WAITS: no.
; Entry: nothing. Exit: drop if the places differ; a then the high byte of the
; address that was pulled, else the low byte of the first hero's y.
    %at($C0F0CD, $C0F0CD)
ObjectCompareFirstSecond:
    lda.w object_x
    cmp.w girl_x
    bne .L1
    lda.w object_y
    cmp.w girl_y
    beq ObjectCompareFirstSecondEnd
.L1:
    pla
    pla

; @routine C0:F0DF ObjectCompareFirstSecondEnd
; WHAT IT DOES: Nothing: the way out shared by the routines before it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0F0DF, $C0F0DF)
ObjectCompareFirstSecondEnd:
    rts

; @routine C0:F0E0 ObjectGatherThirdWaitsFirst
; WHAT IT DOES: Ends its caller if the first hero is in play and not yet on the
; third one's spot.
; HOW: Goes on into the compare of the two, which drops the return address when
; they are apart.
; WAITS: no.
; Entry: nothing. Exit: a the last byte worked on; drop when they are apart.
    %at($C0F0E0, $C0F0E0)
ObjectGatherThirdWaitsFirst:
    lda.w object_state
    beq .L1
    bpl ObjectCompareFirstThird
.L1:
    rts

; @routine C0:F0E8 ObjectGatherFirstWaitsThird
; WHAT IT DOES: Ends its caller if the third hero is in play and not yet on the
; first one's spot.
; HOW: Runs on into the compare of the two, which drops the return address when
; they are apart.
; WAITS: no.
; Entry: nothing. Exit: true (drop) when they are apart.
    %at($C0F0E8, $C0F0E8)
ObjectGatherFirstWaitsThird:
    lda.w sprite_child_state
    beq ObjectCompareFirstThirdEnd
    bmi ObjectCompareFirstThirdEnd

; @routine C0:F0EF ObjectCompareFirstThird
; WHAT IT DOES: Compares the places of the first and third hero.
; HOW: Only the low bytes. When they differ it pulls the two bytes of the
; return address, so that the routine which asked ends.
; WAITS: no.
; Entry: nothing. Exit: drop if the places differ; a then the high byte of the
; address that was pulled, else the low byte of the first hero's y.
    %at($C0F0EF, $C0F0EF)
ObjectCompareFirstThird:
    lda.w object_x
    cmp.w sprite_child_x
    bne .L1
    lda.w object_y
    cmp.w sprite_child_y
    beq ObjectCompareFirstThirdEnd
.L1:
    pla
    pla

; @routine C0:F101 ObjectCompareFirstThirdEnd
; WHAT IT DOES: Nothing: the way out shared by the routines before it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0F101, $C0F101)
ObjectCompareFirstThirdEnd:
    rts

; @routine C0:F102 ObjectGatherThirdWaitsSecond
; WHAT IT DOES: Ends its caller if the second hero is in play and not yet on
; the third one's spot.
; HOW: Goes on into the compare of the two, which drops the return address when
; they are apart.
; WAITS: no.
; Entry: nothing. Exit: true (drop) when they are apart.
    %at($C0F102, $C0F102)
ObjectGatherThirdWaitsSecond:
    lda.w girl_state
    beq .L1
    bpl ObjectCompareSecondThird
.L1:
    rts

; @routine C0:F10A ObjectGatherSecondWaitsThird
; WHAT IT DOES: Ends its caller if the third hero is in play and not yet on the
; second one's spot.
; HOW: Runs on into the compare of the two, which drops the return address when
; they are apart.
; WAITS: no.
; Entry: nothing. Exit: true (drop) when they are apart.
    %at($C0F10A, $C0F10A)
ObjectGatherSecondWaitsThird:
    lda.w sprite_child_state
    beq ObjectCompareSecondThirdEnd
    bmi ObjectCompareSecondThirdEnd

; @routine C0:F111 ObjectCompareSecondThird
; WHAT IT DOES: Compares the places of the second and third hero.
; HOW: Only the low bytes. When they differ it pulls the return address, so
; that the routine which asked ends.
; WAITS: no.
; Entry: nothing. Exit: true (drop) when they are apart.
    %at($C0F111, $C0F111)
ObjectCompareSecondThird:
    lda.w girl_x
    cmp.w sprite_child_x
    bne .L1
    lda.w girl_y
    cmp.w sprite_child_y
    beq ObjectCompareSecondThirdEnd
.L1:
    pla
    pla

; @routine C0:F123 ObjectCompareSecondThirdEnd
; WHAT IT DOES: Nothing: the way out shared by the routines before it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0F123, $C0F123)
ObjectCompareSecondThirdEnd:
    rts

; @routine C0:F124 ObjectSpeedToLeader
; WHAT IT DOES: Works out the speeds that take a follower to his leader.
; HOW: For x and then y: the distance, the shorter way round on a map that
; joins up with itself ($C0 wide, $C2 high), less the room to be kept. Nothing
; left means speed 0; up to 3 dots are walked in one step; else the leader's
; own speed is taken, at least 3. Bit 7 is the direction, left or up.
; WAITS: no.
; Entry: the leader's place in $1C and $1E, the follower's in $0C and $0E, the
; room in $18 and $1A, the leader's speeds in $16 and $17. Exit: the speeds in
; $06 and $07.
    %at($C0F124, $C0F124)
ObjectSpeedToLeader:
    sep #$10
    rep #$20
    stz.b scratch_g
    ldx.b #$00
    lda.b work_m
    sec
    sbc.b scratch_m
    bpl .L1
    ldx.b #$80
    eor.w #$FFFF
    inc a
.L1:
    asl a
    cmp.b map_wrap_width
    bcc .L2
    sta.b scratch_a
    txa
    eor.w #$0080
    tax
    lda.b map_wrap_width
    asl a
    sec
    sbc.b scratch_a
.L2:
    sec
    sbc.b work_i
    bmi .L5
    beq .L5
    lsr a
    cmp.w #$0004
    sep #$20
    bcc .L3
    lda.b work_g
    cmp.b #$03
    bcs .L3
    lda.b #$03
.L3:
    cpx.b #$80
    bcc .L4
    ora.b #$80
.L4:
    sta.b scratch_g
.L5:
    rep #$20
    ldx.b #$00
    lda.b work_o
    sec
    sbc.b scratch_o
    bpl .L6
    ldx.b #$80
    eor.w #$FFFF
    inc a
.L6:
    asl a
    cmp.b map_wrap_height
    bcc .L7
    sta.b scratch_a
    txa
    eor.w #$0080
    tax
    lda.b map_wrap_height
    asl a
    sec
    sbc.b scratch_a
.L7:
    sec
    sbc.b work_k
    bmi .L10
    beq .L10
    lsr a
    cmp.w #$0004
    sep #$20
    bcc .L8
    lda.b work_h
    cmp.b #$03
    bcs .L8
    lda.b #$03
.L8:
    cpx.b #$80
    bcc .L9
    ora.b #$80
.L9:
    sta.b scratch_h
.L10:
    sec
    rts
