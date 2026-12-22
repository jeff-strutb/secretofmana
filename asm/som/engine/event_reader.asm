; Events: starting them by number and reading them order by order.

; @routine C1:E753 EventStartFromActor
; WHAT IT DOES: Starts an event, or uses a door, for code that has a direct page of its own.
; HOW: Puts the direct page at 0 for the time and does the work in the common routine.
; WAITS: no.
; Entry: a the number, y handed through. Exit: a and y as the common routine leaves them.
    %at($C1E753, $C1E753)
EventStartFromActor:
    php
    phd
    phb
    rep #$20
    pha
    lda.w #$0000
    tcd
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$20
    pla
    jsr.w EventStart
    plb
    pld
    plp
    rtl

; @routine C1:E76D EventStartFar
; WHAT IT DOES: Starts an event, or uses a door.
; HOW: A far door to the common routine.
; WAITS: no.
; Entry: a the number, y and v handed through. Exit: a, y and v as the common routine leaves them.
    %at($C1E76D, $C1E76D)
EventStartFar:
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    jsr.w EventStart
    plb
    rtl

; @routine C1:E77B EventStart
; WHAT IT DOES: Starts what a number stands for: an event, a door to another map, or a flight.
; HOW: Below $800 an event: its start is looked up in bank C9 or CA, unless one is running. If the state
; is $FF an event calls another, and only the pointer changes; else the player of the led hero is held
; and the hero stands still. From $800 a door: map, place and way of arriving come from the table at
; C8:3000. From $C00 and from $D00 a place out of a table at C6:7A80 or C6:7C80, unless bit 7 of $FF
; tells that a change of maps is on its way. Above $D80 nothing.
; WAITS: no.
; Entry: a the number, y and v handed through. Exit: a, y and v as the last step left them.
    %at($C1E77B, $C1E77B)
EventStart:
    rep #$30
    phx
    cmp.w #$0800
    bcs .L5
    sta.b scratch_a
    lda.b event_state
    and.w #$00FF
    beq .L1
    cmp.w #$00FF
    beq .L1
    brl .L12
.L1:
    lda.b scratch_a
    cmp.w #$0400
    php
    and.w #$03FF
    asl a
    tax
    plp
    bcs .L2
    lda.l event_starts_low,x
    sta.b event_pointer
    sep #$20
    lda.b #$C9
    bra .L3
.L2:
    lda.l event_starts_high,x
    sta.b event_pointer
    sep #$20
    lda.b #$CA
.L3:
    sta.b event_pointer+2
    lda.b event_state
    cmp.b #$01
    lda.b #$01
    sta.b event_state
    bcc .L4
    plx
    rts
.L4:
    brl .L13
.L5:
    cmp.w #$0C00
    bcs .L6
    pha
    jsl low(MapNoteReturnAndKeep)
    rep #$20
    pla
    and.w #$03FF
    sta.w door_number
    asl a
    asl a
    tax
    lda.l doors,x
    and.w #$01FF
    sta.b map_number
    lda.l doors+1,x
    and.w #$00FF
    lsr a
    sta.b map_next_x
    lda.l doors+2,x
    sta.b map_next_y
    sep #$20
    lda.b #$40
    sta.b leave_state
    stz.b map_arrival_kind
    brl .L12
.L6:
    cmp.w #$0D00
    bcs .L8
    bit.b flight_spin
    bmi .L7
    and.w #$00FF
    asl a
    tax
    lda.l flight_places,x
    sta.b scratch_a
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b world_x
    lda.b scratch_b
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b world_y
    stz.b flight_heading
    sep #$20
    lda.b #$04
    sta.b map_arrival_kind
    jsl low(MapNoteReturnFar)
.L7:
    brl .L12
.L8:
    cmp.w #$0D80
    bcs .L10
    bit.b flight_spin
    bmi .L9
    and.w #$007F
    asl a
    asl a
    tax
    lda.l map_change_places,x
    sta.b scratch_a
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b world_x
    lda.b scratch_b
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b world_y
    lda.l map_change_places+2,x
    sta.w flight_goal_x
    jsl low(MapLeaveForFlight)
.L9:
    brl .L12
.L10:
    cmp.w #$0E00
    bcs .L11
    brl .L12
.L11:
    cmp.w #$0F00
    bcs .L12
    brl .L12
.L12:
    rep #$10
    sep #$20
    stz.b pads_pressed
    stz.b pads_pressed+1
    stz.b pads_pressed+2
    plx
    rts
.L13:
    rep #$10
    sep #$20
    stz.b pads_pressed
    stz.b pads_pressed+1
    stz.b pads_pressed+2
    ldx.b led_hero
    ldy.w #$0000
    lda.w object_player,x
    and.b #$07
    beq .L15
    lsr a
    beq .L14
    iny
    lsr a
    beq .L14
    iny
.L14:
    lda.w player_hero_bits,y
    ora.b #$80
    sta.w player_hero_bits,y
.L15:
    lda.b leave_state
    bne .L16
    rep #$20
    lda.w #$0000
    sta.w object_speed_x,x
    sta.w object_rise,x
.L16:
    jsr.w EventHaltHero
    plx
    rts

; @routine C1:E8C7 EventRunFar
; WHAT IT DOES: Gives the running event its turn in this frame.
; HOW: A far door to the routine that follows.
; WAITS: no.
; Entry: y handed through. Exit: nothing.
    %at($C1E8C7, $C1E8C7)
EventRunFar:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    jsr.w EventRun
    plb
    rtl

; @routine C1:E8D3 EventRun
; WHAT IT DOES: The heart of the events: does the next order, or looks whether a wait is over.
; HOW: Rests while the screen fades (bit 0 of $E2), maps change ($FF), $52 is not 0 or bit 2 of $E8 is
; set. A state from $80 on is a wait, with a routine of its own. Else the order's first two bytes are
; put at $0004 and the first one chooses the routine; all from $50 on share the last, the text. An order
; that is done at once comes back here for the next, others end the turn.
; WAITS: no.
; Entry: y handed through. Exit: nothing.
    %at($C1E8D3, $C1E8D3)
EventRun:
    sep #$30
    lda.b screen_effects
    and.b #$01
    ora.b leave_state
    ora.b logo_stage
    beq .L2
.L1:
    rts
.L2:
    lda.b map_arrival_kind
    and.b #$04
    bne .L1
    lda.b event_state
    bpl .L3
    asl a
    tax
    jmp.w (EventWaitTable,x)
.L3:
    rep #$20
    lda.b [event_pointer]
    sta.b scratch_e
    sep #$20
    cmp.b #$50
    bcc .L4
    lda.b #$50
.L4:
    asl a
    tax
    jmp.w (EventOrderTable,x)

; @routine C1:E9C4 EventOrderEnd
; WHAT IT DOES: Event order $00: the event is over.
; HOW: Clears the event's state and the gathering of the party, forgets the presses and lets the three
; players go.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1E9C4, $C1E9C4)
EventOrderEnd:
    stz.b hold_marks
    stz.b event_state
    stz.b party_gathering
    stz.b event_object
    stz.b event_object+1
    stz.b pads_pressed
    stz.b pads_pressed+1
    stz.b pads_pressed+2
    lda.b player_hero_bits
    and.b #$7F
    sta.b player_hero_bits
    lda.b player_hero_bits+1
    and.b #$7F
    sta.b player_hero_bits+1
    lda.b player_hero_bits+2
    and.b #$7F
    sta.b player_hero_bits+2
    rts

; @routine C1:E9E7 EventOrderPause
; WHAT IT DOES: Event order $01: nothing for one frame.
; HOW: Goes on by the one byte and ends the turn.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1E9E7, $C1E9E7)
EventOrderPause:
    rep #$20
    inc.b event_pointer
    rts

; @routine C1:E9EC EventOrderReturn
; WHAT IT DOES: Event order $02: back into the event that called this one.
; HOW: Takes the pointer kept at $D6 and reads on. Only one is kept.
; WAITS: no.
; Entry: y handed through. Exit: nothing.
    %at($C1E9EC, $C1E9EC)
EventOrderReturn:
    lda.b event_return_pointer
    sta.b event_pointer
    lda.b event_return_pointer+1
    sta.b event_pointer+1
    lda.b event_return_pointer+2
    sta.b event_pointer+2
    brl EventRun

; @routine C1:EAF0 EventOrderJump
; WHAT IT DOES: Event orders $10 to $17: goes over to another event.
; HOW: The number is the low three bits of the order and the byte behind it. The state is cleared first,
; so the event starts as a fresh one.
; WAITS: no.
; Entry: y handed through. Exit: nothing.
    %at($C1EAF0, $C1EAF0)
EventOrderJump:
    stz.b event_state
    rep #$20
    lda.b scratch_e
    xba
    and.w #$07FF
    jsr.w EventStart
    sep #$20
    lda.b event_state
    bne .L1
    rts
.L1:
    brl EventRun

; @routine C1:EBF2 EventOrderCall
; WHAT IT DOES: Event orders $20 to $27: does another event and comes back.
; HOW: Keeps the pointer behind the order at $D6, sets the state to $FF for the start routine and hands
; it the number, made as for a jump.
; WAITS: no.
; Entry: y handed through. Exit: nothing.
    %at($C1EBF2, $C1EBF2)
EventOrderCall:
    lda.b event_pointer+2
    sta.b event_return_pointer+2
    lda.b #$FF
    sta.b event_state
    rep #$20
    lda.b event_pointer
    clc
    adc.w #$0002
    sta.b event_return_pointer
    sep #$20
    lda.b scratch_e
    and.b #$07
    xba
    lda.b scratch_f
    jsr.w EventStart
    sep #$20
    lda.b event_state
    bne .L1
    rts
.L1:
    brl EventRun

; @routine C1:EC1A EventOrderWait
; WHAT IT DOES: Event order $28: waits a number of frames, or for a button.
; HOW: With 0 behind the order the state becomes $83 and the presses of the led hero's player are
; forgotten; else $82, with the frames in $4F. If no player leads the hero, a byte at $1CB is cleared
; instead.
; WAITS: no; the wait is a state of the event.
; Entry: a's high byte, the order's second byte, is the index's too. Exit: nothing.
    %at($C1EC1A, $C1EC1A)
EventOrderWait:
    lda.b scratch_f
    bne .L2
    lda.b #$83
    sta.b event_state
    rep #$10
    ldx.b led_hero
    lda.w object_player,x
    dec a
    cmp.b #$03
    bne .L1
    lda.b #$02
.L1:
    sep #$20
    tax
    lda.b #$00
    sta.b pads_pressed,x
    bra .L3
.L2:
    sta.b event_wait_frames
    lda.b #$82
    sta.b event_state
.L3:
    rep #$20
    inc.b event_pointer
    inc.b event_pointer
    rts

; @routine C1:F2E9 EventWaitGather
; WHAT IT DOES: State $80 of an event: waits until the party has gathered.
; HOW: Reads on once $4E is 0.
; WAITS: no; it looks once a frame.
; Entry: y handed through. Exit: nothing.
    %at($C1F2E9, $C1F2E9)
EventWaitGather:
    lda.b party_gathering
    beq .L1
    rts
.L1:
    lda.b #$01
    sta.b event_state
    brl EventRun

; @routine C1:F2F5 EventWaitText
; WHAT IT DOES: State $81 of an event: waits until the text has been read.
; HOW: Once $48 is 0 the event goes on where the text's pointer stands.
; WAITS: no; it looks once a frame.
; Entry: y handed through. Exit: nothing.
    %at($C1F2F5, $C1F2F5)
EventWaitText:
    lda.b event_text_runs
    beq .L1
    rts
.L1:
    lda.w text_pointer
    sta.b event_pointer
    lda.w text_pointer+1
    sta.b event_pointer+1
    lda.w text_pointer+2
    sta.b event_pointer+2
    lda.b #$01
    sta.b event_state
    brl EventRun

; The jump table of EventRun.
    %at($C1E902, $C1E902)
EventWaitTable:
    dw lo16(EventWaitGather)
    dw lo16(EventWaitText)
    dw lo16(EventWaitFrames)
    dw lo16(EventWaitButton)
    dw lo16(EventWaitNothing)
    dw lo16(EventWaitActors)
    dw lo16(EventWaitScroll)
    dw lo16(EventWaitSpare)
    dw lo16(EventWaitSpare)
    dw lo16(EventWaitSpare)
    dw lo16(EventWaitSpare)
    dw lo16(EventWaitSpare)
    dw lo16(EventWaitSpare)
    dw lo16(EventWaitSpare)
    dw lo16(EventWaitSpare)
    dw lo16(EventWaitSpare)

; The jump table of EventRun.
    %at($C1E922, $C1E922)
EventOrderTable:
    dw lo16(EventOrderEnd)
    dw lo16(EventOrderPause)
    dw lo16(EventOrderReturn)
    dw lo16(EventOrderGather)
    dw lo16(EventOrderPartyShow)
    dw lo16(EventOrderPartyShow)
    dw lo16(EventOrderPartyHold)
    dw lo16(EventOrderPartyFree)
    dw lo16(EventOrderWaitActors)
    dw lo16(EventOrderActorsAgain)
    dw lo16(EventOrderMapPiecesAll)
    dw lo16(EventOrderKeepDoor)
    dw lo16(EventOrderForgetDoor)
    dw lo16(EventOrderKeptDoor)
    dw lo16(EventOrderRingSecond)
    dw lo16(EventOrderRingThird)
    dw lo16(EventOrderJump)
    dw lo16(EventOrderJump)
    dw lo16(EventOrderJump)
    dw lo16(EventOrderJump)
    dw lo16(EventOrderJump)
    dw lo16(EventOrderJump)
    dw lo16(EventOrderJump)
    dw lo16(EventOrderJump)
    dw lo16(EventOrderDoor)
    dw lo16(EventOrderDoor)
    dw lo16(EventOrderDoor)
    dw lo16(EventOrderDoor)
    dw lo16(EventOrderPlaceAndEnd)
    dw lo16(EventOrderPlace)
    dw lo16(EventOrderGive)
    dw lo16(EventOrderSpecial)
    dw lo16(EventOrderCall)
    dw lo16(EventOrderCall)
    dw lo16(EventOrderCall)
    dw lo16(EventOrderCall)
    dw lo16(EventOrderCall)
    dw lo16(EventOrderCall)
    dw lo16(EventOrderCall)
    dw lo16(EventOrderCall)
    dw lo16(EventOrderWait)
    dw lo16(EventOrderFlagUp)
    dw lo16(EventOrderFlagDown)
    dw lo16(EventOrderJoin)
    dw lo16(EventOrderLeave)
    dw lo16(EventOrderEffect)
    dw lo16(EventOrderShop)
    dw lo16(EventOrderHeal)
    dw lo16(EventOrderFlagSet)
    dw lo16(EventOrderAnimate)
    dw lo16(EventOrderWalk)
    dw lo16(EventOrderBackColour)
    dw lo16(EventOrderAnimateFree)
    dw lo16(EventOrderShowHealth)
    dw lo16(EventOrderMoney)
    dw lo16(EventOrderMoney)
    dw lo16(EventOrderIfHeroLeads)
    dw lo16(EventOrderSetValue)
    dw lo16(EventOrderSetFrame)
    dw lo16(EventOrderIfPlayer)
    dw lo16(EventOrderIfPlayers)
    dw lo16(EventOrderNothing3D)
    dw lo16(EventOrderNothing3E)
    dw lo16(EventOrderNothing3F)
    dw lo16(EventOrderSound)
    dw lo16(EventOrderMapPiece)
    dw lo16(EventOrderIfFlag)
    dw lo16(EventOrderFlagBits)
    dw lo16(EventOrderNothing44)
    dw lo16(EventOrderNothing45)
    dw lo16(EventOrderNothing46)
    dw lo16(EventOrderNothing47)
    dw lo16(EventOrderTwoFlags)
    dw lo16(EventOrderIfValue)
    dw lo16(EventOrderIfValue)
    dw lo16(EventOrderIfValue)
    dw lo16(EventOrderIfValue)
    dw lo16(EventOrderIfValue)
    dw lo16(EventOrderIfValue)
    dw lo16(EventOrderNothing4F)
    dw lo16(EventOrderText)
