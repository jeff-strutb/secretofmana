; What a press of A does for the heroes the players lead: starting to run.

; @routine C2:B665 PlayerRunAll
; WHAT IT DOES: Looks for each of the three players whether his hero is to run.
; HOW: A player whose byte is 0 or has bit 7 set is passed over. The bit of his character, 1, 2 or 4,
; gives the hero's record.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B665, $C2B665)
PlayerRunAll:
    rep #$10
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    lda.b player_hero_bits
    beq .L1
    bmi .L1
    and.b #$06
    xba
    lda.b #$00
    tax
    ldy.b pads_held
    sty.b scratch_b
    lda.b pads_pressed
    sta.b scratch_a
    jsr.w PlayerRunOne
    lda.b scratch_a
    sta.b pads_pressed
    ldy.b scratch_b
    sty.b pads_held
.L1:
    lda.b player_hero_bits+1
    beq .L2
    bmi .L2
    and.b #$06
    xba
    lda.b #$00
    tax
    ldy.b pads_held+2
    sty.b scratch_b
    lda.b pads_pressed+1
    sta.b scratch_a
    jsr.w PlayerRunOne
    lda.b scratch_a
    sta.b pads_pressed+1
    ldy.b scratch_b
    sty.b pads_held+2
.L2:
    lda.b player_hero_bits+2
    beq .L3
    bmi .L3
    and.b #$06
    xba
    lda.b #$00
    tax
    ldy.b pads_held+4
    sty.b scratch_b
    lda.b pads_pressed+2
    sta.b scratch_a
    jsr.w PlayerRunOne
    lda.b scratch_a
    sta.b pads_pressed+2
    ldy.b scratch_b
    sty.b pads_held+4
.L3:
    plb
    rtl

; @routine C2:B6CD PlayerRunOne
; WHAT IT DOES: Lets a hero run if A was pressed, and takes away the buttons it cannot obey now.
; HOW: A hero under one of the ailments $C160 of $E190 or under an effect keeps only the presses X and
; Select, and nothing held. One that recharges, acts or is stunned stops running and loses A. Otherwise a
; press of A is used up: a hero that has a speed keeps its directions and goes at 3 dots a frame, one that
; stands runs the way it faces.
; WAITS: no.
; Entry: the hero's record; the new presses in $00, what is held in $01 and $02. Exit: the same places.
    %at($C2B6CD, $C2B6CD)
PlayerRunOne:
    rep #$20
    lda.w actor_condition_now,x
    bit.w #$C160
    sep #$20
    bne .L6
    lda.w object_effect,x
    bne .L6
    lda.w object_recharge,x
    ora.w object_deed,x
    ora.w object_stun,x
    bne .L5
    lda.b #$80
    trb.b scratch_a
    beq .L4
    lda.w hero_charge_step,x
    ora.w hero_charge_level,x
    bne .L4
    lda.w hero_run_and_figure,x
    ora.b #$01
    sta.w hero_run_and_figure,x
    lda.b #$02
    sta.w object_animation,x
    lda.w object_speed_x,x
    beq .L1
    and.b #$80
    ora.b #$03
    sta.w object_speed_x,x
.L1:
    lda.w object_speed_y,x
    beq .L2
    and.b #$80
    ora.b #$03
    sta.w object_speed_y,x
.L2:
    ora.w object_speed_x,x
    bne .L7
    ldy.w #$8300
    lda.w object_facing,x
    beq .L3
    ldy.w #$0300
    dec a
    beq .L3
    ldy.w #$0003
    dec a
    beq .L3
    ldy.w #$0083
.L3:
    phy
    pla
    sta.w object_speed_x,x
    pla
    sta.w object_speed_y,x
.L4:
    rts
.L5:
    lda.w hero_run_and_figure,x
    and.b #$F0
    sta.w hero_run_and_figure,x
    lda.b #$80
    trb.b scratch_a
    lda.b #$80
    trb.b scratch_b
    rts
.L6:
    lda.b #$42
    eor.b #$FF
    trb.b scratch_a
    stz.b scratch_b
    stz.b scratch_c
.L7:
    rts
