; Records of objects: clearing one, finding a spare one and copying one.

; @routine C2:A2E8 ObjectClearRecord
; WHAT IT DOES: Clears what an object's record holds of movement, counts and marks.
; HOW: Goes through a list of words of the record; the last store sets $E030, the
; animation now running, to $FF, so that the next one counts as new.
; WAITS: no.
; Entry: the object's record. Exit: nothing.
    %at($C2A2E8, $C2A2E8)
ObjectClearRecord:
    rep #$20
    lda.w #$0000
    sta.w object_speed_x,x
    sta.w object_rise,x
    sta.w object_stun,x
    sta.w object_facing,x
    sta.w object_frame_time,x
    sta.w object_unread_word,x
    sta.w object_script_next,x
    sta.w object_script_start,x
    sta.w hero_charge_step,x
    sta.w object_deed,x
    sta.w hero_unread_number,x
    sta.w object_screen_x,x
    sta.w object_screen_y,x
    sta.w object_player,x
    sta.w object_detour_and_hits,x
    sta.w object_animated,x
    sta.w object_pace,x
    sta.w object_unread_byte,x
    sta.w object_forced_frame,x
    sta.w object_event_waits,x
    sta.w object_place_flags,x
    sta.w object_lift+1,x
    sta.w object_ground,x
    sta.w object_tile_calls,x
    sta.w object_tile,x
    sta.w object_near_marks,x
    sta.w object_gaps_first,x
    sta.w object_sides_first,x
    sta.w object_gaps_second+1,x
    sta.w object_gaps_third,x
    sta.w object_sides_third,x
    sta.w object_effect,x
    sta.w object_body_pieces,x
    sta.w palette_cycle_flags,x
    sta.w part_cycle_flags,x
    sta.w object_spell_waits,x
    lda.w #$00FF
    sta.w object_animated,x
    rtl

; @routine C2:A360 ObjectFindSpare
; WHAT IT DOES: Looks for a record another object can be put in.
; HOW: Only while bit 7 of $ED is set. Goes through the three records after the heroes,
; from the last. One is spare if it is not in use, or if its object, not the asking one,
; is more than 32 dots outside the screen.
; WAITS: no.
; Entry: a value nobody uses, the asking object's record, a value to hand on. Exit: the
; spare record, with true; or false. The third value is bit 6 of $ED before the first
; record is passed over, false after it.
    %at($C2A360, $C2A360)
ObjectFindSpare:
    clc
    bit.b map_has_fights
    bpl .L4
    ldy.w #$0A00
.L1:
    lda.w object_state,y
    beq .L5
    rep #$20
    stx.b scratch_a
    cpy.b scratch_a
    beq .L3
    lda.w object_screen_x,y
    cmp.w #$0120
    bcc .L2
    cmp.w #$FFE0
    bcc .L5
.L2:
    lda.w object_screen_y,y
    cmp.w #$0100
    bcc .L3
    cmp.w #$FFE0
    bcc .L5
.L3:
    tya
    sec
    sbc.w #$0200
    tay
    sep #$20
    cpy.w #$0600
    bcs .L1
.L4:
    rtl
.L5:
    sec
    rtl

; @routine C2:A39F ObjectCopyRecord
; WHAT IT DOES: Makes a second object like the first.
; HOW: Copies the record of 512 bytes except the places its pictures are sent to ($6C to
; $6F) and its tile words ($86 to $8B). Of the last byte left out the high half is
; copied, which is priority and flips. Then the copy's counts and colour movements are
; put to rest.
; WAITS: no.
; Entry: the object's record, the record of the copy. Exit: the record of the copy.
    %at($C2A39F, $C2A39F)
ObjectCopyRecord:
    rep #$20
    phx
    phy
    txa
    ora.w #$E000
    tax
    tya
    ora.w #$E000
    tay
    lda.w #$006B
    mvn $7E,$7E
    inx
    inx
    inx
    inx
    iny
    iny
    iny
    iny
    lda.w #$0015
    mvn $7E,$7E
    tya
    clc
    adc.w #$0006
    tay
    txa
    clc
    adc.w #$0006
    tax
    lda.w #$0173
    mvn $7E,$7E
    ply
    plx
    sep #$20
    lda.w object_body_tile+1,x
    and.b #$F0
    sta.b scratch_a
    lda.w object_body_tile+1,y
    and.b #$0F
    ora.b scratch_a
    sta.w object_body_tile+1,y
    lda.b #$FF
    sta.w object_animated,y
    tyx
    stz.w part_cycle_flags,x
    stz.w palette_cycle_flags,x
    stz.w object_body_pieces,x
    stz.w object_held_pieces,x
    stz.w object_deed,x
    stz.w object_stun,x
    stz.w object_order_done,x
    stz.w object_walk_length,x
    rtl
