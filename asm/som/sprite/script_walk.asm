; Actor scripts: walking towards something, away from it, or just on.

; @routine C1:19FE ActorScriptWalkToFirst
; WHAT IT DOES: Script command $E4. Sends the actor towards its first target, in the pose
; and for the length the script gives.
; HOW: Takes the direction from the actor to the target, one of eight. Without a target on
; the screen the command is stepped over.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
; actor has something to do and the script rests, $FFFF if it goes on.
    %at($C119FE, $C119FE)
ActorScriptWalkToFirst:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorDirectionTo
    and.b #$0F
    sta.w actor_order_way,y
    lda.b #$C1
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_pose,y
    lda.l actor_script_byte_2,x
    sta.w actor_order_length,y
    rep #$20
    txa
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$0000
    bra .L2
.L1:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$FFFF
.L2:
    rts

; @routine C1:1A40 ActorScriptWalkToSecond
; WHAT IT DOES: Script command $E5. Sends the actor towards its second target, in the pose
; and for the length the script gives.
; HOW: Takes the direction from the actor to the target, one of eight. Without a target on
; the screen the command is stepped over.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
; actor has something to do and the script rests, $FFFF if it goes on.
    %at($C11A40, $C11A40)
ActorScriptWalkToSecond:
    jsr.w ActorTargetSecond
    bne .L1
    jsr.w ActorDirectionTo
    and.b #$0F
    sta.w actor_order_way,y
    lda.b #$C1
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_pose,y
    lda.l actor_script_byte_2,x
    sta.w actor_order_length,y
    rep #$20
    txa
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$0000
    bra .L2
.L1:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$FFFF
.L2:
    rts

; @routine C1:1A82 ActorScriptWalkFromFirst
; WHAT IT DOES: Script command $E6. Sends the actor away from its first target, in the pose
; and for the length the script gives.
; HOW: Takes the direction from the target to the actor, one of eight. Without a target on
; the screen the command is stepped over.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
; actor has something to do and the script rests, $FFFF if it goes on; the actor's record.
    %at($C11A82, $C11A82)
ActorScriptWalkFromFirst:
    jsr.w ActorTargetFirst
    bne .L1
    phx
    tyx
    ply
    jsr.w ActorDirectionTo
    and.b #$0F
    txy
    sta.w actor_order_way,y
    lda.b #$C1
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_pose,y
    lda.l actor_script_byte_2,x
    sta.w actor_order_length,y
    rep #$20
    txa
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$0000
    bra .L2
.L1:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$FFFF
.L2:
    rts

; @routine C1:1AC8 ActorScriptWalkFromSecond
; WHAT IT DOES: Script command $E7. Sends the actor away from its second target, in the
; pose and for the length the script gives.
; HOW: Takes the direction from the target to the actor, one of eight. Without a target on
; the screen the command is stepped over.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
; actor has something to do and the script rests, $FFFF if it goes on; the actor's record.
    %at($C11AC8, $C11AC8)
ActorScriptWalkFromSecond:
    jsr.w ActorTargetSecond
    bne .L1
    phx
    tyx
    ply
    jsr.w ActorDirectionTo
    and.b #$0F
    txy
    sta.w actor_order_way,y
    lda.b #$C1
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_pose,y
    lda.l actor_script_byte_2,x
    sta.w actor_order_length,y
    rep #$20
    txa
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$0000
    bra .L2
.L1:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$FFFF
.L2:
    rts

; @routine C1:1B0E ActorScriptWalkToFirstStraight
; WHAT IT DOES: Script command $BE. Sends the actor towards its first target, straight, in
; the pose and for the length the script gives.
; HOW: Takes the direction from the actor to the target, on the axis on which the two are
; further apart. Without a target on the screen the command is stepped over.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
; actor has something to do and the script rests, $FFFF if it goes on.
    %at($C11B0E, $C11B0E)
ActorScriptWalkToFirstStraight:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorDirectionTo
    xba
    and.b #$0F
    sta.w actor_order_way,y
    lda.b #$C1
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_pose,y
    lda.l actor_script_byte_2,x
    sta.w actor_order_length,y
    rep #$20
    txa
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$0000
    bra .L2
.L1:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$FFFF
.L2:
    rts

; @routine C1:1B51 ActorScriptWalkFromFirstStraight
; WHAT IT DOES: Script command $BF. Sends the actor away from its first target, straight,
; in the pose and for the length the script gives.
; HOW: Takes the direction from the target to the actor, on the axis on which the two are
; further apart. Without a target on the screen the command is stepped over.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
; actor has something to do and the script rests, $FFFF if it goes on; the actor's record.
    %at($C11B51, $C11B51)
ActorScriptWalkFromFirstStraight:
    jsr.w ActorTargetFirst
    bne .L1
    phx
    tyx
    ply
    jsr.w ActorDirectionTo
    txy
    xba
    and.b #$0F
    sta.w actor_order_way,y
    lda.b #$C1
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_pose,y
    lda.l actor_script_byte_2,x
    sta.w actor_order_length,y
    rep #$20
    txa
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$0000
    bra .L2
.L1:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$FFFF
.L2:
    rts

; @routine C1:1B98 ActorScriptWalkToFirstSlanting
; WHAT IT DOES: Script command $FD. Sends the actor towards its first target, on a slant,
; in the pose and for the length the script gives.
; HOW: Takes the direction from the actor to the target, on both axes, always. Without a
; target on the screen the command is stepped over.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
; actor has something to do and the script rests, $FFFF if it goes on.
    %at($C11B98, $C11B98)
ActorScriptWalkToFirstSlanting:
    jsr.w ActorTargetFirst
    bne .L1
    jsr.w ActorDirectionTo
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w actor_order_way,y
    lda.b #$C1
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_pose,y
    lda.l actor_script_byte_2,x
    sta.w actor_order_length,y
    rep #$20
    txa
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$0000
    bra .L2
.L1:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$FFFF
.L2:
    rts

; @routine C1:1BDC ActorScriptWalkFromFirstSlanting
; WHAT IT DOES: Script command $FE. Sends the actor away from its first target, on a slant,
; in the pose and for the length the script gives.
; HOW: Takes the direction from the target to the actor, on both axes, always. Without a
; target on the screen the command is stepped over.
; WAITS: no.
; Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
; actor has something to do and the script rests, $FFFF if it goes on; the actor's record.
    %at($C11BDC, $C11BDC)
ActorScriptWalkFromFirstSlanting:
    jsr.w ActorTargetFirst
    bne .L1
    phx
    tyx
    ply
    jsr.w ActorDirectionTo
    lsr a
    lsr a
    lsr a
    lsr a
    txy
    sta.w actor_order_way,y
    lda.b #$C1
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_pose,y
    lda.l actor_script_byte_2,x
    sta.w actor_order_length,y
    rep #$20
    txa
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$0000
    bra .L2
.L1:
    rep #$20
    lda.w actor_script_pos,y
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$FFFF
.L2:
    rts

; @routine C1:1C24 ActorScriptWalkOn
; WHAT IT DOES: Script command $E3. Sends the actor on the way it is moving, or facing if
; it stands still, in the pose and for the length the script gives.
; HOW: A speed along an axis, at $06 and $07 of the record, gives a direction on that axis.
; The sign was to tell left from right and up from down, but the original has BIT $80 where
; BIT #$80 is meant: it tests the speed against a byte 128 past its stack frame. That is
; beyond the top of the stack, in the actors' work RAM, at $0255 to $025B by how many calls
; are open: the high byte of one of the last products, or of half a guard's height. Where the
; two have a bit in common the way is left or up, else right or down.
; WAITS: no.
; Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
    %at($C11C24, $C11C24)
ActorScriptWalkOn:
    phd
    php
    rep #$20
    phb
    tsc
    tcd
    sep #$20
    stz.b fp+1
    lda.w record_head+6,y
    beq .L2
    bit.b fp+128
    beq .L1
    lda.b #$02
    sta.b fp+1
    bra .L2
.L1:
    lda.b #$01
    sta.b fp+1
.L2:
    lda.w record_head+7,y
    beq .L4
    bit.b fp+128
    beq .L3
    lda.b fp+1
    ora.b #$08
    sta.b fp+1
    bra .L4
.L3:
    lda.b fp+1
    ora.b #$04
    sta.b fp+1
.L4:
    lda.b fp+1
    bne .L5
    jsr.w ActorFacingDirection
.L5:
    sta.w actor_order_way,y
    lda.b #$C1
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_pose,y
    lda.l actor_script_byte_2,x
    sta.w actor_order_length,y
    rep #$20
    txa
    clc
    adc.w #$0003
    sta.w actor_script_pos,y
    lda.w #$0000
    sep #$20
    sta.b 1,s
    pla
    plp
    pld
    rts

; @routine C1:1C8E ActorScriptWalk
; WHAT IT DOES: Script command $E0. Sends the actor in the direction, in the pose and for
; the length the script gives.
; HOW: They are the three bytes after the command.
; WAITS: no.
; Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
    %at($C11C8E, $C11C8E)
ActorScriptWalk:
    lda.b #$C1
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_way,y
    lda.l actor_script_byte_2,x
    sta.w actor_order_pose,y
    lda.l actor_script_byte_3,x
    sta.w actor_order_length,y
    lda.b #$04
    jmp.w ActorScriptAdvanceStop
