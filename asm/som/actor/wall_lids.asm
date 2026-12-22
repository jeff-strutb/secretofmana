; The two pictures that go with the wall's eyes and change as the eyes do.

; @routine C2:8374 EnemyWallLeftLidUpdate
; WHAT IT DOES: Runs the state of the picture that goes with the left eye.
; HOW: The state number ($94) picks the routine: start or follow.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the picture may go.
    %at($C28374, $C2836F)
EnemyWallLeftLidUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyWallLeftLidStateTable,x)

; @routine C2:8380 EnemyWallLeftLidStart
; WHAT IT DOES: State 0: brings the picture into play.
; HOW: Animation $12C, height 0, $22 at $07FF; then state 1 at once.
; WAITS: no.
; Entry: nothing. Exit: true when the wall is gone.
    %at($C28380, $C2837B)
EnemyWallLeftLidStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$012C
    jsr.w ActorSetAnimation
    stz.w actor_altitude,x
    lda.w #$07FF
    sta.w actor_screen_y,x
    inc.w actor_state,x

; @routine C2:839D EnemyWallLeftLidFollow
; WHAT IT DOES: State 1: changes with the left eye until the wall is gone.
; HOW: The wall's record is in $B2, the eye's in $B0.
; WAITS: no.
; Entry: nothing. Exit: true when the wall is gone.
    %at($C2839D, $C28395)
EnemyWallLeftLidFollow:
    ldx.b actor_now
    ldy.w actor_script_place,x
    lda.w actor_state,y
    cmp.w #$0006
    beq .L1
    jsr.w EnemyWallLeftLidPicture
    clc
    rts
.L1:
    sec
    rts

; @routine C2:83B1 EnemyWallLeftLidPicture
; WHAT IT DOES: Starts the animation that goes with the left eye's picture.
; HOW: The picture's address is looked for in a list of three; the animation ($12C, $12B or $12A) stands at
; the same place of a second list. Any other picture changes nothing.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C283B1, $C283A9)
EnemyWallLeftLidPicture:
    ldy.w actor_owner,x
    lda.w actor_picture,y
    sta.b actor_scratch_1
    ldx.w #$0000
.L1:
    lda.l enemy_wall_left_pictures,x
    cmp.b actor_scratch_1
    beq .L2
    inx
    inx
    cpx.w #$0006
    bne .L1
    sec
    rts
.L2:
    lda.l enemy_wall_left_animations,x
    ldx.b actor_now
    jsr.w ActorSetAnimation
    clc
    rts

; @routine C2:83D8 EnemyWallRightLidUpdate
; WHAT IT DOES: Runs the state of the picture that goes with the right eye.
; HOW: The state number ($94) picks the routine: start, follow, gone.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the picture may go.
    %at($C283D8, $C283D0)
EnemyWallRightLidUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyWallRightLidStateTable,x)

; @routine C2:83E6 EnemyWallRightLidStart
; WHAT IT DOES: State 0: brings the picture into play.
; HOW: Animation $132, height 0, $22 at $07FF; then state 1 at once.
; WAITS: no.
; Entry: nothing. Exit: false, the picture stays.
    %at($C283E6, $C283DE)
EnemyWallRightLidStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$0132
    jsr.w ActorSetAnimation
    stz.w actor_altitude,x
    lda.w #$07FF
    sta.w actor_screen_y,x
    inc.w actor_state,x

; @routine C2:8403 EnemyWallRightLidFollow
; WHAT IT DOES: State 1: stays on the wall and changes with the right eye until the wall is gone.
; HOW: The place is the wall's own. With the wall in its last state animation $133 starts and state 2
; follows.
; WAITS: no.
; Entry: nothing. Exit: false, the picture stays.
    %at($C28403, $C283F8)
EnemyWallRightLidFollow:
    ldx.b actor_now
    ldy.w actor_script_place,x
    lda.w actor_state,y
    cmp.w #$0006
    beq .L1
    lda.w actor_map_x,y
    sta.w actor_map_x,x
    lda.w actor_map_y,y
    sta.w actor_map_y,x
    jsr.w EnemyWallRightLidPicture
    clc
    rts
.L1:
    lda.w #$0133
    jsr.w ActorSetAnimation
    inc.w actor_state,x
    clc
    rts

; @routine C2:842C EnemyWallRightLidEnd
; WHAT IT DOES: State 2: the picture is finished.
; HOW: Hands back carry set, which takes the actor away.
; WAITS: no.
; Entry: nothing. Exit: true, the actor is done.
    %at($C2842C, $C28421)
EnemyWallRightLidEnd:
    sec
    rts

; @routine C2:842E EnemyWallRightLidPicture
; WHAT IT DOES: Starts the animation that goes with the right eye's picture.
; HOW: As for the left eye, with lists of its own; the animations are $132, $131 and $130.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C2842E, $C28423)
EnemyWallRightLidPicture:
    ldy.w actor_owner,x
    lda.w actor_picture,y
    sta.b actor_scratch_1
    ldx.w #$0000
.L1:
    lda.l enemy_wall_right_pictures,x
    cmp.b actor_scratch_1
    beq .L2
    inx
    inx
    cpx.w #$0006
    bne .L1
    sec
    rts
.L2:
    lda.l enemy_wall_right_animations,x
    ldx.b actor_now
    jsr.w ActorSetAnimation
    clc
    rts

; The jump table of EnemyWallLeftLidUpdate.
    %at($C2837C, $C28377)
EnemyWallLeftLidStateTable:
    dw lo16(EnemyWallLeftLidStart)
    dw lo16(EnemyWallLeftLidFollow)

; The jump table of EnemyWallRightLidUpdate.
    %at($C283E0, $C283D8)
EnemyWallRightLidStateTable:
    dw lo16(EnemyWallRightLidStart)
    dw lo16(EnemyWallRightLidFollow)
    dw lo16(EnemyWallRightLidEnd)
