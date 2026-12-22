; What the pads make the heroes do on a map: walking, striking, charging and talking.

; @routine C0:B710 ObjectSteerHero
; WHAT IT DOES: Turns one player's pad into the speed of his hero and into the
; marks for running.
; HOW: Right and down give 2, left and up $82. Without the B button the marks
; of L and R are dropped. A hero who is stunned or busy keeps what he had. When
; the A button asks for running, animation 2 lets nothing change; otherwise
; the running bit is dropped again, and if bit 0 of $E063 is set, or when a hero
; who ran stops, the recharge starts from 50 and half of what $E189 lacks to 100.
; WAITS: no.
; Entry: the pad's high byte in $10, its low byte in $12, the hero's bit in $11
; (used up). Exit: a the last value looked at: what holds the hero, the animation,
; or the speed across.
    %at($C0B710, $C0B710)
ObjectSteerHero:
    ldx.b #$00
    txy
    lda.b work_a
    and.b #$03
    beq .L1
    ldx.b #$02
    and.b #$01
    bne .L1
    ldx.b #$82
.L1:
    lda.b work_a
    and.b #$0C
    beq .L2
    ldy.b #$02
    and.b #$04
    bne .L2
    ldy.b #$82
.L2:
    bit.b work_a
    bmi .L3
    lda.b #$30
    trb.b work_c
.L3:
    tya
    xba
    txa
    rep #$10
    lsr.b work_b
    bcs .L5
    lsr.b work_b
    bcs .L4
    ldx.w #$0400
    bra .L6
.L4:
    ldx.w #$0200
    bra .L6
.L5:
    ldx.w #$0000
.L6:
    tay
    stz.w object_walking,x
    lda.w object_deed,x
    ora.w object_effect,x
    ora.w object_stun,x
    beq .L7
    rts
.L7:
    lda.b work_c
    bpl .L8
    sta.w hero_buttons,x
    lda.w object_animation,x
    cmp.b #$02
    beq .L12
    lda.b #$80
    trb.b work_c
    lda.w hero_run_and_figure,x
    lsr a
    bcc .L10
    bcs .L9
.L8:
    bit.w hero_buttons,x
    bpl .L11
.L9:
    lda.b #$64
    sec
    sbc.w actor_agility,x
    lsr a
    clc
    adc.b #$32
    sta.w object_recharge,x
.L10:
    lda.b work_c
.L11:
    sta.w hero_buttons,x
    rep #$20
    tya
    sta.w object_speed_x,x
.L12:
    rts

; @routine C0:B799 ObjectActOnButtons
; WHAT IT DOES: Lets each player's B button act, and charges the weapons of the
; heroes nobody leads.
; HOW: Nothing happens while $F1 is set, which is looked at after the call that
; comes first. A press is taken out of $CC to $CE and goes to talking and
; striking; without one, and only where there are fights, the button held or not
; decides between charging and letting go.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0B799, $C0B799)
ObjectActOnButtons:
    jsl low(PlayerRunAll)
    lda.b hold_marks
    beq .L1
    rts
.L1:
    sep #$30
    lda.b player_hero_bits
    beq .L4
    bmi .L4
    lda.b #$08
    trb.b pads_pressed
    beq .L2
    lda.b player_hero_bits
    jsr.w ObjectTalkOrStrike
    bra .L4
.L2:
    bit.b map_has_fights
    bpl .L4
    lda.b player_hero_bits
    bit.b pads_held+1
    bpl .L3
    jsr.w WeaponCharge
    bra .L4
.L3:
    jsr.w WeaponLetGo
.L4:
    sep #$30
    lda.b player_hero_bits+1
    beq .L7
    bmi .L7
    lda.b #$08
    trb.b pads_pressed+1
    beq .L5
    lda.b player_hero_bits+1
    jsr.w ObjectTalkOrStrike
    bra .L7
.L5:
    bit.b map_has_fights
    bpl .L7
    lda.b player_hero_bits+1
    bit.b pads_held+3
    bpl .L6
    jsr.w WeaponCharge
    bra .L7
.L6:
    jsr.w WeaponLetGo
.L7:
    sep #$30
    lda.b player_hero_bits+2
    beq .L10
    bmi .L10
    lda.b #$08
    trb.b pads_pressed+2
    beq .L8
    lda.b player_hero_bits+2
    jsr.w ObjectTalkOrStrike
    bra .L10
.L8:
    bit.b map_has_fights
    bpl .L10
    lda.b player_hero_bits+2
    bit.b pads_held+5
    bpl .L9
    jsr.w WeaponCharge
    bra .L10
.L9:
    jsr.w WeaponLetGo
.L10:
    sep #$20
    bit.b map_has_fights
    bpl .L13
    lda.l object_player
    bne .L11
    lda.l object_charges_alone
    beq .L11
    lda.b #$01
    jsr.w WeaponChargeUnled
.L11:
    lda.l girl_player
    bne .L12
    lda.l girl_charges_alone
    beq .L12
    lda.b #$02
    jsr.w WeaponChargeUnled
.L12:
    lda.l sprite_child_player
    bne .L13
    lda.l sprite_child_charges_alone
    beq .L13
    lda.b #$04
    jsr.w WeaponChargeUnled
.L13:
    rts

; @routine C0:B851 ObjectTalkOrStrike
; WHAT IT DOES: A press of the B button: the hero talks to whom he faces, or
; strikes where there are fights.
; HOW: Goes through the objects from the last one down, fewer where there are
; enemies and fewer still with a boss. One counts that has an event of kind 4, 5
; or 6 in $E03F, is near by the gaps it keeps for this hero, stands on the same
; plane and at about the same height, and is looked at. Kinds 4 and 5 turn to
; the hero; kind 6 must face him already. Both stand still and the event starts.
; While another event runs nobody is turned, and the search is over.
; WAITS: no.
; Entry: a the hero's bit, 1, 2 or 4. Exit: a the low byte the event, the stroke
; or the last look left.
    %at($C0B851, $C0B851)
ObjectTalkOrStrike:
    rep #$10
    sta.b work_c
    ldx.w #$0000
    lsr a
    bcs .L1
    ldx.w #$0200
    lsr a
    bcs .L1
    ldx.w #$0400
.L1:
    phx
    jsr.w WeaponRestoreParty
    sep #$20
    plx
    stx.b work_a
    ldy.w #$1600
    bit.b map_has_fights
    bpl .L2
    ldy.w #$0A00
    bit.b boss_flags
    bpl .L2
    ldy.w #$0800
.L2:
    phb
    lda.b #$7E
    pha
    plb
.L3:
    sep #$20
    lda.w object_state,y
    bne .L5
.L4:
    brl .L20
.L5:
    bmi .L4
    lda.w object_deed,y
    ora.w object_effect,y
    bne .L4
    lda.w object_place_kind,y
    bpl .L4
    lda.w object_event+1,y
    sta.b scratch_b
    and.b #$70
    cmp.b #$40
    bne .L6
    lda.b #$08
    bra .L8
.L6:
    cmp.b #$50
    beq .L7
    cmp.b #$60
    bne .L4
.L7:
    lda.b #$1C
.L8:
    sta.b scratch_c
    sta.b scratch_d
    lda.w object_facing,x
    cmp.b #$02
    bcs .L9
    lda.b #$01
    sta.b scratch_c
    bra .L10
.L9:
    lda.b #$03
    sta.b scratch_d
.L10:
    cpx.w #$0000
    beq .L12
    cpx.w #$0200
    beq .L11
    lda.w object_sides_third,y
    sta.b scratch_a
    rep #$20
    lda.w object_gaps_third,y
    bra .L13
.L11:
    lda.w object_sides_second,y
    sta.b scratch_a
    rep #$20
    lda.w object_gaps_second,y
    bra .L13
.L12:
    lda.w object_sides_first,y
    sta.b scratch_a
    rep #$20
    lda.w object_gaps_first,y
.L13:
    sep #$20
    cmp.b scratch_c
    bcs .L20
    xba
    cmp.b scratch_d
    bcs .L20
    lda.w object_plane,x
    eor.w object_plane,y
    bmi .L20
    and.b #$03
    cmp.b #$03
    beq .L20
    lda.w object_lift,x
    clc
    adc.w object_lift,y
    cmp.b #$04
    bcs .L20
    lda.b scratch_b
    and.b #$70
    cmp.b #$60
    bcc .L16
    lda.w object_facing,x
    cmp.b #$02
    bcc .L14
    eor.b #$80
    bra .L15
.L14:
    eor.b #$01
.L15:
    cmp.w object_facing,y
    bne .L20
    bra .L26
.L16:
    lda.w object_facing,x
    beq .L18
    cmp.b #$01
    beq .L19
    cmp.b #$02
    beq .L17
    bit.b scratch_a
    bvs .L20
    bvc .L23
.L17:
    bit.b scratch_a
    bvc .L20
    bvs .L23
.L18:
    bit.b scratch_a
    bmi .L20
    bpl .L23
.L19:
    bit.b scratch_a
    bmi .L23
.L20:
    rep #$20
    tya
    sec
    sbc.w #$0200
    tay
    cmp.w #$0600
    bcc .L21
    brl .L3
.L21:
    plb
    sep #$20
    bit.b map_has_fights
    bmi .L22
    rts
.L22:
    lda.b work_c
    brl WeaponStrikeByHero
.L23:
    lda.b event_state
    bne .L21
    lda.b #$00
    sta.w object_stun,y
    sta.w object_deed,y
    sta.w object_animation,y
    lda.w object_facing,x
    cmp.b #$02
    bcc .L24
    eor.b #$80
    bra .L25
.L24:
    eor.b #$01
.L25:
    sta.w object_facing,y
.L26:
    rep #$20
    sty.b event_object
    stx.b led_hero
    lda.w #$0000
    sta.w object_speed_x,x
    sta.w object_rise,x
    sta.w object_speed_x,y
    sta.w object_rise,y
    lda.w object_event,y
    and.w #$0FFF
    jsl low(EventStartFar)
    plb
    rts
