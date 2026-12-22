; Actor scripts: the four small counters each script has, half a byte apiece.
; Counters 1 and 2 are the low and high half of $0146, 3 and 4 those of $0147.

; @routine C1:00DB ActorScriptSpareCounter1
; WHAT IT DOES: Reads a script's counter 1; nothing calls this copy.
; HOW: The low half of the first counter byte.
; WAITS: no.
; Entry: the actor. Exit: nothing anybody takes.
    %at($C100DB, $C100DB)
ActorScriptSpareCounter1:
    phd
    php
    rep #$20
    sep #$20
    lda.w actor_script_counters,y
    and.b #$0F
    plp
    pld
    rts

; @routine C1:00E9 ActorScriptSpareCounter2
; WHAT IT DOES: Reads a script's counter 2; nothing calls this copy.
; HOW: The high half of the first counter byte.
; WAITS: no.
; Entry: the actor. Exit: nothing anybody takes.
    %at($C100E9, $C100E9)
ActorScriptSpareCounter2:
    phd
    php
    rep #$20
    sep #$20
    lda.w actor_script_counters,y
    lsr a
    lsr a
    lsr a
    lsr a
    plp
    pld
    rts

; @routine C1:015B ActorScriptCounter1
; WHAT IT DOES: Reads a script's counter 1.
; HOW: The low half of the first counter byte.
; WAITS: no.
; Entry: the actor. Exit: the counter, 0 to 15.
    %at($C1015B, $C1015B)
ActorScriptCounter1:
    phd
    php
    rep #$20
    sep #$20
    lda.w actor_script_counters,y
    and.b #$0F
    plp
    pld
    rts

; @routine C1:0169 ActorScriptCounter2
; WHAT IT DOES: Reads a script's counter 2.
; HOW: The high half of the first counter byte.
; WAITS: no.
; Entry: the actor. Exit: the counter, 0 to 15.
    %at($C10169, $C10169)
ActorScriptCounter2:
    phd
    php
    rep #$20
    sep #$20
    lda.w actor_script_counters,y
    lsr a
    lsr a
    lsr a
    lsr a
    plp
    pld
    rts

; @routine C1:0179 ActorScriptCounter3
; WHAT IT DOES: Reads a script's counter 3.
; HOW: The low half of the second counter byte.
; WAITS: no.
; Entry: the actor. Exit: the counter, 0 to 15.
    %at($C10179, $C10179)
ActorScriptCounter3:
    phd
    php
    rep #$20
    sep #$20
    lda.w actor_script_counters+1,y
    and.b #$0F
    plp
    pld
    rts

; @routine C1:0187 ActorScriptCounter4
; WHAT IT DOES: Reads a script's counter 4.
; HOW: The high half of the second counter byte.
; WAITS: no.
; Entry: the actor. Exit: the counter, 0 to 15.
    %at($C10187, $C10187)
ActorScriptCounter4:
    phd
    php
    rep #$20
    sep #$20
    lda.w actor_script_counters+1,y
    lsr a
    lsr a
    lsr a
    lsr a
    plp
    pld
    rts

; @routine C1:0197 ActorScriptSetCounter1
; WHAT IT DOES: Sets a script's counter 1.
; HOW: Keeps the value's low half and leaves counter 2 alone.
; WAITS: no.
; Entry: the value, the actor. Exit: nothing.
    %at($C10197, $C10197)
ActorScriptSetCounter1:
    phd
    php
    rep #$30
    sep #$20
    and.b #$0F
    pha
    lda.w actor_script_counters,y
    and.b #$F0
    ora.b 1,s
    sta.w actor_script_counters,y
    pla
    plp
    pld
    rts

; @routine C1:01AE ActorScriptSetCounter2
; WHAT IT DOES: Sets a script's counter 2.
; HOW: Keeps the value's low half and leaves counter 1 alone.
; WAITS: no.
; Entry: the value, the actor. Exit: nothing.
    %at($C101AE, $C101AE)
ActorScriptSetCounter2:
    phd
    php
    rep #$30
    sep #$20
    asl a
    asl a
    asl a
    asl a
    pha
    lda.w actor_script_counters,y
    and.b #$0F
    ora.b 1,s
    sta.w actor_script_counters,y
    pla
    plp
    pld
    rts

; @routine C1:01C7 ActorScriptSetCounter3
; WHAT IT DOES: Sets a script's counter 3.
; HOW: Keeps the value's low half and leaves counter 4 alone.
; WAITS: no.
; Entry: the value, the actor. Exit: nothing.
    %at($C101C7, $C101C7)
ActorScriptSetCounter3:
    phd
    php
    rep #$30
    sep #$20
    and.b #$0F
    pha
    lda.w actor_script_counters+1,y
    and.b #$F0
    ora.b 1,s
    sta.w actor_script_counters+1,y
    pla
    plp
    pld
    rts

; @routine C1:01DE ActorScriptSetCounter4
; WHAT IT DOES: Sets a script's counter 4.
; HOW: Keeps the value's low half and leaves counter 3 alone.
; WAITS: no.
; Entry: the value, the actor. Exit: nothing.
    %at($C101DE, $C101DE)
ActorScriptSetCounter4:
    phd
    php
    rep #$30
    sep #$20
    asl a
    asl a
    asl a
    asl a
    pha
    lda.w actor_script_counters+1,y
    and.b #$0F
    ora.b 1,s
    sta.w actor_script_counters+1,y
    pla
    plp
    pld
    rts

; @routine C1:05DA ActorScriptCounter1Up
; WHAT IT DOES: Script order 26: counts counter 1 up.
; HOW: 15 is followed by 0.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C105DA, $C105DA)
ActorScriptCounter1Up:
    jsr.w ActorScriptCounter1
    inc a
    jsr.w ActorScriptSetCounter1
    jmp.w ActorScriptAdvance1

; @routine C1:05E4 ActorScriptCounter2Up
; WHAT IT DOES: Script order 27: counts counter 2 up.
; HOW: 15 is followed by 0.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C105E4, $C105E4)
ActorScriptCounter2Up:
    jsr.w ActorScriptCounter2
    inc a
    jsr.w ActorScriptSetCounter2
    jmp.w ActorScriptAdvance1

; @routine C1:05EE ActorScriptCounter3Up
; WHAT IT DOES: Script order 28: counts counter 3 up.
; HOW: 15 is followed by 0.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C105EE, $C105EE)
ActorScriptCounter3Up:
    jsr.w ActorScriptCounter3
    inc a
    jsr.w ActorScriptSetCounter3
    jmp.w ActorScriptAdvance1

; @routine C1:05F8 ActorScriptCounter4Up
; WHAT IT DOES: Script order 29: counts counter 4 up.
; HOW: 15 is followed by 0.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C105F8, $C105F8)
ActorScriptCounter4Up:
    jsr.w ActorScriptCounter4
    inc a
    jsr.w ActorScriptSetCounter4
    jmp.w ActorScriptAdvance1

; @routine C1:0602 ActorScriptCounter1Down
; WHAT IT DOES: Script order 30: counts counter 1 down.
; HOW: 0 is followed by 15.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10602, $C10602)
ActorScriptCounter1Down:
    jsr.w ActorScriptCounter1
    dec a
    jsr.w ActorScriptSetCounter1
    jmp.w ActorScriptAdvance1

; @routine C1:060C ActorScriptCounter2Down
; WHAT IT DOES: Script order 31: counts counter 2 down.
; HOW: 0 is followed by 15.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C1060C, $C1060C)
ActorScriptCounter2Down:
    jsr.w ActorScriptCounter2
    dec a
    jsr.w ActorScriptSetCounter2
    jmp.w ActorScriptAdvance1

; @routine C1:0616 ActorScriptCounter3Down
; WHAT IT DOES: Script order 32: counts counter 3 down.
; HOW: 0 is followed by 15.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10616, $C10616)
ActorScriptCounter3Down:
    jsr.w ActorScriptCounter3
    dec a
    jsr.w ActorScriptSetCounter3
    jmp.w ActorScriptAdvance1

; @routine C1:0620 ActorScriptCounter4Down
; WHAT IT DOES: Script order 33: counts counter 4 down.
; HOW: 0 is followed by 15.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10620, $C10620)
ActorScriptCounter4Down:
    jsr.w ActorScriptCounter4
    dec a
    jsr.w ActorScriptSetCounter4
    jmp.w ActorScriptAdvance1

; @routine C1:062A ActorScriptCounter1To2
; WHAT IT DOES: Script order 34: copies counter 1 to counter 2.
; HOW: One read, one set.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C1062A, $C1062A)
ActorScriptCounter1To2:
    jsr.w ActorScriptCounter1
    jsr.w ActorScriptSetCounter2
    jmp.w ActorScriptAdvance1

; @routine C1:0633 ActorScriptCounter1To3
; WHAT IT DOES: Script order 35: copies counter 1 to counter 3.
; HOW: One read, one set.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10633, $C10633)
ActorScriptCounter1To3:
    jsr.w ActorScriptCounter1
    jsr.w ActorScriptSetCounter3
    jmp.w ActorScriptAdvance1

; @routine C1:063C ActorScriptCounter1To4
; WHAT IT DOES: Script order 36: copies counter 1 to counter 4.
; HOW: One read, one set.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C1063C, $C1063C)
ActorScriptCounter1To4:
    jsr.w ActorScriptCounter1
    jsr.w ActorScriptSetCounter4
    jmp.w ActorScriptAdvance1

; @routine C1:0645 ActorScriptJumpCounter1Set
; WHAT IT DOES: Script order 2: jumps when counter 1 is not zero.
; HOW: The jump distance follows the order.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10645, $C10645)
ActorScriptJumpCounter1Set:
    jsr.w ActorScriptCounter1
    cmp.b #$00
    bne .L1
    jsr.w ActorScriptSkipJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt1
.L2:
    rts

; @routine C1:0655 ActorScriptJumpCounter2Set
; WHAT IT DOES: Script order 3: jumps when counter 2 is not zero.
; HOW: The jump distance follows the order.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10655, $C10655)
ActorScriptJumpCounter2Set:
    jsr.w ActorScriptCounter2
    cmp.b #$00
    bne .L1
    jsr.w ActorScriptSkipJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt1
.L2:
    rts

; @routine C1:0665 ActorScriptJumpCounter3Set
; WHAT IT DOES: Script order 4: jumps when counter 3 is not zero.
; HOW: The jump distance follows the order.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10665, $C10665)
ActorScriptJumpCounter3Set:
    jsr.w ActorScriptCounter3
    cmp.b #$00
    bne .L1
    jsr.w ActorScriptSkipJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt1
.L2:
    rts

; @routine C1:0675 ActorScriptJumpCounter4Set
; WHAT IT DOES: Script order 5: jumps when counter 4 is not zero.
; HOW: The jump distance follows the order.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10675, $C10675)
ActorScriptJumpCounter4Set:
    jsr.w ActorScriptCounter4
    cmp.b #$00
    bne .L1
    jsr.w ActorScriptSkipJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt1
.L2:
    rts

; @routine C1:0685 ActorScriptJumpCounter1Zero
; WHAT IT DOES: Script order 6: jumps when counter 1 is zero.
; HOW: The jump distance follows the order.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10685, $C10685)
ActorScriptJumpCounter1Zero:
    jsr.w ActorScriptCounter1
    cmp.b #$00
    beq .L1
    jsr.w ActorScriptSkipJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt1
.L2:
    rts

; @routine C1:0695 ActorScriptJumpCounter2Zero
; WHAT IT DOES: Script order 7: jumps when counter 2 is zero.
; HOW: The jump distance follows the order.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10695, $C10695)
ActorScriptJumpCounter2Zero:
    jsr.w ActorScriptCounter2
    cmp.b #$00
    beq .L1
    jsr.w ActorScriptSkipJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt1
.L2:
    rts

; @routine C1:06A5 ActorScriptJumpCounter3Zero
; WHAT IT DOES: Script order 8: jumps when counter 3 is zero.
; HOW: The jump distance follows the order.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C106A5, $C106A5)
ActorScriptJumpCounter3Zero:
    jsr.w ActorScriptCounter3
    cmp.b #$00
    beq .L1
    jsr.w ActorScriptSkipJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt1
.L2:
    rts

; @routine C1:06B5 ActorScriptJumpCounter4Zero
; WHAT IT DOES: Script order 9: jumps when counter 4 is zero.
; HOW: The jump distance follows the order.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C106B5, $C106B5)
ActorScriptJumpCounter4Zero:
    jsr.w ActorScriptCounter4
    cmp.b #$00
    beq .L1
    jsr.w ActorScriptSkipJumpAt1
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt1
.L2:
    rts
