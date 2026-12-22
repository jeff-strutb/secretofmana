; What the lifting boss sends out: a short picture at its place, and a shot that follows a character.

; @routine C2:6C9F EnemyGrabberPuffUpdate
; WHAT IT DOES: Runs the state of the short picture at the boss's place.
; HOW: The state number ($94) picks one of two routines: start, wait.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the picture may go.
    %at($C26C9F, $C26CAF)
EnemyGrabberPuffUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyGrabberPuffStateTable,x)

; @routine C2:6CAB EnemyGrabberPuffStart
; WHAT IT DOES: State 0 of the short picture: brings it into play.
; HOW: Animation $D9, drawing place $07FF, which is in front of everything, then the next state at once.
; WAITS: no.
; Entry: nothing. Exit: true when the picture may go.
    %at($C26CAB, $C26CBB)
EnemyGrabberPuffStart:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w #$00D9
    jsr.w ActorSetAnimation
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$07FF
    sta.w actor_screen_y,x

; @routine C2:6CC2 EnemyGrabberPuffWait
; WHAT IT DOES: State 1 of the short picture: lets it stand for 38 frames.
; HOW: Compares the actor's count of frames.
; WAITS: no.
; Entry: nothing. Exit: true when the time is over.
    %at($C26CC2, $C26CD2)
EnemyGrabberPuffWait:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0026
    rts

; @routine C2:6D6F EnemyGrabberShotUpdate
; WHAT IT DOES: Runs the state of the shot.
; HOW: The state number ($94) picks one of two routines: start, fly.
; WAITS: no.
; Entry: nothing. Exit: true when the shot may go.
    %at($C26D6F, $C26D7F)
EnemyGrabberShotUpdate:
    ldx.b actor_now
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyGrabberShotStateTable,x)

; @routine C2:6D7D EnemyGrabberShotStart
; WHAT IT DOES: State 0 of the shot: brings it into play.
; HOW: Animation $E5 on the ground, on the same layer of the map as the character ($0B), with the common
; movement by speed, then the next state's work at once.
; WAITS: no.
; Entry: nothing. Exit: true when the shot may go.
    %at($C26D7D, $C26D8D)
EnemyGrabberShotStart:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w #$00E5
    jsr.w ActorSetAnimation
    stz.w actor_script_place,x
    stz.w actor_altitude,x
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    sep #$20
    lda.w actor_plane,y
    sta.w actor_plane,x
    rep #$20
    lda.w #lo16(ActorMoveFree)
    sta.w actor_move_routine,x

; @routine C2:6DAE EnemyGrabberShotFly
; WHAT IT DOES: State 1 of the shot: steers it towards the character until it hits.
; HOW: His direction picks a change of speed from the table at DC:E440, with no speed above 2. A counter in
; $B2 looks meant to do this only every third frame, but the test is the wrong way round: the count is put
; back to 0 each time and the shot is steered in every frame. The place down is also its drawing place.
; WAITS: no.
; Entry: nothing. Exit: true when the shot may go.
    %at($C26DAE, $C26DBE)
EnemyGrabberShotFly:
    ldx.b actor_now
    inc.w actor_script_place,x
    lda.w actor_script_place,x
    cmp.w #$0003
    bcs .L1
    stz.w actor_script_place,x
    lda.w actor_nearest_hero,x
    jsr.w ActorHeroDirection8
    ldx.b actor_now
    sta.w actor_hero_direction,x
    lda.w #$0002
    sta.b setup_progress
    lda.w #$DC00
    sta.b actor_scratch_pointer+1
    lda.w #$E440
    sta.b actor_scratch_pointer
    jsr.w ActorSpeedUpTowards
.L1:
    lda.w actor_map_y,x
    sta.w actor_screen_y,x
    jsr.w ActorMissileIsOver
    bcs .L2
.L2:
    rts

; The jump table of EnemyGrabberPuffUpdate.
    %at($C26CA7, $C26CB7)
EnemyGrabberPuffStateTable:
    dw lo16(EnemyGrabberPuffStart)
    dw lo16(EnemyGrabberPuffWait)

; The jump table of EnemyGrabberShotUpdate.
    %at($C26D79, $C26D89)
EnemyGrabberShotStateTable:
    dw lo16(EnemyGrabberShotStart)
    dw lo16(EnemyGrabberShotFly)
