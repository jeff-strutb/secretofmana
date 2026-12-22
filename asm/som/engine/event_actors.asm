; Event orders for one hero or actor: joining and leaving, healing, walking, animations.

; @routine C1:ECA0 EventOrderJoin
; WHAT IT DOES: Event order $2B: a hero joins the party.
; HOW: The low digit of the byte behind the order is his number from 0. He is put where the event's
; actor stands, at rest, on the led hero's plane and turned towards him. Then his looks are loaded and
; the status line is made again.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C1ECA0, $C1ECA0)
EventOrderJoin:
    rep #$30
    ldy.b led_hero
    lda.b scratch_e
    and.w #$0F00
    asl a
    tax
    lda.w #$0001
    sta.w object_state,x
    ldy.b event_object
    lda.w object_x,y
    sta.w object_x,x
    lda.w object_y,y
    sta.w object_y,x
    lda.w #$0000
    sta.w object_speed_x,x
    sta.w object_rise,x
    ldy.b led_hero
    inc.b event_pointer
    inc.b event_pointer
    sep #$20
    lda.w object_plane,y
    sta.w object_plane,x
    lda.w object_priority,y
    sta.w object_priority,x
    lda.w object_tile,y
    sta.w object_tile,x
    lda.w object_facing,y
    cmp.b #$02
    bcc .L1
    eor.b #$80
    bra .L2
.L1:
    eor.b #$01
.L2:
    sta.w object_facing,x
    lda.b #$FF
    sta.w object_animated,x
    lda.w object_body_kind,x
    jsl ActorDoorScriptStart
    jmp.w ScreenHealthRebuildShown

; @routine C1:ED01 EventOrderLeave
; WHAT IT DOES: Event order $2C: a hero leaves the party.
; HOW: His record is put out of play. If a player led him, that player has no hero any more, and the
; far routine gives him one again. Then the status line is made again.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C1ED01, $C1ED01)
EventOrderLeave:
    rep #$30
    lda.b scratch_e
    and.w #$0F00
    asl a
    tax
    lda.w #$0080
    sta.w object_state,x
    inc.b event_pointer
    inc.b event_pointer
    sep #$20
    lda.w object_player,x
    beq .L2
    stz.w object_player,x
    and.b #$0F
    dec a
    cmp.b #$03
    bne .L1
    lda.b #$02
.L1:
    sep #$10
    tax
    lda.b #$00
    sta.b player_hero_bits,x
    jsl low(PartyJoinOrLeaveFar)
.L2:
    jmp.w ScreenHealthRebuildShown

; @routine C1:EDEF EventOrderHeal
; WHAT IT DOES: Event order $2F: gives heroes back their hit points or magic points, or cures them.
; HOW: Bits 6 and 7 of the byte behind the order say what: 0 hit points, bit 7 magic points, bit 6 alone
; the cure. The rest says who: 0 the led hero, 1 to 3 one hero, more all three.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EDEF, $C1EDEF)
EventOrderHeal:
    rep #$10
    ldy.b event_pointer
    iny
    iny
    sty.b event_pointer
    ldx.b led_hero
    lda.b scratch_f
    bmi .L3
    cmp.b #$40
    bcs .L7
    and.b #$3F
    beq .L1
    cmp.b #$04
    bcs .L2
    dec a
    asl a
    xba
    lda.b #$00
    tax
.L1:
    rep #$20
    lda.w object_hit_points_most,x
    sta.w object_hit_points,x
    bra .L6
.L2:
    rep #$20
    lda.w object_hit_points_most
    sta.w object_hit_points
    lda.w girl_hit_points_most
    sta.w girl_hit_points
    lda.w sprite_child_hit_points_most
    sta.w sprite_child_hit_points
    bra .L6
.L3:
    and.b #$7F
    beq .L4
    cmp.b #$04
    bcs .L5
    dec a
    asl a
    xba
    lda.b #$00
    tax
.L4:
    lda.w object_magic_points_most,x
    sta.w object_magic_points,x
    bra .L6
.L5:
    lda.w object_magic_points_most
    sta.w object_magic_points
    lda.w girl_magic_points_most
    sta.w girl_magic_points
    lda.w sprite_magic_points_most
    sta.w sprite_magic_points
.L6:
    brl EventRun
.L7:
    and.b #$3F
    beq .L8
    cmp.b #$04
    bcs .L9
    dec a
    asl a
    xba
    lda.b #$00
    tax
.L8:
    jsr.w EventCure
    brl EventRun
.L9:
    ldx.w #$0000
    jsr.w EventCure
    ldx.w #$0200
    jsr.w EventCure
    ldx.w #$0400
    jsr.w EventCure
    brl EventRun

; @routine C1:EE83 EventCure
; WHAT IT DOES: Cures one hero.
; HOW: Lets the routine for a thing that is used on somebody work with the number $FF.
; WAITS: as that routine does.
; Entry: x the hero's record, y and v handed through. Exit: y and v as that routine leaves them.
    %at($C1EE83, $C1EE83)
EventCure:
    sep #$20
    lda.b #$FF
    jsl low(ObjectTurnBefell)
    rts

; @routine C1:EEA9 EventOrderAnimate
; WHAT IT DOES: Event order $31: gives somebody an animation, for which the event can wait.
; HOW: Starts it and goes on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EEA9, $C1EEA9)
EventOrderAnimate:
    jsr.w EventStartAnimation
    brl EventRun

; @routine C1:EEAF EventStartAnimation
; WHAT IT DOES: Starts an animation of the led hero, of the event's actor or of an actor by number.
; HOW: Behind the order stand who (0, from $80 on, or a number from 1) and the animation. The actor is
; brought to rest, $1C of his record becomes $40, and $42 becomes 1 until he is done.
; WAITS: no.
; Entry: nothing. Exit: x the actor's record, y and v as the routine that brings him to rest leaves them.
    %at($C1EEAF, $C1EEAF)
EventStartAnimation:
    ldy.b #$02
    lda.b [event_pointer],y
    sta.b scratch_c
    rep #$30
    ldy.b event_pointer
    iny
    iny
    iny
    sty.b event_pointer
    ldx.b led_hero
    lda.b scratch_f
    and.w #$00FF
    beq .L1
    ldx.b event_object
    bit.w #$0080
    bne .L1
    dec a
    asl a
    xba
    tax
.L1:
    jsr.w ObjectBringToRest
    lda.b #$40
    sta.w object_deed,x
    lda.b scratch_c
    sta.w object_animation,x
    lda.b #$FF
    sta.w object_animated,x
    lda.b #$01
    sta.w object_event_waits,x
    rts

; @routine C1:EEEA EventOrderWalk
; WHAT IT DOES: Event order $32: lets somebody walk, or only turn.
; HOW: Behind the order stand who (0, from $80 on, or a number from 1) and a byte with the direction in
; its top two bits, up, down, right, left, and the number of frames. With no frames the actor turns
; without moving. Speeds are 2, with bit 7 for up and left. An actor who is no hero gets the walking
; animation too, or the standing one if he only turns; one with bit 5 or 6 of $71 set always the
; standing one, and with bit 6 he always faces up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EEEA, $C1EEEA)
EventOrderWalk:
    rep #$10
    ldy.w #$0002
    lda.b [event_pointer],y
    sta.b scratch_a
    ldy.b event_pointer
    iny
    iny
    iny
    sty.b event_pointer
    ldx.b led_hero
    lda.b scratch_f
    beq .L2
    bpl .L1
    ldx.b event_object
    bra .L2
.L1:
    dec a
    asl a
    xba
    lda.b #$00
    tax
.L2:
    stz.w object_deed,x
    stz.w object_slant,x
    lda.b #$FF
    sta.b scratch_b
    lda.b scratch_a
    and.b #$3F
    bne .L3
    stz.b scratch_b
    lda.b #$01
.L3:
    sta.w object_stun,x
    stz.w object_walking,x
    lda.b #$01
    sta.w object_event_waits,x
    lda.b scratch_a
    and.b #$C0
    beq .L5
    cmp.b #$40
    beq .L6
    cmp.b #$80
    beq .L4
    lda.b #$82
    and.b scratch_b
    sta.w object_speed_x,x
    lda.b #$00
    sta.w object_speed_y,x
    lda.b #$82
    sta.w object_facing,x
    cpx.w #$0600
    bcc .L11
    bra .L7
.L4:
    lda.b #$02
    and.b scratch_b
    sta.w object_speed_x,x
    lda.b #$00
    sta.w object_speed_y,x
    lda.b #$02
    sta.w object_facing,x
    cpx.w #$0600
    bcc .L11
    bra .L7
.L5:
    lda.b #$00
    sta.w object_speed_x,x
    lda.b #$82
    and.b scratch_b
    sta.w object_speed_y,x
    lda.b #$00
    sta.w object_facing,x
    cpx.w #$0600
    bcc .L11
    bra .L7
.L6:
    lda.b #$00
    sta.w object_speed_x,x
    lda.b #$02
    and.b scratch_b
    sta.w object_speed_y,x
    lda.b #$01
    sta.w object_facing,x
    cpx.w #$0600
    bcc .L11
.L7:
    lda.b #$FF
    sta.w object_animated,x
    lda.w object_body_traits,x
    and.b #$60
    beq .L9
    and.b #$40
    beq .L8
    stz.w object_facing,x
.L8:
    lda.b #$00
    bra .L10
.L9:
    lda.b #$01
    and.b scratch_b
.L10:
    sta.w object_animation,x
.L11:
    brl EventRun

; @routine C1:EFD1 EventOrderAnimateFree
; WHAT IT DOES: Event order $34: gives somebody an animation for which the event cannot wait.
; HOW: As the order $31, but with $30 in $1C of the record and nothing to wait for in $42.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EFD1, $C1EFD1)
EventOrderAnimateFree:
    jsr.w EventStartAnimation
    lda.b #$30
    sta.w object_deed,x
    stz.w object_event_waits,x
    brl EventRun

; @routine C1:EFDF EventOrderShowHealth
; WHAT IT DOES: Event order $35: shows the hit points as they are now.
; HOW: Writes the status line again and ends the event's turn.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C1EFDF, $C1EFDF)
EventOrderShowHealth:
    rep #$20
    inc.b event_pointer
    jsr.w ScreenHealthShow
    rts

; @routine C1:F010 EventOrderSetValue
; WHAT IT DOES: Event order $39: sets one of the values in somebody's record.
; HOW: Behind the order stand who (0, from $80 on, or a number from 1), the place in the second half of
; the record, and the value. The event's turn ends.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F010, $C1F010)
EventOrderSetValue:
    rep #$30
    ldy.w #$0002
    lda.b [event_pointer],y
    sta.b scratch_a
    lda.b event_pointer
    clc
    adc.w #$0004
    sta.b event_pointer
    ldx.b led_hero
    lda.b scratch_f
    and.w #$00FF
    beq .L1
    ldx.b event_object
    bit.w #$0080
    bne .L1
    dec a
    asl a
    xba
    tax
.L1:
    stx.b scratch_c
    lda.b scratch_a
    and.w #$00FF
    clc
    adc.w #$0100
    ora.b scratch_c
    tax
    sep #$20
    lda.b scratch_b
    sta.w object_state,x
    rts

; @routine C1:F04B EventOrderSetFrame
; WHAT IT DOES: Event order $3A: shows one fixed frame of somebody for a time.
; HOW: Behind the order stand who (0 the led hero, or a number from 1), the frame and the time. The
; event's turn ends.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F04B, $C1F04B)
EventOrderSetFrame:
    rep #$30
    ldy.w #$0002
    lda.b [event_pointer],y
    sta.b scratch_a
    lda.b event_pointer
    clc
    adc.w #$0004
    sta.b event_pointer
    ldx.b led_hero
    lda.b scratch_f
    and.w #$00FF
    beq .L1
    dec a
    asl a
    xba
    tax
.L1:
    lda.b scratch_a
    sta.w object_forced_frame,x
    rts
