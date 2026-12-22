; Event orders for the whole party: gathering, holding, showing.

; @routine C1:E9FB EventOrderGather
; WHAT IT DOES: Event order $03: the followers walk onto the led hero's spot.
; HOW: Sets $4E and the state that waits for it, and brings the two heroes who are not led to rest.
; WAITS: no; the wait is a state of the event.
; Entry: nothing. Exit: nothing.
    %at($C1E9FB, $C1E9FB)
EventOrderGather:
    lda.b #$80
    sta.b party_gathering
    sta.b event_state
    rep #$10
    ldx.w #$0000
    cpx.b led_hero
    beq .L1
    jsr.w ObjectBringToRest
.L1:
    ldx.w #$0200
    cpx.b led_hero
    beq .L2
    jsr.w ObjectBringToRest
.L2:
    ldx.w #$0400
    cpx.b led_hero
    beq .L3
    jsr.w ObjectBringToRest
.L3:
    rep #$20
    inc.b event_pointer
    rts

; @routine C1:EA26 EventOrderPartyShow
; WHAT IT DOES: Event orders $04 and $05: turns bit 7 of $0E over in the records of the three heroes.
; HOW: The two orders do the same.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EA26, $C1EA26)
EventOrderPartyShow:
    lda.w object_look_flags
    eor.b #$80
    sta.w object_look_flags
    lda.w girl_look_flags
    eor.b #$80
    sta.w girl_look_flags
    lda.w sprite_child_look_flags
    eor.b #$80
    sta.w sprite_child_look_flags
    rep #$20
    inc.b event_pointer
    rts

; @routine C1:EA43 EventOrderPartyHold
; WHAT IT DOES: Event order $06: the party is held for what the event does.
; HOW: Sets bit 7 of $F1 and stops the heroes. As long as one of them is still busy the order is not
; passed, and is done again in the next frame.
; WAITS: no; it looks once a frame.
; Entry: nothing. Exit: nothing.
    %at($C1EA43, $C1EA43)
EventOrderPartyHold:
    lda.b #$80
    tsb.b hold_marks
    jsl low(PartyHalt)
    bcc EventPassByte
    rts

; @routine C1:EA4E EventOrderPartyFree
; WHAT IT DOES: Event order $07: the party is free again.
; HOW: Clears bit 7 of $F1 and passes the order.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EA4E, $C1EA4E)
EventOrderPartyFree:
    lda.b hold_marks
    and.b #$7F
    sta.b hold_marks

; @routine C1:EA54 EventPassByte
; WHAT IT DOES: Passes an order of one byte and ends the event's turn.
; HOW: Counts the pointer up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EA54, $C1EA54)
EventPassByte:
    rep #$20
    inc.b event_pointer
    rts

; @routine C1:EA59 EventOrderWaitActors
; WHAT IT DOES: Event order $08: waits until every actor has done what the event told him.
; HOW: State $85, which looks at $42 of all records.
; WAITS: no; the wait is a state of the event.
; Entry: nothing. Exit: nothing.
    %at($C1EA59, $C1EA59)
EventOrderWaitActors:
    lda.b #$85
    sta.b event_state
    rep #$20
    inc.b event_pointer
    rts

; @routine C1:EA62 EventOrderActorsAgain
; WHAT IT DOES: Event order $09: looks again who is to be on the map, after flags have changed.
; HOW: Goes through the records behind the heroes from the last down; with bit 7 of $ED set there are
; three of them, else nine.
; WAITS: no.
; Entry: a is not used. Exit: nothing.
    %at($C1EA62, $C1EA62)
EventOrderActorsAgain:
    rep #$10
    ldx.w #$1600
    bit.b map_has_fights
    bpl .L1
    ldx.w #$0A00
.L1:
    stx.b work_a
    jsr.w EventActorAgain
    rep #$20
    lda.b work_a
    sec
    sbc.w #$0200
    tax
    cmp.w #$0600
    bcs .L1
    inc.b event_pointer
    rts

; @routine C1:EA84 EventActorAgain
; WHAT IT DOES: Sets one actor of the map up again unless he is there and rightly so.
; HOW: The record's $34 leads to the flag, and the span of its values, for which the actor is there.
; WAITS: no.
; Entry: x the actor's record. Exit: nothing.
    %at($C1EA84, $C1EA84)
EventActorAgain:
    sep #$20
    lda.w object_state,x
    beq .L1
    ldy.w object_place,x
    jsl low(EventFlagInRange)
    bcs .L2
.L1:
    jsl low(ObjectReplace)
.L2:
    rts
