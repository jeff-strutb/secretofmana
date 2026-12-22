; Actor scripts: on which side of the actor is its target?

; @routine C1:0F71 ActorScriptIfFirstInColumnWithin64
; WHAT IT DOES: Script command $66. Goes on if the first target is straight above or below
; the actor and within 64 pixels, else jumps.
; HOW: The target may be up to 15 pixels off the line. An actor 256 or more pixels away
; along one axis counts as in the 64 pixel ring too. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C10F71, $C10F71)
ActorScriptIfFirstInColumnWithin64:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$F3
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

; @routine C1:0F90 ActorScriptIfFirstInColumnWithin48
; WHAT IT DOES: Script command $68. Goes on if the first target is straight above or below
; the actor and within 48 pixels, else jumps.
; HOW: The target may be up to 15 pixels off the line. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C10F90, $C10F90)
ActorScriptIfFirstInColumnWithin48:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$F3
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

; @routine C1:0FAF ActorScriptIfFirstInColumnAnywhere
; WHAT IT DOES: Script command $6A. Goes on if the first target is straight above or below
; the actor and at any distance, else jumps.
; HOW: The target may be up to 15 pixels off the line. No distance fails the last test.
; Without a target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C10FAF, $C10FAF)
ActorScriptIfFirstInColumnAnywhere:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$F3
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

; @routine C1:0FCE ActorScriptIfFirstInRowWithin64
; WHAT IT DOES: Script command $6F. Goes on if the first target is straight beside the
; actor and within 64 pixels, else jumps.
; HOW: The target may be up to 15 pixels off the line. An actor 256 or more pixels away
; along one axis counts as in the 64 pixel ring too. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C10FCE, $C10FCE)
ActorScriptIfFirstInRowWithin64:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$FC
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

; @routine C1:0FED ActorScriptIfFirstInRowWithin48
; WHAT IT DOES: Script command $71. Goes on if the first target is straight beside the
; actor and within 48 pixels, else jumps.
; HOW: The target may be up to 15 pixels off the line. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C10FED, $C10FED)
ActorScriptIfFirstInRowWithin48:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$FC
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

; @routine C1:100C ActorScriptIfFirstInRowAnywhere
; WHAT IT DOES: Script command $73. Goes on if the first target is straight beside the
; actor and at any distance, else jumps.
; HOW: The target may be up to 15 pixels off the line. No distance fails the last test.
; Without a target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C1100C, $C1100C)
ActorScriptIfFirstInRowAnywhere:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$FC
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

; @routine C1:102B ActorScriptIfSecondInColumnWithin64
; WHAT IT DOES: Script command $67. Goes on if the second target is straight above or below
; the actor and within 64 pixels, else jumps.
; HOW: The target may be up to 15 pixels off the line. An actor 256 or more pixels away
; along one axis counts as in the 64 pixel ring too. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C1102B, $C1102B)
ActorScriptIfSecondInColumnWithin64:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$F3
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

; @routine C1:104A ActorScriptIfSecondInColumnWithin48
; WHAT IT DOES: Script command $69. Goes on if the second target is straight above or below
; the actor and within 48 pixels, else jumps.
; HOW: The target may be up to 15 pixels off the line. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C1104A, $C1104A)
ActorScriptIfSecondInColumnWithin48:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$F3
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

; @routine C1:1069 ActorScriptIfSecondInColumnAnywhere
; WHAT IT DOES: Script command $6B. Goes on if the second target is straight above or below
; the actor and at any distance, else jumps.
; HOW: The target may be up to 15 pixels off the line. No distance fails the last test.
; Without a target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11069, $C11069)
ActorScriptIfSecondInColumnAnywhere:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$F3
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

; @routine C1:1088 ActorScriptIfSecondInRowWithin64
; WHAT IT DOES: Script command $70. Goes on if the second target is straight beside the
; actor and within 64 pixels, else jumps.
; HOW: The target may be up to 15 pixels off the line. An actor 256 or more pixels away
; along one axis counts as in the 64 pixel ring too. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11088, $C11088)
ActorScriptIfSecondInRowWithin64:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$FC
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

; @routine C1:10A7 ActorScriptIfSecondInRowWithin48
; WHAT IT DOES: Script command $72. Goes on if the second target is straight beside the
; actor and within 48 pixels, else jumps.
; HOW: The target may be up to 15 pixels off the line. Without a target on the screen it
; jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C110A7, $C110A7)
ActorScriptIfSecondInRowWithin48:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$FC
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

; @routine C1:10C6 ActorScriptIfSecondInRowAnywhere
; WHAT IT DOES: Script command $74. Goes on if the second target is straight beside the
; actor and at any distance, else jumps.
; HOW: The target may be up to 15 pixels off the line. No distance fails the last test.
; Without a target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C110C6, $C110C6)
ActorScriptIfSecondInRowAnywhere:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$FC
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

; @routine C1:10E5 ActorScriptIfFirstAbove
; WHAT IT DOES: Script command $75. Goes on if the first target is above the actor, else
; jumps.
; HOW: Looks at the main direction only: the axis on which the two are further apart.
; Without a target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C110E5, $C110E5)
ActorScriptIfFirstAbove:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$08
    bne .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:10FB ActorScriptIfFirstBelow
; WHAT IT DOES: Script command $77. Goes on if the first target is below the actor, else
; jumps.
; HOW: Looks at the main direction only: the axis on which the two are further apart.
; Without a target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C110FB, $C110FB)
ActorScriptIfFirstBelow:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$04
    bne .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:1111 ActorScriptIfFirstLeft
; WHAT IT DOES: Script command $79. Goes on if the first target is to the left of the
; actor, else jumps.
; HOW: Looks at the main direction only: the axis on which the two are further apart.
; Without a target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11111, $C11111)
ActorScriptIfFirstLeft:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$02
    bne .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:1127 ActorScriptIfFirstRight
; WHAT IT DOES: Script command $7B. Goes on if the first target is to the right of the
; actor, else jumps.
; HOW: Looks at the main direction only: the axis on which the two are further apart.
; Without a target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11127, $C11127)
ActorScriptIfFirstRight:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$01
    bne .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:113D ActorScriptIfSecondAbove
; WHAT IT DOES: Script command $76. By its place among the commands it asks whether the
; second target is above the actor; it goes on if that target is to the left or right, else
; jumps.
; HOW: All four commands about the second target test the same two bits, left and right,
; where those about the first target have a bit each: an original bug, or a set never
; finished. Without a target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C1113D, $C1113D)
ActorScriptIfSecondAbove:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$03
    bne .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:1153 ActorScriptIfSecondBelow
; WHAT IT DOES: Script command $78. By its place among the commands it asks whether the
; second target is below the actor; it goes on if that target is to the left or right, else
; jumps.
; HOW: All four commands about the second target test the same two bits, left and right,
; where those about the first target have a bit each: an original bug, or a set never
; finished. Without a target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11153, $C11153)
ActorScriptIfSecondBelow:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$03
    bne .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:1169 ActorScriptIfSecondLeft
; WHAT IT DOES: Script command $7A. By its place among the commands it asks whether the
; second target is to the left of the actor; it goes on if that target is to the left or
; right, else jumps.
; HOW: All four commands about the second target test the same two bits, left and right,
; where those about the first target have a bit each: an original bug, or a set never
; finished. Without a target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11169, $C11169)
ActorScriptIfSecondLeft:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$03
    bne .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts

; @routine C1:117F ActorScriptIfSecondRight
; WHAT IT DOES: Script command $7C. By its place among the commands it asks whether the
; second target is to the right of the actor; it goes on if that target is to the left or
; right, else jumps.
; HOW: All four commands about the second target test the same two bits, left and right,
; where those about the first target have a bit each: an original bug, or a set never
; finished. Without a target on the screen it jumps.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C1117F, $C1117F)
ActorScriptIfSecondRight:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorDirectionTo
    xba
    bit.b #$03
    bne .L2
.L1:
    jsr.w ActorScriptJumpAt1
    bra .L3
.L2:
    jsr.w ActorScriptSkipJumpAt1
.L3:
    rts
