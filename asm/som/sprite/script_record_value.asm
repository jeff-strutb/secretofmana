; Actor scripts: testing and changing any value in an actor's record.

; @routine C1:1FEB ActorScriptFindValue
; WHAT IT DOES: Finds the value a script command speaks of: a byte or a word in the second
; part of an actor's record.
; HOW: The first byte after the command names the actor: a number, $80 for the actor itself,
; $81 and $82 for its two targets. Anything above means the table of the three heroes'
; values, with a hero's number taken from the actor's own record. The second byte is the
; offset. A target of $FF, nobody, is not caught: it counts as actor $7F.
; WAITS: no.
; Entry: X, saved and not used; the actor's record. Exit: the offset in bank $7E, to which
; the user adds $0180.
    %at($C11FEB, $C11FEB)
ActorScriptFindValue:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_2,x
    and.w #$00FF
    sta.b fp+1
    sep #$20
    lda.l actor_script_byte_1,x
    cmp.b #$80
    bcc .L3
    beq .L4
    cmp.b #$82
    bcc .L2
    beq .L1
    rep #$20
    tya
    and.w #$0600
    lsr a
    xba
    clc
    adc.w #$CA80
    bra .L5
.L1:
    lda.w actor_second_target,y
    bra .L3
.L2:
    lda.w actor_first_target,y
.L3:
    asl a
    xba
    lda.b #$00
    rep #$20
    clc
    adc.w #$E000
    bra .L5
.L4:
    rep #$20
    tya
.L5:
    clc
    adc.b fp+1
    tax
    sep #$20
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine C1:2042 ActorScriptIfBitsClear
; WHAT IT DOES: Script command $2D. Tests that none of the bits in the script is set in a
; byte of an actor's record.
; HOW: If one is set, the script jumps.
; WAITS: no.
; Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
    %at($C12042, $C12042)
ActorScriptIfBitsClear:
    jsr.w ActorScriptFindValue
    lda.w actor_kind,x
    ldx.w actor_script_pos,y
    and.l actor_script_byte_3,x
    bne .L1
    jsr.w ActorScriptSkipJumpAt4
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt4
.L2:
    rts

; @routine C1:205A ActorScriptIfBitsSet
; WHAT IT DOES: Script command $2E. Tests that one of the bits in the script is set in a byte
; of an actor's record.
; HOW: If none is set, the script jumps.
; WAITS: no.
; Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
    %at($C1205A, $C1205A)
ActorScriptIfBitsSet:
    jsr.w ActorScriptFindValue
    lda.w actor_kind,x
    ldx.w actor_script_pos,y
    and.l actor_script_byte_3,x
    beq .L1
    jsr.w ActorScriptSkipJumpAt4
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt4
.L2:
    rts

; @routine C1:2072 ActorScriptIfAtLeast
; WHAT IT DOES: Script command $2F. Tests that a byte of an actor's record is not below the
; number in the script.
; HOW: If it is below, the script jumps.
; WAITS: no.
; Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
    %at($C12072, $C12072)
ActorScriptIfAtLeast:
    jsr.w ActorScriptFindValue
    lda.w actor_kind,x
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_3,x
    bcc .L1
    jsr.w ActorScriptSkipJumpAt4
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt4
.L2:
    rts

; @routine C1:208A ActorScriptIfAtMost
; WHAT IT DOES: Script command $30. Tests that a byte of an actor's record is not above the
; number in the script.
; HOW: If it is above, the script jumps.
; WAITS: no.
; Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
    %at($C1208A, $C1208A)
ActorScriptIfAtMost:
    jsr.w ActorScriptFindValue
    lda.w actor_kind,x
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_3,x
    beq .L1
    bcs .L2
.L1:
    jsr.w ActorScriptSkipJumpAt4
    bra .L3
.L2:
    jsr.w ActorScriptJumpAt4
.L3:
    rts

; @routine C1:20A4 ActorScriptIfWordBitsClear
; WHAT IT DOES: Script command $BA. Tests that none of the bits in the script is set in a
; word of an actor's record.
; HOW: If one is set, the script jumps.
; WAITS: no.
; Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
    %at($C120A4, $C120A4)
ActorScriptIfWordBitsClear:
    rep #$20
    jsr.w ActorScriptFindValue
    lda.w actor_kind,x
    ldx.w actor_script_pos,y
    and.l actor_script_byte_3,x
    bne .L1
    jsr.w ActorScriptSkipJumpAt5
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt5
.L2:
    rts

; @routine C1:20BE ActorScriptIfWordBitsSet
; WHAT IT DOES: Script command $BB. Tests that one of the bits in the script is set in a word
; of an actor's record.
; HOW: If none is set, the script jumps.
; WAITS: no.
; Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
    %at($C120BE, $C120BE)
ActorScriptIfWordBitsSet:
    rep #$20
    jsr.w ActorScriptFindValue
    lda.w actor_kind,x
    ldx.w actor_script_pos,y
    and.l actor_script_byte_3,x
    beq .L1
    jsr.w ActorScriptSkipJumpAt5
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt5
.L2:
    rts

; @routine C1:20D8 ActorScriptIfWordAtLeast
; WHAT IT DOES: Script command $BC. Tests that a word of an actor's record is not below the
; number in the script.
; HOW: If it is below, the script jumps.
; WAITS: no.
; Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
    %at($C120D8, $C120D8)
ActorScriptIfWordAtLeast:
    rep #$20
    jsr.w ActorScriptFindValue
    lda.w actor_kind,x
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_3,x
    bcc .L1
    jsr.w ActorScriptSkipJumpAt5
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt5
.L2:
    rts

; @routine C1:20F2 ActorScriptIfWordAtMost
; WHAT IT DOES: Script command $BD. Tests that a word of an actor's record is not above the
; number in the script.
; HOW: If it is above, the script jumps.
; WAITS: no.
; Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
    %at($C120F2, $C120F2)
ActorScriptIfWordAtMost:
    rep #$20
    jsr.w ActorScriptFindValue
    lda.w actor_kind,x
    ldx.w actor_script_pos,y
    cmp.l actor_script_byte_3,x
    beq .L1
    bcs .L2
.L1:
    jsr.w ActorScriptSkipJumpAt5
    bra .L3
.L2:
    jsr.w ActorScriptJumpAt5
.L3:
    rts

; @routine C1:210E ActorScriptSetBits
; WHAT IT DOES: Script command $DA. Sets the bits in the script in a byte of an actor's
; record.
; HOW: Reads, joins and writes back.
; WAITS: no.
; Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on with its next
; command.
    %at($C1210E, $C1210E)
ActorScriptSetBits:
    jsr.w ActorScriptFindValue
    phx
    lda.w actor_kind,x
    ldx.w actor_script_pos,y
    ora.l actor_script_byte_3,x
    plx
    sta.w actor_kind,x
    jmp.w ActorScriptAdvance4

; @routine C1:2124 ActorScriptKeepBits
; WHAT IT DOES: Script command $DB. Clears every bit of a byte in an actor's record that is
; not set in the script's number.
; HOW: Reads, masks and writes back.
; WAITS: no.
; Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on with its next
; command.
    %at($C12124, $C12124)
ActorScriptKeepBits:
    jsr.w ActorScriptFindValue
    phx
    lda.w actor_kind,x
    ldx.w actor_script_pos,y
    and.l actor_script_byte_3,x
    plx
    sta.w actor_kind,x
    jmp.w ActorScriptAdvance4

; @routine C1:213A ActorScriptSetValue
; WHAT IT DOES: Script command $DC. Puts the number in the script into a byte of an actor's
; record.
; HOW: Finds the byte and stores.
; WAITS: no.
; Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on with its next
; command.
    %at($C1213A, $C1213A)
ActorScriptSetValue:
    jsr.w ActorScriptFindValue
    phx
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_3,x
    plx
    sta.w actor_kind,x
    jmp.w ActorScriptAdvance4
