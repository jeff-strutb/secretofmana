; An actor's turn in the fighting rules: what has happened to it, and what its mover is told.

; @routine C0:3A3A StatusActorRefresh
; WHAT IT DOES: The short form of an actor's turn: brings its conditions and look up to date.
; HOW: With no player at the pads the first one is given the first character. Then the new conditions
; are taken in, and if something of the look has changed the answer says so.
; WAITS: no.
; Entry: the actor record. Exit: the answer in A, 0 or 4, with X the changes for 4, and Y as the last
; step leaves it.
    %at($C03A3A, $C03A32)
StatusActorRefresh:
    lda.w #$0300
    tcd
    txa
    and.w #$1FFF
    sta.b rules_second
    tax
    sep #$20
    xba
    lsr a
    sta.b rules_second_number
    lda.w player_hero_bits
    bne .L1
    lda.w player_hero_bits+1
    bne .L1
    lda.w player_hero_bits+2
    bne .L1
    lda.b #$81
    sta.w player_hero_bits
    lda.b #$01
    sta.w object_player
.L1:
    jsl StatusAilmentsEnforce
    jsr.w StatusActorNewConditions
    lda.w actor_changes,x
    beq .L2
    stz.w actor_changes,x
    tax
    lda.b #$04
.L2:
    jmp.w StatusActorTurnEnd

; @routine C0:3A79 StatusActorTurn
; WHAT IT DOES: Settles once a frame what has happened to an actor in the fight.
; HOW: Mode $FF is the short form. Else: an actor that has been vanishing for 64 turns is let go of; one
; that is still to wait ($E1F8) gets nothing this turn, and at the wait's end the marks of who hit it
; are cleared; one that has been acted on or has other marks goes to StatusActorMarked, and all others
; to StatusActorFullTurn.
; WAITS: no.
; Entry: the mode, the actor record, and Y, handed through. Exit: the answer's number in A's low byte
; and its details in A's high byte, X and Y.
    %at($C03A79, $C03A71)
StatusActorTurn:
    phd
    phb
    php
    rep #$30
    and.w #$00FF
    cmp.w #$00FF
    beq StatusActorRefresh
    lda.w #$0300
    tcd
    stz.b blow_strength_kept
    txa
    and.w #$1FFF
    sta.b rules_second
    tax
    sep #$20
    xba
    lsr a
    sta.b rules_second_number
    lda.w object_effect,x
    cmp.b #$20
    bne .L1
    inc.w actor_effect_turns,x
    lda.w actor_effect_turns,x
    cmp.b #$40
    bne .L2
    stz.w object_effect,x
.L1:
    stz.w actor_effect_turns,x
.L2:
    lda.w actor_rest,x
    beq .L4
    dec.w actor_rest,x
    bne .L3
    stz.w menu_actor_hit_by,x
.L3:
    lda.b #$00
    bra StatusActorTurnEnd
.L4:
    lda.w actor_marks,x
    bit.b #$36
    beq StatusActorFullTurn

; @routine C0:3AC8 StatusActorMarked
; WHAT IT DOES: The turn of an actor that carries a mark of having been acted on.
; HOW: An actor in no special state, or held, loses the mark and is told to do act 0. The same goes for
; one whose attacker is an actor of kind $EA still in play. Otherwise the mark of an opened chest is
; taken away and there is nothing to say.
; WAITS: no.
; Entry: the marks in A's low byte, the actor record's offset, Y, handed through. Exit: the answer in A;
; Y, the attacker's record if it was looked at.
    %at($C03AC8, $C03AC0)
StatusActorMarked:
    bit.b #$02
    beq .L3
    lda.w object_effect,x
    cmp.b #$40
    beq .L1
    bit.b #$E0
    bne .L3
.L1:
    lda.w actor_marks,x
    and.b #$FD
    sta.w actor_marks,x
.L2:
    rep #$20
    lda.w #$0002
    bra StatusActorTurnEnd
.L3:
    lda.w actor_attacker,x
    bmi .L4
    asl a
    xba
    lda.b #$00
    tay
    lda.w member_kind,y
    cmp.b #$EA
    bne .L4
    lda.w member_in_use,y
    beq .L4
    bra .L2
.L4:
    lda.w actor_marks,x
    and.b #$FB
    sta.w actor_marks,x
    lda.b #$00

; @routine C0:3B08 StatusActorTurnEnd
; WHAT IT DOES: The common end of an actor's turn; the answer goes to the caller as it is.
; HOW: The original tests the answer for 0 and returns either way in the same manner.
; WAITS: no.
; Entry: the answer's number. Exit: nothing.
    %at($C03B08, $C03B00)
StatusActorTurnEnd:
    sep #$20
    cmp.b #$00
    bne .L1
    plp
    plb
    pld
    rtl
.L1:
    plp
    plb
    pld
    rtl

; @routine C0:3B16 StatusActorFullTurn
; WHAT IT DOES: The whole turn of an actor: conditions, blows, timers, damage and healing, and what of
; all that the code that moves the actor must hear first.
; HOW: Runs the steps one after the other. Then it looks, in this order, for: an act that is waiting
; ($E1E5), a number to show ($E175), a character's death as act $2F or his return as $2B, condition $10
; as act $0F or, for a plain enemy, $0A, a change of the look, and for a character a change of the
; party's points. One answer a turn; the others keep until the next. An act and a number wait while a
; grave condition has just begun or ended.
; WAITS: no.
; Entry: the actor record's offset, and Y. Exit: the answer as for StatusActorTurn.
    %at($C03B16, $C03B0E)
StatusActorFullTurn:
    jsr.w StatusLeavePlaceMark
    lda.w actor_condition_now,x
    bpl .L1
    jsr.w StatusPadsTurn
.L1:
    jsl StatusAilmentsEnforce
    jsl StatusBlowsTaken
    jsr.w StatusTimers
    ldx.b rules_second
    jsl StatusAilmentsEnforce
    jsr.w StatusPointsSettle
    sep #$20
    jsr.w StatusActorTellSprites
    lda.w actor_marks,x
    bit.b #$02
    beq .L2
    jmp.w StatusActorMarked
.L2:
    lda.w object_effect,x
    cmp.b #$40
    beq .L3
    bit.b #$E0
    beq .L3
    jmp.w .L11
.L3:
    rep #$20
    lda.w actor_condition_now,x
    eor.w actor_condition_before,x
    bit.w #$D760
    sep #$20
    bne .L6
    lda.w actor_act,x
    bmi .L5
    rep #$20
    lda.w actor_condition_before,x
    ora.w actor_condition_now,x
    bit.w #$C570
    sep #$20
    beq .L4
    lda.b #$FF
    sta.w actor_act,x
    bra .L5
.L4:
    lda.w actor_act,x
    xba
    lda.b #$FF
    sta.w actor_act,x
    lda.b #$02
    jmp.w StatusActorTurnEnd
.L5:
    lda.w actor_show_number,x
    beq .L6
    lda.b #$00
    xba
    ldy.w actor_number,x
    lda.w actor_show_number,x
    stz.w actor_show_number,x
    tax
    lda.b #$01
    jmp.w StatusActorTurnEnd
.L6:
    rep #$20
    lda.w actor_condition_before,x
    bit.w #$4560
    sep #$20
    bne .L10
    lda.w actor_shields,x
    bit.b #$08
    beq .L8
    and.b #$F7
    sta.w actor_shields,x
    lda.w actor_condition_now+1,x
    rep #$20
    bmi .L7
    lda.w #$2B02
    jmp.w StatusActorTurnEnd
.L7:
    lda.w #$2F02
    jmp.w StatusActorTurnEnd
.L8:
    lda.w actor_shields,x
    bit.b #$01
    beq .L10
    and.b #$FE
    sta.w actor_shields,x
    lda.w actor_condition_now,x
    bit.b #$10
    beq .L10
    lda.w actor_marks,x
    bit.b #$81
    rep #$20
    beq .L9
    lda.w #$0F02
    jmp.w StatusActorTurnEnd
.L9:
    lda.w #$0A02
    jmp.w StatusActorTurnEnd
.L10:
    jsr.w StatusActorNewConditions
    lda.w actor_changes,x
    beq .L11
    stz.w actor_changes,x
    tax
    lda.b #$04
    jmp.w StatusActorTurnEnd
.L11:
    lda.w actor_marks,x
    bpl .L12
    lda.b #$40
    trb.b rules_flags
    beq .L12
    lda.b #$03
    bra .L13
.L12:
    lda.b #$00
.L13:
    jmp.w StatusActorTurnEnd

; @routine C0:3E80 StatusActorNewConditions
; WHAT IT DOES: Takes in that an actor's conditions or looks have changed.
; HOW: If the look or the values are marked as changed the values are worked out anew. If the conditions
; have changed: a character that has died or come back ($8000) gets the mark for act $2F or $2B. Of those
; that were not there before, one of $4160 sets the mark of having been acted on. A new
; one of $4160, or for an actor no player moves of $5760, sets the mark that the sprite code is to be
; told. Then the conditions are kept as the old ones.
; WAITS: no.
; Entry: A's high byte, handed through, and the actor record's offset. Exit: A, of which only the high
; byte counts: the conditions, or what came in; X, the offset; Y, the changed conditions or 0.
    %at($C03E80, $C03E78)
StatusActorNewConditions:
    sep #$20
    lda.w actor_changes,x
    bit.b #$05
    beq .L1
    stz.w actor_weapon_magic_left,x
    jsl StatusActorUpdate
.L1:
    lda.w actor_changes,x
    bit.b #$02
    beq .L6
    lda.w actor_marks,x
    bit.b #$40
    bne .L6
    rep #$20
    lda.w actor_condition_now,x
    eor.w actor_condition_before,x
    tay
    bpl .L2
    lda.w actor_changes,x
    bpl .L2
    lda.w actor_shields,x
    ora.w #$0008
    sta.w actor_shields,x
.L2:
    tya
    and.w actor_condition_now,x
    sta.b rules_new_conditions
    bit.w #$4160
    beq .L3
    lda.w actor_marks,x
    ora.w #$0002
    sta.w actor_marks,x
.L3:
    lda.w object_player,x
    bit.w #$000F
    bne .L4
    lda.b rules_new_conditions
    bit.w #$5760
    beq .L5
    sep #$20
    lda.w actor_marks,x
    ora.b #$08
    sta.w actor_marks,x
    bra .L5
.L4:
    lda.b rules_new_conditions
    bit.w #$4160
    beq .L5
    sep #$20
    lda.w actor_marks,x
    ora.b #$08
    sta.w actor_marks,x
.L5:
    rep #$20
    lda.w actor_condition_now,x
    sta.w actor_condition_before,x
    sep #$20
    rts
.L6:
    sep #$20
    ldy.w #$0000
    rts

; @routine C0:3F08 StatusActorTellSprites
; WHAT IT DOES: Tells the sprite code once that a grave condition has begun in an actor.
; HOW: Takes the mark away and calls the sprite code with 1 for a character and 2 for an enemy. The
; Japanese version does not call while the actor's script has eleven or more returns stacked.
; WAITS: no.
; Entry: A's high byte, handed through, the actor record's offset, Y, handed through. Exit: A, of which
; only the high byte counts, X, the offset, and Y, the sprite code's if it was called.
    %at($C03F08, $C03F00)
StatusActorTellSprites:
    lda.w actor_marks,x
    bit.b #$08
    beq .L2
    and.b #$F7
    sta.w actor_marks,x
if !JP == 0
    lda.w actor_marks,x
else
    lda.w actor_script_returns,x
    cmp.b #$0B
    bcs .J1
    lda.w actor_marks,x
endif
    php
    lda.b #$01
    plp
    bmi .L1
    inc a
.L1:
    jsl ActorDoorScriptInterrupt
    ldx.b rules_second
.L2:
    sep #$20
    rts
if !JP
.J1:
    rts
endif
