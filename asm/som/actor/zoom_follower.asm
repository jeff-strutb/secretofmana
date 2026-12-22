; The actor that keeps a boss's picture on the turning layer: its size and its slow roll.

; @routine C2:8883 EnemyZoomFollowerUpdate
; WHAT IT DOES: Runs the state of the actor that draws the boss on the turning layer.
; HOW: The state number ($94) picks the routine: start, follow, end.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the actor may go.
    %at($C28883, $C28879)
EnemyZoomFollowerUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyZoomFollowerStateTable,x)

; @routine C2:8891 EnemyZoomFollowerStart
; WHAT IT DOES: State 0: brings the actor into play and sets the turning layer up.
; HOW: Animation $10F, the shake and the angle at 0, the size number at its goal at once. The two numbers
; at $02D5 and $02D7 are set to 48 and 32, twice over. Outside its picture the layer is empty ($C0 to
; M7SEL). Then state 1 at once.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C28891, $C28887)
EnemyZoomFollowerStart:
    ldx.b actor_now
    lda.w #$0001
    sta.w actor_in_use,x
    inc.w actor_state,x
    lda.w #$010F
    jsr.w ActorSetAnimation
    stz.w actor_owner,x
    stz.w actor_script_place,x
    lda.w actor_attack_choice,x
    sta.w actor_start_routine,x
    lda.w #$0030
    sta.w turn_centre_x
    lda.w #$0020
    sta.w turn_centre_y
    lda.w #$0030
    sta.w turn_centre_x
    lda.w #$0020
    sta.w turn_centre_y
    sep #$20
    lda.b #$C0
    sta.l M7SEL
    rep #$20

; @routine C2:88D0 EnemyZoomFollowerFollow
; WHAT IT DOES: State 1: keeps the picture on the boss, brings its size to the goal and makes it throb.
; HOW: The place is the boss's, 16 higher. The size number ($B4) goes one step to its goal; a sine divided
; by 30 is added to it, while the boss is hit ($B2 of the boss) four times as fast and divided by 15. The
; sine and cosine of the angle in $B2, which stays 0, times that size make the four numbers of the turning
; layer at $02CD to $02D3. With the boss in its last state animation $17B starts and state 2 follows.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C288D0, $C288C6)
EnemyZoomFollowerFollow:
    ldx.b actor_now
    ldy.w actor_move_choice,x
    lda.w actor_map_x,y
    sta.w actor_map_x,x
    lda.w actor_map_y,y
    sec
    sbc.w #$0010
    sta.w actor_map_y,x
    jsr.w EnemyZoomStep
    ldx.b actor_now
    lda.w actor_owner,x
    jsr.w ActorSine
    sta.b multiply_a
    ldx.b actor_now
    ldy.w actor_move_choice,x
    lda.w actor_script_place,y
    bne .L1
    lda.w actor_owner,x
    clc
    adc.w #$0040
    sta.w actor_owner,x
    lda.w #$001E
    bra .L2
.L1:
    lda.w actor_owner,x
    clc
    adc.w #$0100
    sta.w actor_owner,x
    lda.w #$000F
.L2:
    sta.b multiply_b
    jsr.w ActorDivideSignedWords
    ldx.b actor_now
    lda.b product_low
    clc
    adc.w actor_start_routine,x
    sta.b actor_scratch_1
    ldx.b actor_now
    lda.w actor_script_place,x
    jsr.w ActorSine
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.w actor_script_place,x
    jsr.w ActorCosine
    sta.b actor_scratch_3
    lda.b actor_scratch_3
    sta.b multiply_a
    lda.b actor_scratch_1
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    sta.b actor_scratch_4
    lda.b actor_scratch_2
    sta.b multiply_a
    lda.b actor_scratch_1
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    sta.b actor_scratch_5
    lda.b actor_scratch_2
    eor.b word_ones
    inc a
    sta.b multiply_a
    lda.b actor_scratch_1
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    sta.b actor_scratch_6
    lda.b actor_scratch_4
    sta.w turn_matrix_a
    lda.b actor_scratch_5
    sta.w turn_matrix_b
    lda.b actor_scratch_6
    sta.w turn_matrix_c
    lda.b actor_scratch_4
    sta.w turn_matrix_d
    ldx.b actor_now
    ldy.w actor_move_choice,x
    lda.w actor_state,y
    cmp.w #$0006
    bne .L3
    inc.w actor_state,x
    lda.w #$017B
    jsr.w ActorSetAnimation
.L3:
    clc
    rts

; The jump table of EnemyZoomFollowerUpdate.
    %at($C2888B, $C28881)
EnemyZoomFollowerStateTable:
    dw lo16(EnemyZoomFollowerStart)
    dw lo16(EnemyZoomFollowerFollow)
    dw lo16(EnemyZoomFollowerEnd)
