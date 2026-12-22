; Actor scripts: is a monster at some distance, and how many are there?

; @routine C1:0AEC ActorFindMonsterAt16
; WHAT IT DOES: Looks for a monster 16 dots away or less.
; HOW: The first of the three who can be a target and is at that step of distance.
; WAITS: no.
; Entry: the actor. Exit: the monster's number, $FF for nobody.
    %at($C10AEC, $C10AEC)
ActorFindMonsterAt16:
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
    bcs .L2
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

; @routine C1:0B23 ActorScriptIfMonsterAt16
; WHAT IT DOES: Script order 50: goes on when a monster is 16 dots away or less.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10B23, $C10B23)
ActorScriptIfMonsterAt16:
    jsr.w ActorFindMonsterAt16
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0B33 ActorFindMonsterAt32
; WHAT IT DOES: Looks for a monster more than 16 and up to 32 dots away.
; HOW: The first of the three who can be a target and is at that step of distance.
; WAITS: no.
; Entry: the actor. Exit: the monster's number, $FF for nobody.
    %at($C10B33, $C10B33)
ActorFindMonsterAt32:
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
    bcs .L2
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

; @routine C1:0B6A ActorScriptIfMonsterAt32
; WHAT IT DOES: Script order 56: goes on when a monster is more than 16 and up to 32 dots away.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10B6A, $C10B6A)
ActorScriptIfMonsterAt32:
    jsr.w ActorFindMonsterAt32
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0B7A ActorFindMonsterAt48
; WHAT IT DOES: Looks for a monster more than 32 and up to 48 dots away.
; HOW: The first of the three who can be a target and is at that step of distance.
; WAITS: no.
; Entry: the actor. Exit: the monster's number, $FF for nobody.
    %at($C10B7A, $C10B7A)
ActorFindMonsterAt48:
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
    bcs .L2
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

; @routine C1:0BB1 ActorScriptIfMonsterAt48
; WHAT IT DOES: Script order 62: goes on when a monster is more than 32 and up to 48 dots away.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10BB1, $C10BB1)
ActorScriptIfMonsterAt48:
    jsr.w ActorFindMonsterAt48
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0BC1 ActorFindMonsterAt64
; WHAT IT DOES: Looks for a monster more than 48 and up to 64 dots away.
; HOW: The first of the three who can be a target and is at that step of distance.
; WAITS: no.
; Entry: the actor. Exit: the monster's number, $FF for nobody.
    %at($C10BC1, $C10BC1)
ActorFindMonsterAt64:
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
    bcs .L2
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

; @routine C1:0BF8 ActorScriptIfMonsterAt64
; WHAT IT DOES: Script order 68: goes on when a monster is more than 48 and up to 64 dots away.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10BF8, $C10BF8)
ActorScriptIfMonsterAt64:
    jsr.w ActorFindMonsterAt64
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0C08 ActorFindMonsterWithin32
; WHAT IT DOES: Looks for a monster 32 dots away or less.
; HOW: The first of the three who can be a target and is at that step of distance or a
; nearer one.
; WAITS: no.
; Entry: the actor. Exit: the monster's number, $FF for nobody.
    %at($C10C08, $C10C08)
ActorFindMonsterWithin32:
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
    bcs .L2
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

; @routine C1:0C41 ActorScriptIfMonsterWithin32
; WHAT IT DOES: Script order 74: goes on when a monster is 32 dots away or less.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10C41, $C10C41)
ActorScriptIfMonsterWithin32:
    jsr.w ActorFindMonsterWithin32
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0C51 ActorFindMonsterWithin48
; WHAT IT DOES: Looks for a monster 48 dots away or less.
; HOW: The first of the three who can be a target and is at that step of distance or a
; nearer one.
; WAITS: no.
; Entry: the actor. Exit: the monster's number, $FF for nobody.
    %at($C10C51, $C10C51)
ActorFindMonsterWithin48:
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
    bcs .L2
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

; @routine C1:0C8A ActorScriptIfMonsterWithin48
; WHAT IT DOES: Script order 79: goes on when a monster is 48 dots away or less.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10C8A, $C10C8A)
ActorScriptIfMonsterWithin48:
    jsr.w ActorFindMonsterWithin48
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0C9A ActorFindMonsterWithin64
; WHAT IT DOES: Looks for a monster 64 dots away or less.
; HOW: The first of the three who can be a target and is at that step of distance or a
; nearer one.
; WAITS: no.
; Entry: the actor. Exit: the monster's number, $FF for nobody.
    %at($C10C9A, $C10C9A)
ActorFindMonsterWithin64:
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
    bcs .L2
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

; @routine C1:0CD3 ActorScriptIfMonsterWithin64
; WHAT IT DOES: Script order 84: goes on when a monster is 64 dots away or less.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10CD3, $C10CD3)
ActorScriptIfMonsterWithin64:
    jsr.w ActorFindMonsterWithin64
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0CE3 ActorFindMonsterWithin96
; WHAT IT DOES: Looks for a monster 96 dots away or less.
; HOW: The comparison is one for numbers with a sign and looks at the overflow flag, which
; a compare does not set: an original slip. The first monster is judged by whatever the
; flag was before, and when it was set by the opposite of what is meant. Stepping to the
; next record clears it, so the others are judged rightly.
; WAITS: no.
; Entry: the actor, the overflow flag. Exit: the monster's number, $FF for nobody.
    %at($C10CE3, $C10CE3)
ActorFindMonsterWithin96:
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
    bcs .L3
    jsr.w ActorRangeTo
    cmp.b #$20
    bmi .L2
    bvs .L4
    bra .L3
.L2:
    bvc .L4
.L3:
    clc
    rep #$20
    txa
    adc.w #$0200
    tax
    sep #$20
    dec.b fp+1
    bne .L1
    lda.b #$FF
    bra .L5
.L4:
    jsr.w ActorNumber
.L5:
    sta.b 1,s
    pla
    plp
    pld
    rts

; @routine C1:0D20 ActorScriptTargetMonster
; WHAT IT DOES: Script order 214: makes a monster within 96 dots the first target the actor
; remembers, and goes on.
; HOW: Jumps by the distance behind the order when there is none; the target stays as it was.
; WAITS: no.
; Entry: the actor, the overflow flag for the search. Exit: $FFFF, go on.
    %at($C10D20, $C10D20)
ActorScriptTargetMonster:
    jsr.w ActorFindMonsterWithin96
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    sta.w actor_first_target,y
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0D33 ActorCountMonsters
; WHAT IT DOES: Counts the monsters on the screen.
; HOW: Of the three records from $E600, those in use and within the screen.
; WAITS: no.
; Entry: a register that is only saved. Exit: 0 to 3.
    %at($C10D33, $C10D33)
ActorCountMonsters:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    lda.b #$03
    sta.b fp+1
    stz.b fp+2
    ldx.w #$E600
.L1:
    jsr.w ActorIsOnScreen
    bne .L2
    inc.b fp+2
.L2:
    clc
    rep #$20
    txa
    adc.w #$0200
    tax
    sep #$20
    dec.b fp+1
    bne .L1
    lda.b fp+2
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine C1:0D63 ActorScriptIfFewMonsters
; WHAT IT DOES: Script order 245: goes on when no more monsters are on the screen than the
; byte behind the order says.
; HOW: Jumps when there are more; the jump distance follows that byte.
; WAITS: no.
; Entry: a register that is only handed on, the actor. Exit: $FFFF, go on.
    %at($C10D63, $C10D63)
ActorScriptIfFewMonsters:
    jsr.w ActorCountMonsters
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    beq .L1
    bcc .L1
    jsr.w ActorScriptJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt2
.L2:
    rts
