; A boss that hovers: its start, its choice of moves and attacks, its bobbing flight.

; @routine C2:8AFC HoverStart
; WHAT IT DOES: Start of the hovering boss: sets its height and makes its two loose parts.
; HOW: Height $60 in the record and as the middle of the bobbing, the bobbing at rest, field $A5 at 32. The
; two parts are actors of their own that keep this boss's record in $B0. If no actor is free the maker
; hands back 9 in place of a record, and the word goes to $7E:00B9.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C28AFC, $C28AF2)
HoverStart:
    lda.w #$0060
    sta.w actor_altitude,x
    sta.w hover_middle
    stz.w boss_own_word_1
    stz.w boss_own_word_2
    stz.w actor_mode,x
    lda.w #$0020
    sta.w actor_feet,x
    ldy.w #$3901
    ldx.w #lo16(HoverBodyUpdate)
    jsr.w ActorMake
    lda.b actor_now
    sta.w actor_owner,x
    ldy.w #$2909
    ldx.w #lo16(HoverShadowUpdate)
    jsr.w ActorMake
    lda.b actor_now
    sta.w actor_owner,x
    rts

; @routine C2:8B31 HoverChooseMove
; WHAT IT DOES: Picks the boss's next move.
; HOW: The variant in the record ($42) picks one of three routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: the address of the move's script.
    %at($C28B31, $C28B27)
HoverChooseMove:
    lda.w actor_variant,x
    asl a
    tax
    jmp.w (HoverMoveTable,x)

; @routine C2:8B3F HoverMoveFromSide
; WHAT IT DOES: The first variant's move: line up with the nearest character from the side.
; HOW: 80 or more apart up and down gives one script, 32 or more apart left and right another. Nearer than
; that it turns round if it must, or takes the script for the character's direction from a table.
; The record used is the one the search for the character hands back.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C28B3F, $C28B35)
HoverMoveFromSide:
    jsr.w ActorFindNearestHero
    sta.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_map_y,x
    sec
    sbc.w hero_y,y
    bpl .L1
    eor.b word_ones
    inc a
.L1:
    cmp.w #$0050
    bcc .L2
    lda.w #ver($F032,$F056)
    rts
.L2:
    lda.w actor_map_x,x
    sec
    sbc.w hero_x,y
    bpl .L3
    eor.b word_ones
    inc a
.L3:
    cmp.w #$0020
    bcc .L4
    lda.w #ver($F034,$F058)
    rts
.L4:
    jsr.w HoverTurnToHero
    bcs .L5
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l hover_near_moves,x
.L5:
    rts

; @routine C2:8B85 HoverMoveFromAbove
; WHAT IT DOES: The second variant's move: line up with the nearest character from above or below.
; HOW: As the first variant with the axes changed over: 80 apart left and right, then 32 up and down.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C28B85, $C28B7B)
HoverMoveFromAbove:
    jsr.w ActorFindNearestHero
    sta.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_map_x,x
    sec
    sbc.w hero_x,y
    bpl .L1
    eor.b word_ones
    inc a
.L1:
    cmp.w #$0050
    bcc .L2
    lda.w #ver($F032,$F056)
    rts
.L2:
    lda.w actor_map_y,x
    sec
    sbc.w hero_y,y
    bpl .L3
    eor.b word_ones
    inc a
.L3:
    cmp.w #$0020
    bcc .L4
    lda.w #ver($F036,$F05A)
    rts
.L4:
    ldx.b actor_now
    jsr.w HoverTurnToHero
    bcs .L5
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l hover_near_moves,x
.L5:
    rts

; @routine C2:8BCD HoverMoveStraight
; WHAT IT DOES: The third variant's move: goes straight at the nearest character.
; HOW: By the distance in blocks of 16: five or more, two or more, or near.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C28BCD, $C28BC3)
HoverMoveStraight:
    jsr.w ActorFindNearestHero
    sta.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0005
    bcc .L1
    lda.w #ver($F032,$F056)
    rts
.L1:
    cmp.w #$0002
    bcc .L2
    lda.w #ver($F038,$F05C)
    rts
.L2:
    jsr.w HoverTurnToHero
    bcs .L3
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l hover_near_moves,x
.L3:
    rts

; @routine C2:8BF7 HoverTurnToHero
; WHAT IT DOES: Finds which side of its character the boss is on, and asks for the turning script if the side
; changed.
; HOW: The side is 1 when the boss is at the character's place or right of it, 0 when left; $7E of the record
; holds the last one.
; WAITS: no.
; Entry: self, the actor's record, with the character's number in $A9. Exit: true and the script's address
; when the boss must turn, else false and the side.
    %at($C28BF7, $C28BED)
HoverTurnToHero:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_map_x,x
    sec
    sbc.w hero_x,y
    bpl .L1
    lda.b word_zero
    bra .L2
.L1:
    lda.w #$0001
.L2:
    cmp.w actor_mode,x
    beq .L3
    sta.w actor_mode,x
    lda.w #ver($F030,$F054)
    sec
    rts
.L3:
    clc
    rts

; @routine C2:8C20 HoverChooseAttack
; WHAT IT DOES: Picks the boss's next attack, if a character is near enough.
; HOW: The variant in the record ($42) picks one of three routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: false and the script's address, or true for no attack.
    %at($C28C20, $C28C16)
HoverChooseAttack:
    lda.w actor_variant,x
    asl a
    tax
    jmp.w (HoverAttackTable,x)

; @routine C2:8C2E HoverAttackFirst
; WHAT IT DOES: The first variant's attack.
; HOW: Only within six blocks of the character. In directions 1 to 3 one of two scripts comes up by chance,
; in the others one of three.
; WAITS: no.
; Entry: nothing. Exit: false and the script's address, or true and the distance.
    %at($C28C2E, $C28C24)
HoverAttackFirst:
    ldx.b actor_now
    jsr.w ActorLookAtNearestEight
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0006
    bcs .L2
    lda.w actor_hero_direction,x
    cmp.w #$0001
    bcc .L1
    cmp.w #$0004
    bcs .L1
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l hover_front_attacks,x
    clc
    rts
.L1:
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l hover_attacks_first,x
    clc
    rts
.L2:
    sec
    rts

; @routine C2:8C69 HoverAttackSecond
; WHAT IT DOES: The second variant's attack.
; HOW: Only within four blocks. In directions 1 to 3 it is a fixed script from height 128 up and one of two
; by chance below that; in the others one of three by chance.
; WAITS: no.
; Entry: nothing. Exit: false and the script's address, or true and the distance.
    %at($C28C69, $C28C5F)
HoverAttackSecond:
    ldx.b actor_now
    jsr.w ActorLookAtNearestEight
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0004
    bcs .L3
    lda.w actor_hero_direction,x
    cmp.w #$0001
    bcc .L2
    cmp.w #$0004
    bcs .L2
    lda.w actor_altitude,x
    cmp.w #$0080
    bcs .L1
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l hover_front_attacks,x
    clc
    rts
.L1:
    lda.w #ver($F052,$F076)
    clc
    rts
.L2:
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l hover_attacks_second,x
    clc
    rts
.L3:
    sec
    rts

; @routine C2:8CB1 HoverAttackThird
; WHAT IT DOES: The third variant's attack.
; HOW: As the second variant's, with another list of three for the other directions.
; WAITS: no.
; Entry: nothing. Exit: false and the script's address, or true and the distance.
    %at($C28CB1, $C28CA7)
HoverAttackThird:
    ldx.b actor_now
    jsr.w ActorLookAtNearestEight
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0004
    bcs .L3
    lda.w actor_hero_direction,x
    cmp.w #$0001
    bcc .L2
    cmp.w #$0004
    bcs .L2
    lda.w actor_altitude,x
    cmp.w #$0080
    bcs .L1
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l hover_front_attacks,x
    clc
    rts
.L1:
    lda.w #ver($F052,$F076)
    clc
    rts
.L2:
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l hover_attacks_third,x
    clc
    rts
.L3:
    sec
    rts

; @routine C2:8CFA HoverNothing
; WHAT IT DOES: Nothing: the boss has no routine of its own for this field of its record.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28CFA, $C28CF0)
HoverNothing:
    rts

; @routine C2:8CFB HoverBob
; WHAT IT DOES: Makes the boss bob up and down in the air.
; HOW: The angle goes on by 8 of 1024 a frame; its sine times 16 is added to the middle height, with a
; fraction word, and becomes the height.
; WAITS: no.
; Entry: nothing. Exit: the actor's record.
    %at($C28CFB, $C28CF1)
HoverBob:
    lda.w boss_own_word_2
    clc
    adc.w #$0008
    sta.w boss_own_word_2
    jsr.w ActorSine
    sta.b multiply_a
    lda.w #$0010
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    ldx.b actor_now
    lda.b guard_half_height+1
    and.w #$FF00
    clc
    adc.w boss_own_word_1
    sta.w actor_altitude_part,x
    lda.b product_low+1
    adc.w hover_middle
    sta.w actor_altitude,x
    rts

; @routine C2:8D29 HoverChase
; WHAT IT DOES: Movement each frame: speeds up toward the character while bobbing.
; HOW: Two is the top speed, and the change of speed for each direction comes from the table at DC:E5DB.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C28D29, $C28D1F)
HoverChase:
    lda.w #$0002
    sta.b setup_progress
    lda.w #$DC00
    sta.b actor_scratch_pointer+1
    lda.w #$E5DB
    sta.b actor_scratch_pointer
    jsr.w ActorSpeedUpTowards
    jsr.w HoverBob
    jsr.w ActorMoveFree
    rts

; @routine C2:8D42 HoverAimAcross
; WHAT IT DOES: Script command: sets the speed left or right toward the character.
; HOW: Two a frame to the right if the boss is left of the character, else two to the left.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C28D42, $C28D38)
HoverAimAcross:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_map_x,x
    cmp.w hero_x,y
    bcc .L1
    lda.w #$FFFE
    sta.w actor_speed_x,x
    rts
.L1:
    lda.w #$0002
    sta.w actor_speed_x,x
    rts

; @routine C2:8D62 HoverAimDown
; WHAT IT DOES: Script command: sets the speed up or down toward the character.
; HOW: Two a frame downward if the boss is above the character, else two upward.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C28D62, $C28D58)
HoverAimDown:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_map_y,x
    cmp.w hero_y,y
    bcc .L1
    lda.w #$FFFE
    sta.w actor_speed_y,x
    rts
.L1:
    lda.w #$0002
    sta.w actor_speed_y,x
    rts

; @routine C2:8D82 HoverDrift
; WHAT IT DOES: Movement each frame: goes on at its speed, stopped by walls, while bobbing.
; HOW: Bobs, then calls the common movement with its test of the ground.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28D82, $C28D78)
HoverDrift:
    jsr.w HoverBob
    jsr.w ActorMoveFine
    rts

; @routine C2:8D89 HoverFarAcross
; WHAT IT DOES: Tells whether the boss is still 48 or more from its character left and right.
; HOW: Compares the distance of the two places.
; WAITS: no.
; Entry: nothing. Exit: true when it is that far.
    %at($C28D89, $C28D7F)
HoverFarAcross:
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_map_x,x
    sec
    sbc.w hero_x,y
    bpl .L1
    eor.b word_ones
    inc a
.L1:
    cmp.w #$0030
    rts

; @routine C2:8DA5 HoverFarDown
; WHAT IT DOES: Tells whether the boss is still 48 or more from its character up and down.
; HOW: Compares the distance of the two places.
; WAITS: no.
; Entry: nothing. Exit: true when it is that far.
    %at($C28DA5, $C28D9B)
HoverFarDown:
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
    bpl .L1
    eor.b word_ones
    inc a
.L1:
    cmp.w #$0030
    rts

; @routine C2:8DC1 HoverFarEither
; WHAT IT DOES: Tells whether the boss is still 48 or more from its character on either axis.
; HOW: Left and right first; up and down only if that is near.
; WAITS: no.
; Entry: nothing. Exit: true when it is that far.
    %at($C28DC1, $C28DB7)
HoverFarEither:
    jsr.w HoverFarAcross
    bcs .L1
    jsr.w HoverFarDown
.L1:
    rts

; The jump table of HoverChooseMove.
    %at($C28B39, $C28B2F)
HoverMoveTable:
    dw lo16(HoverMoveFromSide)
    dw lo16(HoverMoveFromAbove)
    dw lo16(HoverMoveStraight)

; The jump table of HoverChooseAttack.
    %at($C28C28, $C28C1E)
HoverAttackTable:
    dw lo16(HoverAttackFirst)
    dw lo16(HoverAttackSecond)
    dw lo16(HoverAttackThird)
