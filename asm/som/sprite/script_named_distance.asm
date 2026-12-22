; Actor scripts: how far away is an actor the script names by number?

; @routine C1:1899 ActorScriptIfNamedAt16
; WHAT IT DOES: Script command $36. Goes on if the actor whose number is in the script is
; there and up to 16 pixels away, else jumps.
; HOW: Asks only whether the record is in use, not whether it is on the screen. It must be
; in that very ring.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11899, $C11899)
ActorScriptIfNamedAt16:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    asl a
    xba
    lda.b #$00
    rep #$20
    clc
    adc.w #$E000
    tax
    sep #$20
    lda.w record_head,x
    cmp.b #$01
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$01
    bne .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:18C4 ActorScriptIfNamedAt32
; WHAT IT DOES: Script command $3C. Goes on if the actor whose number is in the script is
; there and 17 to 32 pixels away, else jumps.
; HOW: Asks only whether the record is in use, not whether it is on the screen. It must be
; in that very ring.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C118C4, $C118C4)
ActorScriptIfNamedAt32:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    asl a
    xba
    lda.b #$00
    rep #$20
    clc
    adc.w #$E000
    tax
    sep #$20
    lda.w record_head,x
    cmp.b #$01
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$02
    bne .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:18EF ActorScriptIfNamedAt48
; WHAT IT DOES: Script command $42. Goes on if the actor whose number is in the script is
; there and 33 to 48 pixels away, else jumps.
; HOW: Asks only whether the record is in use, not whether it is on the screen. It must be
; in that very ring.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C118EF, $C118EF)
ActorScriptIfNamedAt48:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    asl a
    xba
    lda.b #$00
    rep #$20
    clc
    adc.w #$E000
    tax
    sep #$20
    lda.w record_head,x
    cmp.b #$01
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$04
    bne .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:191A ActorScriptIfNamedAt64
; WHAT IT DOES: Script command $48. Goes on if the actor whose number is in the script is
; there and 49 to 64 pixels away, else jumps.
; HOW: Asks only whether the record is in use, not whether it is on the screen. An actor
; 256 or more pixels away along one axis counts as in the 64 pixel ring too.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C1191A, $C1191A)
ActorScriptIfNamedAt64:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    asl a
    xba
    lda.b #$00
    rep #$20
    clc
    adc.w #$E000
    tax
    sep #$20
    lda.w record_head,x
    cmp.b #$01
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$08
    bne .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:1945 ActorScriptIfNamedNotAt16
; WHAT IT DOES: Goes on if the actor whose number is in the script is there and not up to
; 16 pixels away, else jumps. No command of the script leads here.
; HOW: The other way round of the test above; an actor that is not there makes it jump all
; the same.
; WAITS: no.
; Entry: the actor's record. Exit: nothing anybody takes.
    %at($C11945, $C11945)
ActorScriptIfNamedNotAt16:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    asl a
    xba
    lda.b #$00
    rep #$20
    clc
    adc.w #$E000
    tax
    sep #$20
    lda.w record_head,x
    cmp.b #$01
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$01
    beq .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:1970 ActorScriptIfNamedNotAt32
; WHAT IT DOES: Goes on if the actor whose number is in the script is there and not 17 to
; 32 pixels away, else jumps. No command of the script leads here.
; HOW: The other way round of the test above; an actor that is not there makes it jump all
; the same.
; WAITS: no.
; Entry: the actor's record. Exit: nothing anybody takes.
    %at($C11970, $C11970)
ActorScriptIfNamedNotAt32:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    asl a
    xba
    lda.b #$00
    rep #$20
    clc
    adc.w #$E000
    tax
    sep #$20
    lda.w record_head,x
    cmp.b #$01
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$02
    beq .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:199B ActorScriptIfNamedNotAt48
; WHAT IT DOES: Goes on if the actor whose number is in the script is there and not 33 to
; 48 pixels away, else jumps. No command of the script leads here.
; HOW: The other way round of the test above; an actor that is not there makes it jump all
; the same.
; WAITS: no.
; Entry: the actor's record. Exit: nothing anybody takes.
    %at($C1199B, $C1199B)
ActorScriptIfNamedNotAt48:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    asl a
    xba
    lda.b #$00
    rep #$20
    clc
    adc.w #$E000
    tax
    sep #$20
    lda.w record_head,x
    cmp.b #$01
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$04
    beq .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts

; @routine C1:19C6 ActorScriptIfNamedNotAt64
; WHAT IT DOES: Goes on if the actor whose number is in the script is there and not 49 to
; 64 pixels away, else jumps. No command of the script leads here.
; HOW: The other way round of the test above; an actor that is not there makes it jump all
; the same. An actor 256 or more pixels away along one axis counts as in the 64 pixel ring
; too.
; WAITS: no.
; Entry: the actor's record. Exit: nothing anybody takes.
    %at($C119C6, $C119C6)
ActorScriptIfNamedNotAt64:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    asl a
    xba
    lda.b #$00
    rep #$20
    clc
    adc.w #$E000
    tax
    sep #$20
    lda.w record_head,x
    cmp.b #$01
    bne .L1
    jsr.w ActorRangeTo
    cmp.b #$08
    beq .L1
    jsr.w ActorScriptSkipJumpAt2
    bra .L2
.L1:
    jsr.w ActorScriptJumpAt2
.L2:
    rts
