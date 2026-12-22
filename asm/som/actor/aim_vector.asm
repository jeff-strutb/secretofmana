; The way from one place to another as a length and a step of length one.
; Given are the place it starts from, across in $0295 and down in $0299, and the place it goes to, in
; $029D and $02A1. The length comes out in $02AD; the step across in $02A5 and the step down in $02A9
; have 16 bits of fraction, the whole number in the word above.

; @routine C2:2F61 ActorAimVector
; WHAT IT DOES: Length of the way between two places and the step of one dot along it.
; HOW: Divides both ways by the length. A way straight up or down is told apart first: its length needs no
; root and its step is 1 or -1. For two equal places that gives length 0 and a step of 1 down.
; WAITS: no.
; Entry: nothing in registers. Exit: nothing; $029D and $02A1 hold the way across and down.
    %at($C22F61, $C22F3E)
ActorAimVector:
    sec
    lda.b actor_scratch_7
    sbc.b actor_scratch_3
    sta.b actor_scratch_7
    sec
    lda.b actor_scratch_5
    sbc.b actor_scratch_1
    sta.b actor_scratch_5
    lda.b actor_scratch_5
    bne .L3
    lda.b actor_scratch_7
    sta.b aim_length
    lda.b aim_length
    bpl .L1
    sec
    lda.b word_zero
    sbc.b aim_length
    sta.b aim_length
.L1:
    stz.b aim_step_x_part
    stz.b aim_step_x
    lda.b actor_scratch_7
    bmi .L2
    lda.w #$0001
    sta.b aim_step_y
    stz.b aim_step_y_part
    rts
.L2:
    lda.w #$FFFF
    sta.b aim_step_y
    stz.b aim_step_y_part
    rts
.L3:
    jsr.w ActorAimLength
    stz.b multiply_a
    lda.b actor_scratch_5
    sta.b multiply_a_high
    stz.b multiply_b_high
    lda.b aim_length
    sta.b multiply_b
    jsr.w ActorDivideSignedLongs
    lda.b product_low
    sta.b aim_step_x_part
    lda.b product_word_1
    sta.b aim_step_x
    stz.b multiply_a
    lda.b actor_scratch_7
    sta.b multiply_a_high
    stz.b multiply_b_high
    lda.b aim_length
    sta.b multiply_b
    jsr.w ActorDivideSignedLongs
    lda.b product_low
    sta.b aim_step_y_part
    lda.b product_word_1
    sta.b aim_step_y
    rts

; @routine C2:2FCC ActorAimLength
; WHAT IT DOES: Length of a way, from how far it goes across and down.
; HOW: Root of the sum of the squares. The squares stand in $02A5 and $02AD for the time being.
; WAITS: no.
; Entry: nothing in registers; the ways in $029D and $02A1. Exit: nothing; the length is in $02AD.
    %at($C22FCC, $C22FA9)
ActorAimLength:
    lda.b actor_scratch_7
    sta.b multiply_a
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low
    sta.b aim_step_x_part
    lda.b product_word_1
    sta.b aim_step_x
    lda.b actor_scratch_5
    sta.b multiply_a
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low
    sta.b aim_length
    lda.b product_word_1
    sta.b aim_square_high
    clc
    lda.b aim_step_x_part
    adc.b aim_length
    sta.b aim_step_x_part
    lda.b aim_step_x
    adc.b aim_square_high
    sta.b aim_step_x
    lda.b aim_step_x_part
    sta.b multiply_a
    lda.b aim_step_x
    sta.b multiply_a_high
    jsr.w ActorSquareRoot
    lda.b multiply_b
    sta.b aim_length
    rts
