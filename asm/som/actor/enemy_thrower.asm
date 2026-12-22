; A great enemy that comes in two forms, throws a missile that steers itself, and has a thing standing by.

if !JP == 0
; @routine C2:3D48 EnemyThrowerStartFirstLook
; WHAT IT DOES: Start of this enemy in the US version.
; HOW: Sets the byte $C7 in the record ($A2), which the Japanese version does not do, then starts as there.
; WAITS: no.
; Entry: self, the enemy's record. Exit: nothing.
    %at($C23D48, $C23D48)
EnemyThrowerStartFirstLook:
    jsr.w ActorSetPictureC7
endif

; @routine C2:3D4B EnemyThrowerStart
; WHAT IT DOES: Start of this enemy: its first form brings an actor of its own along.
; HOW: Only form 0 ($42) makes it.
; WAITS: no.
; Entry: self, the enemy's record. Exit: nothing.
    %at($C23D4B, $C23D25)
EnemyThrowerStart:
    lda.w actor_variant,x
    bne .L1
    ldx.w #lo16(EnemyThrowerStandbyUpdate)
    ldy.w #$2901
    jsr.w ActorMake
.L1:
    rts

; @routine C2:3D5A EnemyThrowerChooseMove
; WHAT IT DOES: Picks the enemy's next move.
; HOW: With the nearest character close by, one of two scripts now and then (one chance in three, then one in
; three for the second of them); else the script for the character's direction.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C23D5A, $C23D34)
EnemyThrowerChooseMove:
    jsr.w ActorLookAtNearestEight
    lda.w actor_nearest_hero,x
    jsr.w ActorNearnessOfHero
    cmp.w #$0002
    bcs .L2
    lda.w #$0002
    jsr.w ActorRandom
    bne .L2
    lda.w #$0002
    jsr.w ActorRandom
    beq .L1
    lda.w #$D0AA
    rts
.L1:
    lda.w #$D09E
    rts
.L2:
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l thrower_moves,x
    rts

; @routine C2:3D8C EnemyThrowerChooseAttack
; WHAT IT DOES: Picks the enemy's attack.
; HOW: The form in the record ($42) picks one of two routines.
; WAITS: no.
; Entry: self, the enemy's record. Exit: the script's address, and true if there is no attack now.
    %at($C23D8C, $C23D66)
EnemyThrowerChooseAttack:
    lda.w actor_variant,x
    asl a
    tax
    jmp.w (EnemyThrowerAttackTable,x)

; @routine C2:3D98 EnemyThrowerAttackFirst
; WHAT IT DOES: The first form's attack.
; HOW: None if the character is in direction 6. Far away one of two scripts, one of them at one chance in
; three; at middle distance always the same; near by the script for the character's direction.
; WAITS: no.
; Entry: nothing. Exit: the script's address, and true if there is no attack now.
    %at($C23D98, $C23D72)
EnemyThrowerAttackFirst:
    ldx.b actor_now
    jsr.w ActorLookAtNearestEight
    lda.w actor_hero_direction,x
    cmp.w #$0006
    bne .L1
    sec
    rts
.L1:
    lda.w actor_nearest_hero,x
    jsr.w ActorNearnessOfHero
    cmp.w #$0004
    bcc .L3
    lda.w #$0002
    jsr.w ActorRandom
    beq .L2
    lda.w #$D0BA
    clc
    rts
.L2:
    lda.w #$D0BD
    clc
    rts
.L3:
    cmp.w #$0003
    bcc .L4
    lda.w #$D0BF
    clc
    rts
.L4:
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l thrower_near_attacks,x
    clc
    rts

; @routine C2:3DDB EnemyThrowerAttackSecond
; WHAT IT DOES: The second form's attack.
; HOW: Far away one script at two chances in three, else one of two from a list; at middle distance one of
; two from another list; near by the script for the character's direction.
; WAITS: no.
; Entry: nothing. Exit: the script's address, and false, there is always an attack.
    %at($C23DDB, $C23DB5)
EnemyThrowerAttackSecond:
    ldx.b actor_now
    jsr.w ActorLookAtNearestEight
    lda.w actor_nearest_hero,x
    jsr.w ActorNearnessOfHero
    cmp.w #$0003
    bcc .L2
    lda.w #$0002
    jsr.w ActorRandom
    beq .L1
    lda.w #$D0BA
    clc
    rts
.L1:
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l thrower_far_attacks,x
    clc
    rts
.L2:
    cmp.w #$0002
    bcc .L3
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l thrower_middle_attacks,x
    clc
    rts
.L3:
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l thrower_near_attacks,x
    clc
    rts

; @routine C2:3E27 EnemyThrowerStandbyUpdate
; WHAT IT DOES: The state routine of the actor the first form brings along.
; HOW: The state in $94 picks one of four routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when it is over, which it never is.
    %at($C23E27, $C23E01)
EnemyThrowerStandbyUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyThrowerStandbyStateTable,x)

; @routine C2:3E37 EnemyThrowerStandbyStart
; WHAT IT DOES: First frame of the actor that stands by: its fixed place, its picture and a small shadow.
; HOW: Animation $E7 at 334 across, 318 down.
; WAITS: no.
; Entry: nothing. Exit: false, it goes on.
    %at($C23E37, $C23E11)
EnemyThrowerStandbyStart:
    ldx.b actor_now
    lda.w #$014E
    sta.w actor_map_x,x
    lda.w #$013E
    sta.w actor_map_y,x
    inc.w actor_state,x
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$00E7
    jsr.w ActorSetAnimation
    lda.w #$0001
    jsr.w ActorMakeShadow

; @routine C2:3E5A EnemyThrowerStandbyWait
; WHAT IT DOES: Lets 16 frames go by.
; HOW: Goes on to the next state after them.
; WAITS: no.
; Entry: nothing. Exit: false, it goes on.
    %at($C23E5A, $C23E34)
EnemyThrowerStandbyWait:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0010
    bcc .L1
    inc.w actor_state,x
.L1:
    clc
    rts

; @routine C2:3E69 EnemyThrowerStandbyWatch
; WHAT IT DOES: Changes the picture once a sign is taken away.
; HOW: While bit 0 of the word at $7E:CFFF is set nothing happens; then comes animation $E6 and the last
; state.
; WAITS: no.
; Entry: nothing. Exit: false, it goes on.
    %at($C23E69, $C23E43)
EnemyThrowerStandbyWatch:
    ldx.b actor_now
    lda.l actors_halted
    bit.w #$0001
    bne EnemyThrowerStandbyStay
    inc.w actor_state,x
    lda.w #$00E6
    jsr.w ActorSetAnimation

; @routine C2:3E7D EnemyThrowerStandbyStay
; WHAT IT DOES: Nothing more: the actor stays as it is.
; HOW: A return with the carry clear.
; WAITS: no.
; Entry: nothing. Exit: false, it goes on.
    %at($C23E7D, $C23E57)
EnemyThrowerStandbyStay:
    clc
    rts

; @routine C2:3E7F EnemyThrowerThrow
; WHAT IT DOES: Throws the missile that steers itself.
; HOW: A new actor 12 dots to the left of the enemy and 4 below, with its first speed by the character's
; direction from a table. It keeps the character's number and the enemy's record. With no free actor nothing
; is thrown.
; WAITS: no.
; Entry: self, the enemy's record. Exit: nothing.
    %at($C23E7F, $C23E59)
EnemyThrowerThrow:
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sta.b actor_scratch_2
    lda.w actor_nearest_hero,x
    sta.b actor_scratch_5
    stx.b actor_scratch_6
    lda.w actor_hero_direction,x
    asl a
    asl a
    tax
    lda.l thrown_first_speeds,x
    sta.b actor_scratch_3
    lda.l thrown_first_speeds+2,x
    sta.b actor_scratch_4
    ldy.w #$2801
    ldx.w #lo16(EnemyThrownUpdate)
    jsr.w ActorMake
    bcs .L1
    lda.b actor_scratch_1
    sec
    sbc.w #$000C
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    clc
    adc.w #$0004
    sta.w actor_map_y,x
    lda.b actor_scratch_3
    sta.w actor_speed_x,x
    lda.b actor_scratch_4
    sta.w actor_speed_y,x
    lda.b actor_scratch_5
    sta.w actor_nearest_hero,x
    lda.b actor_scratch_6
    sta.w actor_owner,x
.L1:
    ldx.b actor_now
    rts

; @routine C2:3ED6 EnemyThrownUpdate
; WHAT IT DOES: The state routine of the missile.
; HOW: The state in $94 picks one of two routines.
; WAITS: no.
; Entry: nothing. Exit: true when it is over.
    %at($C23ED6, $C23EB0)
EnemyThrownUpdate:
    ldx.b actor_now
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyThrownStateTable,x)

; @routine C2:3EE4 EnemyThrownStart
; WHAT IT DOES: First frame of the missile.
; HOW: Animation $17, on the same layer as the character it is after ($0B), with the routine that moves it
; through everything. Then it steers for the first time.
; WAITS: no.
; Entry: nothing. Exit: true when it is over.
    %at($C23EE4, $C23EBE)
EnemyThrownStart:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w #$0017
    jsr.w ActorSetAnimation
    stz.w actor_script_place,x
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    sep #$20
    lda.w actor_plane,y
    sta.w actor_plane,x
    rep #$20
    lda.w #lo16(ActorMoveFree)
    sta.w actor_move_routine,x

; @routine C2:3F12 EnemyThrownSteer
; WHAT IT DOES: Turns the missile towards its character each frame, and ends it when it hits.
; HOW: The direction picks a push from the table at DC:E048; the speed stays within 4 dots a frame each way.
; The count in $B2 looks meant to leave frames out, but the test lets every count below 3 through and the
; count goes back to 0 each time, so it steers in every frame.
; WAITS: no.
; Entry: nothing. Exit: true when it is over.
    %at($C23F12, $C23EEC)
EnemyThrownSteer:
    ldx.b actor_now
    inc.w actor_script_place,x
    lda.w actor_script_place,x
    cmp.w #$0003
    bcs .L1
    stz.w actor_script_place,x
    lda.w actor_nearest_hero,x
    jsr.w ActorHeroDirection8
    ldx.b actor_now
    sta.w actor_hero_direction,x
    lda.w #$0004
    sta.b setup_progress
    lda.w #$DC00
    sta.b actor_scratch_pointer+1
    lda.w #$E048
    sta.b actor_scratch_pointer
    jsr.w ActorSpeedUpTowards
.L1:
    lda.w actor_map_y,x
    sta.w actor_screen_y,x
    jsr.w ActorMissileIsOver
    bcs .L2
    rts
.L2:
    rts

; The jump table of EnemyThrowerChooseAttack.
    %at($C23D94, $C23D6E)
EnemyThrowerAttackTable:
    dw lo16(EnemyThrowerAttackFirst)
    dw lo16(EnemyThrowerAttackSecond)

; The jump table of EnemyThrowerStandbyUpdate.
    %at($C23E2F, $C23E09)
EnemyThrowerStandbyStateTable:
    dw lo16(EnemyThrowerStandbyStart)
    dw lo16(EnemyThrowerStandbyWait)
    dw lo16(EnemyThrowerStandbyWatch)
    dw lo16(EnemyThrowerStandbyStay)

; The jump table of EnemyThrownUpdate.
    %at($C23EE0, $C23EBA)
EnemyThrownStateTable:
    dw lo16(EnemyThrownStart)
    dw lo16(EnemyThrownSteer)
