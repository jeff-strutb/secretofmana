; An effect that begins on an actor: what the actor was at is put aside.

; @routine C2:B49C EffectBeginOnTarget
; WHAT IT DOES: Begins the effect of a thing that was used on an actor.
; HOW: The thing's row in the table at $D0:4157 gives the colours, the list of pictures and the script. The
; actor's act, colour cycles, target and speeds are kept in $E122 to $E135, from where they come back
; when the effect is over; then they are cleared, and the picture starts where the actor stands. 1 in $E118
; tells the end that this was a thing and no spell.
; WAITS: no.
; Entry: 16 times the number of the thing, the actor's record. Exit: nothing.
    %at($C2B49C, $C2B49C)
EffectBeginOnTarget:
    sep #$20
    lda.l item_effect_colours,x
    sta.w object_effect_colours,y
    lda.b #$C0
    sta.w object_effect,y
    lda.w object_deed,y
    sta.w second_shot_x,y
    lda.w object_steps_away,y
    sta.w second_shot_x+1,y
    lda.b #$40
    sta.w object_deed,y
    lda.b #$00
    sta.w object_held_motion,y
    sta.w object_steps_away,y
    sta.w object_frame_time,y
    sta.w object_new_frame,y
    sta.w object_held_shift,y
    sta.w object_held_pieces,y
    rep #$20
    lda.w part_cycle_flags,y
    sta.w object_part_cycle_kept,y
    lda.w part_cycle_last,y
    sta.w second_shot_wait,y
    lda.w object_target,y
    sta.w second_shot_y,y
    lda.w object_speed_x,y
    sta.w third_shot_wait,y
    lda.w object_rise,y
    sta.w second_shot_heading,y
    lda.l item_effect_script,x
    sta.w object_effect_script,y
    lda.l item_effect_frames,x
    sta.w object_held_list,y
    lda.w #$0000
    sta.w part_cycle_flags,y
    sta.w object_speed_x,y
    sta.w object_rise,y
    sta.w object_free_y,y
    sta.w object_free_speed_x,y
    sta.w object_free_pause,y
    inc a
    sta.w object_free_x,y
    rtl
