; Actor scripts: is there a fight, and how far away are the heroes the players lead?

; @routine C1:1CB0 ActorScriptIfPlayerFarOrCalm
; WHAT IT DOES: Script command $62. Goes on if there is no enemy on the screen, or if a
; hero a player leads is more than 96 pixels away from the actor. Else jumps.
; HOW: Looks for an enemy in the three enemy records first, then through the three
; controllers. A distance of 256 or more along one axis does not count as far: the distance
; routine calls it 64.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11CB0, $C11CB0)
ActorScriptIfPlayerFarOrCalm:
    phd
    php
    rep #$20
    phb
    tsc
    tcd
    sep #$20
    lda.b #$03
    sta.b fp+1
    ldx.w #$E600
.L1:
    jsr.w ActorIsNoMonsterTarget
    bcc .L2
    clc
    rep #$20
    txa
    adc.w #$0200
    tax
    sep #$20
    dec.b fp+1
    bne .L1
    bra .L5
.L2:
    lda.b #$03
    sta.b fp+1
.L3:
    lda.b #$03
    sec
    sbc.b fp+1
    jsr.w ActorOfPlayer
    cpx.w #$0000
    beq .L4
    jsr.w ActorRangeTo
    bit.b #$20
    bne .L5
.L4:
    dec.b fp+1
    bne .L3
    jsr.w ActorScriptJumpAt1
    bra .L6
.L5:
    jsr.w ActorScriptSkipJumpAt1
.L6:
    sta.b 1,s
    pla
    plp
    pld
    rts

; @routine C1:1CFF ActorScriptIfPlayerNearInFight
; WHAT IT DOES: Script command $F6. Goes on if there is an enemy on the screen and a hero a
; player leads is within 96 pixels of the actor. Else jumps.
; HOW: Looks for an enemy in the three enemy records first, then through the three
; controllers. A distance of 256 or more along one axis counts as near: the distance
; routine calls it 64.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11CFF, $C11CFF)
ActorScriptIfPlayerNearInFight:
    phd
    php
    rep #$20
    phb
    tsc
    tcd
    sep #$20
    lda.b #$03
    sta.b fp+1
    ldx.w #$E600
.L1:
    jsr.w ActorIsNoMonsterTarget
    bcc .L2
    clc
    rep #$20
    txa
    adc.w #$0200
    tax
    sep #$20
    sep #$20
    dec.b fp+1
    bne .L1
    bra .L5
.L2:
    sep #$20
    lda.b #$03
    sta.b fp+1
.L3:
    lda.b #$03
    sec
    sbc.b fp+1
    jsr.w ActorOfPlayer
    cpx.w #$0000
    beq .L4
    jsr.w ActorRangeTo
    bit.b #$20
    beq .L6
.L4:
    dec.b fp+1
    bne .L3
.L5:
    jsr.w ActorScriptJumpAt1
    bra .L7
.L6:
    jsr.w ActorScriptSkipJumpAt1
.L7:
    sta.b 1,s
    pla
    plp
    pld
    rts
