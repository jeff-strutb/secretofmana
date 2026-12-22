; Whom an actor attacks, and with which of its attacks.

; @routine C1:E40E ObjectChooseAttack
; WHAT IT DOES: Chooses the animation with which an actor attacks his target.
; HOW: The target and a class of distance, 0 to 3, come from the search. They make a row number: 144 for
; each class, plus 16 for each step of the charge, plus 4 to 12 for certain ailments of a target that is
; in play, plus bit 1 of the target's $1B1, plus the lowest bit of the frame counter, which is the
; chance in it. The row gives a column out of a table, and the column the animation out of 40 for a
; hero's shape or 32 for an enemy's kind (the upper 16 of the 32 rows on with bit 7 of $1E4).
; WAITS: no.
; Entry: x the actor's record; c the target is known already. Exit: a the animation, x and y the
; actor's record, v clear. $05E of the record has the target.
    %at($C1E40E, $C1E40E)
ObjectChooseAttack:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    jsr.w ObjectChooseTarget
    sta.l WRMPYA
    lda.b #$90
    sta.l WRMPYB
    lda.w actor_charge,x
    asl a
    asl a
    asl a
    asl a
    sta.b scratch_a
    stz.b scratch_b
    lda.w object_state,y
    beq .L5
    bmi .L5
    lda.w actor_condition_now,y
    bit.b #$01
    beq .L1
    lda.b #$01
    bra .L3
.L1:
    bit.b #$02
    beq .L2
    lda.b #$02
    bra .L3
.L2:
    bit.b #$10
    beq .L4
    lda.b #$03
.L3:
    asl a
    asl a
    ora.b scratch_a
    sta.b scratch_a
.L4:
    lda.w actor_shields,y
    and.b #$02
    ora.b scratch_a
    sta.b scratch_a
.L5:
    lda.b frame_counter
    and.b #$01
    ora.b scratch_a
    sta.b scratch_a
    rep #$20
    tya
    sta.w object_target,x
    lda.l RDMPYL
    clc
    adc.b scratch_a
    txy
    tax
    sep #$20
    cpy.w #$0600
    bcc .L7
    lda.w object_body_kind,y
    sta.l WRMPYA
    lda.b #$20
    sta.l WRMPYB
    lda.w actor_weapon_in_hand+1,y
    asl a
    lda.l enemy_attack_columns,x
    rep #$20
    and.w #$00FF
    bcc .L6
    clc
    adc.w #$0010
.L6:
    adc.l RDMPYL
    tax
    sep #$20
    lda.l enemy_attacks,x
    bra .L8
.L7:
    lda.w object_shape,y
    sta.l WRMPYA
    lda.b #$28
    sta.l WRMPYB
    lda.l hero_attack_columns,x
    rep #$20
    and.w #$00FF
    clc
    adc.l RDMPYL
    tax
    sep #$20
    lda.l hero_attacks,x
.L8:
    tyx
    plb
    rtl

; @routine C1:E4CC ObjectChooseTarget
; WHAT IT DOES: Finds the actor to attack, and how far off he is in four classes.
; HOW: With c set the target is the actor whose number is in $1AC of the record. The distances between a
; hero and an enemy are kept in the enemy's record, a pair for each hero from $50. With c clear the
; nearest of the three on the other side is taken. Two faults of the original: when the third is
; nearest, the distance handed back is that of the one he was compared with last; and an enemy reads the
; distances to the second and third hero one and two records after his own.
; WAITS: no.
; Entry: x the actor's record, c the target is known. Exit: a the distance in sixteens, at most 3; y the
; target's record.
    %at($C1E4CC, $C1E4CC)
ObjectChooseTarget:
    bcc .L8
    lda.w object_target_number,x
    rep #$20
    xba
    and.w #$0F00
    asl a
    tay
    cpx.w #$0600
    bcs .L3
    cpx.w #$0000
    bne .L1
    lda.w object_gaps_first,y
    bra .L6
.L1:
    cpx.w #$0200
    bne .L2
    lda.w object_gaps_second,y
    bra .L6
.L2:
    lda.w object_gaps_third,y
    bra .L6
.L3:
    cpy.w #$0000
    bne .L4
    lda.w object_gaps_first,x
    bra .L6
.L4:
    cpy.w #$0200
    bne .L5
    lda.w object_gaps_second,x
    bra .L6
.L5:
    lda.w object_gaps_third,x
.L6:
    sep #$20
    sta.b scratch_a
    xba
    cmp.b scratch_a
    bcs .L7
    xba
.L7:
    brl .L30
.L8:
    cpx.w #$0600
    bcc .L9
    brl .L20
.L9:
    ldy.w #$0050
    cpx.w #$0000
    beq .L10
    ldy.w #$0053
    cpx.w #$0200
    beq .L10
    ldy.w #$0056
.L10:
    lda.b #$FD
    sta.b scratch_a
    lda.w first_enemy_state
    beq .L12
    bmi .L12
    lda.w first_enemy_state,y
    cmp.w first_enemy_effect_done,y
    bcs .L11
    lda.w first_enemy_effect_done,y
.L11:
    sta.b scratch_a
.L12:
    lda.b #$FE
    sta.b scratch_b
    bit.b boss_flags
    bmi .L14
    lda.w object_count_or_ground
    beq .L14
    bmi .L14
    lda.w object_count_or_ground,y
    cmp.w object_count_or_ground+1,y
    bcs .L13
    lda.w object_count_or_ground+1,y
.L13:
    sta.b scratch_b
.L14:
    lda.b #$FF
    sta.b scratch_c
    bit.b boss_flags
    bmi .L16
    lda.w third_enemy_state
    beq .L16
    bmi .L16
    lda.w third_enemy_state,y
    cmp.w object_count_or_ground+513,y
    bcs .L15
    lda.w object_count_or_ground+513,y
.L15:
    sta.b scratch_c
.L16:
    lda.b scratch_a
    cmp.b scratch_b
    bcc .L17
    lda.b scratch_b
    cmp.b scratch_c
    bcs .L18
    ldy.w #$0800
    bra .L30
.L17:
    cmp.b scratch_c
    bcc .L19
.L18:
    ldy.w #$0A00
    bra .L30
.L19:
    ldy.w #$0600
    bra .L30
.L20:
    lda.b #$FD
    sta.b scratch_a
    lda.w object_state
    beq .L22
    bmi .L22
    lda.w object_gaps_first,x
    cmp.w object_gaps_first+1,x
    bcs .L21
    lda.w object_gaps_first+1,x
.L21:
    sta.b scratch_a
.L22:
    lda.b #$FE
    sta.b scratch_b
    bit.b boss_flags
    bmi .L24
    lda.w girl_state
    beq .L24
    bmi .L24
    lda.w girl_gaps_second,x
    cmp.w girl_gaps_second+1,x
    bcs .L23
    lda.w girl_gaps_second+1,x
.L23:
    sta.b scratch_b
.L24:
    lda.b #$FF
    sta.b scratch_c
    bit.b boss_flags
    bmi .L26
    lda.w sprite_child_state
    beq .L26
    bmi .L26
    lda.w sprite_child_gaps_third,x
    cmp.w sprite_child_gaps_third+1,x
    bcs .L25
    lda.w sprite_child_gaps_third+1,x
.L25:
    sta.b scratch_c
.L26:
    lda.b scratch_a
    cmp.b scratch_b
    bcc .L27
    lda.b scratch_b
    cmp.b scratch_c
    bcs .L28
    ldy.w #$0200
    bra .L30
.L27:
    cmp.b scratch_c
    bcc .L29
.L28:
    ldy.w #$0400
    bra .L30
.L29:
    ldy.w #$0000
.L30:
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$04
    bcc .L31
    lda.b #$03
.L31:
    rts
