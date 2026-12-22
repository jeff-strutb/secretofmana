; A boss that leaps up and comes down on a character: its start, its moves and attacks, its leap.

if !JP == 0
; @routine C2:5150 EnemyPouncerStartMarked
; WHAT IT DOES: The US version's start of the boss.
; HOW: The record's $A2 is set to $C7 first, then the start proper.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C25150, $C25150)
EnemyPouncerStartMarked:
    jsr.w ActorSetPictureC7
endif

; @routine C2:5153 EnemyPouncerStart
; WHAT IT DOES: Start of the boss: gets its colours and makes its two loose parts.
; HOW: Colours of kind $5F from the status program. The parts are actors of their own that keep the boss's
; record in $B0 and their number, 0 or 1, in $B2. If no actor is free the maker hands back 9 in place of a
; record, and the words go near the start of work RAM.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C25153, $C25174)
EnemyPouncerStart:
    lda.w #$002A
    sta.w actor_feet,x
    lda.w #$0011
    sta.w actor_body_size,x
    lda.w #$005F
    jsl StatusDoorActorSetKind
    ldx.b actor_now
    stx.b actor_scratch_1
    ldx.w #lo16(EnemySidePartUpdate)
    ldy.w #$3801
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_owner,x
    lda.w #$0000
    sta.w actor_script_place,x
    ldx.w #lo16(EnemySidePartUpdate)
    ldy.w #$3801
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_owner,x
    lda.w #$0001
    sta.w actor_script_place,x
    rts

; @routine C2:5193 EnemyPouncerChooseMove
; WHAT IT DOES: Picks the boss's next move.
; HOW: The low byte of $7E, 0 or 1, picks one of two routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: the address of the move's script.
    %at($C25193, $C251B4)
EnemyPouncerChooseMove:
    lda.w actor_mode,x
    and.w #$00FF
    asl a
    tax
    jmp.w (EnemyPouncerMoveTable,x)

; @routine C2:51A2 EnemyPouncerMoveFirst
; WHAT IT DOES: The move in the first mode.
; HOW: One script always when bit 15 of $7E is set, and one time in three else; otherwise a script for the
; direction of the nearest character from a table.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C251A2, $C251C3)
EnemyPouncerMoveFirst:
    jsr.w ActorLookAtNearestFour
    lda.w actor_mode,x
    bit.w #$8000
    beq .L1
    lda.w #ver($D902,$D926)
    rts
.L1:
    lda.w #$0002
    jsr.w ActorRandom
    bne .L2
    lda.w #ver($D902,$D926)
    rts
.L2:
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l pouncer_moves,x
    rts

; @routine C2:51C9 EnemyPouncerMoveSecond
; WHAT IT DOES: The move in the second mode.
; HOW: Always the same script.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C251C9, $C251EA)
EnemyPouncerMoveSecond:
    lda.w #ver($D900,$D924)
    rts

; @routine C2:51CD EnemyPouncerChooseAttack
; WHAT IT DOES: Picks the boss's next attack.
; HOW: The low byte of $7E, 0 or 1, picks one of two routines. The carry they get is 0, from the doubling.
; WAITS: no.
; Entry: self, the actor's record. Exit: the script's address, and false as there always is one.
    %at($C251CD, $C251EE)
EnemyPouncerChooseAttack:
    lda.w actor_mode,x
    and.w #$00FF
    asl a
    tax
    jmp.w (EnemyPouncerAttackTable,x)

; @routine C2:51DC EnemyPouncerAttackFirst
; WHAT IT DOES: The attack in the first mode.
; HOW: With bit 15 of $7E set and the nearest character in direction 1 less than two steps of 16 away, a
; script of its own. In directions 4 to 7 of eight another. If bit 6 of $01B1 is clear a third. Else one of
; two by chance for a character without a condition, and one fixed script for one who has any.
; WAITS: no.
; Entry: nothing. Exit: the script's address, and false.
    %at($C251DC, $C251FD)
EnemyPouncerAttackFirst:
    jsr.w ActorLookAtNearestFour
    lda.w actor_mode,x
    bit.w #$8000
    beq .L1
    lda.w actor_hero_direction,x
    cmp.w #$0001
    bne .L1
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0002
    bcs .L1
    lda.w #ver($D916,$D93A)
    clc
    rts
.L1:
    lda.w actor_nearest_hero,x
    jsr.w ActorHeroDirection8
    cmp.w #$0004
    bcc .L2
    lda.w #ver($D908,$D92C)
    clc
    rts
.L2:
    ldx.b actor_now
    lda.w actor_shield_marks,x
    bit.w #$0040
    bne .L3
    lda.w #ver($D906,$D92A)
    clc
    rts
.L3:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_conditions,y
    bne .L4
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l pouncer_attacks,x
    clc
    rts
.L4:
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.w #ver($D902,$D926)
    clc
    rts

; @routine C2:5248 EnemyPouncerAttackSecond
; WHAT IT DOES: The attack in the second mode.
; HOW: The first time one of four scripts by chance, and bit 15 of $7E is set; from then on always the same.
; WAITS: no.
; Entry: carry, handed back when bit 15 was set; its caller gives false. Exit: the script's address and
; false.
    %at($C25248, $C25269)
EnemyPouncerAttackSecond:
    ldx.b actor_now
    lda.w actor_mode,x
    bit.w #$8000
    beq .L1
    lda.w #ver($D911,$D935)
    rts
.L1:
    ora.w #$8000
    sta.w actor_mode,x
    lda.w #$0003
    jsr.w ActorRandom
    asl a
    tax
    lda.l pouncer_first_attacks,x
    clc
    rts

; @routine C2:526A EnemyPouncerHitScript
; WHAT IT DOES: Names the script that runs when the boss was hit.
; HOW: A table has one for each mode.
; WAITS: no.
; Entry: self, the actor's record. Exit: the script's address.
    %at($C2526A, $C2528B)
EnemyPouncerHitScript:
    lda.w actor_mode,x
    and.w #$00FF
    asl a
    tax
    lda.l pouncer_hit_scripts,x
    rts

; @routine C2:5277 EnemyPouncerNothing
; WHAT IT DOES: Nothing: the boss has no doings of its own at its end.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25277, $C25298)
EnemyPouncerNothing:
    rts

; @routine C2:5278 EnemyPouncerLeap
; WHAT IT DOES: Movement each frame during a leap: up and down, and across the ground.
; HOW: Height and upward speed are a whole part and a fraction. Below the ground all four become 0. Then the
; pull in $0FC0 and $0FC2 is added to the upward speed, and the common movement does the rest.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C25278, $C25299)
EnemyPouncerLeap:
    lda.w actor_rise_part,x
    clc
    adc.w actor_altitude_part,x
    sta.w actor_altitude_part,x
    lda.w actor_rise,x
    adc.w actor_altitude,x
    sta.w actor_altitude,x
    bpl .L1
    stz.w actor_altitude_part,x
    stz.w actor_altitude,x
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

; @routine C2:52B0 EnemyPouncerOutOfSight
; WHAT IT DOES: Tells the script whether the boss is high enough to be out of sight.
; HOW: Height 512 or more.
; WAITS: no.
; Entry: self, the actor's record. Exit: true to go on.
    %at($C252B0, $C252D1)
EnemyPouncerOutOfSight:
    lda.w actor_altitude,x
    cmp.w #$0200
    rts

; @routine C2:52B7 EnemyPouncerPin
; WHAT IT DOES: Puts the character the boss is after under it and holds him.
; HOW: First the common hold of a character who is in animation $A4. Then his place becomes
; the boss's. If he has no condition and fields $60 and $0E of his record are 0, animation $24 goes to $01E5,
; bit 0 is set in $0190, and $01B4 becomes $20.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C252B7, $C252D8)
EnemyPouncerPin:
    jsr.w EnemyCatcherHideHeld
    lda.w actor_map_x,x
    sta.w hero_x,y
    lda.w actor_map_y,x
    sta.w hero_y,y
    lda.w actor_conditions,y
    bne .L2
    sep #$20
    lda.w actor_effect,y
    bne .L1
    lda.w actor_look_marks,y
    bne .L1
    lda.w actor_act_wanted,y
    lda.b #$24
    sta.w actor_act_wanted,y
    lda.b #$01
    ora.w actor_conditions,y
    sta.w actor_conditions,y
    lda.b #$20
    sta.w actor_held_time,y
.L1:
    rep #$20
.L2:
    rts

; @routine C2:52F0 EnemyPouncerMarkBothHit
; WHAT IT DOES: Notes that the boss and the character it is after have hit each other already.
; HOW: $59 of the boss gets the character's bit, $5A of the character the boss's, by the number of its
; record.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C252F0, $C25311)
EnemyPouncerMarkBothHit:
    lda.w actor_nearest_hero,x
    txy
    tax
    sep #$20
    lda.l bit_of_number,x
    ora.w actor_hit_by,y
    sta.w actor_hit_by,y
    rep #$20
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.b actor_now
    sec
    sbc.w #$E600
    lsr a
    xba
    tax
    sep #$20
    lda.l bit_of_number,x
    ora.w actor_has_hit,y
    sta.w actor_has_hit,y
    rep #$20
    ldx.b actor_now
    rts

; The jump table of EnemyPouncerChooseMove.
    %at($C2519E, $C251BF)
EnemyPouncerMoveTable:
    dw lo16(EnemyPouncerMoveFirst)
    dw lo16(EnemyPouncerMoveSecond)

; The jump table of EnemyPouncerChooseAttack.
    %at($C251D8, $C251F9)
EnemyPouncerAttackTable:
    dw lo16(EnemyPouncerAttackFirst)
    dw lo16(EnemyPouncerAttackSecond)
