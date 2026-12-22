; The two loose parts of the hovering boss: one below its body and one on the ground.

; @routine C2:8DCA HoverBodyUpdate
; WHAT IT DOES: Runs the state of the part that hangs on the boss's body.
; HOW: The state number ($94) picks the routine: start or follow.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the part may go.
    %at($C28DCA, $C28DC0)
HoverBodyUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (HoverBodyStateTable,x)

; @routine C2:8DD6 HoverBodyStart
; WHAT IT DOES: State 0: brings the part into play.
; HOW: Animation $157, the movement that keeps it on the boss, no animation remembered yet; then the next
; state at once.
; WAITS: no.
; Entry: nothing. Exit: true when the part may go.
    %at($C28DD6, $C28DCC)
HoverBodyStart:
    ldx.b actor_now
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$0157
    jsr.w ActorSetAnimation
    inc.w actor_state,x
    lda.w #lo16(HoverBodyMove)
    sta.w actor_move_routine,x
    stz.w actor_script_place,x

; @routine C2:8DF0 HoverBodyFollow
; WHAT IT DOES: State 1: touches the characters, shows the animation that goes with the boss's, and ends with
; the boss.
; HOW: The boss's frame number ($7A) picks an animation from a table; it is started only when it differs
; from the last one, kept in $B2. A boss in state 6 or later takes the part away.
; WAITS: no.
; Entry: nothing. Exit: true when the boss is going.
    %at($C28DF0, $C28DE6)
HoverBodyFollow:
    ldx.b actor_now
    jsr.w ActorOwnerHitsHero
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_state,y
    cmp.w #$0006
    bcs .L2
    lda.w actor_step,y
    asl a
    tax
    lda.l hover_body_animations,x
    ldx.b actor_now
    cmp.w actor_script_place,x
    beq .L1
    sta.w actor_script_place,x
    jsr.w ActorSetAnimation
.L1:
    clc
.L2:
    rts

; @routine C2:8E1A HoverBodyMove
; WHAT IT DOES: Movement each frame: keeps the part 8 right of the boss and 56 below, at the boss's height.
; HOW: Copies the place and the height from the record in $B0.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C28E1A, $C28E10)
HoverBodyMove:
    ldy.w actor_owner,x
    lda.w actor_map_x,y
    clc
    adc.w #$0008
    sta.w actor_map_x,x
    lda.w actor_map_y,y
    clc
    adc.w #$0038
    sta.w actor_map_y,x
    lda.w actor_altitude,y
    sta.w actor_altitude,x
    rts

; @routine C2:8E38 HoverShadowUpdate
; WHAT IT DOES: Runs the state of the part that stays under the boss.
; HOW: The state number ($94) picks the routine: start, follow or end.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the part may go.
    %at($C28E38, $C28E2E)
HoverShadowUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (HoverShadowStateTable,x)

; @routine C2:8E46 HoverShadowStart
; WHAT IT DOES: State 0: brings the part into play.
; HOW: Animation $15A, the movement that keeps it under the boss, no animation remembered yet; then the
; next state at once.
; WAITS: no.
; Entry: nothing. Exit: false, the part stays.
    %at($C28E46, $C28E3C)
HoverShadowStart:
    ldx.b actor_now
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$015A
    jsr.w ActorSetAnimation
    inc.w actor_state,x
    lda.w #lo16(HoverShadowMove)
    sta.w actor_move_routine,x
    stz.w actor_script_place,x

; @routine C2:8E60 HoverShadowFollow
; WHAT IT DOES: State 1: shows the animation that goes with the boss's, until the boss is going.
; HOW: The boss's frame number ($7A) picks an animation from a table, started only when it changes. With the
; boss in state 6 or later animation $133 starts and the last state follows.
; WAITS: no.
; Entry: nothing. Exit: false, the part stays.
    %at($C28E60, $C28E56)
HoverShadowFollow:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_state,y
    cmp.w #$0006
    bcs .L2
    lda.w actor_step,y
    asl a
    tax
    lda.l hover_shadow_animations,x
    ldx.b actor_now
    cmp.w actor_script_place,x
    beq .L1
    sta.w actor_script_place,x
    jsr.w ActorSetAnimation
.L1:
    clc
    rts
.L2:
    inc.w actor_state,x
    lda.w #$0133
    jsr.w ActorSetAnimation
    clc
    rts

; @routine C2:8E90 HoverShadowEnd
; WHAT IT DOES: State 2: the part is finished.
; HOW: Hands back carry set, which takes the actor away.
; WAITS: no.
; Entry: nothing. Exit: true, the actor is done.
    %at($C28E90, $C28E86)
HoverShadowEnd:
    sec
    rts

; @routine C2:8E92 HoverShadowMove
; WHAT IT DOES: Movement each frame: keeps the part under the boss, higher on the screen the higher the boss
; flies.
; HOW: Copies the boss's place, then takes half the boss's height from the place up and down.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C28E92, $C28E88)
HoverShadowMove:
    ldy.w actor_owner,x
    lda.w actor_map_x,y
    sta.w actor_map_x,x
    lda.w actor_map_y,y
    sta.w actor_map_y,x
    lda.w actor_altitude,y
    lsr a
    eor.b word_ones
    inc a
    clc
    adc.w actor_map_y,x
    sta.w actor_map_y,x
    rts

; The jump table of HoverBodyUpdate.
    %at($C28DD2, $C28DC8)
HoverBodyStateTable:
    dw lo16(HoverBodyStart)
    dw lo16(HoverBodyFollow)

; The jump table of HoverShadowUpdate.
    %at($C28E40, $C28E36)
HoverShadowStateTable:
    dw lo16(HoverShadowStart)
    dw lo16(HoverShadowFollow)
    dw lo16(HoverShadowEnd)
