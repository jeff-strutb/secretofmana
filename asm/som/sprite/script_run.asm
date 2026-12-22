; Actor scripts: starting them, breaking in on them, and running them each time round.

; @routine C1:2457 ActorScriptHeroFollows
; WHAT IT DOES: Keeps a hero's script from running while a player's hero has pose number 2:
; the hero is given order 7, and from the second time on order 1.
; HOW: It asks that no hero has any of the conditions $C57B, and that the hero of one of the
; three players has 2 at $11 and 0 at $1C of his record. The hero's script is then put back
; to its start, and a flag remembers that the first time is over. If not, the flag is cleared.
; WAITS: no.
; Entry: X, saved and not used; the hero's record. Exit: 0 if the hero has got his order,
; $FF if his script is to run.
    %at($C12457, $C12457)
ActorScriptHeroFollows:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    lda.w #$0003
    sta.b fp+1
    ldx.w #$E000
.L1:
    lda.w actor_condition,x
    and.w #$C57B
    bne .L4
    clc
    txa
    adc.w #$0200
    tax
    dec.b fp+1
    bne .L1
    sep #$20
    lda.b #$03
    sta.b fp+1
.L2:
    lda.b #$03
    sec
    sbc.b fp+1
    jsr.w ActorOfPlayer
    cpx.w #$0000
    beq .L3
    lda.w hero_animation_now,x
    cmp.b #$02
    bne .L3
    lda.w effect_pictures_step,x
    cmp.b #$00
    beq .L5
.L3:
    dec.b fp+1
    bne .L2
.L4:
    sep #$20
    lda.w actor_script_flags,y
    and.b #$FD
    sta.w actor_script_flags,y
    lda.b #$FF
    bra .L8
.L5:
    lda.w actor_script_flags,y
    pha
    lda.w actor_kind,y
    tyx
    phy
    jsr.w ActorScriptRestartKind
    ply
    pla
    bit.b #$02
    beq .L6
    lda.b #$01
    bra .L7
.L6:
    lda.b #$07
.L7:
    sta.w actor_order,y
    lda.w actor_script_flags,y
    ora.b #$02
    sta.w actor_script_flags,y
    lda.b #$00
.L8:
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine C1:24D7 ActorScriptTurnRound
; WHAT IT DOES: Turns a walk or a pose round to the opposite side while the actor has
; condition bit 7.
; HOW: Only for orders $C1 and $40. Of the four direction bits the pair for up and down and
; the pair for left and right are each flipped if a bit of the pair is set.
; WAITS: no.
; Entry: the actor's record. Exit: nothing.
    %at($C124D7, $C124D7)
ActorScriptTurnRound:
    phd
    php
    rep #$20
    phb
    tsc
    tcd
    sep #$20
    lda.w actor_order,y
    cmp.b #$C1
    beq .L1
    cmp.b #$40
    bne .L4
.L1:
    lda.w actor_condition,y
    and.b #$80
    beq .L4
    stz.b fp+1
    lda.w actor_order_way,y
    bit.b #$0C
    beq .L2
    lda.b #$0C
    sta.b fp+1
    lda.w actor_order_way,y
.L2:
    bit.b #$03
    beq .L3
    lda.b #$03
    ora.b fp+1
    sta.b fp+1
    lda.w actor_order_way,y
.L3:
    eor.b fp+1
    sta.w actor_order_way,y
.L4:
    sta.b 1,s
    pla
    plp
    pld
    rts

; @routine C1:251A ActorScriptStep
; WHAT IT DOES: Carries out one command of an actor's script.
; HOW: The command's byte is the number of a routine in the table at C1:2257.
; WAITS: no.
; Entry: the actor's record; the overflow flag, which two of the tests look at. Exit: A as
; the command leaves it, low byte 0 if the script is to rest; the actor's record.
    %at($C1251A, $C1251A)
ActorScriptStep:
    phd
    php
    rep #$20
    ldx.w actor_script_pos,y
    lda.l actor_scripts,x
    and.w #$00FF
    asl a
    tax
    sep #$20
    jsr.w (ActorScriptCommandTable,x)
    rep #$20
    plp
    pld
    rts

; @routine C1:2534 ActorScriptWalkAhead
; WHAT IT DOES: Gives the actor a walk of five steps the way it looks, for a spell that
; cannot be cast.
; HOW: Order $C1 with the direction of the actor's facing, pose 0 and length 5.
; WAITS: no.
; Entry: the actor's record. Exit: nothing.
    %at($C12534, $C12534)
ActorScriptWalkAhead:
    phd
    php
    rep #$20
    sep #$20
    lda.b #$C1
    sta.w actor_order,y
    jsr.w ActorFacingDirection
    sta.w actor_order_way,y
    lda.b #$00
    sta.w actor_order_pose,y
    lda.b #$05
    sta.w actor_order_length,y
    plp
    pld
    rts

; @routine C1:2552 ActorScriptRun
; WHAT IT DOES: Runs an actor's script until it has an order for the actor.
; HOW: A hero may get his order without his script. Else command after command is carried
; out until one lets the script rest; after 256 of them the script is taken for a runaway and
; started again. Then the order may be turned round, and a copy of it is kept.
; WAITS: no.
; Entry: the actor's record, with or without $E000; the overflow flag. Exit: the record from
; $E000 on.
    %at($C12552, $C12552)
ActorScriptRun:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    txa
    and.w #$1FFF
    ora.w #$E000
    tay
    cmp.w #$E600
    sep #$20
    bcs .L1
    jsr.w ActorScriptHeroFollows
    cmp.b #$00
    beq .L3
.L1:
    stz.b fp+1
.L2:
    jsr.w ActorScriptStep
    cmp.b #$00
    beq .L3
    dec.b fp+1
    bne .L2
    jsr.w ActorScriptRestart
.L3:
    jsr.w ActorScriptTurnRound
    lda.w actor_order,y
    sta.w actor_order_last,y
    plb
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine C1:2599 ActorScriptHeroValues
; WHAT IT DOES: Has a hero's values worked out again as his script starts.
; HOW: Only for kinds $80 to $82, the heroes.
; WAITS: no.
; Entry: the actor's kind, the actor's record. Exit: A and Y as the call leaves them; for any
; other kind the kind plus $80 in A's low byte, and the record.
    %at($C12599, $C12599)
ActorScriptHeroValues:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    clc
    adc.b #$80
    cmp.b #$03
    bcs .L1
    tyx
    jsl StatusDoorActorUpdate
.L1:
    plb
    plp
    pld
    rts

; @routine C1:25B6 ActorScriptStart
; WHAT IT DOES: Starts the script for an actor's kind.
; HOW: The script's offset is in the 16-byte record of the kind, found with the hardware
; multiplication. Targets, counters, flags and the stack of return offsets are cleared. A hero
; in one of the conditions $5760 goes to the script for that first. His values are then
; worked out again.
; WAITS: no.
; Entry: the kind, the actor's record with or without $E000. Exit: A and Y as the last call
; leaves them.
    %at($C125B6, $C125B6)
ActorScriptStart:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0002
    tcd
    tcs
    lda.b 3,s
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    sta.b fp+1
    txa
    and.w #$1FFF
    ora.w #$E000
    sta.b fp+3
    tay
    lda.w #$FFFF
    sta.w actor_first_target,y
    lda.b fp+1
    sep #$20
    xba
    lda.b #$10
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    tax
    lda.l kind_script,x
    sta.w actor_script_pos,y
    lda.w #$0000
    sta.w actor_script_counters,y
    sta.w actor_script_flags,y
    sep #$20
    sta.w spark_steps_left,y
    sta.w actor_script_depth,y
    rep #$20
    lda.b fp+1
    sec
    sbc.w #$0080
    cmp.w #$0003
    bcs .L1
    lda.w actor_condition,y
    and.w #$5760
    beq .L1
    tyx
    lda.w #$0001
    jsr.w ActorScriptInterrupt
.L1:
    lda.b fp+1
    ldy.b fp+3
    jsr.w ActorScriptHeroValues
    plb
    sep #$20
    sta.b 4,s
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine C1:263C ActorScriptRestartKind
; WHAT IT DOES: Puts an actor's script back to its beginning, behind the first three bytes.
; HOW: As starting it, but the script's first command, which is for the first time alone, is
; left out, and nothing else is done.
; WAITS: no.
; Entry: the kind, the actor's record with or without $E000. Exit: 0, and the record from
; $E000 on.
    %at($C1263C, $C1263C)
ActorScriptRestartKind:
    phd
    php
    rep #$30
    pha
    tsc
    tcd
    pla
    phx
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    sta.b fp+1
    txa
    and.w #$1FFF
    ora.w #$E000
    tay
    lda.w #$FFFF
    sta.w actor_first_target,y
    lda.b fp+1
    sep #$20
    xba
    lda.b #$10
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    tax
    lda.l kind_script,x
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$0000
    sta.w actor_script_counters,y
    sta.w actor_script_flags,y
    sep #$20
    sta.w spark_steps_left,y
    sta.w actor_script_depth,y
    plb
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine C1:2698 ActorScriptInterrupt
; WHAT IT DOES: Sends an actor's script to one of the common scripts, from which it comes back
; to where it was.
; HOW: Puts the script's offset on the actor's stack of return offsets and takes the new one
; from a table. If the stack is full after that, the script starts again from its beginning.
; WAITS: no.
; Entry: the number of the common script, the actor's record with or without $E000. Exit: A's
; high byte is that of the new offset, or 0 after a fresh start; the record from $E000 on.
    %at($C12698, $C12698)
ActorScriptInterrupt:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0002
    tcd
    tcs
    lda.b 3,s
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    sta.b fp+1
    txa
    and.w #$1FFF
    ora.w #$E000
    tay
    lda.w actor_script_depth,y
    asl a
    and.w #$00FF
    clc
    adc.w #$0150
    sta.b fp+3
    lda.w actor_script_pos,y
    sta.b (fp+3),y
    lda.b fp+1
    asl a
    and.w #$00FF
    tax
    lda.l common_scripts,x
    sta.w actor_script_pos,y
    sep #$20
    lda.w actor_script_depth,y
    inc a
    cmp.b #$10
    bcs .L1
    sta.w actor_script_depth,y
    bra .L2
.L1:
    lda.w actor_kind,y
    tyx
    jsr.w ActorScriptRestartKind
.L2:
    plb
    sta.b 4,s
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; The jump table of ActorScriptStep.
    %at($C12257, $C12257)
ActorScriptCommandTable:
    dw lo16(ActorScriptReturn)
    dw lo16(ActorScriptJumpAt1)
    dw lo16(ActorScriptJumpCounter1Set)
    dw lo16(ActorScriptJumpCounter2Set)
    dw lo16(ActorScriptJumpCounter3Set)
    dw lo16(ActorScriptJumpCounter4Set)
    dw lo16(ActorScriptJumpCounter1Zero)
    dw lo16(ActorScriptJumpCounter2Zero)
    dw lo16(ActorScriptJumpCounter3Zero)
    dw lo16(ActorScriptJumpCounter4Zero)
    dw lo16(ActorScriptIfFirstCounterIs)
    dw lo16(ActorScriptIfSecondCounterIs)
    dw lo16(ActorScriptIfThirdCounterIs)
    dw lo16(ActorScriptIfFourthCounterIs)
    dw lo16(ActorScriptIfFirstCounterIsNot)
    dw lo16(ActorScriptIfSecondCounterIsNot)
    dw lo16(ActorScriptIfThirdCounterIsNot)
    dw lo16(ActorScriptIfFourthCounterIsNot)
    dw lo16(ActorScriptIfFirstCounterAtMost)
    dw lo16(ActorScriptIfSecondCounterAtMost)
    dw lo16(ActorScriptIfThirdCounterAtMost)
    dw lo16(ActorScriptIfFourthCounterAtMost)
    dw lo16(ActorScriptIfFirstCounterAtLeast)
    dw lo16(ActorScriptIfSecondCounterAtLeast)
    dw lo16(ActorScriptIfThirdCounterAtLeast)
    dw lo16(ActorScriptIfFourthCounterAtLeast)
    dw lo16(ActorScriptCounter1Up)
    dw lo16(ActorScriptCounter2Up)
    dw lo16(ActorScriptCounter3Up)
    dw lo16(ActorScriptCounter4Up)
    dw lo16(ActorScriptCounter1Down)
    dw lo16(ActorScriptCounter2Down)
    dw lo16(ActorScriptCounter3Down)
    dw lo16(ActorScriptCounter4Down)
    dw lo16(ActorScriptCounter1To2)
    dw lo16(ActorScriptCounter1To3)
    dw lo16(ActorScriptCounter1To4)
    dw lo16(ActorScriptSetFirstCounter)
    dw lo16(ActorScriptSetSecondCounter)
    dw lo16(ActorScriptSetThirdCounter)
    dw lo16(ActorScriptSetFourthCounter)
    dw lo16(ActorScriptRollFirstCounter)
    dw lo16(ActorScriptRollSecondCounter)
    dw lo16(ActorScriptRollThirdCounter)
    dw lo16(ActorScriptRollFourthCounter)
    dw lo16(ActorScriptIfBitsClear)
    dw lo16(ActorScriptIfBitsSet)
    dw lo16(ActorScriptIfAtLeast)
    dw lo16(ActorScriptIfAtMost)
    dw lo16(ActorScriptIfHeroAt16)
    dw lo16(ActorScriptIfMonsterAt16)
    dw lo16(ActorScriptIfBystanderAt16)
    dw lo16(ActorScriptIfFirstAt16)
    dw lo16(ActorScriptIfSecondAt16)
    dw lo16(ActorScriptIfNamedAt16)
    dw lo16(ActorScriptIfHeroAt32)
    dw lo16(ActorScriptIfMonsterAt32)
    dw lo16(ActorScriptIfBystanderAt32)
    dw lo16(ActorScriptIfFirstAt32)
    dw lo16(ActorScriptIfSecondAt32)
    dw lo16(ActorScriptIfNamedAt32)
    dw lo16(ActorScriptIfHeroAt48)
    dw lo16(ActorScriptIfMonsterAt48)
    dw lo16(ActorScriptIfPersonAt48)
    dw lo16(ActorScriptIfFirstAt48)
    dw lo16(ActorScriptIfSecondAt48)
    dw lo16(ActorScriptIfNamedAt48)
    dw lo16(ActorScriptIfHeroAt64)
    dw lo16(ActorScriptIfMonsterAt64)
    dw lo16(ActorScriptIfPersonAt64)
    dw lo16(ActorScriptIfFirstAt64)
    dw lo16(ActorScriptIfSecondAt64)
    dw lo16(ActorScriptIfNamedAt64)
    dw lo16(ActorScriptIfHeroWithin32)
    dw lo16(ActorScriptIfMonsterWithin32)
    dw lo16(ActorScriptIfPersonWithin32)
    dw lo16(ActorScriptIfFirstWithin32)
    dw lo16(ActorScriptIfSecondWithin32)
    dw lo16(ActorScriptIfHeroWithin48)
    dw lo16(ActorScriptIfMonsterWithin48)
    dw lo16(ActorScriptIfPersonWithin48)
    dw lo16(ActorScriptIfFirstWithin48)
    dw lo16(ActorScriptIfSecondWithin48)
    dw lo16(ActorScriptIfHeroWithin64)
    dw lo16(ActorScriptIfMonsterWithin64)
    dw lo16(ActorScriptIfPersonWithin64)
    dw lo16(ActorScriptIfFirstWithin64)
    dw lo16(ActorScriptIfSecondWithin64)
    dw lo16(ActorScriptIfHeroAnywhere)
    dw lo16(ActorScriptIfFirstAnywhere)
    dw lo16(ActorScriptIfFirstBeyond64)
    dw lo16(ActorScriptIfSecondAnywhere)
    dw lo16(ActorScriptIfSecondBeyond64)
    dw lo16(ActorScriptFirstTargetHeroBeyond64)
    dw lo16(ActorScriptSecondTargetHeroBeyond64)
    dw lo16(ActorScriptIfOnScreen)
    dw lo16(ActorScriptIfOffScreen)
    dw lo16(ActorScriptChestSpring)
    dw lo16(ActorScriptIfPlayerFarOrCalm)
    dw lo16(ActorScriptIfHeroAlong)
    dw lo16(ActorScriptIfMonsterAlong)
    dw lo16(ActorScriptIfBystanderAlong)
    dw lo16(ActorScriptIfFirstInColumnWithin64)
    dw lo16(ActorScriptIfSecondInColumnWithin64)
    dw lo16(ActorScriptIfFirstInColumnWithin48)
    dw lo16(ActorScriptIfSecondInColumnWithin48)
    dw lo16(ActorScriptIfFirstInColumnAnywhere)
    dw lo16(ActorScriptIfSecondInColumnAnywhere)
    dw lo16(ActorScriptIfHeroAcross)
    dw lo16(ActorScriptIfMonsterAcross)
    dw lo16(ActorScriptIfBystanderAcross)
    dw lo16(ActorScriptIfFirstInRowWithin64)
    dw lo16(ActorScriptIfSecondInRowWithin64)
    dw lo16(ActorScriptIfFirstInRowWithin48)
    dw lo16(ActorScriptIfSecondInRowWithin48)
    dw lo16(ActorScriptIfFirstInRowAnywhere)
    dw lo16(ActorScriptIfSecondInRowAnywhere)
    dw lo16(ActorScriptIfFirstAbove)
    dw lo16(ActorScriptIfSecondAbove)
    dw lo16(ActorScriptIfFirstBelow)
    dw lo16(ActorScriptIfSecondBelow)
    dw lo16(ActorScriptIfFirstLeft)
    dw lo16(ActorScriptIfSecondLeft)
    dw lo16(ActorScriptIfFirstRight)
    dw lo16(ActorScriptIfSecondRight)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptIfMoved)
    dw lo16(ActorScriptIfNotMoved)
    dw lo16(ActorScriptKeepPlace)
    dw lo16(ActorScriptFirstTargetNone)
    dw lo16(ActorScriptFirstTargetCopy)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptFirstTargetSelf)
    dw lo16(ActorScriptFirstTargetHeroAt16)
    dw lo16(ActorScriptFirstTargetEnemyAt16)
    dw lo16(ActorScriptFirstTargetPersonAt16)
    dw lo16(ActorScriptFirstTargetHeroAt32)
    dw lo16(ActorScriptFirstTargetEnemyAt32)
    dw lo16(ActorScriptFirstTargetPersonAt32)
    dw lo16(ActorScriptFirstTargetHeroAt48)
    dw lo16(ActorScriptFirstTargetEnemyAt48)
    dw lo16(ActorScriptFirstTargetPersonAt48)
    dw lo16(ActorScriptFirstTargetHeroAt64)
    dw lo16(ActorScriptFirstTargetEnemyAt64)
    dw lo16(ActorScriptFirstTargetPersonAt64)
    dw lo16(ActorScriptFirstTargetHeroWithin32)
    dw lo16(ActorScriptFirstTargetEnemyWithin32)
    dw lo16(ActorScriptFirstTargetPersonWithin32)
    dw lo16(ActorScriptFirstTargetHeroWithin48)
    dw lo16(ActorScriptFirstTargetEnemyWithin48)
    dw lo16(ActorScriptFirstTargetPersonWithin48)
    dw lo16(ActorScriptFirstTargetHeroWithin64)
    dw lo16(ActorScriptFirstTargetEnemyWithin64)
    dw lo16(ActorScriptFirstTargetPersonWithin64)
    dw lo16(ActorScriptIfWordBitsClear)
    dw lo16(ActorScriptIfWordBitsSet)
    dw lo16(ActorScriptIfWordAtLeast)
    dw lo16(ActorScriptIfWordAtMost)
    dw lo16(ActorScriptWalkToFirstStraight)
    dw lo16(ActorScriptWalkFromFirstStraight)
    dw lo16(ActorScriptSecondTargetNone)
    dw lo16(ActorScriptSecondTargetCopy)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptSecondTargetSelf)
    dw lo16(ActorScriptSecondTargetHeroAt16)
    dw lo16(ActorScriptSecondTargetEnemyAt16)
    dw lo16(ActorScriptSecondTargetPersonAt16)
    dw lo16(ActorScriptSecondTargetHeroAt32)
    dw lo16(ActorScriptSecondTargetEnemyAt32)
    dw lo16(ActorScriptSecondTargetPersonAt32)
    dw lo16(ActorScriptSecondTargetHeroAt48)
    dw lo16(ActorScriptSecondTargetEnemyAt48)
    dw lo16(ActorScriptSecondTargetPersonAt48)
    dw lo16(ActorScriptSecondTargetHeroAt64)
    dw lo16(ActorScriptSecondTargetEnemyAt64)
    dw lo16(ActorScriptSecondTargetPersonAt64)
    dw lo16(ActorScriptSecondTargetHeroWithin32)
    dw lo16(ActorScriptSecondTargetEnemyWithin32)
    dw lo16(ActorScriptSecondTargetPersonWithin32)
    dw lo16(ActorScriptSecondTargetHeroWithin48)
    dw lo16(ActorScriptSecondTargetEnemyWithin48)
    dw lo16(ActorScriptTargetMonster)
    dw lo16(ActorScriptSecondTargetHeroWithin64)
    dw lo16(ActorScriptSecondTargetEnemyWithin64)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptSetBits)
    dw lo16(ActorScriptKeepBits)
    dw lo16(ActorScriptSetValue)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptStrikePlain)
    dw lo16(ActorScriptWalk)
    dw lo16(ActorScriptStand)
    dw lo16(ActorScriptPose)
    dw lo16(ActorScriptWalkOn)
    dw lo16(ActorScriptWalkToFirst)
    dw lo16(ActorScriptWalkToSecond)
    dw lo16(ActorScriptWalkFromFirst)
    dw lo16(ActorScriptWalkFromSecond)
    dw lo16(ActorScriptStrike)
    dw lo16(ActorScriptCastOnSecond)
    dw lo16(ActorScriptCastOnSide)
    dw lo16(ActorScriptSound)
    dw lo16(ActorScriptOrder3)
    dw lo16(ActorScriptChangeKind)
    dw lo16(ActorScriptVanish)
    dw lo16(ActorScriptChangeSprite)
    dw lo16(ActorScriptNameFirstTarget)
    dw lo16(ActorScriptNameSecondTarget)
    dw lo16(ActorScriptIfChargeWanted)
    dw lo16(ActorScriptOrder6)
    dw lo16(ActorScriptOrder7)
    dw lo16(ActorScriptIfFewMonsters)
    dw lo16(ActorScriptIfPlayerNearInFight)
    dw lo16(ActorScriptOrder82)
    dw lo16(ActorScriptRestart)
    dw lo16(ActorScriptSetCharge)
    dw lo16(ActorScriptStrikeWith)
    dw lo16(ActorScriptSetChargeFromCounter)
    dw lo16(ActorScriptSwapWeapon)
    dw lo16(ActorScriptWalkToFirstSlanting)
    dw lo16(ActorScriptWalkFromFirstSlanting)
    dw lo16(ActorScriptCall)
