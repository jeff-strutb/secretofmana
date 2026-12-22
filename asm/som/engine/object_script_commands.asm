; Animation: the commands between an animation's steps, and what follows on its end.

; @routine C0:F8B3 ObjectChooseDeed
; WHAT IT DOES: Lets an object choose what to do next, if it may.
; HOW: Not while $52, $FF, $F1 or bit 2 of $E8 is set, and not for a record with bit 7
; in its state. A hero must not be hidden or have bit 7 of $E191 set; while the party
; gathers (bit 7 of $4E) he only has bit 7 of $E067 and the rest of it cleared. Any other
; object must not have bit 7 of $E044 set or be the one at $3A. The choice is made by
; the object's script.
; WAITS: no.
; Entry: x the record's offset, y and v only handed on. Exit: x, y and v as the script
; leaves them, or as given; for a hero v is bit 6 of $4E once that was read.
    %at($C0F8B3, $C0F8B3)
ObjectChooseDeed:
    sep #$20
    lda.b logo_stage
    ora.b leave_state
    ora.b hold_marks
    bne .L3
    lda.b map_arrival_kind
    and.b #$04
    bne .L3
    lda.w object_state,x
    bmi .L3
    cpx.w #$0600
    bcs .L1
    lda.w object_hidden,x
    bne .L3
    lda.w actor_condition_now+1,x
    bmi .L3
    bit.b party_gathering
    bpl .L2
    stz.w object_walking,x
    bra .L3
.L1:
    lda.w object_place_flags,x
    bmi .L3
    cpx.b event_object
    beq .L3
.L2:
    jsl low(ObjectObeyScript)
.L3:
    rts

; @routine C0:F8EE ObjectAnimateNextDeed
; WHAT IT DOES: An animation is over: the object chooses its next deed and is animated anew.
; HOW: The choice is left out for a hero a player leads, for an object under an effect
; and for one whose last order is not carried out. $FF in the note of the running
; animation makes the next one start from its first step. The routine that called for
; the command is left for good, as the animation is done from its start.
; WAITS: no.
; Entry: x the record's offset, y and v only handed on. Exit: a, x, y, c and v as the
; animation leaves them.
    %at($C0F8EE, $C0F8EE)
ObjectAnimateNextDeed:
    sep #$20
    lda.b #$FF
    sta.w object_animated,x
    lda.w object_player,x
    ora.w object_effect,x
    bne .L1
    lda.w object_order_done,x
    bpl .L1
    jsr.w ObjectChooseDeed
.L1:
    rep #$20
    pla
    jmp.w ObjectAnimateBody

; @routine C0:F90B ObjectScriptCommand
; WHAT IT DOES: Carries out one command in an animation's script.
; HOW: $FF ends the script: back from steps somewhere else ($E05D); again from the start for
; deed $30 while an event runs; else the deed is over, after a blow the weapon recharges for
; 50 frames and half of what the agility lacks to 100 (unless shots are still under way),
; and the next deed is chosen. $FE holds the object while any of the ailments $7B lasts.
; $FB lets its shots fly. $FC holds it while bit 6 of its effect or one of the two lowest
; bits of its condition is set. $FD holds it under an effect; when that is the gathering of
; power the spell is let go and the script ends here. The rest are orders by length: below
; $B0 one byte, below $F0 two, below $F8 three, then four. After one of one byte the object
; may be gone; then nothing more is animated.
; WAITS: no.
; Entry: a the command, x the record's offset, y and v handed on, $00 the 24-bit pointer to
; the command. Exit: c set when the script goes on at $00; drop when the caller is to return
; at once, with all as it is left. a and y are what the command left there; for an object
; that stays at its command a is the return address that was pulled.
    %at($C0F90B, $C0F90B)
ObjectScriptCommand:
    cmp.b #$FF
    bne .L6
    lda.b #$00
    sta.w object_frame_time,x
    lda.w object_steps_away,x
    beq .L1
    stz.w object_steps_away,x
    rep #$20
    lda.w object_target,x
    sta.b scratch_a
    sec
    rts
.L1:
    lda.w object_deed,x
    beq ObjectAnimateNextDeed
    bpl .L3
    stz.w hero_charge_step,x
    stz.w hero_charge_level,x
.L2:
    lda.w object_missiles_fly,x
    bne .L4
    stz.w actor_charge,x
    lda.b #$64
    sec
    sbc.w actor_agility,x
    lsr a
    clc
    adc.b #$32
    sta.w object_recharge,x
    bra .L4
.L3:
    cmp.b #$20
    beq .L2
    cmp.b #$30
    bne .L4
    lda.b event_state
    bne .L5
.L4:
    stz.w object_deed,x
    stz.w object_animation,x
    stz.w object_forced_time,x
    stz.w object_event_waits,x
    stz.w object_speed_x,x
    stz.w object_speed_y,x
    stz.w object_rise,x
    brl ObjectAnimateNextDeed
.L5:
    rep #$20
    lda.w object_script_start,x
    sta.b scratch_a
    sec
    rts
.L6:
    cmp.b #$FE
    bne .L8
    lda.w actor_condition_now,x
    and.b #$7B
    bne .L10
.L7:
    rep #$20
    inc.b scratch_a
    sec
    rts
.L8:
    cmp.b #$FB
    bcc .L12
    bne .L9
    jsl low(ObjectShoot)
    bra .L7
.L9:
    cmp.b #$FC
    bne .L11
    lda.w object_effect,x
    and.b #$40
    bne .L10
    lda.w actor_condition_now,x
    and.b #$03
    bne .L10
    bra .L7
.L10:
    rep #$20
    lda.b scratch_a
    sta.w object_script_next,x
    pla
    rts
.L11:
    lda.w object_effect,x
    beq .L7
    cmp.b #$20
    bne .L10
    rep #$20
    lda.b scratch_a
    sta.w object_script_next,x
    pla
    jsl low(MagicSpellLetGo)
    rts
.L12:
    cmp.b #$B0
    bcs .L13
    jsl low(ObjectOrderShort)
    sep #$20
    lda.w object_state,x
    beq .L10
    sec
    rts
.L13:
    cmp.b #$F0
    bcs .L14
    jsl low(ObjectOrderPair)
    sec
    rts
.L14:
    cmp.b #$F8
    bcs .L15
    jsl low(ObjectOrderMiddle)
    sec
    rts
.L15:
    jsl low(ObjectOrderLong)
    sec
    rts
