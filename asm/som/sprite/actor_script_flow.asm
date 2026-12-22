; Actor scripts: moving on in a script, its jumps, its calls and its end.
; 
; An actor's record is $200 bytes at $7E:E000 and up. A script is a row of
; orders at D0:4F15; the actor keeps the offset of the order it is at. An
; order's routine hands back a low byte of $FF to go on with the next order at
; once and of 0 to stop for this time.

; @routine C1:0091 ActorScriptSpareAdvanceStop
; WHAT IT DOES: Moves a script on by a given number of bytes; nothing calls this copy.
; HOW: Adds the number to the script's offset.
; WAITS: no.
; Entry: the number of bytes, the actor. Exit: nothing.
    %at($C10091, $C10091)
ActorScriptSpareAdvanceStop:
    rep #$20
    and.w #$00FF
    clc
    adc.w actor_script_pos,y
    sta.w actor_script_pos,y
    lda.w #$0000
    rts

; @routine C1:00A1 ActorScriptSpareAdvance1
; WHAT IT DOES: Moves a script on by one byte; nothing calls this copy.
; HOW: Counts the script's offset up.
; WAITS: no.
; Entry: the actor. Exit: nothing.
    %at($C100A1, $C100A1)
ActorScriptSpareAdvance1:
    rep #$20
    tyx
    inc.w actor_script_pos,x
    lda.w #$FFFF
    rts

; @routine C1:00AB ActorScriptSpareAdvance2
; WHAT IT DOES: Moves a script on by two bytes; nothing calls this copy.
; HOW: Adds to the script's offset.
; WAITS: no.
; Entry: the actor. Exit: nothing.
    %at($C100AB, $C100AB)
ActorScriptSpareAdvance2:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0002
    sta.w actor_script_pos,y
    lda.w #$FFFF
    rts

; @routine C1:00BB ActorScriptSpareAdvance3
; WHAT IT DOES: Moves a script on by three bytes; nothing calls this copy.
; HOW: Adds to the script's offset.
; WAITS: no.
; Entry: the actor. Exit: nothing.
    %at($C100BB, $C100BB)
ActorScriptSpareAdvance3:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$FFFF
    rts

; @routine C1:00CB ActorScriptSpareAdvance4
; WHAT IT DOES: Moves a script on by four bytes; nothing calls this copy.
; HOW: Adds to the script's offset.
; WAITS: no.
; Entry: the actor. Exit: nothing.
    %at($C100CB, $C100CB)
ActorScriptSpareAdvance4:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0004
    sta.w actor_script_pos,y
    lda.w #$FFFF
    rts

; @routine C1:0100 ActorScriptRestart
; WHAT IT DOES: Starts the actor's script from its beginning and lets the actor do nothing
; this time.
; HOW: Has the script set up again for the actor's kind and clears its present action. It
; serves script orders 125 to 139, and a call or a return that goes too deep.
; WAITS: no.
; Entry: a word of which nothing is really used, the actor. Exit: low byte 0, stop; the
; high byte is that of the setting up.
    %at($C10100, $C10100)
ActorScriptRestart:
    phy
    tyx
    lda.w actor_kind,y
    jsr.w ActorScriptRestartKind
    ply
    lda.b #$00
    sta.w actor_order,y
    lda.b #$00
    rts

; @routine C1:0111 ActorScriptAdvanceStop
; WHAT IT DOES: Moves a script on by a given number of bytes and stops it for this time.
; HOW: Adds the number to the script's offset.
; WAITS: no.
; Entry: the number of bytes, the actor. Exit: 0, stop.
    %at($C10111, $C10111)
ActorScriptAdvanceStop:
    rep #$20
    and.w #$00FF
    clc
    adc.w actor_script_pos,y
    sta.w actor_script_pos,y
    lda.w #$0000
    rts

; @routine C1:0121 ActorScriptAdvance1
; WHAT IT DOES: Goes on behind an order of one byte.
; HOW: Counts the script's offset up.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10121, $C10121)
ActorScriptAdvance1:
    rep #$20
    tyx
    inc.w actor_script_pos,x
    lda.w #$FFFF
    rts

; @routine C1:012B ActorScriptAdvance2
; WHAT IT DOES: Goes on behind an order of two bytes.
; HOW: Adds to the script's offset.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C1012B, $C1012B)
ActorScriptAdvance2:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0002
    sta.w actor_script_pos,y
    lda.w #$FFFF
    rts

; @routine C1:013B ActorScriptAdvance3
; WHAT IT DOES: Goes on behind an order of three bytes; nothing calls it.
; HOW: Adds to the script's offset.
; WAITS: no.
; Entry: the actor. Exit: nothing.
    %at($C1013B, $C1013B)
ActorScriptAdvance3:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$FFFF
    rts

; @routine C1:014B ActorScriptAdvance4
; WHAT IT DOES: Goes on behind an order of four bytes.
; HOW: Adds to the script's offset.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C1014B, $C1014B)
ActorScriptAdvance4:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0004
    sta.w actor_script_pos,y
    lda.w #$FFFF
    rts

; @routine C1:01F7 ActorScriptSkipJump
; WHAT IT DOES: Goes on behind a jump distance that is not wanted.
; HOW: A distance is one byte long when its top bit is set, otherwise two.
; WAITS: no.
; Entry: the distance's offset in the scripts, the actor. Exit: $FFFF, go on.
    %at($C101F7, $C101F7)
ActorScriptSkipJump:
    phd
    php
    rep #$20
    sep #$20
    lda.l actor_scripts,x
    bit.b #$80
    bne .L1
    inx
.L1:
    inx
    rep #$20
    txa
    sta.w actor_script_pos,y
    lda.w #$FFFF
    plp
    pld
    rts

; @routine C1:0213 ActorScriptSkipJumpAt1
; WHAT IT DOES: Does not jump: goes on behind an order whose jump distance follows at once.
; HOW: Skips the distance at byte 1.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10213, $C10213)
ActorScriptSkipJumpAt1:
    ldx.w actor_script_pos,y
    inx
    jsr.w ActorScriptSkipJump
    rts

; @routine C1:021B ActorScriptSkipJumpAt2
; WHAT IT DOES: Does not jump: goes on behind an order with one byte before its jump distance.
; HOW: Skips the distance at byte 2.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C1021B, $C1021B)
ActorScriptSkipJumpAt2:
    ldx.w actor_script_pos,y
    inx
    inx
    jsr.w ActorScriptSkipJump
    rts

; @routine C1:0224 ActorScriptSkipJumpAt3
; WHAT IT DOES: Goes on behind an order with two bytes before its jump distance; nothing
; calls it.
; HOW: Skips the distance at byte 3.
; WAITS: no.
; Entry: the actor. Exit: nothing.
    %at($C10224, $C10224)
ActorScriptSkipJumpAt3:
    ldx.w actor_script_pos,y
    inx
    inx
    inx
    jsr.w ActorScriptSkipJump
    rts

; @routine C1:022E ActorScriptSkipJumpAt4
; WHAT IT DOES: Does not jump: goes on behind an order with three bytes before its jump
; distance.
; HOW: Skips the distance at byte 4.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C1022E, $C1022E)
ActorScriptSkipJumpAt4:
    ldx.w actor_script_pos,y
    inx
    inx
    inx
    inx
    jsr.w ActorScriptSkipJump
    rts

; @routine C1:0239 ActorScriptSkipJumpAt5
; WHAT IT DOES: Does not jump: goes on behind an order with four bytes before its jump
; distance.
; HOW: Skips the distance at byte 5.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10239, $C10239)
ActorScriptSkipJumpAt5:
    ldx.w actor_script_pos,y
    inx
    inx
    inx
    inx
    inx
    jsr.w ActorScriptSkipJump
    rts

; @routine C1:0245 ActorScriptTakeJump
; WHAT IT DOES: Jumps in a script by the distance written at a given place.
; HOW: The distance counts from the byte behind it. With the top bit set it is one byte
; holding seven bits with a sign, otherwise two bytes, the high one first, holding fifteen
; bits with a sign.
; WAITS: no.
; Entry: the distance's offset in the scripts, the actor. Exit: $FFFF, go on.
    %at($C10245, $C10245)
ActorScriptTakeJump:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    lda.l actor_scripts,x
    sep #$20
    bit.b #$80
    beq .L2
    bit.b #$40
    bne .L1
    and.b #$7F
    xba
    lda.b #$00
    bra .L3
.L1:
    xba
    lda.b #$FF
    bra .L3
.L2:
    inx
    bit.b #$40
    beq .L3
    ora.b #$80
.L3:
    xba
    rep #$20
    inc a
    stx.b fp+1
    clc
    adc.b fp+1
    sta.w actor_script_pos,y
    lda.w #$FFFF
    sep #$20
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine C1:0285 ActorScriptJumpAt1
; WHAT IT DOES: Jumps by the distance that follows the order at once.
; HOW: Takes the distance at byte 1. It is script order 1 by itself, and the end of many others.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C10285, $C10285)
ActorScriptJumpAt1:
    ldx.w actor_script_pos,y
    inx
    jsr.w ActorScriptTakeJump
    rts

; @routine C1:028D ActorScriptJumpAt2
; WHAT IT DOES: Jumps in an order with one byte before its jump distance.
; HOW: Takes the distance at byte 2.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C1028D, $C1028D)
ActorScriptJumpAt2:
    ldx.w actor_script_pos,y
    inx
    inx
    jsr.w ActorScriptTakeJump
    rts

; @routine C1:0296 ActorScriptJumpAt3
; WHAT IT DOES: Jumps in an order with two bytes before its jump distance; nothing calls it.
; HOW: Takes the distance at byte 3.
; WAITS: no.
; Entry: the actor. Exit: nothing.
    %at($C10296, $C10296)
ActorScriptJumpAt3:
    ldx.w actor_script_pos,y
    inx
    inx
    inx
    jsr.w ActorScriptTakeJump
    rts

; @routine C1:02A0 ActorScriptJumpAt4
; WHAT IT DOES: Jumps in an order with three bytes before its jump distance.
; HOW: Takes the distance at byte 4.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C102A0, $C102A0)
ActorScriptJumpAt4:
    ldx.w actor_script_pos,y
    inx
    inx
    inx
    inx
    jsr.w ActorScriptTakeJump
    rts

; @routine C1:02AB ActorScriptJumpAt5
; WHAT IT DOES: Jumps in an order with four bytes before its jump distance.
; HOW: Takes the distance at byte 5.
; WAITS: no.
; Entry: the actor. Exit: $FFFF, go on.
    %at($C102AB, $C102AB)
ActorScriptJumpAt5:
    ldx.w actor_script_pos,y
    inx
    inx
    inx
    inx
    inx
    jsr.w ActorScriptTakeJump
    rts

; @routine C1:02B7 ActorScriptCall
; WHAT IT DOES: Script order 255: calls another piece of script.
; HOW: The offset behind the order's three bytes goes on the actor's own stack of 16 and the
; script goes on at the offset in the order, written high byte first. The stack's last place
; may be filled but not kept: a call that deep starts the script from its beginning.
; WAITS: no.
; Entry: a register that is only saved, the actor. Exit: low byte $FF, go on, or 0, stop.
    %at($C102B7, $C102B7)
ActorScriptCall:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    lda.w actor_script_depth,y
    asl a
    and.w #$00FF
    clc
    adc.w #$0150
    sta.b fp+1
    lda.w actor_script_pos,y
    tax
    clc
    adc.w #$0003
    sta.b (fp+1),y
    lda.l actor_script_byte_1,x
    xba
    sta.w actor_script_pos,y
    sep #$20
    lda.w actor_script_depth,y
    inc a
    cmp.b #$10
    bcs .L1
    sta.w actor_script_depth,y
    lda.b #$FF
    bra .L2
.L1:
    jsr.w ActorScriptRestart
.L2:
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine C1:02F8 ActorScriptReturn
; WHAT IT DOES: Script order 0: goes back behind the call that led here.
; HOW: Takes the last offset off the actor's own stack. With nothing on it the script starts
; from its beginning. The original then hands on a word whose high byte is left over from
; its stack pointer; nobody uses it, and it is 0 here.
; WAITS: no.
; Entry: a register that is only saved, the actor. Exit: low byte $FF, go on, or 0, stop.
    %at($C102F8, $C102F8)
ActorScriptReturn:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    lda.w actor_script_depth,y
    dec a
    cmp.b #$10
    bcs .L1
    sta.w actor_script_depth,y
    asl a
    rep #$20
    and.w #$00FF
    clc
    adc.w #$0150
    sta.b fp+1
    lda.b (fp+1),y
    sta.w actor_script_pos,y
    lda.w #$FFFF
    bra .L2
.L1:
    jsr.w ActorScriptRestart
.L2:
    sep #$20
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts
