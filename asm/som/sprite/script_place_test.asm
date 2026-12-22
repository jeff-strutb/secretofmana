; Actor scripts: a place kept to see whether the actor has moved, who is on the screen, and
; whether a hero's weapon is charged as far as it should be.

; @routine C1:214D ActorScriptIfMoved
; WHAT IT DOES: Script command $9D. Tests that the actor has moved since the script last kept
; its place.
; HOW: Compares the place across, then the line on the screen, with those kept. If both are
; the same the script jumps.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on.
    %at($C1214D, $C1214D)
ActorScriptIfMoved:
    rep #$20
    lda.w actor_x,y
    cmp.w actor_kept_x,y
    bne .L1
    jsr.w ActorSeenLineSelf
    cmp.w actor_kept_line,y
    bne .L1
    jsr.w ActorScriptJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptSkipJumpAt1
.L2:
    rts

; @routine C1:2168 ActorScriptIfNotMoved
; WHAT IT DOES: Script command $9E. Tests that the actor stands where the script last kept
; its place.
; HOW: Compares the place across, then the line on the screen, with those kept. If one
; differs the script jumps.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on.
    %at($C12168, $C12168)
ActorScriptIfNotMoved:
    rep #$20
    lda.w actor_x,y
    cmp.w actor_kept_x,y
    bne .L1
    jsr.w ActorSeenLineSelf
    cmp.w actor_kept_line,y
    bne .L1
    jsr.w ActorScriptSkipJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt1
.L2:
    rts

; @routine C1:2183 ActorScriptKeepPlace
; WHAT IT DOES: Script command $9F. Keeps the actor's place, to test later whether it moved.
; HOW: Stores the place across and the line on the screen, which is the place down less the
; height.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C12183, $C12183)
ActorScriptKeepPlace:
    rep #$20
    lda.w actor_x,y
    sta.w actor_kept_x,y
    jsr.w ActorSeenLineSelf
    sta.w actor_kept_line,y
    jmp.w ActorScriptAdvance1

; @routine C1:2194 ActorScriptIfOnScreen
; WHAT IT DOES: Script command $5F. Tests that the actor named in the script is on the
; screen: 8 to $F8 across and 8 to $D8 down.
; HOW: Finds the actor's record from a value in it and compares its place, signed. If it is
; outside the script jumps. Original bug: the signed compares look at the overflow flag,
; which a compare does not set, so with that flag left set by older sums the answers turn
; round.
; WAITS: no.
; Entry: X, not used; the actor's record; the overflow flag. Exit: $FFFF, the script goes on.
    %at($C12194, $C12194)
ActorScriptIfOnScreen:
    rep #$20
    jsr.w ActorScriptFindValue
    txa
    and.w #$FE00
    tax
    lda.w actor_x,x
    cmp.w #$0008
    bmi .L1
    bvs .L9
    bra .L2
.L1:
    bvc .L9
.L2:
    cmp.w #$00F8
    beq .L4
    bmi .L3
    bvc .L9
    bra .L4
.L3:
    bvs .L9
.L4:
    jsr.w ActorSeenLineOther
    cmp.w #$0008
    bmi .L5
    bvs .L9
    bra .L6
.L5:
    bvc .L9
.L6:
    cmp.w #$00D8
    beq .L8
    bmi .L7
    bvc .L9
    bra .L8
.L7:
    bvs .L9
.L8:
    jsr.w ActorScriptSkipJumpAt2
    bra .L10
.L9:
    jsr.w ActorScriptJumpAt2
.L10:
    rts

; @routine C1:21DD ActorScriptIfOffScreen
; WHAT IT DOES: Script command $60. Tests that the actor named in the script is not on the
; screen.
; HOW: As the test for being on it, bug and all, with the two ways exchanged.
; WAITS: no.
; Entry: X, not used; the actor's record; the overflow flag. Exit: $FFFF, the script goes on.
    %at($C121DD, $C121DD)
ActorScriptIfOffScreen:
    rep #$20
    jsr.w ActorScriptFindValue
    txa
    and.w #$FE00
    tax
    lda.w actor_x,x
    cmp.w #$0008
    bmi .L1
    bvs .L9
    bra .L2
.L1:
    bvc .L9
.L2:
    cmp.w #$00F8
    beq .L4
    bmi .L3
    bvc .L9
    bra .L4
.L3:
    bvs .L9
.L4:
    jsr.w ActorSeenLineOther
    cmp.w #$0008
    bmi .L5
    bvs .L9
    bra .L6
.L5:
    bvc .L9
.L6:
    cmp.w #$00D8
    beq .L8
    bmi .L7
    bvc .L9
    bra .L8
.L7:
    bvs .L9
.L8:
    jsr.w ActorScriptJumpAt2
    bra .L10
.L9:
    jsr.w ActorScriptSkipJumpAt2
.L10:
    rts

; @routine C1:2226 ActorScriptIfChargeWanted
; WHAT IT DOES: Script command $F2. Tests whether a hero's weapon is charged as far as the
; player has set for him. With 0 in the script the test holds if it is, with any other number
; if it is not.
; HOW: The charge wanted is kept for each hero, and compared with the one for his next
; strike. If the test does not hold the script jumps.
; WAITS: no.
; Entry: the hero's record. Exit: $FFFF, the script goes on.
    %at($C12226, $C12226)
ActorScriptIfChargeWanted:
    rep #$20
    tya
    and.w #$0600
    lsr a
    xba
    tax
    sep #$20
    lda.w hero_charge_wanted,x
    xba
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    beq .L2
    xba
    cmp.w actor_strike_charge,y
    beq .L3
    bcc .L3
.L1:
    jsr.w ActorScriptSkipJumpAt2
    bra .L4
.L2:
    xba
    cmp.w actor_strike_charge,y
    beq .L1
    bcc .L1
.L3:
    jsr.w ActorScriptJumpAt2
.L4:
    rts
