; A thing that circles round a boss: its two angles and its place on the circle.

; @routine C2:649D EnemyCirclerTurn
; WHAT IT DOES: Turns the circling part on by one frame and works out where on its circle it is.
; HOW: The angle for the way across ($B0) goes on by 42 of 1024, the one for the way down ($B2) by 32, so the
; two drift apart and the circle keeps changing its shape. The sine of the first goes to $0295, the cosine of
; the second to $0297.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C2649D, $C264B3)
EnemyCirclerTurn:
    lda.w actor_owner,x
    clc
    adc.w #$002A
    sta.w actor_owner,x
    jsr.w ActorSine
    sta.b actor_scratch_1
    ldx.b actor_now
    lda.w actor_script_place,x
    clc
    adc.w #$0020
    sta.w actor_script_place,x
    jsr.w ActorCosine
    sta.b actor_scratch_2
    rts

; @routine C2:64BE EnemyCirclerPlace
; WHAT IT DOES: Puts the circling part at its place round the actor it belongs to.
; HOW: $BA of the record names the actor in the middle, $B4 is the radius and $B6 and $B8 a fixed offset. The
; sine at $0295 and the cosine at $0297 are each multiplied by the radius. The offset and the middle are
; added in one chain, so a carry out of the first sum adds one dot.
; WAITS: no.
; Entry: self, the actor's record; the sines of EnemyCirclerTurn. Exit: nothing.
    %at($C264BE, $C264D4)
EnemyCirclerPlace:
    lda.w actor_struck_choice,x
    tax
    lda.w actor_map_x,x
    sta.b actor_scratch_3
    lda.w actor_map_y,x
    sta.b actor_scratch_4
    ldx.b actor_now
    lda.w actor_start_routine,x
    sta.b multiply_a
    lda.b actor_scratch_1
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    ldx.b actor_now
    clc
    adc.w actor_move_choice,x
    adc.b actor_scratch_3
    sta.w actor_map_x,x
    lda.w actor_start_routine,x
    sta.b multiply_a
    lda.b actor_scratch_2
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    ldx.b actor_now
    clc
    adc.w actor_attack_choice,x
    adc.b actor_scratch_4
    sta.w actor_map_y,x
    rts
