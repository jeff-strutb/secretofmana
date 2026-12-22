; A boss that lines up with a character and shoots along his row: moves, attacks, shooting, its end.

; @routine C2:70B3 EnemyMarksmanStart
; WHAT IT DOES: Start of the boss that shoots along a row.
; HOW: Height 32. The third variant has $4C cleared, the word that names the states of its own for its end,
; so it ends as other enemies do.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C270B3, $C270C3)
EnemyMarksmanStart:
    lda.w #$0020
    sta.w actor_altitude,x
    lda.w actor_variant,x
    cmp.w #$0002
    bne .L1
    stz.w actor_end_routines,x
.L1:
    rts

; @routine C2:70C5 EnemyMarksmanChooseMove
; WHAT IT DOES: Picks the boss's next move by where the character nearest to its row is.
; HOW: Four scripts: the character left or right of it, on its row or not. On the row means that the boss is
; on his line or up to 31 dots below.
; WAITS: no.
; Entry: self, the actor's record. Exit: the address of the move's script.
    %at($C270C5, $C270D5)
EnemyMarksmanChooseMove:
    jsr.w EnemyMarksmanFindRow
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w hero_y,y
    sta.b actor_scratch_2
    lda.w hero_x,y
    sta.b actor_scratch_1
    sec
    sbc.w actor_map_x,x
    bpl .L2
    lda.w actor_map_y,x
    sec
    sbc.b actor_scratch_2
    sta.b actor_scratch_3
    bmi .L1
    cmp.w #$0020
    bcs .L1
    lda.w #ver($EB6F,$EB93)
    rts
.L1:
    lda.w #ver($EB73,$EB97)
    rts
.L2:
    lda.w actor_map_y,x
    sec
    sbc.b actor_scratch_2
    sta.b actor_scratch_3
    bmi .L3
    cmp.w #$0020
    bcs .L3
    lda.w #ver($EB6D,$EB91)
    rts
.L3:
    lda.w #ver($EB71,$EB95)
    rts

; @routine C2:7110 EnemyMarksmanChooseAttack
; WHAT IT DOES: Picks the boss's next attack.
; HOW: Finds the character nearest to its row; the variant in the record ($42) picks one of three routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: the script's address, and false.
    %at($C27110, $C27120)
EnemyMarksmanChooseAttack:
    jsr.w EnemyMarksmanFindRow
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    sty.b actor_scratch_1
    lda.w actor_variant,x
    asl a
    tax
    jmp.w (EnemyMarksmanAttackTable,x)

; @routine C2:712D EnemyMarksmanAttackFirst
; WHAT IT DOES: The first variant's attack.
; HOW: On the character's row the script for his side. Off the row, the script for his side from another
; pair, or a fixed one while the byte at $1B0 of the record is 0.
; WAITS: no.
; Entry: hero, the character's record. Exit: the script's address, and false.
    %at($C2712D, $C2713D)
EnemyMarksmanAttackFirst:
    ldx.b actor_now
    lda.w actor_map_y,x
    sec
    sbc.w hero_y,y
    bmi .L2
    cmp.w #$0020
    bcs .L2
    lda.w actor_map_x,x
    cmp.w hero_x,y
    bcs .L1
    lda.l marksman_attacks_first
    clc
    rts
.L1:
    lda.l marksman_attacks_first+2
    clc
    rts
.L2:
    lda.w actor_magic_marks,x
    and.w #$00FF
    bne .L3
    lda.w #ver($EB99,$EBBD)
    clc
    rts
.L3:
    lda.w actor_map_x,x
    cmp.w hero_x,y
    bcs .L4
    lda.l marksman_attacks_first+4
    clc
    rts
.L4:
    lda.l marksman_attacks_first+6
    clc
    rts

; @routine C2:7172 EnemyMarksmanAttackSecond
; WHAT IT DOES: The second variant's attack.
; HOW: On the character's row one of three scripts for his side by chance. Off the row a fixed one while the
; byte at $1B0 of the record is 0; else, by his side, the first of two, or either of them by chance once the
; boss is down to half of its hit points or less.
; WAITS: no.
; Entry: hero, the character's record. Exit: the script's address, and false.
    %at($C27172, $C27182)
EnemyMarksmanAttackSecond:
    ldx.b actor_now
    lda.w actor_map_y,x
    sec
    sbc.w hero_y,y
    bmi .L2
    cmp.w #$0020
    bcs .L2
    lda.w actor_map_x,x
    cmp.w hero_x,y
    bcs .L1
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l marksman_right_second,x
    clc
    rts
.L1:
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l marksman_left_second,x
    clc
    rts
.L2:
    lda.w actor_magic_marks,x
    and.w #$00FF
    bne .L3
    lda.w #ver($EB99,$EBBD)
    clc
    rts
.L3:
    lda.w actor_map_x,x
    cmp.w hero_x,y
    bcs .L5
    jsr.w ActorOwnLoss
    cmp.w #$0002
    bcc .L4
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l marksman_off_right_second,x
    clc
    rts
.L4:
    lda.l marksman_off_right_second
    clc
    rts
.L5:
    jsr.w ActorOwnLoss
    cmp.w #$0002
    bcc .L6
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l marksman_off_left_second,x
    clc
    rts
.L6:
    lda.l marksman_off_left_second
    clc
    rts

; @routine C2:71F3 EnemyMarksmanAttackThird
; WHAT IT DOES: The third variant's attack.
; HOW: On the character's row one of two scripts for his side by chance. Off the row a fixed one while bit 6
; of the byte at $1B1 is clear, another while the byte at $1B0 is 0; else a script by his side and by whether
; the boss is down to half of its hit points or less.
; WAITS: no.
; Entry: hero, the character's record. Exit: the script's address, and false.
    %at($C271F3, $C27203)
EnemyMarksmanAttackThird:
    ldx.b actor_now
    lda.w actor_map_y,x
    sec
    sbc.w hero_y,y
    bmi .L2
    cmp.w #$0020
    bcs .L2
    lda.w actor_map_x,x
    cmp.w hero_x,y
    bcs .L1
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l marksman_right_third,x
    clc
    rts
.L1:
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l marksman_left_third,x
    clc
    rts
.L2:
    lda.w actor_shield_marks,x
    bit.w #$0040
    bne .L3
    lda.w #ver($EB9B,$EBBF)
    clc
    rts
.L3:
    lda.w actor_magic_marks,x
    and.w #$00FF
    bne .L4
    lda.w #ver($EB99,$EBBD)
    clc
    rts
.L4:
    lda.w actor_map_x,x
    cmp.w hero_x,y
    bcs .L6
    jsr.w ActorOwnLoss
    cmp.w #$0002
    bcc .L5
    lda.l marksman_off_right_third+2
    clc
    rts
.L5:
    lda.l marksman_off_right_third
    clc
    rts
.L6:
    jsr.w ActorOwnLoss
    cmp.w #$0002
    bcc .L7
    lda.l marksman_off_left_third+2
    clc
    rts
.L7:
    lda.l marksman_off_left_third
    clc
    rts

; @routine C2:7272 EnemyMarksmanNothing
; WHAT IT DOES: Nothing: the boss has no routine of its own for this field of its record.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27272, $C27282)
EnemyMarksmanNothing:
    rts

; @routine C2:7273 EnemyMarksmanShotColours
; WHAT IT DOES: Loads the colours of the shot.
; HOW: Colour set $58 into line 15 of the palette.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27273, $C27283)
EnemyMarksmanShotColours:
    ldx.w #$000F
    lda.w #$0058
    jsr.w EffectColorsSet
    rts

; @routine C2:727D EnemyMarksmanEndStart
; WHAT IT DOES: First state of the boss's end: waits until the boss is free, then starts the end.
; HOW: While the byte at $60 of the record is not 0 nothing happens. Then the next state, animation $10A,
; mirrored if $7E is set, the first of the colour lines in $18 to $1A replaced by the second and the other
; two cleared, and the common start of a boss's end.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C2727D, $C2728D)
EnemyMarksmanEndStart:
    ldx.b actor_now
    lda.w actor_effect,x
    and.w #$00FF
    bne .L3
    inc.w actor_state,x
    lda.w #$010A
    jsr.w ActorSetAnimation
    lda.w actor_mode,x
    bne .L1
    lda.w actor_look,x
    and.w #$FB3F
    sta.w actor_look,x
    bra .L2
.L1:
    lda.w actor_look,x
    and.w #$FB3F
    ora.w #$0040
    sta.w actor_look,x
.L2:
    sep #$20
    lda.w actor_palettes+1,x
    sta.w actor_palettes,x
    stz.w actor_palettes+1,x
    stz.w actor_palettes+2,x
    rep #$20
    jsr.w EnemyDefeatFlash
.L3:
    clc
    rts

; @routine C2:72C1 EnemyMarksmanEndBursts
; WHAT IT DOES: Second state of the boss's end: 48 frames of bursts while its colours run.
; HOW: A burst every fourth frame and a step of the colours in each. In frame 24 event $7F8 is started and
; the boss's effect stopped. After 48 frames the picture is taken away, the next state follows and request
; $8A00 is made. The American version starts the event through a routine that prepares it first.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C272C1, $C272D1)
EnemyMarksmanEndBursts:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0018
    bne .L1
    lda.w #$07F8
if !JP == 0
    jsr.w EnemyStartEvent
else
    jsl low(EventDoorStart)
endif
    ldx.b actor_now
    jsl StatusDoorActorEnd
    ldx.b actor_now
    lda.w actor_frames,x
.L1:
    cmp.w #$0030
    bcs .L3
    and.w #$0003
    bne .L2
    jsr.w ActorMakeFlashNear
.L2:
    jsr.w ActorTurnRowColours
    clc
    rts
.L3:
    stz.w actor_shadow_size,x
    inc.w actor_state,x
    stz.w actor_frames,x
    lda.w #$8A00
    jsr.w ActorAskForMessage
    clc
    rts

; @routine C2:72FF EnemyMarksmanEndLast
; WHAT IT DOES: Last state of the boss's end: the one all bosses share.
; HOW: Calls it.
; WAITS: no.
; Entry: nothing. Exit: true when the boss may go.
    %at($C272FF, $C27310)
EnemyMarksmanEndLast:
    jsr.w EnemyDefeatVanishOwn
    rts

; @routine C2:7303 EnemyMarksmanFindRow
; WHAT IT DOES: Finds the character whose line is nearest to the boss's.
; HOW: Goes through the three characters, leaves out those not in play and those with the top condition bit,
; and keeps the smallest distance up or down. With nobody left the answer is character 0.
; WAITS: no.
; Entry: self, the actor's record. Exit: the record, with the character's number in $A9.
    %at($C27303, $C27314)
EnemyMarksmanFindRow:
    lda.w actor_map_y,x
    sta.b actor_scratch_1
    lda.w #$07FF
    sta.b actor_scratch_2
    stz.b actor_scratch_3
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
    bne .L3
    lda.w actor_conditions,x
    bmi .L3
    lda.w hero_y,x
    sec
    sbc.b actor_scratch_1
    bpl .L2
    eor.b word_ones
    inc a
.L2:
    cmp.b actor_scratch_2
    bcs .L3
    sta.b actor_scratch_2
    sty.b actor_scratch_3
.L3:
    iny
    cpy.w #$0003
    bcc .L1
    ldx.b actor_now
    lda.b actor_scratch_3
    sta.w actor_nearest_hero,x
    rts

; @routine C2:734B EnemyMarksmanGoToRow
; WHAT IT DOES: Moves the boss up or down until it is on the character's row.
; HOW: Two dots a frame with the common movement; the speed down is cleared again after each step.
; WAITS: no.
; Entry: nothing. Exit: true once it is on the row.
    %at($C2734B, $C2735C)
EnemyMarksmanGoToRow:
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_map_y,x
    sec
    sbc.w hero_y,y
    bmi .L1
    cmp.w #$0020
    bcc .L4
.L1:
    lda.w hero_y,y
    sec
    sbc.w actor_map_y,x
    bmi .L2
    lda.w #$0002
    sta.w actor_speed_y,x
    bra .L3
.L2:
    lda.w #$FFFE
    sta.w actor_speed_y,x
.L3:
    lda.b word_zero
    jsr.w ActorMoveChoosing
    stz.w actor_speed_y,x
    clc
    rts
.L4:
    sec
    rts

; @routine C2:7388 EnemyMarksmanIsNear
; WHAT IT DOES: Tells whether the character is less than 64 dots away to the left or right.
; HOW: Takes the difference without its sign.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when he is near.
    %at($C27388, $C27399)
EnemyMarksmanIsNear:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w hero_x,y
    sec
    sbc.w actor_map_x,x
    bpl .L1
    eor.b word_ones
    inc a
.L1:
    cmp.w #$0040
    bcc .L2
    clc
    rts
.L2:
    sec
    rts

; @routine C2:73A7 EnemyMarksmanFly
; WHAT IT DOES: Moves the boss by its speed for one frame.
; HOW: The common movement that stops at walls and turns the speed round there; 0 asks for the turning.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C273A7, $C273B8)
EnemyMarksmanFly:
    lda.b word_zero
    jsr.w ActorMoveChoosing
    rts

; @routine C2:73AD EnemyMarksmanWaveStart
; WHAT IT DOES: Prepares the flight in waves.
; HOW: The present line becomes the middle of the wave, the angle 0.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C273AD, $C273BE)
EnemyMarksmanWaveStart:
    lda.w actor_map_y,x
    sta.w boss_own_word_2
    stz.w boss_own_word_1
    rts

; @routine C2:73B7 EnemyMarksmanWaveFly
; WHAT IT DOES: One frame of the flight in waves, up to 32 dots above and below the middle line.
; HOW: The sine of the angle times 32 gives the line the boss is to be on; the way there becomes its speed
; down, and the common movement runs. The angle goes on by 32 of 1024.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C273B7, $C273C8)
EnemyMarksmanWaveFly:
    lda.w boss_own_word_1
    jsr.w ActorSine
    sta.b multiply_a
    lda.w #$0020
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    ldx.b actor_now
    lda.b product_low+1
    clc
    adc.w boss_own_word_2
    sec
    sbc.w actor_map_y,x
    sta.w actor_speed_y,x
    lda.b word_zero
    jsr.w ActorMoveChoosing
    lda.w boss_own_word_1
    clc
    adc.w #$0020
    sta.w boss_own_word_1
    rts

; @routine C2:73E6 EnemyMarksmanShoot
; WHAT IT DOES: Sends out a shot on the side the boss looks to.
; HOW: The shot is an actor of its own, 30 dots before the boss and 40 above, with speed 4 across and 4 up;
; with the boss mirrored both numbers across change their sign. It is told the character's number ($A9) and
; the boss's record ($B0). With no actor free there is no shot, and its colours are not loaded.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C273E6, $C273F7)
EnemyMarksmanShoot:
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sta.b actor_scratch_2
    lda.w actor_nearest_hero,x
    sta.b actor_scratch_5
    stx.b actor_scratch_6
    lda.w #$001E
    sta.b actor_scratch_3
    lda.w #$0004
    sta.b actor_scratch_7
    lda.w #$FFFC
    sta.b actor_scratch_8
    lda.w actor_look,x
    bit.w #$0040
    beq .L1
    lda.b actor_scratch_3
    eor.b word_ones
    inc a
    sta.b actor_scratch_3
    lda.b actor_scratch_7
    eor.b word_ones
    inc a
    sta.b actor_scratch_7
.L1:
    lda.w #$FFD8
    sta.b actor_scratch_4
    ldy.w #$B801
    ldx.w #lo16(EnemyMarksmanShotUpdate)
    jsr.w ActorMake
    bcs .L2
    lda.b actor_scratch_1
    clc
    adc.b actor_scratch_3
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    clc
    adc.b actor_scratch_4
    sta.w actor_map_y,x
    lda.b actor_scratch_5
    sta.w actor_nearest_hero,x
    lda.b actor_scratch_7
    sta.w actor_speed_x,x
    lda.b actor_scratch_8
    sta.w actor_speed_y,x
    lda.b actor_scratch_6
    sta.w actor_owner,x
    jsr.w EnemyMarksmanShotColours
.L2:
    ldx.b actor_now
    rts

; The jump table of EnemyMarksmanChooseAttack.
    %at($C27127, $C27137)
EnemyMarksmanAttackTable:
    dw lo16(EnemyMarksmanAttackFirst)
    dw lo16(EnemyMarksmanAttackSecond)
    dw lo16(EnemyMarksmanAttackThird)
