; Actor scripts: choosing the actor's second target.

; @routine C1:14CD ActorScriptSecondTargetHeroAt16
; WHAT IT DOES: Script command $C5. Makes the first hero found up to 16 pixels away the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C114CD, $C114CD)
ActorScriptSecondTargetHeroAt16:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindHeroAt16
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:14DF ActorScriptSecondTargetHeroAt32
; WHAT IT DOES: Script command $C8. Makes the first hero found 17 to 32 pixels away the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C114DF, $C114DF)
ActorScriptSecondTargetHeroAt32:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindHeroAt32
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:14F1 ActorScriptSecondTargetHeroAt48
; WHAT IT DOES: Script command $CB. Makes the first hero found 33 to 48 pixels away the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C114F1, $C114F1)
ActorScriptSecondTargetHeroAt48:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindHeroAt48
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1503 ActorScriptSecondTargetHeroAt64
; WHAT IT DOES: Script command $CE. Makes the first hero found 49 to 64 pixels away the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11503, $C11503)
ActorScriptSecondTargetHeroAt64:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindHeroAt64
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1515 ActorScriptSecondTargetHeroBeyond64
; WHAT IT DOES: Script command $5E. Makes the first hero found more than 64 pixels away the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11515, $C11515)
ActorScriptSecondTargetHeroBeyond64:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindHeroBeyond64
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1527 ActorScriptSecondTargetHeroWithin32
; WHAT IT DOES: Script command $D1. Makes the first hero found within 32 pixels the actor's
; second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11527, $C11527)
ActorScriptSecondTargetHeroWithin32:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindHeroWithin32
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1539 ActorScriptSecondTargetHeroWithin48
; WHAT IT DOES: Script command $D4. Makes the first hero found within 48 pixels the actor's
; second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11539, $C11539)
ActorScriptSecondTargetHeroWithin48:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindHeroWithin48
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:154B ActorScriptSecondTargetHeroWithin64
; WHAT IT DOES: Script command $D7. Makes the first hero found within 64 pixels the actor's
; second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1154B, $C1154B)
ActorScriptSecondTargetHeroWithin64:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindHeroWithin64
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:155D ActorScriptSecondTargetEnemyAt16
; WHAT IT DOES: Script command $C6. Makes the first enemy found up to 16 pixels away the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1155D, $C1155D)
ActorScriptSecondTargetEnemyAt16:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindMonsterAt16
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:156F ActorScriptSecondTargetEnemyAt32
; WHAT IT DOES: Script command $C9. Makes the first enemy found 17 to 32 pixels away the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1156F, $C1156F)
ActorScriptSecondTargetEnemyAt32:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindMonsterAt32
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1581 ActorScriptSecondTargetEnemyAt48
; WHAT IT DOES: Script command $CC. Makes the first enemy found 33 to 48 pixels away the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11581, $C11581)
ActorScriptSecondTargetEnemyAt48:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindMonsterAt48
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1593 ActorScriptSecondTargetEnemyAt64
; WHAT IT DOES: Script command $CF. Makes the first enemy found 49 to 64 pixels away the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11593, $C11593)
ActorScriptSecondTargetEnemyAt64:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindMonsterAt64
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:15A5 ActorScriptSecondTargetEnemyWithin32
; WHAT IT DOES: Script command $D2. Makes the first enemy found within 32 pixels the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C115A5, $C115A5)
ActorScriptSecondTargetEnemyWithin32:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindMonsterWithin32
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:15B7 ActorScriptSecondTargetEnemyWithin48
; WHAT IT DOES: Script command $D5. Makes the first enemy found within 48 pixels the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C115B7, $C115B7)
ActorScriptSecondTargetEnemyWithin48:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindMonsterWithin48
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:15C9 ActorScriptSecondTargetEnemyWithin64
; WHAT IT DOES: Script command $D8. Makes the first enemy found within 64 pixels the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C115C9, $C115C9)
ActorScriptSecondTargetEnemyWithin64:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindMonsterWithin64
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:15DB ActorScriptSecondTargetPersonAt16
; WHAT IT DOES: Script command $C7. Makes the first person found up to 16 pixels away the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C115DB, $C115DB)
ActorScriptSecondTargetPersonAt16:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindBystanderAt16
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:15ED ActorScriptSecondTargetPersonAt32
; WHAT IT DOES: Script command $CA. Makes the first person found 17 to 32 pixels away the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C115ED, $C115ED)
ActorScriptSecondTargetPersonAt32:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindBystanderAt32
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:15FF ActorScriptSecondTargetPersonAt48
; WHAT IT DOES: Script command $CD. Makes the first person found 33 to 48 pixels away the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C115FF, $C115FF)
ActorScriptSecondTargetPersonAt48:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorFindBystanderAt48
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1611 ActorScriptSecondTargetPersonAt64
; WHAT IT DOES: Script command $D0. Makes the first person found 49 to 64 pixels away the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11611, $C11611)
ActorScriptSecondTargetPersonAt64:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorScriptFindPersonAt64
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1623 ActorScriptSecondTargetPersonWithin32
; WHAT IT DOES: Script command $D3. Makes the first person found within 32 pixels the
; actor's second target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11623, $C11623)
ActorScriptSecondTargetPersonWithin32:
    lda.b #$FF
    sta.w actor_second_target,y
    jsr.w ActorScriptFindPersonWithin32
    cmp.b #$FF
    beq .L1
    sta.w actor_second_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1635 ActorScriptSecondTargetSelf
; WHAT IT DOES: Script command $C4. Makes the actor its own second target.
; HOW: An actor's number is its place among the records, which are $200 bytes each from
; $E000 on.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11635, $C11635)
ActorScriptSecondTargetSelf:
    rep #$20
    tya
    sec
    sbc.w #$E000
    sep #$20
    xba
    lsr a
    sta.w actor_second_target,y
    jmp.w ActorScriptAdvance1

; @routine C1:1646 ActorScriptSecondTargetCopy
; WHAT IT DOES: Script command $C1. Makes the first target the second target too.
; HOW: Copies the number.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11646, $C11646)
ActorScriptSecondTargetCopy:
    lda.w actor_first_target,y
    sta.w actor_second_target,y
    jmp.w ActorScriptAdvance1

; @routine C1:164F ActorScriptSecondTargetNone
; WHAT IT DOES: Script command $C0. Forgets the second target.
; HOW: The number $FF stands for nobody.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1164F, $C1164F)
ActorScriptSecondTargetNone:
    lda.b #$FF
    sta.w actor_second_target,y
    jmp.w ActorScriptAdvance1
