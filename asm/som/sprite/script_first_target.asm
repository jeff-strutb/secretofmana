; Actor scripts: choosing the actor's first target.

; @routine C1:131F ActorScriptFirstTargetHeroAt16
; WHAT IT DOES: Script command $A5. Makes the first hero found up to 16 pixels away the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1131F, $C1131F)
ActorScriptFirstTargetHeroAt16:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindHeroAt16
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1331 ActorScriptFirstTargetHeroAt32
; WHAT IT DOES: Script command $A8. Makes the first hero found 17 to 32 pixels away the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11331, $C11331)
ActorScriptFirstTargetHeroAt32:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindHeroAt32
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1343 ActorScriptFirstTargetHeroAt48
; WHAT IT DOES: Script command $AB. Makes the first hero found 33 to 48 pixels away the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11343, $C11343)
ActorScriptFirstTargetHeroAt48:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindHeroAt48
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1355 ActorScriptFirstTargetHeroAt64
; WHAT IT DOES: Script command $AE. Makes the first hero found 49 to 64 pixels away the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11355, $C11355)
ActorScriptFirstTargetHeroAt64:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindHeroAt64
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1367 ActorScriptFirstTargetHeroBeyond64
; WHAT IT DOES: Script command $5D. Makes the first hero found more than 64 pixels away the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11367, $C11367)
ActorScriptFirstTargetHeroBeyond64:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindHeroBeyond64
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1379 ActorScriptFirstTargetHeroWithin32
; WHAT IT DOES: Script command $B1. Makes the first hero found within 32 pixels the actor's
; first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11379, $C11379)
ActorScriptFirstTargetHeroWithin32:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindHeroWithin32
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:138B ActorScriptFirstTargetHeroWithin48
; WHAT IT DOES: Script command $B4. Makes the first hero found within 48 pixels the actor's
; first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1138B, $C1138B)
ActorScriptFirstTargetHeroWithin48:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindHeroWithin48
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:139D ActorScriptFirstTargetHeroWithin64
; WHAT IT DOES: Script command $B7. Makes the first hero found within 64 pixels the actor's
; first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1139D, $C1139D)
ActorScriptFirstTargetHeroWithin64:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindHeroWithin64
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:13AF ActorScriptFirstTargetEnemyAt16
; WHAT IT DOES: Script command $A6. Makes the first enemy found up to 16 pixels away the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C113AF, $C113AF)
ActorScriptFirstTargetEnemyAt16:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindMonsterAt16
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:13C1 ActorScriptFirstTargetEnemyAt32
; WHAT IT DOES: Script command $A9. Makes the first enemy found 17 to 32 pixels away the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C113C1, $C113C1)
ActorScriptFirstTargetEnemyAt32:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindMonsterAt32
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:13D3 ActorScriptFirstTargetEnemyAt48
; WHAT IT DOES: Script command $AC. Makes the first enemy found 33 to 48 pixels away the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C113D3, $C113D3)
ActorScriptFirstTargetEnemyAt48:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindMonsterAt48
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:13E5 ActorScriptFirstTargetEnemyAt64
; WHAT IT DOES: Script command $AF. Makes the first enemy found 49 to 64 pixels away the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C113E5, $C113E5)
ActorScriptFirstTargetEnemyAt64:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindMonsterAt64
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:13F7 ActorScriptFirstTargetEnemyWithin32
; WHAT IT DOES: Script command $B2. Makes the first enemy found within 32 pixels the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C113F7, $C113F7)
ActorScriptFirstTargetEnemyWithin32:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindMonsterWithin32
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1409 ActorScriptFirstTargetEnemyWithin48
; WHAT IT DOES: Script command $B5. Makes the first enemy found within 48 pixels the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11409, $C11409)
ActorScriptFirstTargetEnemyWithin48:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindMonsterWithin48
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:141B ActorScriptFirstTargetEnemyWithin64
; WHAT IT DOES: Script command $B8. Makes the first enemy found within 64 pixels the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1141B, $C1141B)
ActorScriptFirstTargetEnemyWithin64:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindMonsterWithin64
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:142D ActorScriptFirstTargetPersonAt16
; WHAT IT DOES: Script command $A7. Makes the first person found up to 16 pixels away the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1142D, $C1142D)
ActorScriptFirstTargetPersonAt16:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindBystanderAt16
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:143F ActorScriptFirstTargetPersonAt32
; WHAT IT DOES: Script command $AA. Makes the first person found 17 to 32 pixels away the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1143F, $C1143F)
ActorScriptFirstTargetPersonAt32:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindBystanderAt32
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1451 ActorScriptFirstTargetPersonAt48
; WHAT IT DOES: Script command $AD. Makes the first person found 33 to 48 pixels away the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11451, $C11451)
ActorScriptFirstTargetPersonAt48:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorFindBystanderAt48
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1463 ActorScriptFirstTargetPersonAt64
; WHAT IT DOES: Script command $B0. Makes the first person found 49 to 64 pixels away the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11463, $C11463)
ActorScriptFirstTargetPersonAt64:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorScriptFindPersonAt64
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1475 ActorScriptFirstTargetPersonWithin32
; WHAT IT DOES: Script command $B3. Makes the first person found within 32 pixels the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11475, $C11475)
ActorScriptFirstTargetPersonWithin32:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorScriptFindPersonWithin32
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1487 ActorScriptFirstTargetPersonWithin48
; WHAT IT DOES: Script command $B6. Makes the first person found within 48 pixels the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11487, $C11487)
ActorScriptFirstTargetPersonWithin48:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorScriptFindPersonWithin48
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1499 ActorScriptFirstTargetPersonWithin64
; WHAT IT DOES: Script command $B9. Makes the first person found within 64 pixels the
; actor's first target.
; HOW: The place says nobody while the search runs, and still does if nothing is found. The
; search takes the lowest number, not the nearest.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11499, $C11499)
ActorScriptFirstTargetPersonWithin64:
    lda.b #$FF
    sta.w actor_first_target,y
    jsr.w ActorScriptFindPersonWithin64
    cmp.b #$FF
    beq .L1
    sta.w actor_first_target,y
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:14AB ActorScriptFirstTargetSelf
; WHAT IT DOES: Script command $A4. Makes the actor its own first target.
; HOW: An actor's number is its place among the records, which are $200 bytes each from
; $E000 on.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C114AB, $C114AB)
ActorScriptFirstTargetSelf:
    rep #$20
    tya
    sec
    sbc.w #$E000
    sep #$20
    xba
    lsr a
    sta.w actor_first_target,y
    jmp.w ActorScriptAdvance1

; @routine C1:14BC ActorScriptFirstTargetCopy
; WHAT IT DOES: Script command $A1. Makes the second target the first target too.
; HOW: Copies the number.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C114BC, $C114BC)
ActorScriptFirstTargetCopy:
    lda.w actor_second_target,y
    sta.w actor_first_target,y
    jmp.w ActorScriptAdvance1

; @routine C1:14C5 ActorScriptFirstTargetNone
; WHAT IT DOES: Script command $A0. Forgets the first target.
; HOW: The number $FF stands for nobody.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C114C5, $C114C5)
ActorScriptFirstTargetNone:
    lda.b #$FF
    sta.w actor_first_target,y
    jmp.w ActorScriptAdvance1
