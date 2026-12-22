; Actor scripts: turning into another actor, sounds, chests, and picking targets by number.

; @routine C1:1F37 ActorScriptChangeKind
; WHAT IT DOES: Script command $ED. Turns the actor into one of another kind.
; HOW: Gives order $43 with the kind from the script; whoever carries out the order loads the
; new kind and starts it.
; WAITS: no.
; Entry: the actor's record. Exit: 0, the script rests after the command's two bytes.
    %at($C11F37, $C11F37)
ActorScriptChangeKind:
    lda.b #$43
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_way,y
    lda.b #$02
    jmp.w ActorScriptAdvanceStop

; @routine C1:1F4B ActorScriptChangeSprite
; WHAT IT DOES: Script command $EF. Gives order $81, which puts the actor on the screen as
; another kind, with two numbers from the script.
; HOW: The second number becomes the actor's kind when the order is carried out.
; WAITS: no.
; Entry: the actor's record. Exit: 0, the script rests after the command's three bytes.
    %at($C11F4B, $C11F4B)
ActorScriptChangeSprite:
    lda.b #$81
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_way,y
    lda.l actor_script_byte_2,x
    sta.w actor_order_pose,y
    lda.b #$03
    jmp.w ActorScriptAdvanceStop

; @routine C1:1F66 ActorScriptSound
; WHAT IT DOES: Script command $EB. Sends the sound program an order and a number from the
; script, heard from the side where the actor stands.
; HOW: The side is the low byte of the actor's place across, brought down to sixteen steps by
; halving, rounding and shifting; 1 is the least and 15 the most.
; WAITS: no.
; Entry: the actor's record. Exit: 0, the script rests after the command's three bytes.
    %at($C11F66, $C11F66)
ActorScriptSound:
    lda.b #$C0
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_way,y
    lda.l actor_script_byte_2,x
    sta.w actor_order_pose,y
    lda.w actor_x,y
    lsr a
    clc
    adc.b #$04
    lsr a
    lsr a
    lsr a
    bne .L1
    lda.b #$01
.L1:
    cmp.b #$10
    bcc .L2
    lda.b #$0F
.L2:
    sta.w actor_order_length,y
    lda.b #$03
    jmp.w ActorScriptAdvanceStop

; @routine C1:1F98 ActorScriptOrder82
; WHAT IT DOES: Script command $F7. Gives order $82 with two numbers from the script.
; HOW: Only stores the order and its numbers.
; WAITS: no.
; Entry: the actor's record. Exit: 0, the script rests after the command's three bytes.
    %at($C11F98, $C11F98)
ActorScriptOrder82:
    lda.b #$82
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_way,y
    lda.l actor_script_byte_2,x
    sta.w actor_order_pose,y
    lda.b #$03
    jmp.w ActorScriptAdvanceStop

; @routine C1:1FB3 ActorScriptCallChest
; WHAT IT DOES: Calls the rule for the trap or the orb of an opened chest.
; HOW: A far call with the data bank at work RAM.
; WAITS: no.
; Entry: the record of who opened it, the chest's record. Exit: nothing.
    %at($C11FB3, $C11FB3)
ActorScriptCallChest:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    phy
    jsl StatusDoorPairRelease
    ply
    plb
    plp
    pld
    rts

; @routine C1:1FC8 ActorScriptChestSpring
; WHAT IT DOES: Script command $61. The chest springs its trap or gives its orb to its first
; target.
; HOW: Looks the target up and calls the chest's rule. Whether there is a target on the
; screen is found out on the way, and not looked at.
; WAITS: no.
; Entry: a value handed on when there is no target; the chest's record. Exit: $FFFF, the
; script goes on with its next command.
    %at($C11FC8, $C11FC8)
ActorScriptChestSpring:
    jsr.w ActorTargetFirst
    jsr.w ActorScriptCallChest
    jmp.w ActorScriptAdvance1

; @routine C1:1FD1 ActorScriptNameFirstTarget
; WHAT IT DOES: Script command $F0. Makes the actor with the number in the script the first
; target.
; HOW: Stores the number.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11FD1, $C11FD1)
ActorScriptNameFirstTarget:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_first_target,y
    jmp.w ActorScriptAdvance2

; @routine C1:1FDE ActorScriptNameSecondTarget
; WHAT IT DOES: Script command $F1. Makes the actor with the number in the script the second
; target.
; HOW: Stores the number.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11FDE, $C11FDE)
ActorScriptNameSecondTarget:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_second_target,y
    jmp.w ActorScriptAdvance2
