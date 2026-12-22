; What one actor can tell about another: where it is, how far, which way, and
; whether it can be a target at all.
; 
; Actor records lie at $7E:E000, $200 bytes apart: first three for the heroes,
; then those of the others. A direction is a set of bits as on the control
; pad: 1 right, 2 left, 4 down, 8 up.

; @routine C1:032E ActorSeenLineSelf
; WHAT IT DOES: The line where an actor is seen on the map.
; HOW: The vertical place less the byte at $45, the height above the ground. A copy of the
; next routine for the other index register.
; WAITS: no.
; Entry: the actor. Exit: the line.
    %at($C1032E, $C1032E)
ActorSeenLineSelf:
    phd
    php
    rep #$20
    lda.w actor_height,y
    and.w #$00FF
    eor.w #$FFFF
    inc a
    clc
    adc.w actor_y,y
    plp
    pld
    rts

; @routine C1:0343 ActorSeenLineOther
; WHAT IT DOES: The line where an actor is seen on the map.
; HOW: The vertical place less the byte at $45, the height above the ground.
; WAITS: no.
; Entry: the actor. Exit: the line.
    %at($C10343, $C10343)
ActorSeenLineOther:
    phd
    php
    rep #$20
    lda.w actor_height,x
    and.w #$00FF
    eor.w #$FFFF
    inc a
    clc
    adc.w actor_y,x
    plp
    pld
    rts

; @routine C1:0358 ActorRangeTo
; WHAT IT DOES: Says in a few steps how far apart two actors are.
; HOW: The sum of the squares of both gaps, by the multiplier, against the squares of 16,
; 32, 48, 64 and 96. Two original oddities: actors 256 or more apart in one direction get
; the step for 64 instead of the last, and the sum is kept in 16 bits, so that some far
; ones come out near.
; WAITS: no.
; Entry: the other actor, the actor itself. Exit: 1, 2, 4, 8 or $10 for within 16, 32, 48,
; 64 or 96 dots, $30 for farther.
    %at($C10358, $C10358)
ActorRangeTo:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    lda.w actor_x,x
    sec
    sbc.w actor_x,y
    beq .L1
    bcs .L2
.L1:
    eor.w #$FFFF
    inc a
.L2:
    bit.w #$FF00
    bne .L12
    sta.b fp+1
    sep #$20
    xba
    lda.b fp+1
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    sta.b fp+3
    jsr.w ActorSeenLineSelf
    sta.b fp+1
    jsr.w ActorSeenLineOther
    sec
    sbc.b fp+1
    beq .L3
    bcs .L4
.L3:
    eor.w #$FFFF
    inc a
.L4:
    bit.w #$FF00
    bne .L12
    sta.b fp+1
    sep #$20
    xba
    lda.b fp+1
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    clc
    adc.b fp+3
    cmp.w #$2400
    beq .L5
    bcs .L14
.L5:
    cmp.w #$1000
    beq .L6
    bcs .L13
.L6:
    cmp.w #$0900
    beq .L7
    bcs .L12
.L7:
    cmp.w #$0400
    beq .L8
    bcs .L11
.L8:
    cmp.w #$0100
    beq .L9
    bcs .L10
.L9:
    lda.w #$0001
    bra .L15
.L10:
    lda.w #$0002
    bra .L15
.L11:
    lda.w #$0004
    bra .L15
.L12:
    lda.w #$0008
    bra .L15
.L13:
    lda.w #$0010
    bra .L15
.L14:
    lda.w #$0030
.L15:
    sep #$20
    sta.b 4,s
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine C1:0404 ActorDirectionTo
; WHAT IT DOES: Says which way another actor lies.
; HOW: Each gap is measured the shorter way about on a round of 256 dots. The larger gap
; gives the main direction; when three quarters of the difference of the two are less than
; the smaller gap, the direction counts as slanting and has both bits.
; WAITS: no.
; Entry: the other actor, the actor itself. Exit: four half bytes from the top: the smaller
; gap in steps of 16 dots, the main direction alone, both directions, the direction with
; the smaller one left out unless it is slanting.
    %at($C10404, $C10404)
ActorDirectionTo:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$000E
    tcd
    tcs
    stz.b fp+11
    lda.w actor_x,x
    sec
    sbc.w actor_x,y
    bcs .L1
    eor.w #$FFFF
    inc a
    pha
    lda.w #$0003
    sta.b fp+11
    pla
.L1:
    bit.w #$FF00
    beq .L2
    ora.w #$FF00
    eor.w #$FFFF
    inc a
    pha
    lda.b fp+11
    eor.w #$0003
    sta.b fp+11
    pla
.L2:
    sta.b fp+1
    jsr.w ActorSeenLineSelf
    sta.b fp+13
    jsr.w ActorSeenLineOther
    sec
    sbc.b fp+13
    bcs .L3
    eor.w #$FFFF
    inc a
    pha
    lda.b fp+11
    ora.w #$000C
    sta.b fp+11
    pla
.L3:
    bit.w #$FF00
    beq .L4
    ora.w #$FF00
    eor.w #$FFFF
    inc a
    pha
    lda.b fp+11
    eor.w #$000C
    sta.b fp+11
    pla
.L4:
    cmp.b fp+1
    beq .L5
    bcs .L6
.L5:
    sta.b fp+5
    lda.b fp+1
    sta.b fp+3
    lda.w #$0003
    sta.b fp+9
    sta.b fp+7
    bra .L7
.L6:
    sta.b fp+3
    lda.b fp+1
    sta.b fp+5
    lda.w #$000C
    sta.b fp+9
    sta.b fp+7
.L7:
    lda.b fp+3
    sec
    sbc.b fp+5
    lsr a
    sta.b fp+1
    lsr a
    clc
    adc.b fp+1
    cmp.b fp+5
    bcs .L8
    lda.w #$000F
    sta.b fp+9
.L8:
    sep #$20
    lda.b #$05
    eor.b fp+11
    and.b fp+7
    sta.b fp+1
    lda.b fp+5
    and.b #$F0
    ora.b fp+1
    xba
    lda.b #$05
    eor.b fp+11
    and.b fp+9
    sta.b fp+1
    lda.b #$05
    eor.b fp+11
    asl a
    asl a
    asl a
    asl a
    ora.b fp+1
    rep #$20
    sta.b 13,s
    tsc
    clc
    adc.w #$000C
    tcs
    pla
    plp
    pld
    rts

; @routine C1:04D3 ActorOfPlayer
; WHAT IT DOES: Finds the hero that a player controls.
; HOW: The player's byte at $D9 has a bit set for the hero; the highest one counts.
; WAITS: no.
; Entry: the player's number. Exit: the hero's record, 0 when the player has none, and a
; word that is the record too, or $00FF for none.
    %at($C104D3, $C104D3)
ActorOfPlayer:
    phd
    php
    rep #$30
    and.w #$0003
    tax
    lda.l bank0(player_hero_bits),x
    and.w #$0007
    tax
    phy
    jsr.w SpriteHighestBit
    ply
    ldx.w #$0000
    sep #$20
    cmp.b #$FF
    beq .L1
    rep #$20
    and.w #$0003
    xba
    asl a
    clc
    adc.w #$E000
    tax
    sep #$20
.L1:
    plp
    pld
    rts

; @routine C1:0502 ActorFacingDirection
; WHAT IT DOES: The way an actor faces, as control pad bits.
; HOW: The facing at $10 is 0 up, 1 down, 2 right, and left for the rest.
; WAITS: no.
; Entry: the actor. Exit: 8 up, 4 down, 2 left, 1 right.
    %at($C10502, $C10502)
ActorFacingDirection:
    phd
    php
    rep #$20
    sep #$20
    lda.w actor_facing,y
    beq .L1
    cmp.b #$01
    beq .L2
    cmp.b #$02
    beq .L3
    lda.b #$02
    bra .L4
.L1:
    lda.b #$08
    bra .L4
.L2:
    lda.b #$04
    bra .L4
.L3:
    lda.b #$01
.L4:
    plp
    pld
    rts

; @routine C1:0526 ActorIsOnScreen
; WHAT IT DOES: Whether a record holds an actor that is within the screen.
; HOW: The record is in use, the actor is less than 256 dots across and is seen less than
; 224 lines down.
; WAITS: no.
; Entry: the actor. Exit: true when it is there.
    %at($C10526, $C10526)
ActorIsOnScreen:
    lda.w record_head,x
    cmp.b #$01
    bne .L2
    rep #$20
    lda.w actor_x,x
    cmp.w #$0100
    bcs .L1
    jsr.w ActorSeenLineOther
    cmp.w #$00E0
    bcs .L1
    sep #$20
    and.b #$00
    bra .L2
.L1:
    sep #$20
    ora.b #$FF
.L2:
    rts

; @routine C1:054A ActorIsTarget
; WHAT IT DOES: Whether another actor is one that an actor can turn to.
; HOW: It is in use, not the actor itself, within the screen and has none of the conditions
; $8460 at $0190.
; WAITS: no.
; Entry: the other actor, the actor itself. Exit: true when it can be a target.
    %at($C1054A, $C1054A)
ActorIsTarget:
    lda.w record_head,x
    cmp.b #$01
    bne .L3
    rep #$20
    phx
    tya
    cmp.b 1,s
    beq .L1
    plx
    lda.w actor_x,x
    cmp.w #$0100
    bcs .L2
    jsr.w ActorSeenLineOther
    cmp.w #$00E0
    bcs .L2
    lda.w actor_condition,x
    and.w #$8460
    bne .L2
    sep #$20
    and.b #$00
    bra .L3
.L1:
    plx
.L2:
    sep #$20
    ora.b #$FF
.L3:
    rts

; @routine C1:057E ActorSpareIsMonster
; WHAT IT DOES: Whether an actor on the screen is a monster; nothing calls it.
; HOW: Kinds below $80 are monsters. The answer was in the carry flag.
; WAITS: no.
; Entry: the actor. Exit: nothing anybody takes.
    %at($C1057E, $C1057E)
ActorSpareIsMonster:
    jsr.w ActorIsOnScreen
    bne .L1
    lda.w actor_kind,x
    cmp.b #$80
    rts
.L1:
    sec
    rts

; @routine C1:058B ActorIsNoMonsterTarget
; WHAT IT DOES: Whether another actor is to be passed over in a search for monsters.
; HOW: It is no target at all, or its kind is not below $80.
; WAITS: no.
; Entry: the other actor, the actor itself. Exit: true to pass it over.
    %at($C1058B, $C1058B)
ActorIsNoMonsterTarget:
    jsr.w ActorIsTarget
    bne .L1
    lda.w actor_kind,x
    cmp.b #$80
    rts
.L1:
    sec
    rts

; @routine C1:0598 ActorIsBystanderTarget
; WHAT IT DOES: Whether another actor is a target that is neither monster nor hero.
; HOW: Kinds from $83 up; $80 to $82 are the three heroes.
; WAITS: no.
; Entry: the other actor, the actor itself. Exit: true when it is one.
    %at($C10598, $C10598)
ActorIsBystanderTarget:
    jsr.w ActorIsTarget
    bne .L1
    lda.w actor_kind,x
    cmp.b #$83
    rts
.L1:
    clc
    rts

; @routine C1:05A5 ActorTargetFirst
; WHAT IT DOES: The first of the two actors that an actor's script remembers.
; HOW: The number at $01AC, $FF for none, made into a record.
; WAITS: no.
; Entry: a word to hand back when there is none, the actor. Exit: the other actor's record,
; and true when it is on the screen.
    %at($C105A5, $C105A5)
ActorTargetFirst:
    lda.w actor_first_target,y
    cmp.b #$FF
    beq .L1
    asl a
    clc
    adc.b #$E0
    xba
    lda.b #$00
    tax
    jmp.w ActorIsOnScreen
.L1:
    ora.b #$FF
    rts

; @routine C1:05BA ActorTargetSecond
; WHAT IT DOES: The second of the two actors that an actor's script remembers.
; HOW: The number at $01AD, $FF for none, made into a record.
; WAITS: no.
; Entry: a word to hand back when there is none, the actor. Exit: the other actor's record,
; and true when it is on the screen.
    %at($C105BA, $C105BA)
ActorTargetSecond:
    lda.w actor_second_target,y
    cmp.b #$FF
    beq .L1
    asl a
    clc
    adc.b #$E0
    xba
    lda.b #$00
    tax
    jmp.w ActorIsOnScreen
.L1:
    ora.b #$FF
    rts

; @routine C1:05CF ActorNumber
; WHAT IT DOES: An actor's number from its record.
; HOW: Records are $200 bytes apart from $E000, so the high byte tells it.
; WAITS: no.
; Entry: the actor. Exit: 0 for the first record, and so on.
    %at($C105CF, $C105CF)
ActorNumber:
    rep #$20
    txa
    sep #$20
    xba
    sec
    sbc.b #$E0
    lsr a
    rts
