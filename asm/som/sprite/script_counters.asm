; Actor scripts: the four small counters an actor's script can set and test.

; @routine C1:16B8 ActorScriptSetFirstCounter
; WHAT IT DOES: Script command $25. Sets the first of the actor's four small counters to a
; number in the script.
; HOW: The counters are four bits each, so only the low half of the number is used.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C116B8, $C116B8)
ActorScriptSetFirstCounter:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    and.b #$0F
    jsr.w ActorScriptSetCounter1
    jmp.w ActorScriptAdvance2

; @routine C1:16C7 ActorScriptSetSecondCounter
; WHAT IT DOES: Script command $26. Sets the second of the actor's four small counters to a
; number in the script.
; HOW: The counters are four bits each, so only the low half of the number is used.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C116C7, $C116C7)
ActorScriptSetSecondCounter:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    and.b #$0F
    jsr.w ActorScriptSetCounter2
    jmp.w ActorScriptAdvance2

; @routine C1:16D6 ActorScriptSetThirdCounter
; WHAT IT DOES: Script command $27. Sets the third of the actor's four small counters to a
; number in the script.
; HOW: The counters are four bits each, so only the low half of the number is used.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C116D6, $C116D6)
ActorScriptSetThirdCounter:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    and.b #$0F
    jsr.w ActorScriptSetCounter3
    jmp.w ActorScriptAdvance2

; @routine C1:16E5 ActorScriptSetFourthCounter
; WHAT IT DOES: Script command $28. Sets the fourth of the actor's four small counters to a
; number in the script.
; HOW: The counters are four bits each, so only the low half of the number is used.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C116E5, $C116E5)
ActorScriptSetFourthCounter:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    and.b #$0F
    jsr.w ActorScriptSetCounter4
    jmp.w ActorScriptAdvance2

; @routine C1:16F4 ActorScriptRollCounter
; WHAT IT DOES: Makes a random number from 0 up to the limit in the script, the limit
; included.
; HOW: Rolls 0 to 15 again and again until the number is not above the limit. A limit of 0
; needs no roll.
; WAITS: no.
; Entry: the actor's record. Exit: the number.
    %at($C116F4, $C116F4)
ActorScriptRollCounter:
    phd
    php
    rep #$20
    phb
    tsc
    tcd
    sep #$20
    phy
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    and.b #$0F
    beq .L2
    sta.b fp+1
.L1:
    jsr.w SpriteRandom
    and.b #$0F
    cmp.b fp+1
    beq .L2
    bcs .L1
.L2:
    ply
    sta.b 1,s
    pla
    plp
    pld
    rts

; @routine C1:171D ActorScriptRollFirstCounter
; WHAT IT DOES: Script command $29. Sets the first counter to a random number from 0 up to
; the limit in the script.
; HOW: Rolls, then stores.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1171D, $C1171D)
ActorScriptRollFirstCounter:
    jsr.w ActorScriptRollCounter
    jsr.w ActorScriptSetCounter1
    jmp.w ActorScriptAdvance2

; @routine C1:1726 ActorScriptRollSecondCounter
; WHAT IT DOES: Script command $2A. Sets the second counter to a random number from 0 up to
; the limit in the script.
; HOW: Rolls, then stores.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11726, $C11726)
ActorScriptRollSecondCounter:
    jsr.w ActorScriptRollCounter
    jsr.w ActorScriptSetCounter2
    jmp.w ActorScriptAdvance2

; @routine C1:172F ActorScriptRollThirdCounter
; WHAT IT DOES: Script command $2B. Sets the third counter to a random number from 0 up to
; the limit in the script.
; HOW: Rolls, then stores.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1172F, $C1172F)
ActorScriptRollThirdCounter:
    jsr.w ActorScriptRollCounter
    jsr.w ActorScriptSetCounter3
    jmp.w ActorScriptAdvance2

; @routine C1:1738 ActorScriptRollFourthCounter
; WHAT IT DOES: Script command $2C. Sets the fourth counter to a random number from 0 up to
; the limit in the script.
; HOW: Rolls, then stores.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11738, $C11738)
ActorScriptRollFourthCounter:
    jsr.w ActorScriptRollCounter
    jsr.w ActorScriptSetCounter4
    jmp.w ActorScriptAdvance2

; @routine C1:1741 ActorScriptIfFirstCounterIs
; WHAT IT DOES: Script command $0A. Goes on if the first counter equals the number in the
; script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11741, $C11741)
ActorScriptIfFirstCounterIs:
    jsr.w ActorScriptCounter1
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    bne .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:1756 ActorScriptIfSecondCounterIs
; WHAT IT DOES: Script command $0B. Goes on if the second counter equals the number in the
; script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11756, $C11756)
ActorScriptIfSecondCounterIs:
    jsr.w ActorScriptCounter2
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    bne .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:176B ActorScriptIfThirdCounterIs
; WHAT IT DOES: Script command $0C. Goes on if the third counter equals the number in the
; script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1176B, $C1176B)
ActorScriptIfThirdCounterIs:
    jsr.w ActorScriptCounter3
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    bne .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:1780 ActorScriptIfFourthCounterIs
; WHAT IT DOES: Script command $0D. Goes on if the fourth counter equals the number in the
; script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11780, $C11780)
ActorScriptIfFourthCounterIs:
    jsr.w ActorScriptCounter4
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    bne .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:1795 ActorScriptIfFirstCounterIsNot
; WHAT IT DOES: Script command $0E. Goes on if the first counter differs from the number in
; the script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11795, $C11795)
ActorScriptIfFirstCounterIsNot:
    jsr.w ActorScriptCounter1
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    beq .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:17AA ActorScriptIfSecondCounterIsNot
; WHAT IT DOES: Script command $0F. Goes on if the second counter differs from the number
; in the script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C117AA, $C117AA)
ActorScriptIfSecondCounterIsNot:
    jsr.w ActorScriptCounter2
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    beq .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:17BF ActorScriptIfThirdCounterIsNot
; WHAT IT DOES: Script command $10. Goes on if the third counter differs from the number in
; the script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C117BF, $C117BF)
ActorScriptIfThirdCounterIsNot:
    jsr.w ActorScriptCounter3
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    beq .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:17D4 ActorScriptIfFourthCounterIsNot
; WHAT IT DOES: Script command $11. Goes on if the fourth counter differs from the number
; in the script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C117D4, $C117D4)
ActorScriptIfFourthCounterIsNot:
    jsr.w ActorScriptCounter4
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    beq .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:17E9 ActorScriptIfFirstCounterAtMost
; WHAT IT DOES: Script command $12. Goes on if the first counter is at most the number in
; the script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C117E9, $C117E9)
ActorScriptIfFirstCounterAtMost:
    jsr.w ActorScriptCounter1
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    beq .L1
    bcs .L2
.L1:
    jsr.w ActorScriptSkipJumpAt2
    bra .L3
.L2:
    jsr.w ActorScriptJumpAt2
.L3:
    rts

; @routine C1:1800 ActorScriptIfSecondCounterAtMost
; WHAT IT DOES: Script command $13. Goes on if the second counter is at most the number in
; the script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11800, $C11800)
ActorScriptIfSecondCounterAtMost:
    jsr.w ActorScriptCounter2
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    beq .L1
    bcs .L2
.L1:
    jsr.w ActorScriptSkipJumpAt2
    bra .L3
.L2:
    jsr.w ActorScriptJumpAt2
.L3:
    rts

; @routine C1:1817 ActorScriptIfThirdCounterAtMost
; WHAT IT DOES: Script command $14. Goes on if the third counter is at most the number in
; the script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11817, $C11817)
ActorScriptIfThirdCounterAtMost:
    jsr.w ActorScriptCounter3
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    beq .L1
    bcs .L2
.L1:
    jsr.w ActorScriptSkipJumpAt2
    bra .L3
.L2:
    jsr.w ActorScriptJumpAt2
.L3:
    rts

; @routine C1:182E ActorScriptIfFourthCounterAtMost
; WHAT IT DOES: Script command $15. Goes on if the fourth counter is at most the number in
; the script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1182E, $C1182E)
ActorScriptIfFourthCounterAtMost:
    jsr.w ActorScriptCounter4
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    beq .L1
    bcs .L2
.L1:
    jsr.w ActorScriptSkipJumpAt2
    bra .L3
.L2:
    jsr.w ActorScriptJumpAt2
.L3:
    rts

; @routine C1:1845 ActorScriptIfFirstCounterAtLeast
; WHAT IT DOES: Script command $16. Goes on if the first counter is at least the number in
; the script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11845, $C11845)
ActorScriptIfFirstCounterAtLeast:
    jsr.w ActorScriptCounter1
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    bcc .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:185A ActorScriptIfSecondCounterAtLeast
; WHAT IT DOES: Script command $17. Goes on if the second counter is at least the number in
; the script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1185A, $C1185A)
ActorScriptIfSecondCounterAtLeast:
    jsr.w ActorScriptCounter2
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    bcc .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:186F ActorScriptIfThirdCounterAtLeast
; WHAT IT DOES: Script command $18. Goes on if the third counter is at least the number in
; the script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1186F, $C1186F)
ActorScriptIfThirdCounterAtLeast:
    jsr.w ActorScriptCounter3
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    bcc .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:1884 ActorScriptIfFourthCounterAtLeast
; WHAT IT DOES: Script command $19. Goes on if the fourth counter is at least the number in
; the script, else jumps.
; HOW: The whole byte of the script is compared, so a number above 15 is never reached.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11884, $C11884)
ActorScriptIfFourthCounterAtLeast:
    jsr.w ActorScriptCounter4
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_1,x
    bcc .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts
