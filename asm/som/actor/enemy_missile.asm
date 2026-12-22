; A thing a boss sends out: it opens, flies up, comes down on a character and bursts.

; @routine C2:89D1 EnemyMissileUpdate
; WHAT IT DOES: Runs the missile's state for this frame.
; HOW: The state number ($94) picks the routine: start, open, fly, burst.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the missile is done and may go.
    %at($C289D1, $C289C7)
EnemyMissileUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyMissileStateTable,x)

; @routine C2:89E1 EnemyMissileStart
; WHAT IT DOES: State 0: brings the missile into play with its opening animation.
; HOW: Marks the record as in use, goes to the next state, starts animation $10C and runs that state at once.
; WAITS: no.
; Entry: nothing. Exit: false, the missile stays.
    %at($C289E1, $C289D7)
EnemyMissileStart:
    ldx.b actor_now
    lda.w #$0001
    sta.w actor_in_use,x
    inc.w actor_state,x
    lda.w #$010C
    jsr.w ActorSetAnimation

; @routine C2:89F2 EnemyMissileOpen
; WHAT IT DOES: State 1: waits for the opening animation to end, then lets the missile fly.
; HOW: Once the animation is over it starts animation $10D, sets the height to 16, the speed upwards $C6
; and $B4, which holds that of the frame before, to 30, and the movement routine that adds the speed to the
; place.
; WAITS: no.
; Entry: nothing. Exit: false, the missile stays.
    %at($C289F2, $C289E8)
EnemyMissileOpen:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    inc.w actor_state,x
    lda.w #$010D
    jsr.w ActorSetAnimation
    lda.w #$0010
    sta.w actor_altitude,x
    lda.w #$001E
    sta.w actor_rise,x
    sta.w actor_start_routine,x
    lda.w #lo16(ActorMoveFree)
    sta.w actor_move_routine,x
.L1:
    clc
    rts

; @routine C2:8A19 EnemyMissileFly
; WHAT IT DOES: State 2: the missile flies up, turns over a character and comes down on him, then bursts.
; HOW: In the frame its speed upwards $C6 turns negative, when that of the frame before, $B4, is not yet, it
; is put on the place of the character whose record $B2 holds. $C6 is then copied to $B4. At height 0
; animation $10E starts and height, movement and $B4 are cleared.
; WAITS: no.
; Entry: nothing. Exit: false, the missile stays.
    %at($C28A19, $C28A0F)
EnemyMissileFly:
    ldx.b actor_now
    lda.w actor_rise,x
    bpl .L1
    lda.w actor_start_routine,x
    bmi .L1
    ldy.w actor_script_place,x
    lda.w hero_x,y
    sta.w actor_map_x,x
    lda.w hero_y,y
    sta.w actor_map_y,x
.L1:
    lda.w actor_rise,x
    sta.w actor_start_routine,x
    lda.w actor_altitude,x
    bne .L2
    inc.w actor_state,x
    lda.w #$010E
    jsr.w ActorSetAnimation
    stz.w actor_altitude,x
    stz.w actor_move_routine,x
    stz.w actor_start_routine,x
.L2:
    clc
    rts

; @routine C2:8A53 EnemyMissileBurst
; WHAT IT DOES: State 3: the burst, which touches the characters once and ends with its animation.
; HOW: As long as $B4 is 0 the touch is tried; when it takes, $B4 becomes $FFFF and it is not tried again.
; WAITS: no.
; Entry: nothing. Exit: true when the animation is over.
    %at($C28A53, $C28A49)
EnemyMissileBurst:
    ldx.b actor_now
    lda.w actor_start_routine,x
    bne .L1
    jsr.w ActorMissileIsOver
    bcc .L1
    ldx.b actor_now
    lda.b word_ones
    sta.w actor_start_routine,x
.L1:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L2
    sec
    rts
.L2:
    clc
    rts

; The jump table of EnemyMissileUpdate.
    %at($C289D9, $C289CF)
EnemyMissileStateTable:
    dw lo16(EnemyMissileStart)
    dw lo16(EnemyMissileOpen)
    dw lo16(EnemyMissileFly)
    dw lo16(EnemyMissileBurst)
