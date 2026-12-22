; Actor scripts: how far away is the actor's target?

; @routine C1:1195 ActorScriptIfFirstAt16
; WHAT IT DOES: Script command $34. Goes on if the first target is on the screen and up to
; 16 pixels away, else jumps.
; HOW: The target must be in that very ring; one that is nearer does not count. Without a
; target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11195, $C11195)
ActorScriptIfFirstAt16:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$01
    beq .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:11AA ActorScriptIfFirstAt32
; WHAT IT DOES: Script command $3A. Goes on if the first target is on the screen and 17 to
; 32 pixels away, else jumps.
; HOW: The target must be in that very ring; one that is nearer does not count. Without a
; target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C111AA, $C111AA)
ActorScriptIfFirstAt32:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$02
    beq .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:11BF ActorScriptIfFirstAt48
; WHAT IT DOES: Script command $40. Goes on if the first target is on the screen and 33 to
; 48 pixels away, else jumps.
; HOW: The target must be in that very ring; one that is nearer does not count. Without a
; target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C111BF, $C111BF)
ActorScriptIfFirstAt48:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$04
    beq .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:11D4 ActorScriptIfFirstAt64
; WHAT IT DOES: Script command $46. Goes on if the first target is on the screen and 49 to
; 64 pixels away, else jumps.
; HOW: The target must be in that very ring; one that is nearer does not count. Without a
; target on the screen it jumps. An actor 256 or more pixels away along one axis counts as
; in the 64 pixel ring too.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C111D4, $C111D4)
ActorScriptIfFirstAt64:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$08
    beq .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:11E9 ActorScriptIfFirstWithin32
; WHAT IT DOES: Script command $4C. Goes on if the first target is on the screen and within
; 32 pixels, else jumps.
; HOW: Rings nearer to the actor have smaller numbers. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C111E9, $C111E9)
ActorScriptIfFirstWithin32:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$02
    beq .L2
    bcc .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:1200 ActorScriptIfFirstWithin48
; WHAT IT DOES: Script command $51. Goes on if the first target is on the screen and within
; 48 pixels, else jumps.
; HOW: Rings nearer to the actor have smaller numbers. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11200, $C11200)
ActorScriptIfFirstWithin48:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$04
    beq .L2
    bcc .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:1217 ActorScriptIfFirstWithin64
; WHAT IT DOES: Script command $56. Goes on if the first target is on the screen and within
; 64 pixels, else jumps.
; HOW: Rings nearer to the actor have smaller numbers. Without a target on the screen it
; jumps. An actor 256 or more pixels away along one axis counts as in the 64 pixel ring
; too.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11217, $C11217)
ActorScriptIfFirstWithin64:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$08
    beq .L2
    bcc .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:122E ActorScriptIfFirstAnywhere
; WHAT IT DOES: Script command $59. Goes on if the first target is on the screen, else
; jumps.
; HOW: No distance fails the test, so only a missing target makes it jump.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C1122E, $C1122E)
ActorScriptIfFirstAnywhere:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$30
    beq .L2
    bcc .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:1245 ActorScriptIfFirstBeyond64
; WHAT IT DOES: Script command $5A. Goes on if the first target is on the screen and more
; than 64 pixels away, else jumps.
; HOW: The two outer rings share the bit tested. One 256 or more pixels away along one axis
; does not count: the distance routine calls it 64. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11245, $C11245)
ActorScriptIfFirstBeyond64:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorRangeTo
    bit.b #$10
    bne .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:125A ActorScriptIfSecondAnywhere
; WHAT IT DOES: Script command $5B. Goes on if the second target is on the screen, else
; jumps.
; HOW: No distance fails the test, so only a missing target makes it jump.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C1125A, $C1125A)
ActorScriptIfSecondAnywhere:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$30
    beq .L2
    bcc .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:1271 ActorScriptIfSecondBeyond64
; WHAT IT DOES: Script command $5C. Goes on if the second target is on the screen and more
; than 64 pixels away, else jumps.
; HOW: The two outer rings share the bit tested. One 256 or more pixels away along one axis
; does not count: the distance routine calls it 64. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11271, $C11271)
ActorScriptIfSecondBeyond64:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorRangeTo
    bit.b #$10
    bne .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:1286 ActorScriptIfSecondAt16
; WHAT IT DOES: Script command $35. Goes on if the second target is on the screen and up to
; 16 pixels away, else jumps.
; HOW: The target must be in that very ring; one that is nearer does not count. Without a
; target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11286, $C11286)
ActorScriptIfSecondAt16:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$01
    beq .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:129B ActorScriptIfSecondAt32
; WHAT IT DOES: Script command $3B. Goes on if the second target is on the screen and 17 to
; 32 pixels away, else jumps.
; HOW: The target must be in that very ring; one that is nearer does not count. Without a
; target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C1129B, $C1129B)
ActorScriptIfSecondAt32:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$02
    beq .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:12B0 ActorScriptIfSecondAt48
; WHAT IT DOES: Script command $41. Goes on if the second target is on the screen and 33 to
; 48 pixels away, else jumps.
; HOW: The target must be in that very ring; one that is nearer does not count. Without a
; target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C112B0, $C112B0)
ActorScriptIfSecondAt48:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$04
    beq .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:12C5 ActorScriptIfSecondAt64
; WHAT IT DOES: Script command $47. Goes on if the second target is on the screen and 49 to
; 64 pixels away, else jumps.
; HOW: The target must be in that very ring; one that is nearer does not count. Without a
; target on the screen it jumps. An actor 256 or more pixels away along one axis counts as
; in the 64 pixel ring too.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C112C5, $C112C5)
ActorScriptIfSecondAt64:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$08
    beq .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:12DA ActorScriptIfSecondWithin32
; WHAT IT DOES: Script command $4D. Goes on if the second target is on the screen and
; within 32 pixels, else jumps.
; HOW: Rings nearer to the actor have smaller numbers. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C112DA, $C112DA)
ActorScriptIfSecondWithin32:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$02
    beq .L2
    bcc .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:12F1 ActorScriptIfSecondWithin48
; WHAT IT DOES: Script command $52. Goes on if the second target is on the screen and
; within 48 pixels, else jumps.
; HOW: Rings nearer to the actor have smaller numbers. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C112F1, $C112F1)
ActorScriptIfSecondWithin48:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$04
    beq .L2
    bcc .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:1308 ActorScriptIfSecondWithin64
; WHAT IT DOES: Script command $57. Goes on if the second target is on the screen and
; within 64 pixels, else jumps.
; HOW: Rings nearer to the actor have smaller numbers. Without a target on the screen it
; jumps. An actor 256 or more pixels away along one axis counts as in the 64 pixel ring
; too.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11308, $C11308)
ActorScriptIfSecondWithin64:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$08
    beq .L2
    bcc .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts
