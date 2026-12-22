; Casting a spell: gathering power, letting it go, and what then flies or lands.

; @routine C1:8707 MagicSpellLetGo
; WHAT IT DOES: The gathering of power is over and the spell is let go.
; HOW: With bit 7 of $F1 set the effect is dropped. An enemy's spell sets out at once. A hero first has
; the casting picture before him: its script is the first word of the spell's record, its tiles, colours
; and list of frames come from one of eight entries at $D0:2A80, chosen by the low bits of $E177. The
; first two heroes' records take the low half of the entry's first byte as the row of colours, the third
; the high half; the second byte is the number of the picture.
; WAITS: no.
; Entry: a, the caster's record, y, the carry. Exit: the record, a, y, carry and overflow as they are left;
; a, y and carry as given when the effect is dropped.
    %at($C18707, $C18707)
MagicSpellLetGo:
    sep #$20
    stz.w object_frame_time,x
    stz.w object_held_shift,x
    stz.w object_held_pieces,x
    bit.b hold_marks
    bpl .L1
    stz.w object_effect,x
    rtl
.L1:
    cpx.w #$0600
    bcc .L2
    jsr.w MagicSpellRelease
    rtl
.L2:
    stx.b object_now
    jsr.w MagicPlaceBeforeCaster
    sep #$20
    lda.b #$80
    sta.w object_effect,x
    lda.w object_cast_spell,x
    txy
    rep #$20
    and.w #$007F
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    rep #$20
    lda.l spell_cast_script,x
    sta.w object_effect_script,y
    lda.w actor_spell_spirit,y
    and.w #$0007
    asl a
    asl a
    tax
    lda.l casting_looks+2,x
    sta.w object_held_list,y
    lda.l casting_looks,x
    sta.b scratch_a
    sep #$20
    cpy.w #$0400
    bcc .L3
    lsr a
    lsr a
    lsr a
    lsr a
.L3:
    ora.b #$F0
    sta.w object_effect_colours,y
    tyx
    rep #$20
    jsr.w EffectPictureCast
    rtl

; @routine C1:8775 MagicSpellRelease
; WHAT IT DOES: Sends a spell from its caster to its targets.
; HOW: Prepares up to three shots. If the kind of spell has no flight it goes to the targets straight
; away; else the picture is opened out and colours, list of frames and script are set from the spell's
; look, and the effect becomes shots on their way.
; WAITS: no.
; Entry: the caster's record. Exit: junk in a, the record, y, carry and overflow as they are left.
    %at($C18775, $C18775)
MagicSpellRelease:
    stx.b object_now
    sep #$20
    stz.w object_frame_time,x
    stz.w object_held_pieces,x
    jsr.w MagicShotsPrepare
    bcs .L1
    jmp.w MagicSpellWithoutFlight
.L1:
    sep #$20
    lda.w object_cast_power,x
    xba
    lda.w object_cast_spell,x
    jsr.w EffectPictureOfSpell
    jsr.w EffectSpellLookOf
    txy
    tax
    sep #$20
    lda.l spell_cast_script,x
    sta.w object_effect_colours,y
    lda.b #$E0
    sta.w object_effect,y
    rep #$20
    lda.l spell_look_frames,x
    sta.w object_held_list,y
    lda.l spell_look_flight_script,x
    sta.w object_effect_script,y
    sta.w object_effect_script_start,y
    sep #$20
    lda.w object_effect_colours,y
    tyx
    jmp.w EffectColoursLoad

; @routine C1:8898 MagicPlaceBeforeCaster
; WHAT IT DOES: Puts the effect 24 dots before a caster, whichever way he faces.
; HOW: By $E010: 0 up, 1 down, bit 7 left, else right. The other direction is cleared.
; WAITS: no.
; Entry: the caster's record. Exit: the distance.
    %at($C18898, $C18898)
MagicPlaceBeforeCaster:
    sep #$20
    lda.b #$00
    xba
    lda.w object_facing,x
    rep #$20
    beq .L4
    bmi .L1
    dec a
    beq .L3
    lda.w #$0018
    bra .L2
.L1:
    lda.w #$FFE8
.L2:
    sta.w object_free_x,x
    stz.w object_free_y,x
    rts
.L3:
    lda.w #$0018
    bra .L5
.L4:
    lda.w #$FFE8
.L5:
    sta.w object_free_y,x
    stz.w object_free_x,x
    rts

; @routine C1:88C7 MagicSpellGather
; WHAT IT DOES: An actor starts to gather power for its spell.
; HOW: Not with bit 7 of $F1 set, not for the led hero during an event, not for one out of play and not
; for one under another effect. $E111 becomes the power, with bit 7 when there is a second or a third
; target. A hero stops, goes into the common animation $14 and gets the picture for gathering; an
; enemy only has the place of its effect set.
; WAITS: no.
; Entry: a, the caster's record, y. Exit: when nothing is begun a as it came with bit 7 of $F1 set, else
; its low byte the last one looked at; when something is, the last value worked on. The record, y as it is
; left, the overflow flag: bit 6 of $F1, or as the unpacker leaves it.
    %at($C188C7, $C188C7)
MagicSpellGather:
    sep #$20
    stx.b object_now
    bit.b hold_marks
    bmi .L2
    lda.b event_state
    beq .L1
    cpx.b led_hero
    beq .L2
.L1:
    lda.w object_state,x
    beq .L2
    bmi .L2
    lda.w object_effect,x
    beq .L3
.L2:
    rts
.L3:
    stz.w object_cast_power,x
    lda.w actor_spell_targets+1,x
    ora.w actor_spell_targets+2,x
    and.b #$07
    beq .L4
    lda.b #$80
    sta.w object_cast_power,x
.L4:
    lda.w actor_spell_level,x
    and.b #$0F
    ora.w object_cast_power,x
    sta.w object_cast_power,x
    stz.w object_spell_waits,x
    cpx.w #$0600
    bcc .L5
    jsr.w MagicPlaceBeforeCaster
    sep #$20
    lda.b #$20
    sta.w object_effect,x
    rep #$10
    ldx.b object_now
    rts
.L5:
    sep #$20
    lda.b #$CE
    cpx.w #$0400
    bcc .L6
    inc a
.L6:
    sta.w object_effect_colours,x
    lda.b #$40
    sta.w object_deed,x
    lda.b #$FF
    sta.w object_animated,x
    lda.b #$94
    sta.w object_animation,x
    stz.w object_speed_x,x
    stz.w object_speed_y,x
    stz.w object_rise,x
    lda.b #$20
    sta.w object_effect,x
    jsr.w EffectPictureGather
    jsr.w EffectColoursOfEffect
    rep #$10
    ldx.b object_now
    rts

; @routine C1:8B82 MagicShotsPrepare
; WHAT IT DOES: Prepares the up to three shots of a spell in the caster's record.
; HOW: The shots' records are at $E110, $E120 and $E130: 0 kind, 2 heading, 3 speed, 4 frames to wait, 5
; top speed, 6 target, 8 and $0A place. They start about the place before the caster. The
; second and the third target are the first when they are missing. Power 8 sets bit 6 of $F1, which
; stops all others. Kind 0 and those over 4 have no flight; there a target that comes twice is
; dropped. Kind 4 is prepared in MagicTrailPrepare. For kinds 1 to 3 the shots leave after 5, 15 and
; 25 frames, headed away to three sides of the caster; a circle has 256 steps, 0 to the right and $40 down.
; WAITS: no.
; Entry: the caster's record. Exit: junk in a, the record, the carry set when there is a flight.
    %at($C18B82, $C18B82)
MagicShotsPrepare:
    rep #$20
    lda.w object_free_x,x
    clc
    adc.w #$0008
    sta.w second_shot_x,x
    sec
    sbc.w #$0010
    sta.w third_shot_x,x
    lda.w object_free_y,x
    clc
    adc.w #$0005
    sta.w second_shot_y,x
    adc.w #$0003
    sta.w third_shot_y,x
    sec
    sbc.w #$0010
    sta.w object_free_y,x
    stz.w object_free_speed_x,x
    txy
    jsr.w EffectSpellLookOf
    tax
    sep #$20
    lda.l spell_look_flight_kind,x
    tyx
    pha
    sta.w shot_kind,x
    sta.w second_shot_kind,x
    sta.w third_shot_kind,x
    lda.w object_cast_power,x
    and.b #$0F
    cmp.b #$08
    bne .L1
    lda.b #$40
    tsb.b hold_marks
.L1:
    lda.w actor_spell_targets+1,x
    bne .L2
    lda.w actor_spell_targets,x
    sta.w actor_spell_targets+1,x
.L2:
    lda.w actor_spell_targets+2,x
    bne .L3
    lda.w actor_spell_targets,x
    sta.w actor_spell_targets+2,x
.L3:
    lda.w actor_spell_targets,x
    and.b #$07
    dec a
    asl a
    sta.w object_chain_left,x
    stz.w object_chain_shown,x
    lda.w actor_spell_targets+1,x
    and.b #$07
    dec a
    asl a
    sta.w second_shot_target+1,x
    stz.w second_shot_target,x
    lda.w actor_spell_targets+2,x
    and.b #$07
    dec a
    asl a
    sta.w third_shot_target+1,x
    stz.w third_shot_target,x
    pla
    bne .L7
.L4:
    lda.w actor_spell_targets,x
    cmp.w actor_spell_targets+2,x
    bne .L5
    lda.b #$80
    sta.w third_shot_target+1,x
.L5:
    lda.w actor_spell_targets,x
    cmp.w actor_spell_targets+1,x
    bne .L6
    lda.b #$80
    sta.w second_shot_target+1,x
.L6:
    clc
    rts
.L7:
    cmp.b #$04
    bne .L8
    brl MagicTrailPrepare
.L8:
    bcs .L4
    lda.b #$05
    sta.w object_held_motion,x
    lda.b #$0F
    sta.w second_shot_wait,x
    lda.b #$19
    sta.w third_shot_wait,x
    lda.b #$70
    sta.w object_chain_next,x
    sta.w second_shot_top_speed,x
    sta.w third_shot_top_speed,x
    stz.w shot_speed,x
    stz.w second_shot_speed,x
    stz.w third_shot_speed,x
    lda.w object_facing,x
    bmi .L9
    beq .L10
    cmp.b #$01
    beq .L11
    lda.b #$C0
    sta.w shot_heading,x
    lda.b #$00
    sta.w second_shot_heading,x
    lda.b #$40
    bra .L13
.L9:
    lda.b #$C0
    sta.w shot_heading,x
    lda.b #$40
    sta.w second_shot_heading,x
    lda.b #$80
    bra .L13
.L10:
    lda.b #$C0
    bra .L12
.L11:
    lda.b #$40
.L12:
    sta.w shot_heading,x
    lda.b #$00
    sta.w second_shot_heading,x
    lda.b #$80
.L13:
    sta.w third_shot_heading,x
    sec
    rts

; @routine C1:8C96 MagicSpellWithoutFlight
; WHAT IT DOES: A spell without a flight reaches its targets at once.
; HOW: Kinds from 8 on have a show of their own first: C0:E328, C1:0038 and C0:E351. Then each target is
; hit; one that throws the spell back sends it to another. If the caster is among those hit, his part starts
; here; else a hero under no effect gets his weapon back.
; WAITS: as the show does.
; Entry: the high byte of a; the caster's record at $14. Exit: junk in a, the record, y, carry and
; overflow as the last step leaves them.
    %at($C18C96, $C18C96)
MagicSpellWithoutFlight:
    ldx.b object_now
    sep #$20
    lda.w shot_kind,x
    cmp.b #$08
    bcc .L1
    pha
    phx
    jsl low(ObjectDrawForMenuFar)
    sep #$20
    plx
    pla
    stx.b object_now
    jsl SpriteDoorRunParts
    jsl low(SpriteTableClearFar)
    sep #$20
    ldx.b object_now
.L1:
    stz.w object_effect,x
    ldy.w object_chain_shown,x
    phx
    jsr.w MagicSpellLand
    rep #$10
    plx
    bcc .L2
    jsr.w MagicSpellLandNext
.L2:
    ldy.w second_shot_target,x
    bmi .L4
    phx
    jsr.w MagicSpellLand
    rep #$10
    plx
    bcc .L3
    jsr.w MagicSpellLandNext
.L3:
    ldy.w third_shot_target,x
    bmi .L4
    phx
    jsr.w MagicSpellLand
    rep #$10
    plx
    bcc .L4
    jsr.w MagicSpellLandNext
.L4:
    sep #$20
    lda.w object_spell_waits,x
    bpl .L5
    txy
    jmp.w MagicTargetBegin
.L5:
    cpx.w #$0600
    bcs .L6
    lda.w object_effect,x
    bne .L6
    stz.w part_cycle_flags,x
    jmp.w MagicWeaponBack
.L6:
    rts
