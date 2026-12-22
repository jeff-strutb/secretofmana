; The parts that trail behind a boss one after the other, each on the path of the one before it.

; @routine C2:77A7 EnemyTrailUpdate
; WHAT IT DOES: Runs the state of a trailing part of the first kind.
; HOW: The state number ($94) picks the routine: start, follow, burst (states 2 to 6), end.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the part may go.
    %at($C277A7, $C277B5)
EnemyTrailUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyTrailStateTable,x)

; @routine C2:77BF EnemyTrailTurningUpdate
; WHAT IT DOES: Runs the state of a trailing part of the second kind, which has pictures for up and down.
; HOW: The state number ($94) picks the routine: start, follow, burst (states 2 to 6), end.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the part may go.
    %at($C277BF, $C277CD)
EnemyTrailTurningUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyTrailTurningStateTable,x)

; @routine C2:77D7 EnemyTrailStart
; WHAT IT DOES: State 0 of the first kind: brings the part into play where its owner is.
; HOW: Animation $13C and the movement that keeps it on the owner's path. The American version also sets $A2
; of the record first.
; WAITS: no.
; Entry: nothing. Exit: false, the part stays.
    %at($C277D7, $C277E5)
EnemyTrailStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    ldy.w actor_owner,x
    lda.w actor_map_x,y
    sta.w actor_map_x,x
    lda.w actor_map_y,y
    sta.w actor_map_y,x
    lda.w #$013C
    jsr.w ActorSetAnimation
    lda.w #$0001
    sta.w actor_in_use,x
    inc.w actor_state,x
    lda.w #lo16(EnemyTrailMove)
    sta.w actor_move_routine,x
    clc
    rts

; @routine C2:7802 EnemyTrailTurningStart
; WHAT IT DOES: State 0 of the second kind: brings the part into play where its owner is.
; HOW: As for the first kind, with animation $140 plus the form in $42.
; WAITS: no.
; Entry: nothing. Exit: false, the part stays.
    %at($C27802, $C2780D)
EnemyTrailTurningStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    ldy.w actor_owner,x
    lda.w actor_map_x,y
    sta.w actor_map_x,x
    lda.w actor_map_y,y
    sta.w actor_map_y,x
    lda.w #$0140
    clc
    adc.w actor_variant,x
    jsr.w ActorSetAnimation
    lda.w #$0001
    sta.w actor_in_use,x
    inc.w actor_state,x
    lda.w #lo16(EnemyTrailMove)
    sta.w actor_move_routine,x
    clc
    rts

; @routine C2:7831 EnemyTrailFollow
; WHAT IT DOES: State 1 of the first kind: faces its owner and passes the boss's signal down the row.
; HOW: The part right behind the boss takes the signal from the boss, the others from the part before them.
; An owner past its burst sends this part to its own.
; WAITS: no.
; Entry: nothing. Exit: false, the part stays.
    %at($C27831, $C27839)
EnemyTrailFollow:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_state,y
    cmp.w #$0007
    bcs .L3
    jsr.w EnemyTrailFaceOwner
    ldx.b actor_now
    lda.w actor_owner,x
    cmp.w #$E600
    bne .L1
    jsr.w EnemyTrailSignalFromBoss
    bra .L2
.L1:
    jsr.w EnemyTrailSignalFromPart
.L2:
    clc
    rts
.L3:
    lda.w #$0006
    sta.w actor_state,x
    clc
    rts

; @routine C2:785D EnemyTrailTurningFollow
; WHAT IT DOES: State 1 of the second kind: shows the picture for its owner's direction and passes the
; signal on.
; HOW: Form 0 shows the signal when it comes, the other form only passes it. An owner past its burst sends
; this part to its own.
; WAITS: no.
; Entry: nothing. Exit: false, the part stays.
    %at($C2785D, $C27865)
EnemyTrailTurningFollow:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_state,y
    cmp.w #$0007
    bcs .L3
    jsr.w EnemyTrailPictureToOwner
    ldx.b actor_now
    lda.w actor_variant,x
    bne .L1
    jsr.w EnemyTrailSignalFromPart
    bra .L2
.L1:
    jsr.w EnemyTrailSignalUnseen
.L2:
    clc
    rts
.L3:
    lda.w #$0006
    sta.w actor_state,x
    clc
    rts

; @routine C2:7886 EnemyTrailBurst
; WHAT IT DOES: States 2 to 6 of both kinds: the part bursts.
; HOW: Next state, look word $9811, animation $15C, frame count from 0.
; WAITS: no.
; Entry: nothing. Exit: false, the part stays.
    %at($C27886, $C2788E)
EnemyTrailBurst:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w #$9811
    sta.w actor_look,x
    lda.w #$015C
    jsr.w ActorSetAnimation
    stz.w actor_frames,x
    clc
    rts

; @routine C2:789C EnemyTrailEnd
; WHAT IT DOES: State 7 of both kinds: the part goes when its burst is over.
; HOW: The animation is over when $9E is 0; the use mark is cleared then.
; WAITS: no.
; Entry: nothing. Exit: true when the part is done.
    %at($C2789C, $C278A4)
EnemyTrailEnd:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    stz.w actor_in_use,x
    sec
    rts
.L1:
    clc
    rts

; @routine C2:78AA EnemyTrailFaceOwner
; WHAT IT DOES: Turns the part's picture to the side its owner is on.
; HOW: The direction to the owner picks from a table whether bit $40 of the look word is set.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C278AA, $C278B2)
EnemyTrailFaceOwner:
    ldy.w actor_owner,x
    lda.w actor_map_x,x
    sta.b multiply_a
    lda.w actor_map_y,x
    sta.b multiply_b
    lda.w actor_map_x,y
    sta.b product_low
    lda.w actor_map_y,y
    sta.b remainder
    jsr.w ActorDirectionOf4
    lda.b picture_scratch_2
    asl a
    tax
    lda.l enemy_trail_turned,x
    sta.b actor_scratch_1
    ldx.b actor_now
    lda.w actor_look,x
    and.w #$FF3F
    ora.b actor_scratch_1
    sta.w actor_look,x
    rts

; @routine C2:78DC EnemyTrailPictureToOwner
; WHAT IT DOES: Gives the part the picture for the direction its owner is in.
; HOW: The direction, kept in $AB, picks the turned bit from one table and the animation from another, of
; which there is one for each form.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C278DC, $C278E4)
EnemyTrailPictureToOwner:
    ldy.w actor_owner,x
    lda.w actor_map_x,x
    sta.b multiply_a
    lda.w actor_map_y,x
    sta.b multiply_b
    lda.w actor_map_x,y
    sta.b product_low
    lda.w actor_map_y,y
    sta.b remainder
    jsr.w ActorDirectionOf4
    lda.b picture_scratch_2
    ldx.b actor_now
    sta.w actor_hero_direction,x
    lda.w actor_variant,x
    bne .L1
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l enemy_trail_turned_2,x
    sta.b actor_scratch_1
    lda.l enemy_trail_animations,x
    ldx.b actor_now
    jsr.w ActorSetAnimation
    bra .L2
.L1:
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l enemy_trail_turned_2,x
    sta.b actor_scratch_1
    lda.l enemy_trail_animations_2,x
    ldx.b actor_now
    jsr.w ActorSetAnimation
.L2:
    lda.w actor_look,x
    and.w #$FF3F
    ora.b actor_scratch_1
    sta.w actor_look,x
    rts

; @routine C2:7938 EnemyTrailMove
; WHAT IT DOES: Movement each frame: the part goes where its owner was five moves ago, bobbing up and down.
; HOW: A row of five places, the oldest first: $B6/$B8, $BA/$BC, $BE/$76, $78/$7A and $7C/$7E. It moves up
; by one, with the owner's place now at the end, only when the owner has moved. The height is $B4 plus $B4
; times the cosine of an angle ($B2) that turns by $10 of $400 a frame.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C27938, $C27940)
EnemyTrailMove:
    lda.w actor_move_choice,x
    sta.w actor_map_x,x
    lda.w actor_attack_choice,x
    sta.w actor_map_y,x
    lda.w actor_script_place,x
    clc
    adc.w #$0010
    sta.w actor_script_place,x
    jsr.w ActorCosine
    sta.b multiply_a
    ldx.b actor_now
    lda.w actor_start_routine,x
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    ldx.b actor_now
    lda.b product_low+1
    clc
    adc.w actor_start_routine,x
    sta.w actor_altitude,x
    ldy.w actor_owner,x
    lda.w actor_map_x,y
    cmp.w actor_step_flags,x
    bne .L1
    lda.w actor_map_y,y
    cmp.w actor_mode,x
    beq .L2
.L1:
    lda.w actor_struck_choice,x
    sta.w actor_move_choice,x
    lda.w actor_first_script,x
    sta.w actor_attack_choice,x
    lda.w actor_struck_script,x
    sta.w actor_struck_choice,x
    lda.w actor_step_table,x
    sta.w actor_first_script,x
    lda.w actor_vanish_routine,x
    sta.w actor_struck_script,x
    lda.w actor_step,x
    sta.w actor_step_table,x
    lda.w actor_step_flags,x
    sta.w actor_vanish_routine,x
    lda.w actor_mode,x
    sta.w actor_step,x
    lda.w actor_map_x,y
    sta.w actor_step_flags,x
    lda.w actor_map_y,y
    sta.w actor_mode,x
.L2:
    rts

; @routine C2:79B8 EnemyTrailSignalFromBoss
; WHAT IT DOES: The first part of the row takes the boss's signal and shows it when it has gone through.
; HOW: The signal is $B4 of the boss's record, cleared once taken. It goes through $80 and $82 to $14, a
; step a frame; when $FFFF arrives there animation $13B starts.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C279B8, $C279C0)
EnemyTrailSignalFromBoss:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_mood,x
    sta.w actor_step_time,x
    lda.w actor_spell_waits,x
    sta.w actor_mood,x
    lda.w actor_start_routine,y
    sta.w actor_spell_waits,x
    lda.b word_zero
    sta.w actor_start_routine,y
    lda.w actor_step_time,x
    cmp.w #$FFFF
    bne .L1
    lda.w #$013B
    jsr.w ActorSetAnimation
.L1:
    rts

; @routine C2:79E3 EnemyTrailSignalFromPart
; WHAT IT DOES: A part farther back takes the signal from the part before it and shows it when it has gone
; through.
; HOW: As the first part does, but from $82 of the owner, which is left alone.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C279E3, $C279EB)
EnemyTrailSignalFromPart:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_mood,x
    sta.w actor_step_time,x
    lda.w actor_spell_waits,x
    sta.w actor_mood,x
    lda.w actor_mood,y
    sta.w actor_spell_waits,x
    lda.w actor_step_time,x
    cmp.w #$FFFF
    bne .L1
    lda.w #$013B
    jsr.w ActorSetAnimation
.L1:
    rts

; @routine C2:7A09 EnemyTrailSignalUnseen
; WHAT IT DOES: The same for a part that does not show the signal.
; HOW: The signal is still compared with $FFFF, but nothing comes of it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27A09, $C27A11)
EnemyTrailSignalUnseen:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_mood,x
    sta.w actor_step_time,x
    lda.w actor_spell_waits,x
    sta.w actor_mood,x
    lda.w actor_mood,y
    sta.w actor_spell_waits,x
    lda.w actor_step_time,x
    cmp.w #$FFFF
    bne .L1
.L1:
    rts

; The jump table of EnemyTrailUpdate.
    %at($C277AF, $C277BD)
EnemyTrailStateTable:
    dw lo16(EnemyTrailStart)
    dw lo16(EnemyTrailFollow)
    dw lo16(EnemyTrailBurst)
    dw lo16(EnemyTrailBurst)
    dw lo16(EnemyTrailBurst)
    dw lo16(EnemyTrailBurst)
    dw lo16(EnemyTrailBurst)
    dw lo16(EnemyTrailEnd)

; The jump table of EnemyTrailTurningUpdate.
    %at($C277C7, $C277D5)
EnemyTrailTurningStateTable:
    dw lo16(EnemyTrailTurningStart)
    dw lo16(EnemyTrailTurningFollow)
    dw lo16(EnemyTrailBurst)
    dw lo16(EnemyTrailBurst)
    dw lo16(EnemyTrailBurst)
    dw lo16(EnemyTrailBurst)
    dw lo16(EnemyTrailBurst)
    dw lo16(EnemyTrailEnd)
