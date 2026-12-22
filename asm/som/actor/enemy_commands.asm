; The commands that set up one step of a great enemy's script, and the spells such a step can cast.

; @routine C2:33BE EnemyMakeSpellActor
; WHAT IT DOES: Makes the actor that shows an enemy's spell flying or striking.
; HOW: It starts at the enemy's place plus the distance in $0295 and $0297, less half the enemy's height. Its
; routine and its animation come from two tables by the spell's number; it keeps the enemy's record in $B0,
; the target's in $B2, the spell in $B4, the animation in $B6 and the target's number in $B8. Then the
; spell's own routine for the colours is called. With no free actor nothing is made.
; WAITS: no.
; Entry: spell, its number; self, the enemy's record; target, the character's number; the distance across in
; $0295, down in $0297. Exit: what the loading of the colours hands back, or the maker's 9 if none was made.
    %at($C233BE, $C2339B)
EnemyMakeSpellActor:
    sta.b actor_scratch_5
    sty.b actor_scratch_6
    lda.w actor_map_x,x
    clc
    adc.b actor_scratch_1
    sta.b actor_scratch_1
    lda.w actor_altitude,x
    lsr a
    sta.b actor_scratch_3
    lda.w actor_map_y,x
    clc
    adc.b actor_scratch_2
    sec
    sbc.b actor_scratch_3
    sta.b actor_scratch_2
    stx.b actor_scratch_3
    tya
    and.w #$0003
    xba
    asl a
    clc
    adc.w #$E000
    sta.b actor_scratch_4
    lda.w actor_look,x
    and.w #$0003
    ora.w #$AA20
    tay
    lda.b actor_scratch_5
    asl a
    tax
    lda.l spell_actor_routines,x
    tax
    jsr.w ActorMake
    bcs .L1
    lda.b actor_scratch_7
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
    lda.b actor_scratch_3
    sta.w actor_owner,x
    lda.b actor_scratch_4
    sta.w actor_script_place,x
    lda.b actor_scratch_6
    sta.w actor_attack_choice,x
    lda.b actor_scratch_5
    sta.w actor_start_routine,x
    phx
    jsr.w EffectUnpackPieces
    lda.b actor_scratch_5
    asl a
    tax
    lda.l spell_actor_animations,x
    plx
    sta.w actor_move_choice,x
    ldx.w #$000F
    jsr.w EffectColorsCopy
.L1:
    rts

; @routine C2:377A EnemySetUpStep
; WHAT IT DOES: Sets up a step of the script.
; HOW: The step already playing is left as it is. Else the kind's table of steps ($76) gives the row of
; commands; everything a step can set is cleared first, then the commands are done one by one up to $FF.
; WAITS: no.
; Entry: step, its number; self, the enemy's record. Exit: the enemy's record.
    %at($C2377A, $C23757)
EnemySetUpStep:
    cmp.w actor_step,x
    beq .L2
    sta.w actor_step,x
    asl a
    tay
    lda.w #$C200
    sta.b setup_script_at+1
    lda.w actor_step_table,x
    sta.b setup_script_at
    lda.b [setup_script_at],y
    sta.b setup_script_at
    stz.w actor_move_routine,x
    stz.w actor_speed_x_part,x
    stz.w actor_speed_x,x
    stz.w actor_speed_y_part,x
    stz.w actor_speed_y,x
    stz.w actor_rise_part,x
    stz.w actor_rise,x
    stz.w actor_step_time,x
    stz.w actor_step_routine,x
    stz.w actor_step_condition,x
    stz.w actor_step_flags,x
    ldy.w #$0000
.L1:
    lda.b [setup_script_at],y
    and.w #$00FF
    cmp.w #$00FF
    beq .L2
    iny
    jsr.w EnemyDoCommand
    bra .L1
.L2:
    rts

; @routine C2:37C7 EnemyDoCommand
; WHAT IT DOES: Does one command of a step.
; HOW: A table of routines, one for each command.
; WAITS: as the command does.
; Entry: command, its number; at, the place after it in the row. Exit: the enemy's record, and the place of
; the next command.
    %at($C237C7, $C237A4)
EnemyDoCommand:
    asl a
    tax
    jmp.w (EnemyCommandTable,x)

; @routine C2:37F8 EnemyCommandAnimation
; WHAT IT DOES: Command 0: starts an animation.
; HOW: The word after the command is the animation's number.
; WAITS: no.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C237F8, $C237D5)
EnemyCommandAnimation:
    ldx.b actor_now
    lda.b [setup_script_at],y
    iny
    iny
    jsr.w ActorSetAnimation
    rts

; @routine C2:3802 EnemyCommandSpeed
; WHAT IT DOES: Command 1: sets the speed.
; HOW: Six words: the speed across and down, each a fraction and a whole number, and the two at $C4 and $C6.
; WAITS: no.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C23802, $C237DF)
EnemyCommandSpeed:
    ldx.b actor_now
    lda.b [setup_script_at],y
    sta.w actor_speed_x_part,x
    iny
    iny
    lda.b [setup_script_at],y
    sta.w actor_speed_x,x
    iny
    iny
    lda.b [setup_script_at],y
    sta.w actor_speed_y_part,x
    iny
    iny
    lda.b [setup_script_at],y
    sta.w actor_speed_y,x
    iny
    iny
    lda.b [setup_script_at],y
    sta.w actor_rise_part,x
    iny
    iny
    lda.b [setup_script_at],y
    sta.w actor_rise,x
    iny
    iny
    rts

; @routine C2:382F EnemyCommandMovement
; WHAT IT DOES: Command 2: sets the routine that moves the enemy each frame.
; HOW: The word goes to $90 of the record.
; WAITS: no.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C2382F, $C2380C)
EnemyCommandMovement:
    ldx.b actor_now
    lda.b [setup_script_at],y
    sta.w actor_move_routine,x
    iny
    iny
    rts

; @routine C2:3839 EnemyCommandStepRoutine
; WHAT IT DOES: Command 3: sets a routine that runs in every frame of the step.
; HOW: The word goes to $48 of the record.
; WAITS: no.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C23839, $C23816)
EnemyCommandStepRoutine:
    ldx.b actor_now
    lda.b [setup_script_at],y
    sta.w actor_step_routine,x
    iny
    iny
    rts

; @routine C2:3843 EnemyCommandCondition
; WHAT IT DOES: Command 4: sets the routine that says when the step is over.
; HOW: The word goes to $4A of the record.
; WAITS: no.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C23843, $C23820)
EnemyCommandCondition:
    ldx.b actor_now
    lda.b [setup_script_at],y
    sta.w actor_step_condition,x
    iny
    iny
    rts

; @routine C2:384D EnemyCommandTime
; WHAT IT DOES: Command 5: sets how many frames the step lasts at most.
; HOW: The word goes to $14 of the record.
; WAITS: no.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C2384D, $C2382A)
EnemyCommandTime:
    ldx.b actor_now
    lda.b [setup_script_at],y
    sta.w actor_step_time,x
    iny
    iny
    rts

; @routine C2:3857 EnemyCommandMirrorAcross
; WHAT IT DOES: Command 6: shows the enemy mirrored left to right.
; HOW: Sets bit $40 of the flags in $98.
; WAITS: no.
; Entry: nothing. Exit: the enemy's record.
    %at($C23857, $C23834)
EnemyCommandMirrorAcross:
    ldx.b actor_now
    lda.w actor_look,x
    and.w #$FFBF
    ora.w #$0040
    sta.w actor_look,x
    rts

; @routine C2:3866 EnemyCommandMirrorDown
; WHAT IT DOES: Command 7: shows the enemy upside down.
; HOW: Sets bit $80 of the flags in $98.
; WAITS: no.
; Entry: nothing. Exit: the enemy's record.
    %at($C23866, $C23843)
EnemyCommandMirrorDown:
    ldx.b actor_now
    lda.w actor_look,x
    and.w #$FF7F
    ora.w #$0080
    sta.w actor_look,x
    rts

; @routine C2:3875 EnemyCommandTurnAcross
; WHAT IT DOES: Command 8: turns the enemy round, left to right.
; HOW: Changes bit $40 of the flags in $98 over.
; WAITS: no.
; Entry: nothing. Exit: the enemy's record.
    %at($C23875, $C23852)
EnemyCommandTurnAcross:
    ldx.b actor_now
    lda.w #$0040
    eor.w actor_look,x
    sta.w actor_look,x
    rts

; @routine C2:3881 EnemyCommandTurnDown
; WHAT IT DOES: Command 9: turns the enemy over.
; HOW: Changes bit $80 of the flags in $98 over.
; WAITS: no.
; Entry: nothing. Exit: the enemy's record.
    %at($C23881, $C2385E)
EnemyCommandTurnDown:
    ldx.b actor_now
    lda.w #$0080
    eor.w actor_look,x
    sta.w actor_look,x
    rts

; @routine C2:388D EnemyCommandPlainAcross
; WHAT IT DOES: Command 10: shows the enemy as it is drawn, not mirrored left to right.
; HOW: Clears bit $40 of the flags in $98.
; WAITS: no.
; Entry: nothing. Exit: the enemy's record.
    %at($C2388D, $C2386A)
EnemyCommandPlainAcross:
    ldx.b actor_now
    lda.w actor_look,x
    and.w #$FFBF
    sta.w actor_look,x
    rts

; @routine C2:3899 EnemyCommandPlainDown
; WHAT IT DOES: Command 11: shows the enemy the right way up.
; HOW: Clears bit $80 of the flags in $98.
; WAITS: no.
; Entry: nothing. Exit: the enemy's record.
    %at($C23899, $C23876)
EnemyCommandPlainDown:
    ldx.b actor_now
    lda.w actor_look,x
    and.w #$FF7F
    sta.w actor_look,x
    rts

; @routine C2:38A5 EnemyCommandSetE3
; WHAT IT DOES: Command 12: sets the word at $1E3 of the record.
; HOW: What that word is for does not show here.
; WAITS: no.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C238A5, $C23882)
EnemyCommandSetE3:
    ldx.b actor_now
    lda.b [setup_script_at],y
    sta.w actor_object_kind,x
    iny
    iny
    rts

; @routine C2:38AF EnemyCommandShadow
; WHAT IT DOES: Command 13: sets the size of the shadow, 0 for none.
; HOW: The word goes to $A7 of the record, where the shadow looks each frame.
; WAITS: no.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C238AF, $C2388C)
EnemyCommandShadow:
    ldx.b actor_now
    lda.b [setup_script_at],y
    sta.w actor_shadow_size,x
    iny
    iny
    rts

; @routine C2:38B9 EnemyCommandSpell
; WHAT IT DOES: Command 14: gets a spell ready, which is let go when the step is over.
; HOW: The low byte of the word is the spell, the upper one says whom it is for. The word at $80 is the sign
; that a spell waits.
; WAITS: no.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C238B9, $C23896)
EnemyCommandSpell:
    ldx.b actor_now
    lda.b [setup_script_at],y
    iny
    iny
    phy
    jsr.w EnemyPrepareSpell
    lda.w #$0001
    sta.w actor_spell_waits,x
    ply
    rts

; @routine C2:38CB EnemyCommandSpellActor
; WHAT IT DOES: Command 15: sends off a spell's picture at once, aimed at the character the enemy looks at.
; HOW: Three bytes: the spell's number, and how far from the enemy it starts, across and down, with signs. If
; the enemy is mirrored the distance across is turned round.
; WAITS: no.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C238CB, $C238A8)
EnemyCommandSpellActor:
    ldx.b actor_now
    sep #$20
    stz.b actor_scratch_1+1
    stz.b actor_scratch_2+1
    stz.b actor_scratch_3+1
    lda.b [setup_script_at],y
    sta.b actor_scratch_3
    iny
    lda.b [setup_script_at],y
    sta.b actor_scratch_1
    bpl .L1
    lda.b #$FF
    sta.b actor_scratch_1+1
.L1:
    iny
    lda.b [setup_script_at],y
    sta.b actor_scratch_2
    bpl .L2
    lda.b #$FF
    sta.b actor_scratch_2+1
.L2:
    iny
    rep #$20
    phy
    ldy.w actor_nearest_hero,x
    lda.w actor_look,x
    bit.w #$0040
    beq .L3
    lda.b actor_scratch_1
    eor.w #$FFFF
    inc a
    sta.b actor_scratch_1
.L3:
    lda.b actor_scratch_3
    jsr.w EnemyMakeSpellActor
    ply
    ldx.b actor_now
    rts

; @routine C2:390F EnemyCommandCall
; WHAT IT DOES: Command 16: runs a routine once.
; HOW: The word is the routine's address in bank C2.
; WAITS: as that routine does.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C2390F, $C238EC)
EnemyCommandCall:
    ldx.b actor_now
    lda.b [setup_script_at],y
    iny
    iny
    phy
    jsr.w EnemyRunCalled
    ply
    ldx.b actor_now
    rts

; @routine C2:391D EnemyRunCalled
; WHAT IT DOES: Runs the routine a command has named.
; HOW: Jumps to it through $0233.
; WAITS: as that routine does.
; Entry: routine, its address in bank C2; self, the enemy's record. Exit: nothing.
    %at($C2391D, $C238FA)
EnemyRunCalled:
    sta.b command_pointer
    jmp.w (command_pointer)

; @routine C2:3922 EnemyCommandSetAny
; WHAT IT DOES: Command 17: sets any word of the enemy's record.
; HOW: Two words, the place in the record and what goes there.
; WAITS: no.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C23922, $C238FF)
EnemyCommandSetAny:
    ldx.b actor_now
    lda.b [setup_script_at],y
    clc
    adc.b actor_now
    sta.b command_pointer
    iny
    iny
    lda.b [setup_script_at],y
    iny
    iny
    sta.b (command_pointer)
    rts

; @routine C2:3934 EnemyCommandMessage
; WHAT IT DOES: Command 18: asks for a message.
; HOW: The word goes to the message routine.
; WAITS: no.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C23934, $C23911)
EnemyCommandMessage:
    lda.b [setup_script_at],y
    iny
    iny
    phy
    jsr.w ActorAskForMessage
    ply
    ldx.b actor_now
    rts

; @routine C2:3940 EnemyCommandWeapon
; WHAT IT DOES: Command 19: gives the enemy another weapon, with the values that go with it.
; HOW: The low byte of the word goes to the routine in bank C0 that works an actor's values out.
; WAITS: as that routine does.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C23940, $C2391D)
EnemyCommandWeapon:
    lda.b [setup_script_at],y
    iny
    iny
    phy
    ldx.b actor_now
    jsl StatusDoorActorSetKind
    ply
    ldx.b actor_now
    rts

; @routine C2:394F EnemyCommandSound
; WHAT IT DOES: Command 20: plays a sound.
; HOW: The low byte of the word is the sound; the order's last word is 15.
; WAITS: as the handing over does.
; Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
    %at($C2394F, $C2392C)
EnemyCommandSound:
    lda.b [setup_script_at],y
    iny
    iny
    ldx.w #$000F
    jsr.w SoundActorEffect
    ldx.b actor_now
    rts

; @routine C2:395C EnemyCommandGoOnAt
; WHAT IT DOES: Command 21: goes on with the commands somewhere else.
; HOW: The word is the address of the other row in the same bank.
; WAITS: no.
; Entry: at, the place in the row. Exit: 0, the place in the new row.
    %at($C2395C, $C23939)
EnemyCommandGoOnAt:
    lda.b [setup_script_at],y
    sta.b setup_script_at
    ldy.b word_zero
    rts

; @routine C2:3963 ActorAskForMessage
; WHAT IT DOES: Hands a message over unless messages are turned off.
; HOW: The top bit of $0362 turns them off.
; WAITS: no.
; Entry: message. Exit: what the message routine hands back, or the message itself if they are off.
    %at($C23963, $C23940)
ActorAskForMessage:
    ldx.w actor_messages_off
    bmi .L1
    jsl low(EffectDoorObjectOrder)
.L1:
    rts

; @routine C2:396D EnemyPrepareSpell
; WHAT IT DOES: Writes a spell and its targets into an enemy's record.
; HOW: The spell goes to $170, the number of targets to $176 and the targets' numbers to $178 and on.
; Characters are targets 1 to 3, enemies 4 to 6. The upper byte of the word says who: without $02 the
; characters, one (the one the enemy looks at) or with $01 all that are in play and up; with $02 the enemies,
; the caster alone or with $01 all of them.
; WAITS: no.
; Entry: spell, with whom it is for in the upper byte; self, the enemy's record; y, anything. Exit: the
; enemy's record; and y, or the record of the last actor looked at.
    %at($C2396D, $C2394A)
EnemyPrepareSpell:
    sta.b actor_scratch_1
    sep #$20
    lda.b actor_scratch_1
    sta.w actor_spell,x
    stz.w cast_spell_spirit,x
    stz.w actor_targets,x
    stz.w actor_targets+1,x
    stz.w actor_targets+2,x
    lda.b actor_scratch_1+1
    bit.b #$02
    bne .L4
    bit.b #$01
    bne .L1
    lda.b #$01
    sta.w actor_target_count,x
    lda.w actor_nearest_hero,x
    inc a
    sta.w actor_targets,x
    rep #$20
    rts
.L1:
    rep #$20
    stz.b strike_hero
    stz.b target_tried
.L2:
    lda.b target_tried
    xba
    asl a
    adc.w #$E000
    tay
    lda.w actor_in_use,y
    and.w #$00FF
    cmp.w #$0001
    bne .L3
    lda.w actor_conditions,y
    bit.w #$8000
    bne .L3
    lda.b actor_now
    clc
    adc.b strike_hero
    tax
    sep #$20
    lda.b target_tried
    inc a
    sta.w actor_targets,x
    rep #$20
    inc.b strike_hero
    ldx.b actor_now
.L3:
    inc.b target_tried
    lda.b target_tried
    cmp.w #$0003
    bcc .L2
    sep #$20
    lda.b strike_hero
    sta.w actor_target_count,x
    bra .L8
.L4:
    bit.b #$01
    bne .L5
    lda.b #$01
    sta.w actor_target_count,x
    lda.b actor_now_number
    clc
    adc.b #$04
    sta.w actor_targets,x
    bra .L8
.L5:
    rep #$20
    stz.b strike_hero
    stz.b target_tried
.L6:
    lda.b target_tried
    xba
    asl a
    adc.w #$E600
    tay
    lda.w actor_in_use,y
    and.w #$00FF
    cmp.w #$0001
    bne .L7
    lda.w actor_conditions,y
    bit.w #$8000
    bne .L7
    lda.b actor_now
    clc
    adc.b strike_hero
    tax
    sep #$20
    lda.b target_tried
    clc
    adc.b #$04
    sta.w actor_targets,x
    rep #$20
    inc.b strike_hero
    ldx.b actor_now
.L7:
    inc.b target_tried
    lda.b target_tried
    cmp.w #$0003
    bcc .L6
    sep #$20
    lda.b strike_hero
    sta.w actor_target_count,x
    bra .L8
.L8:
    rep #$20
    rts

; The jump table of EnemyDoCommand.
    %at($C237CC, $C237A9)
EnemyCommandTable:
    dw lo16(EnemyCommandAnimation)
    dw lo16(EnemyCommandSpeed)
    dw lo16(EnemyCommandMovement)
    dw lo16(EnemyCommandStepRoutine)
    dw lo16(EnemyCommandCondition)
    dw lo16(EnemyCommandTime)
    dw lo16(EnemyCommandMirrorAcross)
    dw lo16(EnemyCommandMirrorDown)
    dw lo16(EnemyCommandTurnAcross)
    dw lo16(EnemyCommandTurnDown)
    dw lo16(EnemyCommandPlainAcross)
    dw lo16(EnemyCommandPlainDown)
    dw lo16(EnemyCommandSetE3)
    dw lo16(EnemyCommandShadow)
    dw lo16(EnemyCommandSpell)
    dw lo16(EnemyCommandSpellActor)
    dw lo16(EnemyCommandCall)
    dw lo16(EnemyCommandSetAny)
    dw lo16(EnemyCommandMessage)
    dw lo16(EnemyCommandWeapon)
    dw lo16(EnemyCommandSound)
    dw lo16(EnemyCommandGoOnAt)
