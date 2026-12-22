; A boss's two side parts, which copy its place and pictures, and the letting go of a caught character.

; @routine C2:5329 EnemySideBossLetGo
; WHAT IT DOES: Lets go of the character the boss had caught.
; HOW: Unless the character's field $60 is in use or the boss itself is beaten (bit 15 of $190), animation
; $0E goes to $1E5 of his record. In any case his $1B4 becomes 1, which ends the hold at once, and bit 7 of
; $0E is taken off.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C25329, $C2534A)
EnemySideBossLetGo:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    sep #$20
    lda.w actor_effect,y
    bne .L1
    lda.w actor_conditions,x
    bmi .L1
    lda.b #$0E
    sta.w actor_act_wanted,y
.L1:
    lda.b #$01
    sta.w actor_held_time,y
    lda.b #$7F
    and.w actor_look_marks,y
    sta.w actor_look_marks,y
    rep #$20
    rts

; @routine C2:5354 EnemySidePartUpdate
; WHAT IT DOES: One frame of a side part, an actor of its own that belongs to a boss.
; HOW: The state in the record ($94) picks the routine: 0 starts, 1 follows.
; WAITS: no.
; Entry: self, the part's record. Exit: true when the part is to go.
    %at($C25354, $C25375)
EnemySidePartUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemySidePartStateTable,x)

; @routine C2:5360 EnemySidePartStart
; WHAT IT DOES: Start of a side part: puts it in play with its first picture and its movement.
; HOW: Next state, animation $87 (kept in $B4 to notice a change), the movement routine in $90. The second
; part ($B2 not 0) is turned over by bit 6 of $98. The first follow step comes in the same frame. The US
; version first writes $C7 to $A2.
; WAITS: no.
; Entry: nothing. Exit: true when the part is to go.
    %at($C25360, $C25381)
EnemySidePartStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    inc.w actor_state,x
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$0087
    sta.w actor_start_routine,x
    jsr.w ActorSetAnimation
    lda.w #lo16(EnemySidePartMove)
    sta.w actor_move_routine,x
    lda.w actor_script_place,x
    beq EnemySidePartFollow
    lda.w actor_look,x
    ora.w #$0040
    sta.w actor_look,x

; @routine C2:538B EnemySidePartFollow
; WHAT IT DOES: Keeps a side part's picture in step with its owner until the owner is beaten.
; HOW: The owner's record is in $B0; from the owner's state 6 on the part goes.
; WAITS: no.
; Entry: nothing. Exit: true when the part is to go.
    %at($C2538B, $C253A9)
EnemySidePartFollow:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_state,y
    cmp.w #$0006
    bcs .L1
    jsr.w EnemySidePartPicture
    clc
    rts
.L1:
    sec
    rts

; @routine C2:539F EnemySidePartMove
; WHAT IT DOES: Movement each frame: the part stands where its owner does.
; HOW: 40 dots nearer to the front than the owner and 80 higher, so that it shows 40 dots above him.
; WAITS: no.
; Entry: self, the part's record. Exit: nothing.
    %at($C2539F, $C253BD)
EnemySidePartMove:
    ldy.w actor_owner,x
    lda.w actor_map_y,y
    clc
    adc.w #$0028
    sta.w actor_map_y,x
    lda.w actor_map_x,y
    sta.w actor_map_x,x
    lda.w actor_altitude,y
    clc
    adc.w #$0050
    sta.w actor_altitude,x
    rts

; @routine C2:53BD EnemySidePartPicture
; WHAT IT DOES: Gives a side part the animation that goes with its owner's present picture.
; HOW: The owner's $7A picks a word from a table; the first and the second part ($B2) have one each. A new
; animation is started only if it is not the one in $B4.
; WAITS: no.
; Entry: self, the part's record; owner, the boss's. Exit: nothing.
    %at($C253BD, $C253DB)
EnemySidePartPicture:
    lda.w actor_script_place,x
    bne .L1
    lda.w actor_step,y
    asl a
    tax
    lda.l side_part_animations_first,x
    ldx.b actor_now
    cmp.w actor_start_routine,x
    beq .L2
    sta.w actor_start_routine,x
    jsr.w ActorSetAnimation
    bra .L2
.L1:
    lda.w actor_step,y
    asl a
    tax
    lda.l side_part_animations_second,x
    ldx.b actor_now
    cmp.w actor_start_routine,x
    beq .L2
    sta.w actor_start_routine,x
    jsr.w ActorSetAnimation
.L2:
    rts

; The jump table of EnemySidePartUpdate.
    %at($C2535C, $C2537D)
EnemySidePartStateTable:
    dw lo16(EnemySidePartStart)
    dw lo16(EnemySidePartFollow)
