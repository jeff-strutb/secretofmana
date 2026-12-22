; The boss picture on the turning layer: the slow change of its size, and the end of its follower.

; @routine C2:8997 EnemyZoomFollowerEnd
; WHAT IT DOES: Last state of the actor that keeps a boss's picture on the turning layer: it is finished.
; HOW: Hands back carry set, which takes the actor away.
; WAITS: no.
; Entry: nothing. Exit: true, the actor is done.
    %at($C28997, $C2898D)
EnemyZoomFollowerEnd:
    sec
    rts

; @routine C2:8999 EnemyZoomStep
; WHAT IT DOES: Moves the picture's size one step the way this kind of follower goes.
; HOW: The variant in the actor's record ($42) picks the routine: 0 lets the size number rise, 1 lets it
; fall.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C28999, $C2898F)
EnemyZoomStep:
    lda.w actor_variant,x
    asl a
    tax
    jmp.w (EnemyZoomDirectionTable,x)

; @routine C2:89A5 EnemyZoomRaise
; WHAT IT DOES: Raises the size number by one until it is at its goal. A higher number draws a smaller
; picture.
; HOW: The number is $B4 of the record, the goal $B8. At or past the goal it is set to the goal.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C289A5, $C2899B)
EnemyZoomRaise:
    ldx.b actor_now
    lda.w actor_start_routine,x
    cmp.w actor_attack_choice,x
    bcs .L1
    inc.w actor_start_routine,x
    rts
.L1:
    lda.w actor_attack_choice,x
    sta.w actor_start_routine,x
    rts

; @routine C2:89BA EnemyZoomLower
; WHAT IT DOES: Lowers the size number by one until it is at its goal, so that the picture grows.
; HOW: The number is $B4 of the record, the goal $B8. At or below the goal it is set to the goal.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C289BA, $C289B0)
EnemyZoomLower:
    ldx.b actor_now
    lda.w actor_start_routine,x
    cmp.w actor_attack_choice,x
    beq .L1
    bcc .L1
    dec.w actor_start_routine,x
    rts
.L1:
    lda.w actor_attack_choice,x
    sta.w actor_start_routine,x
    rts

; The jump table of EnemyZoomStep.
    %at($C289A1, $C28997)
EnemyZoomDirectionTable:
    dw lo16(EnemyZoomRaise)
    dw lo16(EnemyZoomLower)
