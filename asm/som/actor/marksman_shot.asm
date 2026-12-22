; The shot of the boss that shoots along a row: it steers itself towards a character and bursts on him.

; @routine C2:7456 EnemyMarksmanShotUpdate
; WHAT IT DOES: Runs the state of the shot.
; HOW: The state number ($94) picks one of three routines: start, fly, burst.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the shot may go.
    %at($C27456, $C27467)
EnemyMarksmanShotUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyMarksmanShotStateTable,x)

; @routine C2:7464 EnemyMarksmanShotStart
; WHAT IT DOES: State 0 of the shot: brings it into play.
; HOW: Animation $104 and the common movement by speed.
; WAITS: no.
; Entry: nothing. Exit: false, the shot stays.
    %at($C27464, $C27475)
EnemyMarksmanShotStart:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w #$0104
    jsr.w ActorSetAnimation
    stz.w actor_script_place,x
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #lo16(ActorMoveFree)
    sta.w actor_move_routine,x
    clc
    rts

; @routine C2:7480 EnemyMarksmanShotFly
; WHAT IT DOES: State 1 of the shot: steers it towards its character and turns its picture the way it flies.
; HOW: The character's direction picks a change of speed from the table at DC:E545, with no speed above 4.
; The direction of the speed itself then picks one of eight animations and the two bits that mirror it. On a
; hit it gets the burst, animation $15C, with colour run $27. The hit is also reported when the boss is gone;
; then the record handed back is the boss's, and the burst is started there and not on the shot.
; WAITS: no.
; Entry: nothing. Exit: false, the shot stays.
    %at($C27480, $C27491)
EnemyMarksmanShotFly:
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    jsr.w ActorHeroDirection8
    ldx.b actor_now
    sta.w actor_hero_direction,x
    lda.w #$0004
    sta.b setup_progress
    lda.w #$DC00
    sta.b actor_scratch_pointer+1
    lda.w #$E545
    sta.b actor_scratch_pointer
    jsr.w ActorSpeedUpTowards
    lda.w actor_speed_x,x
    sta.b multiply_a
    lda.w actor_speed_y,x
    sta.b multiply_b
    stz.b product_low
    stz.b remainder
    jsr.w ActorDirectionOf8
    asl a
    tax
    lda.l marksman_shot_mirrors,x
    sta.b actor_scratch_2
    lda.l marksman_shot_animations,x
    ldx.b actor_now
    jsr.w ActorSetAnimation
    lda.w actor_look,x
    and.w #$FF3F
    ora.b actor_scratch_2
    sta.w actor_look,x
    lda.w actor_map_y,x
    sta.w actor_screen_y,x
    jsr.w ActorMissileIsOver
    bcs .L1
    rts
.L1:
    lda.w #$015C
    jsr.w ActorSetAnimation
    lda.w #$0027
    jsr.w ActorUnpackToRam
    ldx.b actor_now
    inc.w actor_state,x
    stz.w actor_move_routine,x
    clc
    rts

; @routine C2:74EE EnemyMarksmanShotBurst
; WHAT IT DOES: State 2 of the shot: waits for the end of the burst.
; HOW: $9E of the record is 0 once the animation is over.
; WAITS: no.
; Entry: nothing. Exit: true when the shot may go.
    %at($C274EE, $C274FF)
EnemyMarksmanShotBurst:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    sec
    rts
.L1:
    clc
    rts

; The jump table of EnemyMarksmanShotUpdate.
    %at($C2745E, $C2746F)
EnemyMarksmanShotStateTable:
    dw lo16(EnemyMarksmanShotStart)
    dw lo16(EnemyMarksmanShotFly)
    dw lo16(EnemyMarksmanShotBurst)
