; Actor scripts: is somebody at some distance who is neither hero nor monster?

; @routine C1:0D7A ActorFindBystanderAt16
; WHAT IT DOES: Looks for a bystander 16 dots away or less.
; HOW: The first of all twelve actors who is one and is at that step of distance.
; WAITS: no.
; Entry: the actor. Exit: the number found, $FF for nobody.
    %at($C10D7A, $C10D7A)
ActorFindBystanderAt16:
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
    jsr.w ActorRangeTo
    cmp.b #$01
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

; @routine C1:0DB1 ActorScriptIfBystanderAt16
; WHAT IT DOES: Script order 51: goes on when a bystander is 16 dots away or less.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10DB1, $C10DB1)
ActorScriptIfBystanderAt16:
    jsr.w ActorFindBystanderAt16
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0DC1 ActorFindBystanderAt32
; WHAT IT DOES: Looks for a bystander more than 16 and up to 32 dots away.
; HOW: The first of all twelve actors who is one and is at that step of distance.
; WAITS: no.
; Entry: the actor. Exit: the number found, $FF for nobody.
    %at($C10DC1, $C10DC1)
ActorFindBystanderAt32:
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
    jsr.w ActorRangeTo
    cmp.b #$02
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

; @routine C1:0DF8 ActorScriptIfBystanderAt32
; WHAT IT DOES: Script order 57: goes on when a bystander is more than 16 and up to 32 dots
; away.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10DF8, $C10DF8)
ActorScriptIfBystanderAt32:
    jsr.w ActorFindBystanderAt32
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0E08 ActorFindBystanderAt48
; WHAT IT DOES: Looks for a bystander more than 32 and up to 48 dots away.
; HOW: The first of all twelve actors who is one and is at that step of distance.
; WAITS: no.
; Entry: the actor. Exit: the number found, $FF for nobody.
    %at($C10E08, $C10E08)
ActorFindBystanderAt48:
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
    jsr.w ActorRangeTo
    cmp.b #$04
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
