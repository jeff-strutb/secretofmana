; Which hero a player goes over to when he changes.

; @routine C2:A943 ObjectFindOtherHero
; WHAT IT DOES: Finds the hero a player can take instead of his own.
; HOW: Asks for both others whether they are free. If both are, they take turns by a bit
; that is turned over each time.
; WAITS: no.
; Entry: the player, 0 to 2. Exit: the record of the other hero, that of his own, false;
; or, if none is free, the record asked last, his own, and true.
    %at($C2A943, $C2A943)
ObjectFindOtherHero:
    lda.b player_hero_bits,x
    and.b #$06
    xba
    lda.b #$00
    rep #$10
    tay
    cpy.w #$0000
    beq .L7
    cpy.w #$0200
    beq .L3
    stz.b scratch_a
    ldx.w #$0000
    jsr.w ObjectHeroIsTaken
    bcs .L1
    inc.b scratch_a
.L1:
    ldx.w #$0200
    jsr.w ObjectHeroIsTaken
    bcs .L2
    inc.b scratch_a
    inc.b scratch_a
.L2:
    lda.b scratch_a
    beq .L6
    cmp.b #$01
    beq .L12
    cmp.b #$02
    beq .L11
    lda.b hero_change_turn
    eor.b #$01
    sta.b hero_change_turn
    lsr a
    bcs .L12
    bcc .L11
.L3:
    stz.b scratch_a
    ldx.w #$0000
    jsr.w ObjectHeroIsTaken
    bcs .L4
    inc.b scratch_a
.L4:
    ldx.w #$0400
    jsr.w ObjectHeroIsTaken
    bcs .L5
    inc.b scratch_a
    inc.b scratch_a
.L5:
    lda.b scratch_a
    beq .L6
    cmp.b #$01
    beq .L12
    cmp.b #$02
    beq .L10
    lda.b hero_change_turn
    eor.b #$01
    sta.b hero_change_turn
    lsr a
    bcs .L12
    bcc .L10
.L6:
    sec
    rtl
.L7:
    stz.b scratch_a
    ldx.w #$0200
    jsr.w ObjectHeroIsTaken
    bcs .L8
    inc.b scratch_a
.L8:
    ldx.w #$0400
    jsr.w ObjectHeroIsTaken
    bcs .L9
    inc.b scratch_a
    inc.b scratch_a
.L9:
    lda.b scratch_a
    beq .L6
    cmp.b #$01
    beq .L11
    cmp.b #$02
    beq .L10
    lda.b hero_change_turn
    eor.b #$01
    sta.b hero_change_turn
    lsr a
    bcs .L11
.L10:
    lda.b #$04
    bra .L13
.L11:
    lda.b #$02
    bra .L13
.L12:
    lda.b #$00
.L13:
    xba
    lda.b #$00
    tax
    clc
    rtl

; @routine C2:A9F4 ObjectHeroIsTaken
; WHAT IT DOES: Tells if a player cannot take a hero.
; HOW: He has to be in play, led by nobody, with $E08C at 0, and without the ailments
; $C160.
; WAITS: no.
; Entry: the hero's record. Exit: true if he cannot be taken.
    %at($C2A9F4, $C2A9F4)
ObjectHeroIsTaken:
    lda.l object_state,x
    beq .L1
    bmi .L1
    lda.l object_player,x
    ora.l object_player_waits,x
    bne .L1
    rep #$20
    lda.l actor_condition_now,x
    bit.w #$C160
    sep #$20
    bne .L1
    clc
    rts
.L1:
    sec
    rts
