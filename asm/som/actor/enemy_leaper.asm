; A boss that leaps between fixed places of its room: its start, its choice of moves, and the leap.

if !JP == 0
; @routine C2:66A0 EnemyLeaperStartMarked
; WHAT IT DOES: Start of the leaping boss in the American version.
; HOW: Sets $A2 of the record to $C7 first, then goes on into the common start.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C266A0, $C266A0)
EnemyLeaperStartMarked:
    jsr.w ActorSetPictureC7
endif

; @routine C2:66A3 EnemyLeaperStart
; WHAT IT DOES: Start of the leaping boss: sets its height and makes the two parts at its sides.
; HOW: Height 128, at the home place. Each part is an actor of its own with the boss's record in $B0 and its
; side, 0 or 1, in $B2. At last $0362 becomes $FFFF, a value with which the requests
; $8A00 and $8B00 made at a boss's end are left out.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C266A3, $C266B6)
EnemyLeaperStart:
    lda.w #$0080
    sta.w actor_altitude,x
    stz.w actor_mode,x
    stx.b actor_scratch_1
    ldy.w #$3821
    ldx.w #lo16(EnemyLeaperSideUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_owner,x
    stz.w actor_script_place,x
    ldy.w #$3821
    ldx.w #lo16(EnemyLeaperSideUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_owner,x
    lda.w #$0001
    sta.w actor_script_place,x
    lda.b word_ones
    sta.w actor_messages_off
    rts

; @routine C2:66D9 EnemyLeaperChooseMove
; WHAT IT DOES: Picks the boss's next move.
; HOW: The kind of place it is on, the upper four bits of $7E, picks one of three routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: the address of the move's script.
    %at($C266D9, $C266EC)
EnemyLeaperChooseMove:
    lda.w actor_mode,x
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tax
    jmp.w (EnemyLeaperMoveTable,x)

; @routine C2:66EB EnemyLeaperMoveFromHome
; WHAT IT DOES: The next move from the home place.
; HOW: Half the time the script for the direction the nearest character is in, else one of six by chance.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C266EB, $C266FE)
EnemyLeaperMoveFromHome:
    ldx.b actor_now
    jsr.w ActorLookAtNearestEight
    lda.w #$0001
    jsr.w ActorRandom
    bne .L1
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l leaper_moves,x
    rts
.L1:
    ldx.b actor_now
    lda.w #$0005
    jsr.w ActorRandom
    asl a
    tax
    lda.l leaper_home_moves,x
    rts

; @routine C2:6713 EnemyLeaperMoveFromOuter
; WHAT IT DOES: The next move from one of the outer places.
; HOW: Half the time the script for the direction the nearest character is in, else the one that belongs to
; the place.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C26713, $C26726)
EnemyLeaperMoveFromOuter:
    ldx.b actor_now
    jsr.w ActorLookAtNearestEight
    lda.w #$0001
    jsr.w ActorRandom
    bne .L1
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l leaper_moves,x
    rts
.L1:
    ldx.b actor_now
    lda.w actor_mode,x
    and.w #$000F
    asl a
    tax
    lda.l leaper_outer_moves,x
    ldx.b actor_now
    rts

; @routine C2:673D EnemyLeaperMoveFromFront
; WHAT IT DOES: The next move from one of the two places in front.
; HOW: Half the time the script for the direction the nearest character is in, else always the same one.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C2673D, $C26750)
EnemyLeaperMoveFromFront:
    ldx.b actor_now
    jsr.w ActorLookAtNearestEight
    lda.w #$0001
    jsr.w ActorRandom
    bne .L1
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l leaper_moves,x
    rts
.L1:
    lda.w #ver($E347,$E36B)
    rts

; @routine C2:675A EnemyLeaperChooseAttack
; WHAT IT DOES: Picks the boss's next attack.
; HOW: Finds the nearest character; the variant in the record ($42) picks one of two routines.
; WAITS: no.
; Entry: nothing. Exit: the script's address, and false.
    %at($C2675A, $C2676D)
EnemyLeaperChooseAttack:
    jsr.w ActorLookAtNearestEight
    lda.w actor_variant,x
    asl a
    tax
    jmp.w (EnemyLeaperAttackTable,x)

; @routine C2:6769 EnemyLeaperAttackFirst
; WHAT IT DOES: The first variant's attack.
; HOW: One time in three, if the character has no condition at all, one of two scripts; otherwise one of
; four.
; WAITS: no.
; Entry: nothing. Exit: the script's address, and false.
    %at($C26769, $C2677C)
EnemyLeaperAttackFirst:
    lda.w #$0002
    jsr.w ActorRandom
    bne .L1
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_conditions,y
    bne .L1
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l leaper_attacks_well,x
    clc
    rts
.L1:
    lda.w #$0003
    jsr.w ActorRandom
    asl a
    tax
    lda.l leaper_attacks,x
    clc
    rts

; @routine C2:679E EnemyLeaperAttackSecond
; WHAT IT DOES: The second variant's attack.
; HOW: One of seven scripts by chance.
; WAITS: no.
; Entry: nothing. Exit: the script's address, and false.
    %at($C2679E, $C267B1)
EnemyLeaperAttackSecond:
    lda.w #$0006
    jsr.w ActorRandom
    asl a
    tax
    lda.l leaper_attacks_second,x
    clc
    rts

; @routine C2:67AD EnemyLeaperNothing
; WHAT IT DOES: Nothing: the boss has no routine of its own for this field of its record.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C267AD, $C267C0)
EnemyLeaperNothing:
    rts

; @routine C2:67AE EnemyLeaperTurnColours
; WHAT IT DOES: Sends five colours of the palette round by one place.
; HOW: Each of the words at $07CE to $07D6 takes the one after it, the last the first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C267AE, $C267C1)
EnemyLeaperTurnColours:
    lda.w leaper_turning_colours
    sta.b actor_scratch_1
    lda.w leaper_turning_colours+2
    sta.w leaper_turning_colours
    lda.w leaper_turning_colours+4
    sta.w leaper_turning_colours+2
    lda.w leaper_turning_colours+6
    sta.w leaper_turning_colours+4
    lda.w leaper_turning_colours+8
    sta.w leaper_turning_colours+6
    lda.b actor_scratch_1
    sta.w leaper_turning_colours+8
    rts

; @routine C2:67D1 EnemyLeaperLeap
; WHAT IT DOES: Starts a leap to the place the boss is to go to.
; HOW: From here to there the common routine finds the direction and the distance; the speeds are then made
; so that the leap takes 60 frames.
; WAITS: no.
; Entry: self, the actor's record, with the place in $7E. Exit: nothing.
    %at($C267D1, $C267E4)
EnemyLeaperLeap:
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sta.b actor_scratch_3
    jsr.w EnemyLeaperAim
    jsr.w ActorAimVector
    jsr.w EnemyLeaperSetSpeeds
    rts

; @routine C2:67E5 EnemyLeaperAim
; WHAT IT DOES: Notes where the leap goes.
; HOW: The variant in the record ($42) picks one of two routines, since each has its own room.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing; the place at $029D and $02A1.
    %at($C267E5, $C267F8)
EnemyLeaperAim:
    lda.w actor_variant,x
    asl a
    tax
    jmp.w (EnemyLeaperAimTable,x)

; @routine C2:67F1 EnemyLeaperAimFirst
; WHAT IT DOES: Notes where the first variant's leap goes.
; HOW: $7E of the record picks the home place, an outer one or one in front; each list holds two words a
; place, across and down.
; WAITS: no.
; Entry: nothing. Exit: nothing; the place at $029D and $02A1.
    %at($C267F1, $C26804)
EnemyLeaperAimFirst:
    ldx.b actor_now
    lda.w actor_mode,x
    bne .L1
    lda.l leaper_home_first
    sta.b actor_scratch_5
    lda.l leaper_home_first+2
    sta.b actor_scratch_7
    rts
.L1:
    bit.w #$0020
    bne .L2
    and.w #$000F
    asl a
    asl a
    tax
    lda.l leaper_outer_first,x
    sta.b actor_scratch_5
    lda.l leaper_outer_first+2,x
    sta.b actor_scratch_7
    ldx.b actor_now
    rts
.L2:
    and.w #$000F
    asl a
    asl a
    tax
    lda.l leaper_front_first,x
    sta.b actor_scratch_5
    lda.l leaper_front_first+2,x
    sta.b actor_scratch_7
    ldx.b actor_now
    rts

; @routine C2:6834 EnemyLeaperAimSecond
; WHAT IT DOES: Notes where the second variant's leap goes.
; HOW: As for the first variant, with the lists for the other room.
; WAITS: no.
; Entry: nothing. Exit: nothing; the place at $029D and $02A1.
    %at($C26834, $C26847)
EnemyLeaperAimSecond:
    ldx.b actor_now
    lda.w actor_mode,x
    bne .L1
    lda.l leaper_home_second
    sta.b actor_scratch_5
    lda.l leaper_home_second+2
    sta.b actor_scratch_7
    rts
.L1:
    bit.w #$0020
    bne .L2
    and.w #$000F
    asl a
    asl a
    tax
    lda.l leaper_outer_second,x
    sta.b actor_scratch_5
    lda.l leaper_outer_second+2,x
    sta.b actor_scratch_7
    ldx.b actor_now
    rts
.L2:
    and.w #$000F
    asl a
    asl a
    tax
    lda.l leaper_front_second,x
    sta.b actor_scratch_5
    lda.l leaper_front_second+2,x
    sta.b actor_scratch_7
    ldx.b actor_now
    rts

; @routine C2:6877 EnemyLeaperSetSpeeds
; WHAT IT DOES: Works out the speeds of a leap that takes 60 frames.
; HOW: The distance over 60 is the speed; times the two parts of the direction it gives the speeds across and
; down, each a fraction and a whole word. The speed upwards is the size of the pull at $0FC0 times 30, so
; that the boss is back at its height after 60 frames.
; WAITS: no.
; Entry: nothing; the direction at $02A5 to $02AB, the distance at $02AD. Exit: nothing.
    %at($C26877, $C2688A)
EnemyLeaperSetSpeeds:
    stz.b multiply_a
    lda.b aim_length
    sta.b multiply_a_high
    lda.w #$003C
    sta.b multiply_b
    stz.b multiply_b_high
    jsr.w ActorDivideLongs
    lda.b product_low
    sta.b setup_progress
    sta.b multiply_a
    lda.b product_word_1
    sta.b setup_progress_low
    sta.b multiply_a_high
    lda.b aim_step_x_part
    sta.b multiply_b
    lda.b aim_step_x
    sta.b multiply_b_high
    jsr.w ActorMultiplySignedLongs
    ldx.b actor_now
    lda.b product_word_1
    sta.w actor_speed_x_part,x
    lda.b product_word_2
    sta.w actor_speed_x,x
    lda.b setup_progress
    sta.b multiply_a
    lda.b setup_progress_low
    sta.b multiply_a_high
    lda.b aim_step_y_part
    sta.b multiply_b
    lda.b aim_step_y
    sta.b multiply_b_high
    jsr.w ActorMultiplySignedLongs
    ldx.b actor_now
    lda.b product_word_1
    sta.w actor_speed_y_part,x
    lda.b product_word_2
    sta.w actor_speed_y,x
    lda.w leap_pull_part
    sta.b multiply_a
    lda.w leap_pull
    sta.b multiply_a_high
    lda.b multiply_a_high
    bpl .L1
    sec
    lda.b word_zero
    sbc.b multiply_a
    sta.b multiply_a
    lda.b word_zero
    sbc.b multiply_a_high
    sta.b multiply_a_high
.L1:
    lda.w #$001E
    sta.b multiply_b
    stz.b multiply_b_high
    jsr.w ActorMultiplyLongs
    ldx.b actor_now
    lda.b product_low
    sta.w actor_rise_part,x
    lda.b product_word_1
    sta.w actor_rise,x
    rts

; @routine C2:68FB EnemyLeaperStand
; WHAT IT DOES: Puts the boss exactly on the place it is to be on.
; HOW: The variant in the record ($42) picks one of two routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C268FB, $C2690E)
EnemyLeaperStand:
    lda.w actor_variant,x
    asl a
    tax
    jmp.w (EnemyLeaperStandTable,x)

; @routine C2:6907 EnemyLeaperStandFirst
; WHAT IT DOES: Puts the first variant on its place.
; HOW: The same lists as for the leap. All but the home place go by way of $0295 and $0297.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26907, $C2691A)
EnemyLeaperStandFirst:
    ldx.b actor_now
    lda.w actor_mode,x
    bne .L1
    lda.l leaper_home_first
    sta.w actor_map_x,x
    lda.l leaper_home_first+2
    sta.w actor_map_y,x
    rts
.L1:
    bit.w #$0020
    bne .L2
    and.w #$000F
    asl a
    asl a
    tax
    lda.l leaper_outer_first,x
    sta.b actor_scratch_1
    lda.l leaper_outer_first+2,x
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
    rts
.L2:
    and.w #$000F
    asl a
    asl a
    tax
    lda.l leaper_front_first,x
    sta.b actor_scratch_1
    lda.l leaper_front_first+2,x
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
    rts

; @routine C2:6960 EnemyLeaperStandSecond
; WHAT IT DOES: Puts the second variant on its place.
; HOW: As for the first variant, with the lists for the other room.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26960, $C26973)
EnemyLeaperStandSecond:
    ldx.b actor_now
    lda.w actor_mode,x
    bne .L1
    lda.l leaper_home_second
    sta.w actor_map_x,x
    lda.l leaper_home_second+2
    sta.w actor_map_y,x
    rts
.L1:
    bit.w #$0020
    bne .L2
    and.w #$000F
    asl a
    asl a
    tax
    lda.l leaper_outer_second,x
    sta.b actor_scratch_1
    lda.l leaper_outer_second+2,x
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
    rts
.L2:
    and.w #$000F
    asl a
    asl a
    tax
    lda.l leaper_front_second,x
    sta.b actor_scratch_1
    lda.l leaper_front_second+2,x
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
    rts

; @routine C2:69B9 EnemyLeaperFly
; WHAT IT DOES: One frame of the leap: the height, the pull downwards and the way over the ground.
; HOW: The speed upwards ($C4, $C6) is added to the height; below 128 the height is put back to 128 and the
; speed taken away. Then the pull at $0FC0 is added to the speed, also in the frame of the landing, and the
; common movement does the rest.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C269B9, $C269CC)
EnemyLeaperFly:
    lda.w actor_rise_part,x
    clc
    adc.w actor_altitude_part,x
    sta.w actor_altitude_part,x
    lda.w actor_rise,x
    adc.w actor_altitude,x
    sta.w actor_altitude,x
    cmp.w #$0080
    bcs .L1
    stz.w actor_altitude_part,x
    lda.w #$0080
    sta.w actor_altitude,x
    stz.w actor_rise_part,x
    stz.w actor_rise,x
.L1:
    lda.w actor_rise_part,x
    clc
    adc.w leap_pull_part
    sta.w actor_rise_part,x
    lda.w actor_rise,x
    adc.w leap_pull
    sta.w actor_rise,x
    jsr.w ActorMoveFine
    rts

; @routine C2:69F7 EnemyLeaperLanded
; WHAT IT DOES: Ends the leap once the boss is down at its height again.
; HOW: At 128 or below, or below the ground, the movement routine is taken away and the height set to 128.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the leap is over.
    %at($C269F7, $C26A0A)
EnemyLeaperLanded:
    lda.w actor_altitude,x
    bmi .L1
    cmp.w #$0081
    bcs .L2
.L1:
    stz.w actor_move_routine,x
    stz.w actor_altitude_part,x
    lda.w #$0080
    sta.w actor_altitude,x
    sec
    rts
.L2:
    clc
    rts

; The jump table of EnemyLeaperChooseMove.
    %at($C266E5, $C266F8)
EnemyLeaperMoveTable:
    dw lo16(EnemyLeaperMoveFromHome)
    dw lo16(EnemyLeaperMoveFromOuter)
    dw lo16(EnemyLeaperMoveFromFront)

; The jump table of EnemyLeaperChooseAttack.
    %at($C26765, $C26778)
EnemyLeaperAttackTable:
    dw lo16(EnemyLeaperAttackFirst)
    dw lo16(EnemyLeaperAttackSecond)

; The jump table of EnemyLeaperAim.
    %at($C267ED, $C26800)
EnemyLeaperAimTable:
    dw lo16(EnemyLeaperAimFirst)
    dw lo16(EnemyLeaperAimSecond)

; The jump table of EnemyLeaperStand.
    %at($C26903, $C26916)
EnemyLeaperStandTable:
    dw lo16(EnemyLeaperStandFirst)
    dw lo16(EnemyLeaperStandSecond)
