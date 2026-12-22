; Moving an actor by its speed when it is up to the caller whether it slides along what is in its way.

; @routine C2:0A47 ActorMoveChoosing
; WHAT IT DOES: Moves an actor by its speed in whole dots; the caller says whether it slides.
; HOW: First across, then down. If a wall or a character is there the step is taken back and, unless bit 0 of
; the order is set, a routine tries to move the actor a little along the other axis.
; WAITS: no.
; Entry: order, whose bit 0 forbids sliding; self, the actor's record. Exit: the record.
    %at($C20A47, $C20A47)
ActorMoveChoosing:
    sta.b actor_move_order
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
    lda.b actor_move_order
    bit.w #$0001
    bne .L2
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
    lda.b actor_move_order
    bit.w #$0001
    bne .L4
    jsr.w ActorSlideAcross
.L4:
    rts

; @routine C2:0A9A ActorMoveFineUnused
; WHAT IT DOES: Moves an actor by its speed with fractions of a dot, without any sliding. Nothing calls it.
; HOW: First across, then down; a step that ends in a wall or a character is taken back. The order is
; stored but not looked at.
; WAITS: no.
; Entry: order, not used; self, the actor's record. Exit: nothing.
    %at($C20A9A, $C20A9A)
ActorMoveFineUnused:
    sta.b actor_move_order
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
.L4:
    rts
