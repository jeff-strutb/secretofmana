; How an enemy finds the characters: the nearest, the farthest, their direction, and speed towards them.

; @routine C2:3224 ActorFindNearestHero
; WHAT IT DOES: Finds the character nearest to the actor now running.
; HOW: Goes through the three characters, leaves out those not in play or fallen, and keeps the smallest
; distance (across plus down). With nobody in play the answer is character 0.
; WAITS: no.
; Entry: nothing. Exit: the character's number; the last record looked at, which is the actor's own if the
; third character was in play and that character's if not; and 3 for y.
    %at($C23224, $C23201)
ActorFindNearestHero:
    ldy.w #$0000
    lda.w #$7FFF
    sta.b setup_progress
    stz.b setup_progress_low
.L1:
    tya
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w actor_in_use,x
    and.w #$00FF
    cmp.w #$0001
    bne .L2
    lda.w actor_conditions,x
    bmi .L2
    jsr.w ActorDistanceToRecord
    cmp.b setup_progress
    bcs .L2
    sta.b setup_progress
    sty.b setup_progress_low
.L2:
    iny
    cpy.w #$0003
    bne .L1
    lda.b setup_progress_low
    rts

; @routine C2:325A ActorFindFarthestHero
; WHAT IT DOES: Finds the character farthest from the actor now running.
; HOW: As the search for the nearest, but the greatest distance stays; of two equal ones the later wins.
; WAITS: no.
; Entry: nothing. Exit: the character's number, and 3 for y.
    %at($C2325A, $C23237)
ActorFindFarthestHero:
    ldy.w #$0000
    stz.b setup_progress
    stz.b setup_progress_low
.L1:
    tya
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w actor_in_use,x
    and.w #$00FF
    cmp.w #$0001
    bne .L2
    lda.w actor_conditions,x
    bmi .L2
    jsr.w ActorDistanceToRecord
    cmp.b setup_progress
    bcc .L2
    sta.b setup_progress
    sty.b setup_progress_low
.L2:
    iny
    cpy.w #$0003
    bne .L1
    lda.b setup_progress_low
    rts

; @routine C2:328D ActorFindAilingHero
; WHAT IT DOES: Looks for a character in play who has one of the conditions $0012 in the word at $190.
; HOW: Goes through the three and stops at the first. The original leaves the number, or $FFFF for nobody, in
; the accumulator, but nothing is known to call it, so nobody takes the answer and nothing is changed.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2328D, $C2326A)
ActorFindAilingHero:
    ldy.w #$0000
.L1:
    tya
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w actor_in_use,x
    and.w #$00FF
    cmp.w #$0001
    bne .L2
    lda.w actor_conditions,x
    bmi .L2
    lda.w actor_conditions,x
    bit.w #$0012
    beq .L2
    tya
    rts
.L2:
    iny
    cpy.w #$0003
    bne .L1
    lda.w #$FFFF
    rts

; @routine C2:32BC ActorSpeedUpTowards
; WHAT IT DOES: Pulls an actor's speed towards the direction it has noted, up to a limit.
; HOW: The direction in $AB picks two words, across and down, from the table the pointer in $020C gives. Each
; is added to the speed, which is then held between the limit and its opposite.
; WAITS: no.
; Entry: self, the actor's record; the limit in $021A, the table's address in $020C. Exit: nothing.
    %at($C232BC, $C23299)
ActorSpeedUpTowards:
    lda.b setup_progress
    eor.w #$FFFF
    inc a
    sta.b setup_progress_low
    lda.w actor_hero_direction,x
    asl a
    asl a
    tay
    lda.b [actor_scratch_pointer],y
    sta.b actor_scratch_1
    iny
    iny
    lda.b [actor_scratch_pointer],y
    sta.b actor_scratch_2
    lda.b actor_scratch_1
    clc
    adc.w actor_speed_x,x
    sta.w actor_speed_x,x
    bmi .L1
    cmp.b setup_progress
    bcc .L2
    lda.b setup_progress
    sta.w actor_speed_x,x
    bra .L2
.L1:
    cmp.b setup_progress_low
    bcs .L2
    lda.b setup_progress_low
    sta.w actor_speed_x,x
.L2:
    lda.b actor_scratch_2
    clc
    adc.w actor_speed_y,x
    sta.w actor_speed_y,x
    bmi .L3
    cmp.b setup_progress
    bcc .L4
    lda.b setup_progress
    sta.w actor_speed_y,x
    bra .L4
.L3:
    cmp.b setup_progress_low
    bcs .L4
    lda.b setup_progress_low
    sta.w actor_speed_y,x
.L4:
    rts

; @routine C2:3313 ActorSpeedStraightAtHero
; WHAT IT DOES: Sets an actor's speed so that it goes straight at its character.
; HOW: The direction from the actor to the character is worked out as two numbers with fractions, across and
; down. Each is multiplied by the speed wanted and the whole part of the product is the speed that way.
; WAITS: no.
; Entry: speed, in dots a frame; self, the actor's record. Exit: nothing.
    %at($C23313, $C232F0)
ActorSpeedStraightAtHero:
    sta.b wall_middle_x
    lda.w actor_nearest_hero,x
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w hero_x,x
    sta.b actor_scratch_5
    lda.w hero_y,x
    sta.b actor_scratch_7
    ldx.b actor_now
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sta.b actor_scratch_3
    jsr.w ActorAimVector
    lda.b aim_step_x_part
    sta.b multiply_a
    lda.b aim_step_x
    sta.b multiply_a_high
    lda.b wall_middle_x
    sta.b multiply_b_high
    stz.b multiply_b
    jsr.w ActorMultiplySignedLongs
    lda.b product_word_2
    sta.b actor_scratch_1
    lda.b aim_step_y_part
    sta.b multiply_a
    lda.b aim_step_y
    sta.b multiply_a_high
    lda.b wall_middle_x
    sta.b multiply_b_high
    stz.b multiply_b
    jsr.w ActorMultiplySignedLongs
    lda.b product_word_2
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.b actor_scratch_1
    sta.w actor_speed_x,x
    lda.b actor_scratch_2
    sta.w actor_speed_y,x
    rts

; @routine C2:3372 ActorSetAttackWait
; WHAT IT DOES: Sets how many frames an enemy waits between two attacks.
; HOW: Half of 100 less the byte at $189, so a higher value there makes it attack sooner.
; WAITS: no.
; Entry: self, the enemy's record. Exit: nothing.
    %at($C23372, $C2334F)
ActorSetAttackWait:
    lda.w actor_quickness,x
    and.w #$00FF
    sta.b actor_scratch_1
    lda.w #$0064
    sec
    sbc.b actor_scratch_1
    lsr a
    sta.w actor_pause,x
    rts

; @routine C2:3A41 ActorLookAtNearestEight
; WHAT IT DOES: Finds the nearest character and its direction, out of eight.
; HOW: The number goes to $A9 of the record, the direction, 0 to 7, to $AB.
; WAITS: no.
; Entry: nothing. Exit: the actor's record, and 3 for y.
    %at($C23A41, $C23A1E)
ActorLookAtNearestEight:
    ldx.b actor_now
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorHeroDirection8
    sta.w actor_hero_direction,x
    rts

; @routine C2:3A52 ActorLookAtNearestFour
; WHAT IT DOES: Finds the nearest character and its direction, out of four.
; HOW: The number goes to $A9 of the record, the direction, 0 to 3, to $AB.
; WAITS: no.
; Entry: nothing. Exit: the actor's record.
    %at($C23A52, $C23A2F)
ActorLookAtNearestFour:
    ldx.b actor_now
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorHeroDirection4
    sta.w actor_hero_direction,x
    rts

; @routine C2:3A63 ActorIsOffHeroLines
; WHAT IT DOES: Tells whether the actor stands neither above or below a character nor beside it.
; HOW: True when it is 16 or more dots away across and 8 or more down.
; WAITS: no.
; Entry: hero, the character's number. Exit: the actor's record, and true if it is off both lines.
    %at($C23A63, $C23A40)
ActorIsOffHeroLines:
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w hero_x,x
    sta.b actor_scratch_1
    lda.w hero_y,x
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.w actor_map_x,x
    sec
    sbc.b actor_scratch_1
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    cmp.w #$0010
    bcc .L3
    lda.w actor_map_y,x
    sec
    sbc.b actor_scratch_2
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    cmp.w #$0008
.L3:
    rts
