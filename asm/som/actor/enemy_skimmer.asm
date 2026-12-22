; A boss that floats low over the ground: its start, its moves and attacks, and its picture on the ground.

; @routine C2:6501 EnemySkimmerStart
; WHAT IT DOES: Start of the low floating boss: sets its height and makes the picture on the ground below it.
; HOW: Height 63. The picture is an actor of its own that keeps the boss's record in $B0; it gets effect $64.
; $7E is cleared in the picture's record, not in the boss's, although the boss is the one that uses it. If no
; actor is free the maker hands back 9 in place of a record, and the words go to $7E:00B9 and $7E:0087.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C26501, $C26517)
EnemySkimmerStart:
    lda.w #$003F
    sta.w actor_altitude,x
    ldy.w #$B901
    ldx.w #lo16(EnemySkimmerGroundUpdate)
    jsr.w ActorMake
    lda.b actor_now
    sta.w actor_owner,x
    stz.w actor_mode,x
    lda.w #$0064
    jsl StatusDoorActorSetKind
    rts

; @routine C2:6520 EnemySkimmerChooseMove
; WHAT IT DOES: Picks the boss's next move by how far away the nearest character is and which way he stands.
; HOW: The distance counts in steps of 16. Below 6 the script comes from one table by direction, from 8 on
; from another; in between it is always the same one.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C26520, $C26536)
EnemySkimmerChooseMove:
    jsr.w ActorLookAtNearestEight
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0006
    bcs .L1
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l skimmer_moves_near,x
    rts
.L1:
    cmp.w #$0008
    bcc .L2
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l skimmer_moves_far,x
    rts
.L2:
    lda.w #ver($E146,$E16A)
    rts

; @routine C2:654B EnemySkimmerChooseAttack
; WHAT IT DOES: Picks the boss's next attack.
; HOW: The low byte of $7E is the mode the boss is in, 0 to 4. One time in three, if the top bit of $7E is
; set, one of five scripts comes up by chance, unless the number drawn is the mode it is in already.
; Otherwise the mode picks a routine with scripts of its own.
; WAITS: no.
; Entry: nothing. Exit: the script's address, and false.
    %at($C2654B, $C26561)
EnemySkimmerChooseAttack:
    jsr.w ActorLookAtNearestEight
    lda.w #$0002
    jsr.w ActorRandom
    bne .L1
    ldx.b actor_now
    lda.w actor_mode,x
    bit.w #$8000
    beq .L1
    lda.w actor_mode,x
    and.w #$00FF
    sta.b boss_scratch_1
    lda.w #$0004
    jsr.w ActorRandom
    ldx.b actor_now
    cmp.b boss_scratch_1
    beq .L1
    asl a
    tax
    lda.l skimmer_mode_scripts,x
    clc
    rts
.L1:
    ldx.b actor_now
    lda.w actor_mode,x
    and.w #$00FF
    asl a
    tax
    jmp.w (EnemySkimmerAttackTable,x)

; @routine C2:6593 EnemySkimmerAttackMode0
; WHAT IT DOES: The attack in mode 0.
; HOW: One of two scripts by chance.
; WAITS: no.
; Entry: nothing. Exit: the script's address, and false.
    %at($C26593, $C265A9)
EnemySkimmerAttackMode0:
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l skimmer_attacks_0,x
    clc
    rts

; @routine C2:65A1 EnemySkimmerAttackMode1
; WHAT IT DOES: The attack in mode 1.
; HOW: One of three scripts by chance.
; WAITS: no.
; Entry: nothing. Exit: the script's address, and false.
    %at($C265A1, $C265B7)
EnemySkimmerAttackMode1:
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l skimmer_attacks_1,x
    clc
    rts

; @routine C2:65AF EnemySkimmerAttackMode2
; WHAT IT DOES: The attack in mode 2.
; HOW: One of three scripts by chance.
; WAITS: no.
; Entry: nothing. Exit: the script's address, and false.
    %at($C265AF, $C265C5)
EnemySkimmerAttackMode2:
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l skimmer_attacks_2,x
    clc
    rts

; @routine C2:65BD EnemySkimmerAttackMode3
; WHAT IT DOES: The attack in mode 3.
; HOW: One of three scripts by chance.
; WAITS: no.
; Entry: nothing. Exit: the script's address, and false.
    %at($C265BD, $C265D3)
EnemySkimmerAttackMode3:
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l skimmer_attacks_3,x
    clc
    rts

; @routine C2:65CB EnemySkimmerAttackMode4
; WHAT IT DOES: The attack in mode 4.
; HOW: One of three scripts by chance.
; WAITS: no.
; Entry: nothing. Exit: the script's address, and false.
    %at($C265CB, $C265E1)
EnemySkimmerAttackMode4:
    lda.w #$0002
    jsr.w ActorRandom
    asl a
    tax
    lda.l skimmer_attacks_4,x
    clc
    rts

; @routine C2:65DC EnemySkimmerNothing
; WHAT IT DOES: Nothing: the boss has no routine of its own for this field of its record.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C265DC, $C265F2)
EnemySkimmerNothing:
    rts

; @routine C2:65DD EnemySkimmerPlainColours
; WHAT IT DOES: Gives the boss its usual colours.
; HOW: Colour set $38 into line 15 of the palette.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C265DD, $C265F3)
EnemySkimmerPlainColours:
    lda.w #$0038
    ldx.w #$000F
    jsr.w EffectColorsSet
    rts

; @routine C2:65E7 EnemySkimmerFly
; WHAT IT DOES: Moves the boss by its speed for one frame.
; HOW: The common movement that stops at walls and turns the speed round there; 0 asks for the turning.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C265E7, $C265FD)
EnemySkimmerFly:
    lda.b word_zero
    jsr.w ActorMoveChoosing
    rts

; @routine C2:65ED EnemySkimmerModeColours
; WHAT IT DOES: Shows the mode the boss is in by its colours, with a sound.
; HOW: Colour set $78 plus the word at $7E is noted for line 14 and an actor made that brings it in slowly;
; the sound is $86.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C265ED, $C26603)
EnemySkimmerModeColours:
    lda.w actor_mode,x
    clc
    adc.w #$0078
    ldx.w #$000E
    sep #$20
    sta.w colour_row_palettes,x
    rep #$20
    txy
    tax
    lda.w #$0020
    jsr.w EffectFadeStart
    lda.w #$0086
    ldx.w #$000F
    jsr.w SoundActorEffect
    rts

; @routine C2:6610 EnemySkimmerGroundUpdate
; WHAT IT DOES: Runs the state of the picture on the ground.
; HOW: The state number ($94) picks one of two routines: start, follow.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the picture may go.
    %at($C26610, $C26626)
EnemySkimmerGroundUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemySkimmerGroundStateTable,x)

; @routine C2:661C EnemySkimmerGroundStart
; WHAT IT DOES: State 0 of the picture on the ground: brings it into play.
; HOW: Animation $C7, height 0, next state, and that state's work at once.
; WAITS: no.
; Entry: nothing. Exit: true when the picture may go.
    %at($C2661C, $C26632)
EnemySkimmerGroundStart:
    ldx.b actor_now
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$00C7
    jsr.w ActorSetAnimation
    stz.w actor_altitude,x
    inc.w actor_state,x

; @routine C2:6630 EnemySkimmerGroundFollow
; WHAT IT DOES: State 1 of the picture on the ground: stays under the boss and looks as he does.
; HOW: It strikes whoever stands in it, takes the boss's place, his picture number and the two bits that
; mirror him, and goes when he is in state 6 or later.
; WAITS: no.
; Entry: nothing. Exit: true when the picture may go.
    %at($C26630, $C26646)
EnemySkimmerGroundFollow:
    ldx.b actor_now
    jsr.w ActorOwnerHitsHero
    ldx.b actor_now
    lda.w actor_owner,x
    tax
    lda.w actor_state,x
    cmp.w #$0006
    bcs .L1
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sta.b actor_scratch_2
    lda.w actor_picture_shift,x
    sta.b actor_scratch_3
    lda.w actor_look,x
    and.w #$00C0
    sta.b actor_scratch_4
    ldx.b actor_now
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
    lda.w actor_look,x
    and.w #$FF3F
    ora.b actor_scratch_4
    sta.w actor_look,x
    jsr.w EnemySkimmerGroundPicture
    clc
    rts
.L1:
    sec
    rts

; @routine C2:6678 EnemySkimmerGroundPicture
; WHAT IT DOES: Gives the picture on the ground the animation that goes with the boss's own picture.
; HOW: Looks the low byte of the boss's picture number up in a list of four; its position picks the animation
; from a second list. With any other picture nothing changes.
; WAITS: no.
; Entry: nothing; the picture number at $0299. Exit: nothing.
    %at($C26678, $C2668E)
EnemySkimmerGroundPicture:
    sep #$30
    ldx.b #$00
.L1:
    lda.l skimmer_ground_pictures,x
    cmp.b actor_scratch_3
    beq .L2
    inx
    cpx.b #$04
    bne .L1
    rep #$30
    sec
    rts
.L2:
    txa
    rep #$30
    and.w #$00FF
    asl a
    tax
    lda.l skimmer_ground_animations,x
    ldx.b actor_now
    jsr.w ActorSetAnimation
    clc
    rts

; The jump table of EnemySkimmerChooseAttack.
    %at($C26589, $C2659F)
EnemySkimmerAttackTable:
    dw lo16(EnemySkimmerAttackMode0)
    dw lo16(EnemySkimmerAttackMode1)
    dw lo16(EnemySkimmerAttackMode2)
    dw lo16(EnemySkimmerAttackMode3)
    dw lo16(EnemySkimmerAttackMode4)

; The jump table of EnemySkimmerGroundUpdate.
    %at($C26618, $C2662E)
EnemySkimmerGroundStateTable:
    dw lo16(EnemySkimmerGroundStart)
    dw lo16(EnemySkimmerGroundFollow)
