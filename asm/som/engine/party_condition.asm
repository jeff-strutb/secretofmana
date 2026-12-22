; The three heroes: what state they are in, and putting them at rest.

; @routine C2:AFD0 PartyChangeBackAll
; WHAT IT DOES: Gives back their own looks to all three heroes, where one is due.
; HOW: One after the other.
; WAITS: no.
; Entry: nothing. Exit: a: what the last hero's turn left there.
    %at($C2AFD0, $C2AFD0)
PartyChangeBackAll:
    ldx.w #$0000
    jsr.w PartyChangeBack
    ldx.w #$0200
    jsr.w PartyChangeBack
    ldx.w #$0400
    jsr.w PartyChangeBack
    rtl

; @routine C2:AFE3 PartyChangeBack
; WHAT IT DOES: Takes the ailment of bit 2 of $E191 off a hero and loads its look again.
; HOW: Only a hero in play who has none of the ailments $C1 there. While an effect is on it the look is left
; to that. What it was doing is broken off, unless that is $20, and $FF in $E030 makes the animation
; start anew.
; WAITS: no.
; Entry: the hero's record. Exit: a: the last byte looked at, or what the loading left there.
    %at($C2AFE3, $C2AFE3)
PartyChangeBack:
    sep #$20
    lda.w object_state,x
    beq .L1
    bmi .L1
    lda.w actor_condition_now+1,x
    bit.b #$C1
    beq .L2
.L1:
    rts
.L2:
    bit.b #$04
    beq .L1
    eor.b #$04
    sta.w actor_condition_now+1,x
    lda.w object_effect,x
    bne .L1
    lda.w object_deed,x
    beq .L3
    cmp.b #$20
    beq .L3
    stz.w object_deed,x
    stz.w object_animation,x
.L3:
    lda.b #$FF
    sta.l object_animated,x
    phx
    jsl low(ObjectLoadLookFar)
    plx
    rts

; @routine C2:B01E PartyClearCharge
; WHAT IT DOES: Takes away an actor's charge and what it was about to do; for a hero the figure of the
; recharge gauge is set back too.
; HOW: The figure has 16 bytes a hero at $0A50. It is left alone while the weapon still recharges.
; The last two words overlap by a byte.
; WAITS: no.
; Entry: a register to keep the high byte of, the actor's record. Exit: that high byte, or 0 if the figure
; was set back.
    %at($C2B01E, $C2B01E)
PartyClearCharge:
    stz.w object_charges_alone,x
    stz.w hero_charge_step,x
    stz.w hero_charge_level,x
    stz.w actor_charge,x
    cpx.w #$0600
    bcs .L1
    lda.w object_recharge,x
    bne .L1
    rep #$20
    txa
    xba
    asl a
    asl a
    asl a
    phy
    tay
    lda.w #$2817
    sta.w recharge_tiles+6,y
    lda.w #$0000
    sta.w recharge_tiles,y
    sta.w recharge_tiles+2,y
    sta.w recharge_tiles+3,y
    ply
    sep #$20
.L1:
    rtl

; @routine C2:B053 PartyHalt
; WHAT IT DOES: Stops the three heroes, unless an effect is still on one of them.
; HOW: Looks at the heroes in play, the last first. If none is under an effect, all speeds are cleared
; and so is $E01D of each.
; WAITS: no.
; Entry: nothing. Exit: carry set if an effect is on and nothing was done.
    %at($C2B053, $C2B053)
PartyHalt:
    rep #$10
    ldx.w #$0400
.L1:
    sep #$20
    lda.w object_state,x
    beq .L2
    bmi .L2
    lda.w object_effect,x
    bne .L3
.L2:
    rep #$20
    txa
    sec
    sbc.w #$0200
    tax
    bpl .L1
    stz.w object_speed_x
    stz.w girl_speed_x
    stz.w sprite_child_speed_x
    stz.w object_rise
    stz.w girl_rise
    stz.w sprite_child_rise
    sep #$20
    stz.w hero_buttons
    stz.w girl_buttons
    stz.w sprite_child_buttons
    clc
    rtl
.L3:
    sec
    rtl

; @routine C2:B59D PartyCanLeadAlone
; WHAT IT DOES: Tells whether a hero is free to be led: in play, well enough, and nobody leads it yet.
; HOW: The number of the hero, 0, 2 or 4, is the high byte of its record's offset. None of $C1 of $E191 and
; none of $60 of $E190 may be set, and $E02C and $E08C must both be zero. The x register the original
; saves goes through both ends as a parameter; nothing comes of it.
; WAITS: no.
; Entry: twice the hero's number. Exit: carry clear if it is free.
    %at($C2B59D, $C2B59D)
PartyCanLeadAlone:
    phx
    xba
    lda.b #$00
    rep #$10
    tax
    lda.w object_state,x
    beq PartyCannotLead
    bmi PartyCannotLead
    lda.w actor_condition_now+1,x
    and.b #$C1
    bne PartyCannotLead
    lda.w actor_condition_now,x
    and.b #$60
    bne PartyCannotLead
    lda.w object_player,x
    ora.w object_player_waits,x
    bne PartyCannotLead
    clc
    bra PartyCanLeadEnd

; @routine C2:B5C4 PartyCannotLead
; WHAT IT DOES: The end of the two questions when the answer is no.
; HOW: Sets the carry flag and goes on into the common end.
; WAITS: no.
; Entry: the saved x register. Exit: carry set.
    %at($C2B5C4, $C2B5C4)
PartyCannotLead:
    sec

; @routine C2:B5C5 PartyCanLeadEnd
; WHAT IT DOES: The common end of the two questions.
; HOW: Puts the saved x register back, which the C does not need.
; WAITS: no.
; Entry: the saved x register. Exit: nothing.
    %at($C2B5C5, $C2B5C5)
PartyCanLeadEnd:
    sep #$10
    plx
    rtl

; @routine C2:B5C9 PartyCanLeadAiling
; WHAT IT DOES: The same question with less asked: in play, nobody leads it, and only bit 7 of $E191 counts.
; HOW: As PartyCanLeadAlone.
; WAITS: no.
; Entry: twice the hero's number. Exit: carry clear if it is free, the number in the high byte of a.
    %at($C2B5C9, $C2B5C9)
PartyCanLeadAiling:
    phx
    xba
    lda.b #$00
    rep #$10
    tax
    lda.w object_state,x
    beq PartyCannotLead
    bmi PartyCannotLead
    lda.w object_player,x
    ora.w object_player_waits,x
    bne PartyCannotLead
    lda.w actor_condition_now+1,x
    bmi PartyCannotLead
    clc
    bra PartyCanLeadEnd
