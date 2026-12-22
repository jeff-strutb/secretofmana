; Actor scripts: is somebody straight ahead, behind or beside?

; @routine C1:06C5 ActorFindHeroAlong
; WHAT IT DOES: Looks for a hero straight above or below an actor.
; HOW: The first of the three whose main direction is up or down and who is less than 16
; dots off to the side.
; WAITS: no.
; Entry: the actor. Exit: the hero's number, $FF for nobody.
    %at($C106C5, $C106C5)
ActorFindHeroAlong:
    phd
    php
    rep #$20
    phb
    tsc
    tcd
    sep #$20
    lda.b #$03
    sta.b fp+1
    ldx.w #$E000
.L1:
    jsr.w ActorIsTarget
    bne .L2
    jsr.w ActorDirectionTo
    xba
    bit.b #$F3
    beq .L3
.L2:
    clc
    rep #$20
    txa
    adc.w #$0200
    tax
    sep #$20
    dec.b fp+1
    bne .L1
    lda.b #$FF
    bra .L4
.L3:
    jsr.w ActorNumber
.L4:
    sta.b 1,s
    pla
    plp
    pld
    rts

; @routine C1:06FD ActorScriptIfHeroAlong
; WHAT IT DOES: Script order 99: goes on when a hero is straight above or below.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C106FD, $C106FD)
ActorScriptIfHeroAlong:
    jsr.w ActorFindHeroAlong
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:070D ActorFindHeroAcross
; WHAT IT DOES: Looks for a hero straight to the left or right of an actor.
; HOW: The first of the three whose main direction is left or right and who is less than 16
; dots off up or down.
; WAITS: no.
; Entry: the actor. Exit: the hero's number, $FF for nobody.
    %at($C1070D, $C1070D)
ActorFindHeroAcross:
    phd
    php
    rep #$20
    phb
    tsc
    tcd
    sep #$20
    lda.b #$03
    sta.b fp+1
    ldx.w #$E000
.L1:
    jsr.w ActorIsTarget
    bne .L2
    jsr.w ActorDirectionTo
    xba
    bit.b #$FC
    beq .L3
.L2:
    clc
    rep #$20
    txa
    adc.w #$0200
    tax
    sep #$20
    dec.b fp+1
    bne .L1
    lda.b #$FF
    bra .L4
.L3:
    jsr.w ActorNumber
.L4:
    sta.b 1,s
    pla
    plp
    pld
    rts

; @routine C1:0745 ActorScriptIfHeroAcross
; WHAT IT DOES: Script order 108: goes on when a hero is straight to the left or right.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10745, $C10745)
ActorScriptIfHeroAcross:
    jsr.w ActorFindHeroAcross
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0755 ActorFindMonsterAlong
; WHAT IT DOES: Is meant to look for a monster straight above or below an actor.
; HOW: As the search for heroes, but it looks at $E006 and on, where the monsters' records
; start at $E600: an original slip. It reads every place six bytes off, in the heroes'
; records.
; WAITS: no.
; Entry: the actor. Exit: the number found, $FF for nobody.
    %at($C10755, $C10755)
ActorFindMonsterAlong:
    phd
    php
    rep #$20
    phb
    tsc
    tcd
    sep #$20
    lda.b #$03
    sta.b fp+1
    ldx.w #$E006
.L1:
    jsr.w ActorIsNoMonsterTarget
    bcs .L2
    jsr.w ActorDirectionTo
    xba
    bit.b #$F3
    beq .L3
.L2:
    clc
    rep #$20
    txa
    adc.w #$0200
    tax
    sep #$20
    dec.b fp+1
    bne .L1
    lda.b #$FF
    bra .L4
.L3:
    jsr.w ActorNumber
.L4:
    sta.b 1,s
    pla
    plp
    pld
    rts

; @routine C1:078D ActorScriptIfMonsterAlong
; WHAT IT DOES: Script order 100: goes on when a monster is straight above or below.
; HOW: Jumps by the distance behind the order when the search, which is amiss, finds nobody.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C1078D, $C1078D)
ActorScriptIfMonsterAlong:
    jsr.w ActorFindMonsterAlong
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:079D ActorFindMonsterAcross
; WHAT IT DOES: Is meant to look for a monster straight to the left or right of an actor.
; HOW: Has the same original slip as the search up and down: it looks at $E006 for $E600.
; WAITS: no.
; Entry: the actor. Exit: the number found, $FF for nobody.
    %at($C1079D, $C1079D)
ActorFindMonsterAcross:
    phd
    php
    rep #$20
    phb
    tsc
    tcd
    sep #$20
    lda.b #$03
    sta.b fp+1
    ldx.w #$E006
.L1:
    jsr.w ActorIsNoMonsterTarget
    bcs .L2
    jsr.w ActorDirectionTo
    xba
    bit.b #$FC
    beq .L3
.L2:
    clc
    rep #$20
    txa
    adc.w #$0200
    tax
    sep #$20
    dec.b fp+1
    bne .L1
    lda.b #$FF
    bra .L4
.L3:
    jsr.w ActorNumber
.L4:
    sta.b 1,s
    pla
    plp
    pld
    rts

; @routine C1:07D5 ActorScriptIfMonsterAcross
; WHAT IT DOES: Script order 109: goes on when a monster is straight to the left or right.
; HOW: Jumps by the distance behind the order when the search, which is amiss, finds nobody.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C107D5, $C107D5)
ActorScriptIfMonsterAcross:
    jsr.w ActorFindMonsterAcross
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:07E5 ActorFindBystanderAlong
; WHAT IT DOES: Looks for somebody neither hero nor monster straight above or below an actor.
; HOW: Goes through all twelve records, as the search for heroes does through three.
; WAITS: no.
; Entry: the actor. Exit: the number found, $FF for nobody.
    %at($C107E5, $C107E5)
ActorFindBystanderAlong:
    phd
    php
    rep #$20
    phb
    tsc
    tcd
    sep #$20
    lda.b #$0C
    sta.b fp+1
    ldx.w #$E000
.L1:
    jsr.w ActorIsBystanderTarget
    bcc .L2
    jsr.w ActorDirectionTo
    xba
    bit.b #$F3
    beq .L3
.L2:
    clc
    rep #$20
    txa
    adc.w #$0200
    tax
    sep #$20
    dec.b fp+1
    bne .L1
    lda.b #$FF
    bra .L4
.L3:
    jsr.w ActorNumber
.L4:
    sta.b 1,s
    pla
    plp
    pld
    rts

; @routine C1:081D ActorScriptIfBystanderAlong
; WHAT IT DOES: Script order 101: goes on when a bystander is straight above or below.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C1081D, $C1081D)
ActorScriptIfBystanderAlong:
    jsr.w ActorFindBystanderAlong
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:082D ActorFindBystanderAcross
; WHAT IT DOES: Looks for somebody neither hero nor monster straight to the left or right of
; an actor.
; HOW: Goes through all twelve records, as the search for heroes does through three.
; WAITS: no.
; Entry: the actor. Exit: the number found, $FF for nobody.
    %at($C1082D, $C1082D)
ActorFindBystanderAcross:
    phd
    php
    rep #$20
    phb
    tsc
    tcd
    sep #$20
    lda.b #$0C
    sta.b fp+1
    ldx.w #$E000
.L1:
    jsr.w ActorIsBystanderTarget
    bcc .L2
    jsr.w ActorDirectionTo
    xba
    bit.b #$FC
    beq .L3
.L2:
    clc
    rep #$20
    txa
    adc.w #$0200
    tax
    sep #$20
    dec.b fp+1
    bne .L1
    lda.b #$FF
    bra .L4
.L3:
    jsr.w ActorNumber
.L4:
    sta.b 1,s
    pla
    plp
    pld
    rts

; @routine C1:0865 ActorScriptIfBystanderAcross
; WHAT IT DOES: Script order 110: goes on when a bystander is straight to the left or right.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10865, $C10865)
ActorScriptIfBystanderAcross:
    jsr.w ActorFindBystanderAcross
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts
