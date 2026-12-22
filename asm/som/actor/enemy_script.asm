; The great enemies' state routine: it picks scripts of moves and attacks and plays them step by step.

; @routine C2:3438 EnemyMakeFromDescription
; WHAT IT DOES: Makes a great enemy and fills in what is particular to its kind.
; HOW: A table gives the kind's description in bank C2. Its first word holds the flags the actor is made
; with, the others go to the places of the record in a fixed order: among them the routines at $B4 (start),
; $B6 (choice of move), $B8 (choice of attack), $BA (script when struck) and $78, the first script $BC, the
; script $BE, the table of steps $76, the shadow $A7 and the list $4C. The word for $62 also goes to $45 with
; its sign turned.
; WAITS: no.
; Entry: kind, the number of the description. Exit: the new actor's record.
    %at($C23438, $C23415)
EnemyMakeFromDescription:
    asl a
    tax
    lda.w #$C200
    sta.b actor_scratch_pointer+1
    lda.l enemy_descriptions,x
    sta.b actor_scratch_pointer
    ldy.w #$0000
    lda.b [actor_scratch_pointer],y
    iny
    iny
    phy
    tay
    ldx.w #lo16(EnemyUpdate)
    jsr.w ActorMake
    ply
    lda.b [actor_scratch_pointer],y
    sta.w actor_flags,x
    iny
    iny
    lda.b [actor_scratch_pointer],y
    sta.w actor_start_routine,x
    iny
    iny
    lda.b [actor_scratch_pointer],y
    sta.w actor_move_choice,x
    iny
    iny
    lda.b [actor_scratch_pointer],y
    sta.w actor_attack_choice,x
    iny
    iny
    lda.b [actor_scratch_pointer],y
    sta.w actor_struck_choice,x
    iny
    iny
    lda.b [actor_scratch_pointer],y
    sta.w actor_first_script,x
    iny
    iny
    lda.b [actor_scratch_pointer],y
    sta.w actor_struck_script,x
    iny
    iny
    lda.b [actor_scratch_pointer],y
    sta.w actor_step_table,x
    iny
    iny
    lda.b [actor_scratch_pointer],y
    sta.w actor_shadow_size,x
    iny
    iny
    lda.b [actor_scratch_pointer],y
    sta.w actor_vanish_routine,x
    iny
    iny
    lda.b [actor_scratch_pointer],y
    sta.w actor_burst_offset,x
    eor.b word_ones
    inc a
    sta.w actor_height,x
    iny
    iny
    lda.b [actor_scratch_pointer],y
    sta.w actor_end_routines,x
    iny
    iny
    rts

; @routine C2:34B0 EnemyHasFallen
; WHAT IT DOES: Tells whether an actor has fallen.
; HOW: The top bit of $190.
; WAITS: no.
; Entry: self, the actor's record. Exit: true if it has.
    %at($C234B0, $C2348D)
EnemyHasFallen:
    lda.w actor_conditions,x
    bmi .L1
    clc
    rts
.L1:
    sec
    rts

; @routine C2:34B9 EnemyMayGoOn
; WHAT IT DOES: Tells whether an enemy that waits for something may go on.
; HOW: True after 60 frames in any case; before that only if the byte at $175 is 0 and the one at $60 is not
; $40.
; WAITS: no.
; Entry: self, the enemy's record. Exit: true if it may.
    %at($C234B9, $C23496)
EnemyMayGoOn:
    lda.w actor_frames,x
    cmp.w #$003C
    bcs .L1
    lda.w actor_number_waits,x
    and.w #$00FF
    bne .L2
    lda.w actor_effect,x
    and.w #$00FF
    cmp.w #$0040
    beq .L2
.L1:
    sec
    rts
.L2:
    clc
    rts

; @routine C2:34D8 EnemyUpdate
; WHAT IT DOES: The state routine of the great enemies.
; HOW: Up to state 3 the state picks a routine from the common table. From state 4 on, the enemy's end, one
; that has a list of its own ($4C) goes through that instead. What a routine of such a list leaves in the
; carry is this routine's answer.
; WAITS: no.
; Entry: self, the enemy's record. Exit: true when the enemy is over.
    %at($C234D8, $C234B5)
EnemyUpdate:
    lda.w actor_state,x
    cmp.w #$0004
    bcc .L1
    lda.w actor_end_routines,x
    beq .L1
    sta.b actor_scratch_pointer
    lda.w #$00C2
    sta.b actor_scratch_pointer+2
    lda.w actor_state,x
    sec
    sbc.w #$0004
    asl a
    tay
    lda.b [actor_scratch_pointer],y
    sta.b actor_scratch_pointer
    jmp.w (actor_scratch_pointer)
.L1:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyStateTable,x)

; @routine C2:3512 EnemyStart
; WHAT IT DOES: First frame of a great enemy.
; HOW: Sets the wait between attacks and a step number no step has, makes the shadow if the description asks
; for one, runs the kind's own start routine, and begins the first script. The enemy is in the mood to move.
; WAITS: no.
; Entry: nothing. Exit: true when it is over.
    %at($C23512, $C234EF)
EnemyStart:
    ldx.b actor_now
    jsr.w ActorSetAttackWait
    stz.w actor_rested,x
    lda.w #$00FF
    sta.w actor_step,x
    lda.w actor_shadow_size,x
    beq .L1
    jsr.w ActorMakeShadow
.L1:
    jsr.w EnemyRunStartRoutine
    ldx.b actor_now
    lda.w actor_first_script,x
    sta.w actor_owner,x
    stz.w actor_script_place,x
    lda.w #$0002
    sta.w actor_state,x
    stz.w actor_spell_waits,x
    stz.w actor_step_time,x
    stz.w actor_step_routine,x
    stz.w actor_step_condition,x
    lda.w #$0001
    sta.w actor_mood,x
    jmp.w EnemyReadStep

; @routine C2:3551 EnemyNextScript
; WHAT IT DOES: Chooses the next script and starts it.
; HOW: The choice gives the script's address for $B0; $B2 is the place in it. If the enemy turns out to be
; finished the choice goes straight to its end, and this routine does no more; the end's first step always
; answers that the enemy goes on.
; WAITS: no.
; Entry: nothing. Exit: true when the enemy is over.
    %at($C23551, $C2352E)
EnemyNextScript:
    ldx.b actor_now
    jsr.w EnemyChooseScript
    ldx.b actor_now
    sta.w actor_owner,x
    stz.w actor_script_place,x
    inc.w actor_state,x

; @routine C2:3561 EnemyReadStep
; WHAT IT DOES: Takes the next step of the script.
; HOW: A script is a row of step numbers with $FF at the end. A step is set up and then played from the next
; state on; at the end the state goes back by one and another script is chosen.
; WAITS: no.
; Entry: nothing. Exit: true when the enemy is over.
    %at($C23561, $C2353E)
EnemyReadStep:
    ldx.b actor_now
    lda.w #$C200
    sta.b setup_script_at+1
    lda.w actor_owner,x
    sta.b setup_script_at
    ldy.w actor_script_place,x
    lda.b [setup_script_at],y
    and.w #$00FF
    cmp.w #$00FF
    beq .L1
    iny
    sty.b script_place_next
    jsr.w EnemySetUpStep
    lda.b script_place_next
    sta.w actor_script_place,x
    stz.w actor_frames,x
    inc.w actor_state,x
    jmp.w EnemyPlayStep
.L1:
    dec.w actor_state,x
    jmp.w EnemyNextScript

; @routine C2:3594 EnemyPlayStep
; WHAT IT DOES: One frame of a step.
; HOW: Runs the step's own routine ($48) if it has one, then asks whether the step is done. When it is, a
; spell that was got ready in it ($80) is let go, and the state goes back to reading.
; WAITS: no.
; Entry: nothing. Exit: false, the enemy goes on.
    %at($C23594, $C23571)
EnemyPlayStep:
    ldx.b actor_now
    lda.w actor_step_routine,x
    beq .L1
    jsr.w EnemyRunStepRoutine
.L1:
    ldx.b actor_now
    jsr.w EnemyStepIsDone
    bcc .L3
    ldx.b actor_now
    lda.w actor_spell_waits,x
    beq .L2
    jsr.w EnemyLetSpellGo
    ldx.b actor_now
    stz.w actor_spell_waits,x
.L2:
    dec.w actor_state,x
.L3:
    clc
    rts

; @routine C2:35B9 EnemyLetSpellGo
; WHAT IT DOES: Announces that the enemy now running casts the spell it has got ready.
; HOW: Its record's address in $0360 is the announcement.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C235B9, $C23596)
EnemyLetSpellGo:
    lda.b actor_now
    sta.w spell_caster
    rts

; @routine C2:35BF EnemyRunStartRoutine
; WHAT IT DOES: Runs the start routine of the enemy's kind, if it has one.
; HOW: Jumps to the address in $B4 of the record through $020C.
; WAITS: as that routine does.
; Entry: nothing. Exit: nothing.
    %at($C235BF, $C2359C)
EnemyRunStartRoutine:
    ldx.b actor_now
    lda.w actor_start_routine,x
    beq .L1
    sta.b actor_scratch_pointer
    jmp.w (actor_scratch_pointer)
.L1:
    rts

; @routine C2:35CC EnemyChooseScript
; WHAT IT DOES: Decides whether the enemy moves or attacks next, and with which script.
; HOW: One that was struck and has fallen goes to its end instead, and the caller stops too. After an attack
; the wait starts again. Once the wait is over the kind's attack routine is asked; if that finds no attack,
; or the wait still runs, its move routine is.
; WAITS: no.
; Entry: self, the enemy's record. Exit: the script's address, and whether the caller is to stop at once.
    %at($C235CC, $C235A9)
EnemyChooseScript:
    lda.w actor_mood,x
    cmp.w #$0002
    bne .L1
    jsr.w EnemyHasFallen
    bcc .L1
    lda.w #$0004
    sta.w actor_state,x
    pla
    jmp.w EnemyDefeatBegin
.L1:
    ldx.b actor_now
    lda.w actor_mood,x
    bne .L2
    jsr.w ActorSetAttackWait
    stz.w actor_rested,x
.L2:
    lda.w actor_rested,x
    cmp.w actor_pause,x
    bcc .L3
    stz.w actor_mood,x
    jsr.w EnemyChooseAttack
    bcc .L4
    ldx.b actor_now
.L3:
    lda.w #$0001
    sta.w actor_mood,x
    jmp.w .L5
.L4:
    rts
.L5:
    lda.w actor_move_choice,x
    beq .L6
    sta.b actor_scratch_pointer
    jmp.w (actor_scratch_pointer)
.L6:
    rts

; @routine C2:3617 EnemyChooseAttack
; WHAT IT DOES: Asks the enemy's kind for an attack.
; HOW: Jumps to the address in $B8 of the record through $020C.
; WAITS: as that routine does.
; Entry: self, the enemy's record; none, the answer of a kind without such a routine. Exit: the script's
; address, and true if there is no attack now.
    %at($C23617, $C235F4)
EnemyChooseAttack:
    lda.w actor_attack_choice,x
    beq .L1
    sta.b actor_scratch_pointer
    jmp.w (actor_scratch_pointer)
.L1:
    rts

; @routine C2:3622 EnemyRunStruckRoutine
; WHAT IT DOES: Runs the routine a kind has for being struck.
; HOW: Jumps to the address in $BA of the record through $020C. Nothing is known to call this; the step's end
; goes to the same address in another way.
; WAITS: as that routine does.
; Entry: self, the enemy's record. Exit: nothing.
    %at($C23622, $C235FF)
EnemyRunStruckRoutine:
    lda.w actor_struck_choice,x
    beq .L1
    sta.b actor_scratch_pointer
    jmp.w (actor_scratch_pointer)
.L1:
    rts

; @routine C2:362D EnemyStepIsDone
; WHAT IT DOES: Tells whether the step being played is over, and lets a blow break in.
; HOW: In this order: the step's own condition ($4A). A blow, or the enemy's fall while it attacks: the
; script for a struck enemy takes the place of the running one, from the routine at $BA or else straight from
; $BE, and the wait for the next attack is dropped. A struck enemy that has fallen goes to its end. The
; step's time ($14) is up. The wait for the next attack is over and the step may be broken off (bit 0 of $7C
; clear). With neither condition nor time the end of the animation counts. The routine at $BA
; hands back the script.
; WAITS: no.
; Entry: self, the enemy's record. Exit: true if the step is over.
    %at($C2362D, $C2360A)
EnemyStepIsDone:
    lda.w actor_step_condition,x
    beq .L1
    jsr.w EnemyRunStepRoutine
    bcc .L1
    rts
.L1:
    lda.w actor_mood,x
    cmp.w #$0002
    beq .L5
    jsr.w ActorWasStruck
    bcc .L6
    lda.w actor_mood,x
    bne .L2
    jsr.w EnemyHasFallen
    bcc .L6
.L2:
    lda.w #$0002
    sta.w actor_mood,x
    stz.w actor_pause,x
    lda.w actor_struck_choice,x
    beq .L3
    jsr.w EnemyRunStepRoutine
    ldx.b actor_now
    bra .L4
.L3:
    lda.w actor_struck_script,x
.L4:
    sta.w actor_owner,x
    stz.w actor_script_place,x
    sec
    rts
.L5:
    jsr.w EnemyHasFallen
    bcc .L6
    lda.w #$0004
    sta.w actor_state,x
    clc
    rts
.L6:
    lda.w actor_step_time,x
    beq .L7
    lda.w actor_frames,x
    cmp.w actor_step_time,x
    bcc .L7
    rts
.L7:
    lda.w actor_step_condition,x
    bne .L9
    lda.w actor_mood,x
    beq .L8
    lda.w actor_step_flags,x
    bit.w #$0001
    bne .L8
    lda.w actor_rested,x
    cmp.w actor_pause,x
    bcc .L8
    rts
.L8:
    lda.w actor_step_time,x
    bne .L9
    lda.w actor_animation_runs,x
    bne .L9
    sec
    rts
.L9:
    clc
    rts

; @routine C2:36B3 EnemyRunStepRoutine
; WHAT IT DOES: Runs a routine a step or a kind has named.
; HOW: Jumps to it through $0230.
; WAITS: as that routine does.
; Entry: routine, its address in bank C2; self, the enemy's record. Exit: the routine's yes or no, and
; the script a routine of the kind $BA has chosen.
    %at($C236B3, $C23690)
EnemyRunStepRoutine:
    sta.b setup_script_at
    jmp.w (setup_script_at)

; @routine C2:36B8 EnemyStepUntilStrike
; WHAT IT DOES: A step's condition: the enemy has the mark in $35.
; HOW: The routine it calls looks at the mark and clears it.
; WAITS: no.
; Entry: self, the enemy's record. Exit: true if the mark was there.
    %at($C236B8, $C23695)
EnemyStepUntilStrike:
    jsr.w ActorTakeSecondMark
    rts

; @routine C2:3766 EnemyStepUntilLanded
; WHAT IT DOES: A step's condition: the enemy has come down to the ground.
; HOW: At height 0 or below the height is set to 0 with its fraction and the movement routine is taken away.
; WAITS: no.
; Entry: self, the enemy's record. Exit: true if it is down.
    %at($C23766, $C23743)
EnemyStepUntilLanded:
    lda.w actor_altitude,x
    beq .L1
    bpl .L2
.L1:
    stz.w actor_altitude_part,x
    stz.w actor_altitude,x
    stz.w actor_move_routine,x
    sec
    rts
.L2:
    clc
    rts

; The jump table of EnemyUpdate.
    %at($C23504, $C234E1)
EnemyStateTable:
    dw lo16(EnemyStart)
    dw lo16(EnemyNextScript)
    dw lo16(EnemyReadStep)
    dw lo16(EnemyPlayStep)
    dw lo16(EnemyDefeatBegin)
    dw lo16(EnemyDefeatSparks)
    dw lo16(EnemyDefeatVanishOwn)
