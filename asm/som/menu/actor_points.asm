; Damage and healing: what a turn does to an actor's hit points and magic points.

; @routine C0:4004 StatusPointsSettle
; WHAT IT DOES: Works in what has been done to an actor's points since the last turn.
; HOW: Nothing happens while an act or a number is still waiting, in a special state or for the dead. Else
; the first of these that is there, one a turn: healing of hit points ($E1F3), damage ($E1F1), magic
; points given ($E1F6), magic points lost ($E1F5). At most 999 or 99 at a time. The amount is kept as the
; number to show, and the act that goes with it is chosen. Damage behind a wall wears the wall down and
; is not shown, but only if the attacker is an actor. An enemy or a character whose hit points reach 0
; goes to StatusActorDies.
; WAITS: as the sound code does.
; Entry: A's high byte, handed through, the actor record's offset, Y, handed through. Exit: A, of which
; only the high byte counts, X, the offset, and Y.
    %at($C04004, $C03F68)
StatusPointsSettle:
    lda.w actor_act,x
    bpl .L1
    lda.w actor_show_number,x
    bne .L1
    lda.w object_effect,x
    bit.b #$E0
    bne .L1
    lda.w actor_condition_now+1,x
    bpl .L2
.L1:
    rts
.L2:
    rep #$20
    lda.w actor_healing,x
    beq .L5
    lda.w #$03E7
    cmp.w actor_healing,x
    bcs .L3
    sta.w actor_healing,x
.L3:
    lda.w actor_healing,x
    clc
    adc.w object_hit_points,x
    cmp.w object_hit_points_most,x
    bcc .L4
    lda.w object_hit_points_most,x
.L4:
    sta.w object_hit_points,x
    lda.w actor_healing,x
    sta.w actor_number,x
    stz.w actor_healing,x
    sep #$20
    jsr.w StatusActHealed
    lda.b #$D8
    sta.w actor_show_number,x
    rts
.L5:
    rep #$20
    lda.w actor_damage,x
    bne .L6
    jmp.w .L13
.L6:
    lda.w #$03E7
    cmp.w actor_damage,x
    bcs .L7
    sta.w actor_damage,x
.L7:
    lda.w actor_magic,x
    bit.w #$1000
    beq .L10
    sep #$20
    lda.w actor_attacker,x
    bmi .L10
    lda.w actor_blow_sound,x
    pha
    lda.b #$2F
    sta.w actor_blow_sound,x
    jsr.w StatusSoundOfBlow
    pla
    sta.w actor_blow_sound,x
    rep #$20
    lda.w actor_wall_points,x
    sec
    sbc.w actor_damage,x
    bcs .L8
    lda.w #$0000
.L8:
    sta.w actor_wall_points,x
    bne .L9
    lda.w #$EFFF
    and.w actor_magic,x
    sta.w actor_magic,x
.L9:
    rep #$20
    stz.w actor_damage,x
    sep #$20
    rts
.L10:
    sep #$20
    jsr.w StatusSoundOfBlow
    rep #$20
    lda.w object_hit_points,x
    sec
    sbc.w actor_damage,x
    bcs .L11
    lda.w #$0000
.L11:
    sta.w object_hit_points,x
    bne .L12
    jsr.w StatusActorDies
.L12:
    rep #$20
    lda.w actor_damage,x
    sta.w actor_number,x
    sta.b blow_strength
    stz.w actor_damage,x
    sep #$20
    jsr.w StatusActStruck
    lda.b #$D0
    sta.w actor_show_number,x
    rts
.L13:
    sep #$20
    lda.w actor_magic_gain,x
    beq .L17
    lda.b #$63
    cmp.w actor_magic_gain,x
    bcs .L14
    sta.w actor_magic_gain,x
.L14:
    lda.w actor_magic_gain,x
    clc
    adc.w object_magic_points,x
    bcc .L15
    lda.b #$63
.L15:
    cmp.w object_magic_points_most,x
    bcc .L16
    lda.w object_magic_points_most,x
.L16:
    sta.w object_magic_points,x
    lda.w actor_magic_gain,x
    sta.w actor_number,x
    stz.w actor_number+1,x
    stz.w actor_magic_gain,x
    sep #$20
    jsr.w StatusActHealed
    lda.b #$E8
    sta.w actor_show_number,x
    rts
.L17:
    lda.w actor_magic_loss,x
    beq .L20
    lda.b #$63
    cmp.w actor_magic_loss,x
    bcs .L18
    sta.w actor_magic_loss,x
.L18:
    lda.w actor_magic_loss,x
    sta.b rules_scratch
    lda.w object_magic_points,x
    sec
    sbc.b rules_scratch
    bcs .L19
    lda.b #$00
.L19:
    sta.w object_magic_points,x
    lda.w actor_magic_loss,x
    sta.b blow_strength
    stz.b blow_strength+1
    sta.w actor_number,x
    stz.w actor_number+1,x
    stz.w actor_magic_loss,x
    jsr.w StatusActMagicLost
    lda.b #$E0
    sta.w actor_show_number,x
    rts
.L20:
    rts

; @routine C0:4157 StatusSoundOfBlow
; WHAT IT DOES: Plays the sound of the blow an actor has been dealt, from the side where it stands.
; HOW: The sound's number is in $E1AF; the side is the high half of the byte at $E020, 1 if that is 0.
; WAITS: as the sound code does.
; Entry: the actor record's offset. Exit: nothing.
    %at($C04157, $C040BB)
StatusSoundOfBlow:
    lda.b #$02
    sta.w sound_order
    lda.w actor_blow_sound,x
    sta.w sound_request_number
    lda.b #$0F
    sta.w sound_request_loudness
    lda.w object_screen_x,x
    and.b #$F0
    bne .L1
    inc a
.L1:
    sta.w sound_request_side
    jsl SoundOrderDoor
    rts
