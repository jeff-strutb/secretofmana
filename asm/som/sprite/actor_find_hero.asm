; Actor scripts: is a hero at some distance?

; @routine C1:0875 ActorFindHeroAt16
; WHAT IT DOES: Looks for a hero 16 dots away or less.
; HOW: The first of the three who can be a target and is at that step of distance.
; WAITS: no.
; Entry: the actor. Exit: the hero's number, $FF for nobody.
    %at($C10875, $C10875)
ActorFindHeroAt16:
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

; @routine C1:08AC ActorScriptIfHeroAt16
; WHAT IT DOES: Script order 49: goes on when a hero is 16 dots away or less.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C108AC, $C108AC)
ActorScriptIfHeroAt16:
    jsr.w ActorFindHeroAt16
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:08BC ActorFindHeroAt32
; WHAT IT DOES: Looks for a hero more than 16 and up to 32 dots away.
; HOW: The first of the three who can be a target and is at that step of distance.
; WAITS: no.
; Entry: the actor. Exit: the hero's number, $FF for nobody.
    %at($C108BC, $C108BC)
ActorFindHeroAt32:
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

; @routine C1:08F3 ActorScriptIfHeroAt32
; WHAT IT DOES: Script order 55: goes on when a hero is more than 16 and up to 32 dots away.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C108F3, $C108F3)
ActorScriptIfHeroAt32:
    jsr.w ActorFindHeroAt32
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0903 ActorFindHeroAt48
; WHAT IT DOES: Looks for a hero more than 32 and up to 48 dots away.
; HOW: The first of the three who can be a target and is at that step of distance.
; WAITS: no.
; Entry: the actor. Exit: the hero's number, $FF for nobody.
    %at($C10903, $C10903)
ActorFindHeroAt48:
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

; @routine C1:093A ActorScriptIfHeroAt48
; WHAT IT DOES: Script order 61: goes on when a hero is more than 32 and up to 48 dots away.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C1093A, $C1093A)
ActorScriptIfHeroAt48:
    jsr.w ActorFindHeroAt48
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:094A ActorFindHeroAt64
; WHAT IT DOES: Looks for a hero more than 48 and up to 64 dots away.
; HOW: The first of the three who can be a target and is at that step of distance.
; WAITS: no.
; Entry: the actor. Exit: the hero's number, $FF for nobody.
    %at($C1094A, $C1094A)
ActorFindHeroAt64:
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

; @routine C1:0981 ActorScriptIfHeroAt64
; WHAT IT DOES: Script order 67: goes on when a hero is more than 48 and up to 64 dots away.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10981, $C10981)
ActorScriptIfHeroAt64:
    jsr.w ActorFindHeroAt64
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0991 ActorFindHeroBeyond64
; WHAT IT DOES: Looks for a hero more than 64 dots away.
; HOW: The first of the three who can be a target and whose distance has the bit $10, which
; both the step up to 96 and the last one have.
; WAITS: no.
; Entry: the actor. Exit: the hero's number, $FF for nobody.
    %at($C10991, $C10991)
ActorFindHeroBeyond64:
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
    jsr.w ActorRangeTo
    bit.b #$10
    bne .L3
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

; @routine C1:09C8 ActorFindHeroWithin32
; WHAT IT DOES: Looks for a hero 32 dots away or less.
; HOW: The first of the three who can be a target and is at that step of distance or a
; nearer one.
; WAITS: no.
; Entry: the actor. Exit: the hero's number, $FF for nobody.
    %at($C109C8, $C109C8)
ActorFindHeroWithin32:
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

; @routine C1:0A01 ActorScriptIfHeroWithin32
; WHAT IT DOES: Script order 73: goes on when a hero is 32 dots away or less.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10A01, $C10A01)
ActorScriptIfHeroWithin32:
    jsr.w ActorFindHeroWithin32
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0A11 ActorFindHeroWithin48
; WHAT IT DOES: Looks for a hero 48 dots away or less.
; HOW: The first of the three who can be a target and is at that step of distance or a
; nearer one.
; WAITS: no.
; Entry: the actor. Exit: the hero's number, $FF for nobody.
    %at($C10A11, $C10A11)
ActorFindHeroWithin48:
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

; @routine C1:0A4A ActorScriptIfHeroWithin48
; WHAT IT DOES: Script order 78: goes on when a hero is 48 dots away or less.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10A4A, $C10A4A)
ActorScriptIfHeroWithin48:
    jsr.w ActorFindHeroWithin48
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0A5A ActorFindHeroWithin64
; WHAT IT DOES: Looks for a hero 64 dots away or less.
; HOW: The first of the three who can be a target and is at that step of distance or a
; nearer one.
; WAITS: no.
; Entry: the actor. Exit: the hero's number, $FF for nobody.
    %at($C10A5A, $C10A5A)
ActorFindHeroWithin64:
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

; @routine C1:0A93 ActorScriptIfHeroWithin64
; WHAT IT DOES: Script order 83: goes on when a hero is 64 dots away or less.
; HOW: Jumps by the distance behind the order when nobody is.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10A93, $C10A93)
ActorScriptIfHeroWithin64:
    jsr.w ActorFindHeroWithin64
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:0AA3 ActorFindHeroAnywhere
; WHAT IT DOES: Looks for a hero at any distance on the screen.
; HOW: The first of the three who can be a target; the last step of distance lets all pass.
; WAITS: no.
; Entry: the actor. Exit: the hero's number, $FF for nobody.
    %at($C10AA3, $C10AA3)
ActorFindHeroAnywhere:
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
    jsr.w ActorRangeTo
    cmp.b #$30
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

; @routine C1:0ADC ActorScriptIfHeroAnywhere
; WHAT IT DOES: Script order 88: goes on when there is a hero to turn to.
; HOW: Jumps by the distance behind the order when there is none.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10ADC, $C10ADC)
ActorScriptIfHeroAnywhere:
    jsr.w ActorFindHeroAnywhere
    cmp.b #$FF
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts
