; Actor scripts: is a person (neither enemy nor hero) near the actor?

; @routine C1:0E3F ActorScriptIfPersonAt48
; WHAT IT DOES: Script command $3F. Goes on if a person stands 33 to 48 pixels away, else
; jumps.
; HOW: Asks the search that also picks targets, and only looks whether it found somebody.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C10E3F, $C10E3F)
ActorScriptIfPersonAt48:
    jsr.w ActorFindBystanderAt48
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0E4F ActorScriptFindPersonAt64
; WHAT IT DOES: Finds the first person 49 to 64 pixels from the actor: anybody on the
; screen whose kind is $83 or more, so neither an enemy nor one of the three heroes.
; HOW: Goes through all twelve records. The person must be in that very ring; one that is
; nearer does not count. An actor 256 or more pixels away along one axis counts as in the
; 64 pixel ring too.
; WAITS: no.
; Entry: the actor's record. Exit: the person's number, 0 to 11, or $FF for nobody.
    %at($C10E4F, $C10E4F)
ActorScriptFindPersonAt64:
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
    cmp.b #$08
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

; @routine C1:0E86 ActorScriptIfPersonAt64
; WHAT IT DOES: Script command $45. Goes on if a person stands 49 to 64 pixels away, else
; jumps.
; HOW: Asks the search that also picks targets, and only looks whether it found somebody.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C10E86, $C10E86)
ActorScriptIfPersonAt64:
    jsr.w ActorScriptFindPersonAt64
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0E96 ActorScriptFindPersonWithin32
; WHAT IT DOES: Finds the first person within 32 pixels from the actor: anybody on the
; screen whose kind is $83 or more, so neither an enemy nor one of the three heroes.
; HOW: Goes through all twelve records. The distance rings are numbered so that a smaller
; number is nearer.
; WAITS: no.
; Entry: the actor's record. Exit: the person's number, 0 to 11, or $FF for nobody.
    %at($C10E96, $C10E96)
ActorScriptFindPersonWithin32:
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
    bcc .L3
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

; @routine C1:0ECF ActorScriptIfPersonWithin32
; WHAT IT DOES: Script command $4B. Goes on if a person stands within 32 pixels, else
; jumps.
; HOW: Asks the search that also picks targets, and only looks whether it found somebody.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C10ECF, $C10ECF)
ActorScriptIfPersonWithin32:
    jsr.w ActorScriptFindPersonWithin32
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0EDF ActorScriptFindPersonWithin48
; WHAT IT DOES: Finds the first person within 48 pixels from the actor: anybody on the
; screen whose kind is $83 or more, so neither an enemy nor one of the three heroes.
; HOW: Goes through all twelve records. The distance rings are numbered so that a smaller
; number is nearer.
; WAITS: no.
; Entry: the actor's record. Exit: the person's number, 0 to 11, or $FF for nobody.
    %at($C10EDF, $C10EDF)
ActorScriptFindPersonWithin48:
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
    bcc .L3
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

; @routine C1:0F18 ActorScriptIfPersonWithin48
; WHAT IT DOES: Script command $50. Goes on if a person stands within 48 pixels, else
; jumps.
; HOW: Asks the search that also picks targets, and only looks whether it found somebody.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C10F18, $C10F18)
ActorScriptIfPersonWithin48:
    jsr.w ActorScriptFindPersonWithin48
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0F28 ActorScriptFindPersonWithin64
; WHAT IT DOES: Finds the first person within 64 pixels from the actor: anybody on the
; screen whose kind is $83 or more, so neither an enemy nor one of the three heroes.
; HOW: Goes through all twelve records. The distance rings are numbered so that a smaller
; number is nearer. An actor 256 or more pixels away along one axis counts as in the 64
; pixel ring too.
; WAITS: no.
; Entry: the actor's record. Exit: the person's number, 0 to 11, or $FF for nobody.
    %at($C10F28, $C10F28)
ActorScriptFindPersonWithin64:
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
    cmp.b #$08
    beq .L3
    bcc .L3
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

; @routine C1:0F61 ActorScriptIfPersonWithin64
; WHAT IT DOES: Script command $55. Goes on if a person stands within 64 pixels, else
; jumps.
; HOW: Asks the search that also picks targets, and only looks whether it found somebody.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C10F61, $C10F61)
ActorScriptIfPersonWithin64:
    jsr.w ActorScriptFindPersonWithin64
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts
