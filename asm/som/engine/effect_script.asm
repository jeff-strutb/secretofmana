; The scripts of held things and effects: which frame is shown and for how long.

; @routine C1:818F EffectScriptStep
; WHAT IT DOES: One frame of the script of the effect an object is under.
; HOW: The kind is in the top three bits of $E060: $80 a hero casting, $E0 shots on their way, $C0 a
; spell on its target. Others have no script.
; WAITS: as the spell rule does that a finished script calls.
; Entry: the effect's byte in the low half of a, the object's record, y. Exit: those as they are left.
    %at($C1818F, $C1818F)
EffectScriptStep:
    sep #$20
    stz.w object_new_frame,x
    and.b #$E0
    cmp.b #$80
    bne .L1
    jsr.w EffectScriptCasting
    rtl
.L1:
    cmp.b #$E0
    bne .L2
    jsr.w EffectScriptShots
    rtl
.L2:
    cmp.b #$C0
    bne .L3
    jsr.w EffectScriptOnTarget
    rtl
.L3:
    rtl

; @routine C1:81AF EffectScriptOnTarget
; WHAT IT DOES: One frame of a spell on its target; when its script is over the spell takes effect and the
; target is given back to itself.
; HOW: Kind 5 stands still while $E114 is not 0. At the end the effect is cleared, the rule for the spell
; is called, the target's speeds, state and scripts are put back and so is its weapon. $E121 with 6 in it
; sends the party through the kept door, if there is one, and clears $E0.
; WAITS: as C1:E76D does.
; Entry: the high byte of a, the target's record, y. Exit: those as they are left.
    %at($C181AF, $C181AF)
EffectScriptOnTarget:
    lda.w shot_kind,x
    cmp.b #$05
    bne .L1
    lda.w object_held_motion,x
    beq .L1
    rts
.L1:
    jsr.w EffectScriptFrame
    bcs .L2
    rts
.L2:
    sep #$20
    lda.w object_used_item,x
    pha
    stz.w object_effect,x
    stz.w object_new_frame,x
    stz.w object_held_pieces,x
    txy
    jsr.w MagicTargetRestore
    jsr.w MagicWeaponBack
    sep #$20
    pla
    cmp.b #$06
    bne .L4
    rep #$20
    lda.w door_kept
    beq .L3
    ora.w #$0800
    jsl low(EventStartFar)
.L3:
    sep #$20
    stz.b leave_way_and_facing
.L4:
    rts

; @routine C1:8245 EffectScriptCasting
; WHAT IT DOES: One frame of a hero's casting; when the script is over the spell sets out.
; HOW: EffectScriptFrame, and at the end MagicSpellRelease.
; WAITS: no.
; Entry: the high byte of a, the caster's record, y. Exit: those as they are left.
    %at($C18245, $C18245)
EffectScriptCasting:
    jsr.w EffectScriptFrame
    bcs .L1
    rts
.L1:
    jmp.w MagicSpellRelease

; @routine C1:824E EffectScriptShots
; WHAT IT DOES: One frame of the pictures of a spell's shots on their way.
; HOW: A script that has ended starts over at once; the first and the second script address ($E0FC and
; $E0FE) serve that. The shots of kind 4 move here, by the frames: a start of the script sets their points
; anew, and each frame turns them on.
; WAITS: as MagicTrailTurn does.
; Entry: the high byte of a, the caster's record, y. Exit: a and y as they are left.
    %at($C1824E, $C1824E)
EffectScriptShots:
    jsr.w EffectScriptFrame
    bcs .L2
    lda.w shot_kind,x
    cmp.b #$04
    bne .L1
    brl MagicTrailTurn
.L1:
    rts
.L2:
    rep #$20
    lda.w object_effect_script_start,x
    sta.w object_effect_script,x
    sep #$20
    lda.w shot_kind,x
    cmp.b #$04
    bne EffectScriptShots
    jsr.w MagicTrailAim
    sep #$20
    bra EffectScriptShots

; @routine C1:8276 EffectScriptFrame
; WHAT IT DOES: Counts the current frame's time down and takes the next frame from the script.
; HOW: The script is in bank $D1. Bytes from $80 on are orders and are carried out first, as many as
; there are. A frame has two bytes: time in the low three bits (4 and more count as 0) and the two that
; turn the picture over, then the frame's number, $FF for no picture. A spell on its target moves only for
; one frame of its script: its speeds, which the orders have set, are taken over into the effect's own
; and cleared. Coming here means that something new is to be drawn, which $E00C says.
; WAITS: no.
; Entry: the high byte of a, the object's record, y. Exit: junk in a, y as the orders leave it; the carry
; is set when the script is over.
    %at($C18276, $C18276)
EffectScriptFrame:
    lda.b #$D1
    sta.b scratch_c
    lda.w object_frame_time,x
    beq .L1
    dec a
    sta.w object_frame_time,x
    clc
    rts
.L1:
    rep #$20
    lda.w object_effect_script,x
    sta.b scratch_a
.L2:
    sep #$20
    lda.b [scratch_a]
    bpl .L3
    jsr.w EffectScriptOrder
    bcs .L2
.L3:
    sep #$20
    lda.w object_effect,x
    cmp.b #$C0
    bne .L4
    rep #$20
    lda.w object_speed_x,x
    sta.w object_free_speed_x,x
    lda.w object_pace,x
    sta.w object_free_pause,x
    stz.w object_speed_x,x
    stz.w object_pace,x
.L4:
    rep #$20
    lda.b scratch_a
    inc a
    inc a
    sta.w object_effect_script,x
    sep #$20
    inc.w object_new_frame,x
    rep #$20
    lda.b [scratch_a]
    sep #$20
    pha
    asl a
    sta.w object_flags,x
    pla
    and.b #$07
    cmp.b #$04
    bcc .L5
    lda.b #$00
.L5:
    sta.w object_frame_time,x
    xba
    cmp.b #$FF
    beq .L6
    rep #$20
    and.w #$00FF
    asl a
    sta.w object_frame_offset,x
    sep #$20
    stz.w object_held_shift,x
    clc
    rts
.L6:
    stz.w object_new_frame,x
    stz.w object_held_pieces,x
    clc
    rts

; @routine C1:82F6 EffectScriptOver
; WHAT IT DOES: Ends the work on a script that is over, past the routine that was at it.
; HOW: The original pulls that routine's return address into Y and returns with the carry set, so that
; the one before it goes on.
; WAITS: no.
; Entry: the address that was pulled. Exit: its low byte in y, the carry set.
    %at($C182F6, $C182F6)
EffectScriptOver:
    ply
    sec
    rts

; @routine C1:82F9 EffectScriptOrder
; WHAT IT DOES: Carries out one order of an effect's script.
; HOW: $FF ends the script, or goes back to where a part of it was called from: $E05D says so and $E05E
; has the place. Orders below $B0 have one byte, below $F0 two, below $F8 three, the others four; each
; group has its routine, which moves the script's address at $00 on.
; WAITS: no.
; Entry: the order, the object's record, y; the script's address at $00. Exit: y as it is left, the carry
; set; drop when the script is over and the caller's caller goes on.
    %at($C182F9, $C182F9)
EffectScriptOrder:
    cmp.b #$FF
    bne .L2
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
    brl EffectScriptOver
.L2:
    cmp.b #$B0
    bcs .L3
    jsl low(ObjectOrderShort)
    sec
    rts
.L3:
    cmp.b #$F0
    bcs .L4
    jsl low(ObjectOrderPair)
    sec
    rts
.L4:
    cmp.b #$F8
    bcs .L5
    jsl low(ObjectOrderMiddle)
    sec
    rts
.L5:
    jsl low(ObjectOrderLong)
    sec
    rts
