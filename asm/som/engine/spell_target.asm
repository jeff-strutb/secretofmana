; A spell on its target: how it lands, what is put aside meanwhile, and the end.

; @routine C1:81F2 MagicTargetRestore
; WHAT IT DOES: The picture of a spell on its target is over: the spell takes effect and the target goes on
; where it was.
; HOW: The rule for a landing spell works it out from the caster in $E10C. With 1 in the low byte of
; $E118 a routine is called instead that does nothing. C1:CA4F sees to the cycles of the colours. Then what
; MagicTargetBegin put aside comes back: what the target was at, its speeds, its colours' cycle and the
; place its script was called from.
; WAITS: no.
; Entry: the target's record. Exit: the last word put back, the overflow flag as C1:CA4F leaves it.
    %at($C181F2, $C181F2)
MagicTargetRestore:
    phx
    phy
    tyx
    ldy.w object_spell_caster,x
    lda.w object_free_x,x
    cmp.b #$01
    bne .L1
    lda.w object_used_item,x
    jsl StatusDoorNothing
    bra .L2
.L1:
    jsl StatusDoorPairTouch
.L2:
    ply
    plx
    sep #$20
    jsr.w ObjectColoursRestOfY
    lda.w second_shot_x,y
    sta.w object_deed,y
    lda.w second_shot_x+1,y
    sta.w object_steps_away,y
    lda.b #$FF
    sta.w object_rise,y
    rep #$20
    lda.w object_part_cycle_kept,y
    sta.w part_cycle_flags,y
    lda.w second_shot_wait,y
    sta.w part_cycle_last,y
    lda.w third_shot_wait,y
    sta.w object_speed_x,y
    lda.w second_shot_heading,y
    sta.w object_rise,y
    lda.w second_shot_y,y
    sta.w object_target,y
    rts

; @routine C1:87C2 MagicTargetBegin
; WHAT IT DOES: Starts the picture of a spell on its target.
; HOW: $E108 is cleared. Nothing more with bit 7 of $F1 set or for the actor an event has in hand. Kind,
; spell and power, left at $E109 to $E10B when the spell landed, choose picture, colours, list of frames
; and script. What the target was at is put aside in $E122 to $E135, the target stops and is marked
; busy, and the effect's own place and speeds are cleared. Kind 7 becomes kind 0 with $FFC0 as its place, 64
; dots up.
; WAITS: no.
; Entry: the high byte of a, x, the target's record, carry and overflow. Exit: when nothing is begun the high
; byte of a, x and overflow as they came, the low byte of a the flag that stopped it ($F1 or $D0), and
; the carry set if a compare with a record found the actor in hand; else
; the last colour, the record, the place in the palettes, the carry set for kinds from 7 on.
    %at($C187C2, $C187C2)
MagicTargetBegin:
    sep #$20
    lda.b #$00
    sta.w object_used_item,y
    sta.w object_spell_waits,y
    lda.b hold_marks
    bmi .L2
    lda.b event_state
    beq .L3
    cpy.w #$0600
    bcc .L1
    cpy.b event_object
    bne .L3
    beq .L2
.L1:
    cpy.b led_hero
    bne .L3
.L2:
    rts
.L3:
    lda.w object_spell_kind,y
    sta.w shot_kind,y
    lda.w object_spell_power,y
    xba
    lda.w object_spell_number,y
    rep #$20
    pha
    tyx
    jsr.w EffectPictureOfSpell
    txy
    rep #$20
    pla
    jsr.w EffectSpellLook
    tax
    sep #$20
    lda.l spell_cast_script,x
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
    lda.l spell_look_target_script,x
    sta.w object_effect_script,y
    lda.l spell_look_frames,x
    sta.w object_held_list,y
    lda.w #$0000
    sta.w part_cycle_flags,y
    sta.w object_speed_x,y
    sta.w object_rise,y
    sta.w object_free_x,y
    sta.w object_free_y,y
    sta.w object_free_speed_x,y
    sta.w object_free_pause,y
    sep #$20
    lda.w shot_kind,y
    cmp.b #$07
    bne .L4
    lda.b #$00
    sta.w shot_kind,y
    lda.b #$C0
    sta.w object_free_y,y
    lda.b #$FF
    sta.w object_free_y+1,y
.L4:
    lda.w object_effect_colours,y
    tyx
    jmp.w EffectColoursLoad

; @routine C1:8D09 MagicSpellLandNext
; WHAT IT DOES: A spell that was thrown back lands on the one it was thrown at.
; HOW: MagicSpellLand with the target from A.
; WAITS: no.
; Entry: the new target, the caster's record. Exit: as MagicSpellLand.
    %at($C18D09, $C18D09)
MagicSpellLandNext:
    tay
    phx
    jsr.w MagicSpellLand
    rep #$10
    plx
    rts

; @routine C1:8D12 MagicSpellLand
; WHAT IT DOES: A spell reaches one of its targets.
; HOW: Enemies count only with bit 7 of $ED set, and a target has to be in play. The fighting rules say
; whether the spell is thrown back. If not, kind, spell and power go to $E109 to $E10B of the target and
; the caster to $E10C, and the picture starts at once if the target is under no effect, has a number over
; its head, or is under another spell, which is then ended early. Any other effect ends first; bit 7 of
; $E108 keeps the spell waiting till then.
; WAITS: no.
; Entry: the high byte of a, the caster's record, the target's. Exit: junk in a, y as it is left, the
; overflow flag. When the spell is thrown back a is the new target and the carry is set if the answer of the
; rules has bit 7; the carry is clear in all other cases.
    %at($C18D12, $C18D12)
MagicSpellLand:
    sep #$20
    bit.b map_has_fights
    bmi .L2
    cpy.w #$0600
    bcc .L2
.L1:
    clc
    rts
.L2:
    lda.w object_state,y
    beq .L1
    bmi .L1
    rep #$20
    lda.w object_chain_shown,x
    phx
    phy
    jsl StatusDoorPairExtra
    rep #$20
    and.w #$00FF
    beq .L3
    cmp.w #$0080
    txa
    ply
    plx
    rts
.L3:
    ply
    plx
    sep #$20
    lda.b #$80
    sta.w object_spell_waits,y
    lda.w object_cast_spell,x
    sta.w object_spell_number,y
    lda.w shot_kind,x
    sta.w object_spell_kind,y
    lda.w object_cast_power,x
    sta.w object_spell_power,y
    phx
    lda.w object_effect,y
    beq .L5
    cmp.b #$40
    beq .L5
    cmp.b #$C0
    bne .L4
    jsr.w MagicTargetRestore
    bra .L5
.L4:
    rep #$20
    pla
    sta.w object_spell_caster,y
    clc
    rts
.L5:
    rep #$20
    pla
    sta.w object_spell_caster,y
    jsr.w MagicTargetBegin
    clc
    rts

; @routine C1:8D80 MagicShotsMove
; WHAT IT DOES: One frame of a spell's shots; when the last has landed the caster is given back to himself.
; HOW: As long as one of the kinds at $E110, $E120 and $E130 is not 0 the shots move. After that the
; colours' cycle is stopped; if a spell waits for the caster himself its picture begins, else his weapon
; comes back. An enemy without bit 7 of $ED has none to come back.
; WAITS: no.
; Entry: the caster's record and y. Exit: y as it is left.
    %at($C18D80, $C18D80)
MagicShotsMove:
    lda.w shot_kind,x
    ora.w second_shot_kind,x
    ora.w third_shot_kind,x
    beq .L1
    bra MagicShotsFly
.L1:
    rep #$20
    sep #$20
    stz.w part_cycle_flags,x
    lda.w object_spell_waits,x
    bpl .L2
    txy
    jmp.w MagicTargetBegin
.L2:
    sep #$20
    stz.w object_effect,x
    cpx.w #$0600
    bcc MagicWeaponBack
    bit.b map_has_fights
    bpl MagicWeaponBackNothing

; @routine C1:8DAB MagicWeaponBack
; WHAT IT DOES: After an effect puts the picture and the colours of the held weapon back.
; HOW: C0:E9F4 opens the tiles out again. For an enemy with bit 7 of $5C set it is only marked.
; WAITS: no.
; Entry: the high byte of a, the object's record, y. Exit: junk in a, the record, y, carry and overflow as
; they are left; for a marked enemy the carry is set and the overflow flag is bit 6 of $5C.
    %at($C18DAB, $C18DAB)
MagicWeaponBack:
    sep #$20
    cpx.w #$0600
    bcc .L1
    bit.b boss_flags
    bmi MagicWeaponBackMark
.L1:
    jsl low(ObjectLoadLookFar)
    rep #$10
    ldx.b object_now

; @routine C1:8DBE MagicWeaponBackNothing
; WHAT IT DOES: Nothing: the shared end of the routines before it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C18DBE, $C18DBE)
MagicWeaponBackNothing:
    rts

; @routine C1:8DBF MagicWeaponBackMark
; WHAT IT DOES: Marks an enemy as done with its effect.
; HOW: 2 goes to $E001 of its record.
; WAITS: no.
; Entry: the enemy's record. Exit: that 2.
    %at($C18DBF, $C18DBF)
MagicWeaponBackMark:
    lda.b #$02
    sta.w object_effect_done,x
    rts
