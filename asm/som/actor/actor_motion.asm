; Moving an actor by its speed, with walls and characters in the way.

; @routine C2:36BC ActorMoveWhole
; WHAT IT DOES: Moves an actor by its speed in whole dots and lets it slide along what is in its way.
; HOW: First across, then down. If a wall or a character is there the step is taken back and a routine tries
; to move the actor a little along the other axis.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C236BC, $C23699)
ActorMoveWhole:
    lda.w actor_map_x,x
    clc
    adc.w actor_speed_x,x
    sta.w actor_map_x,x
    jsr.w ActorTouchesWall
    bcs .L1
    jsr.w ActorTouchesHero
    bcc .L2
.L1:
    lda.w actor_map_x,x
    sec
    sbc.w actor_speed_x,x
    sta.w actor_map_x,x
    jsr.w ActorSlideDown
.L2:
    lda.w actor_map_y,x
    clc
    adc.w actor_speed_y,x
    sta.w actor_map_y,x
    jsr.w ActorTouchesWall
    bcs .L3
    jsr.w ActorTouchesHero
    bcc .L4
.L3:
    lda.w actor_map_y,x
    sec
    sbc.w actor_speed_y,x
    sta.w actor_map_y,x
    jsr.w ActorSlideAcross
.L4:
    rts

; @routine C2:36FF ActorMoveFine
; WHAT IT DOES: Moves an actor by its speed, fractions of a dot too, and lets it slide along what is in its
; way.
; HOW: As the move in whole dots, with places and speeds of two words, the fraction and the whole number.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C236FF, $C236DC)
ActorMoveFine:
    lda.w actor_x_part,x
    clc
    adc.w actor_speed_x_part,x
    sta.w actor_x_part,x
    lda.w actor_map_x,x
    adc.w actor_speed_x,x
    sta.w actor_map_x,x
    jsr.w ActorTouchesWall
    bcs .L1
    jsr.w ActorTouchesHero
    bcc .L2
.L1:
    lda.w actor_x_part,x
    sec
    sbc.w actor_speed_x_part,x
    sta.w actor_x_part,x
    lda.w actor_map_x,x
    sbc.w actor_speed_x,x
    sta.w actor_map_x,x
    jsr.w ActorSlideDown
.L2:
    lda.w actor_y_part,x
    clc
    adc.w actor_speed_y_part,x
    sta.w actor_y_part,x
    lda.w actor_map_y,x
    adc.w actor_speed_y,x
    sta.w actor_map_y,x
    jsr.w ActorTouchesWall
    bcs .L3
    jsr.w ActorTouchesHero
    bcc .L4
.L3:
    lda.w actor_y_part,x
    sec
    sbc.w actor_speed_y_part,x
    sta.w actor_y_part,x
    lda.w actor_map_y,x
    sbc.w actor_speed_y,x
    sta.w actor_map_y,x
    jsr.w ActorSlideAcross
.L4:
    rts

; @routine C2:3F4C ActorMoveFree
; WHAT IT DOES: Moves an actor by its speed in whole dots, through everything.
; HOW: The ground under it is still looked up, but what is found does not stop it.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C23F4C, $C23F26)
ActorMoveFree:
    lda.w actor_map_x,x
    clc
    adc.w actor_speed_x,x
    sta.w actor_map_x,x
    lda.w actor_map_y,x
    clc
    adc.w actor_speed_y,x
    sta.w actor_map_y,x
    jsr.w ActorTouchesWall
    rts
