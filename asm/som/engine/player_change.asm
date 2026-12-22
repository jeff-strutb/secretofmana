; Which hero each player leads: changing him, joining the game and leaving it.

; @routine C0:BCF3 HeroChangeForPlayer
; WHAT IT DOES: Gives a player the next hero whom nobody leads.
; HOW: Tries the other two in turn, from the one after his own. The candidates and
; his own hero are kept at $00, $02 and $04 as record offsets.
; WAITS: for the vertical blank when a hero was changed and the status line is shown.
; Entry: y the player, 0 to 2. Exit: nothing.
    %at($C0BCF3, $C0BCF3)
HeroChangeForPlayer:
    sep #$20
    rep #$10
    stz.b scratch_a
    stz.b scratch_c
    stz.b scratch_e
    phb
    lda.b #$7E
    pha
    plb
    lda.w player_hero_bits,y
    lsr a
    bcs .L2
    lsr a
    bcs .L1
    lda.b #$00
    sta.b scratch_b
    lda.b #$02
    sta.b scratch_d
    lda.b #$04
    bra .L3
.L1:
    lda.b #$04
    sta.b scratch_b
    lda.b #$00
    sta.b scratch_d
    lda.b #$02
    bra .L3
.L2:
    lda.b #$02
    sta.b scratch_b
    lda.b #$04
    sta.b scratch_d
    lda.b #$00
.L3:
    sta.b scratch_f
    ldx.b scratch_a
    jsr.w HeroTakeOver
    bcs .L4
    ldx.b scratch_c
    jsr.w HeroTakeOver
.L4:
    plb
    rts

; @routine C0:BD3D HeroTakeOver
; WHAT IT DOES: Lets a player lead another hero, if that one is free and well.
; HOW: The hero must be in play, without the ailments that take him out of hand,
; and led by nobody. The player's bit and the hero's mark are changed, the old
; hero is let go, and unless he was marked at $E08C his own action is started
; anew. Then the marks in the status line are written.
; WAITS: for the vertical blank when the status line is shown.
; Entry: x the new hero's record, y the player, the old hero's record in $04.
; Exit: carry set when it was done, y the player, or what starting the action left.
    %at($C0BD3D, $C0BD3D)
HeroTakeOver:
    lda.w object_state,x
    beq .L4
    bmi .L4
    rep #$20
    lda.w actor_condition_now,x
    and.w #$C160
    sep #$20
    bne .L4
    lda.w object_player,x
    ora.w object_player_waits,x
    bne .L4
    stx.b scratch_a
    lda.b scratch_b
    bne .L1
    inc a
.L1:
    sta.w player_hero_bits,y
    tya
    inc a
    cmp.b #$03
    bne .L2
    lda.b #$04
.L2:
    sta.w object_player,x
    lda.b #$00
    sta.w object_slant,x
    ldx.b scratch_e
    stz.w object_player,x
    lda.w object_player_waits,x
    stz.w object_player_waits,x
    bne .L3
    jsr.w HeroStartOwnAction
    sep #$20
.L3:
    phb
    lda.b #$00
    pha
    plb
    jsr.w HeroShowPlayers
    plb
    sec
    rts
.L4:
    clc
    rts

; @routine C0:BD91 HeroLetGoFirst
; WHAT IT DOES: Lets the first hero go by himself again.
; HOW: Names his record.
; WAITS: no.
; Entry: a its high byte only handed on. Exit: a and y as starting his action
; leaves them.
    %at($C0BD91, $C0BD91)
HeroLetGoFirst:
    rep #$10
    ldx.w #$0000
    bra HeroLetGo

; @routine C0:BD98 HeroLetGoSecond
; WHAT IT DOES: Lets the second hero go by himself again.
; HOW: Names his record.
; WAITS: no.
; Entry: a its high byte only handed on. Exit: a and y as starting his action
; leaves them.
    %at($C0BD98, $C0BD98)
HeroLetGoSecond:
    rep #$10
    ldx.w #$0200
    bra HeroLetGo

; @routine C0:BD9F HeroLetGoThird
; WHAT IT DOES: Lets the third hero go by himself again.
; HOW: Names his record.
; WAITS: no.
; Entry: a its high byte only handed on. Exit: a and y as starting his action
; leaves them.
    %at($C0BD9F, $C0BD9F)
HeroLetGoThird:
    rep #$10
    ldx.w #$0400

; @routine C0:BDA4 HeroLetGo
; WHAT IT DOES: Takes a hero from his player and starts his own action.
; HOW: Clears the player's mark and the one that waits for him to be well again.
; WAITS: no.
; Entry: x the hero's record, a its high byte only handed on. Exit: a and y as
; starting his action leaves them.
    %at($C0BDA4, $C0BDA4)
HeroLetGo:
    sep #$20
    lda.b #$00
    sta.l object_player,x
    sta.l object_player_waits,x

; @routine C0:BDB0 HeroStartOwnAction
; WHAT IT DOES: Starts what a hero does when nobody leads him.
; HOW: The number at $E180 of his record goes to the program that runs the actors.
; WAITS: no.
; Entry: x the hero's record, a its high byte only handed on. Exit: a and y as the
; call leaves them.
    %at($C0BDB0, $C0BDB0)
HeroStartOwnAction:
    sep #$20
    lda.l object_body_kind,x
    jsl ActorDoorScriptStart
    rts

; @routine C0:BDBB PartyJoinOrLeaveFar
; WHAT IT DOES: Lets a player join or leave, for code in other banks.
; HOW: A near call with the data bank set to 0.
; WAITS: as the near routine.
; Entry: as the near routine. Exit: as the near routine.
    %at($C0BDBB, $C0BDBB)
PartyJoinOrLeaveFar:
    phb
    lda.b #$00
    pha
    plb
    jsr.w PartyJoinOrLeave
    plb
    rtl

; @routine C0:BDC5 PartyJoinOrLeave
; WHAT IT DOES: The start button of one player: he joins the game, or leaves it.
; HOW: Nothing while bit 7 of his byte at $D9 is set.
; WAITS: for the vertical blank when the status line is shown.
; Entry: x the player, 0 to 2; a (its high byte), y and overflow only handed on.
; Exit: a (its high byte), y and overflow as the last step left them.
    %at($C0BDC5, $C0BDC5)
PartyJoinOrLeave:
    lda.b player_hero_bits,x
    bpl PartyJoinOrLeaveAndShow

; @routine C0:BDC9 PartyJoinRefused
; WHAT IT DOES: Nothing: the way out when a player can not join or leave.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0BDC9, $C0BDC9)
PartyJoinRefused:
    rts

; @routine C0:BDCA PartyJoinOrLeaveAndShow
; WHAT IT DOES: Lets a player join or leave and writes the marks in the status line.
; HOW: Two calls.
; WAITS: for the vertical blank when the status line is shown.
; Entry: a the player's byte at $D9, x the player, z set when that byte is 0; y and
; overflow only handed on. Exit: a (its high byte), y and overflow as the calls
; leave them.
    %at($C0BDCA, $C0BDCA)
PartyJoinOrLeaveAndShow:
    jsr.w PartyJoinOrLeaveStep
    brl HeroShowPlayers

; @routine C0:BDD0 PartyJoinOrLeaveStep
; WHAT IT DOES: Lets a player leave the game when he leads a hero and somebody else
; plays too, or join it when a hero is free.
; HOW: Leaving: a hero who is busy ($E01C, $E060) can not be left. Here is an
; original bug: for the third hero the record looked at is the one at $E800, which
; is none of a hero, so he is as a rule not held back. The last player can not
; leave. Joining: the first hero who is free and well is taken, else the first one
; who is free; one with certain ailments is only marked at $E08C and waits.
; WAITS: no.
; Entry: a the player's byte at $D9, x the player, z set when it is 0; y only handed
; on. Exit: a (its high byte) and y as the last step left them.
    %at($C0BDD0, $C0BDD0)
PartyJoinOrLeaveStep:
    beq .L2
    stx.b scratch_a
    dec a
    cmp.b #$03
    bne .L1
    lda.b #$04
.L1:
    asl a
    xba
    lda.b #$00
    rep #$10
    tax
    lda.l object_deed,x
    ora.l object_effect,x
    sep #$10
    bne PartyJoinRefused
    ldx.b scratch_a
.L2:
    ldy.b player_hero_bits,x
    beq .L8
    cpx.b #$00
    beq .L4
    cpx.b #$01
    beq .L3
    lda.b player_hero_bits
    bne .L5
    lda.b player_hero_bits+1
    bne .L5
    beq PartyJoinRefused
.L3:
    lda.b player_hero_bits
    bne .L5
    lda.b player_hero_bits+2
    bne .L5
    beq PartyJoinRefused
.L4:
    lda.b player_hero_bits+1
    bne .L5
    lda.b player_hero_bits+2
    beq PartyJoinRefused
.L5:
    stz.b player_hero_bits,x
    tya
    ldy.b #$00
    lsr a
    bcs .L7
    lsr a
    bcs .L6
    brl HeroLetGoThird
.L6:
    brl HeroLetGoSecond
.L7:
    brl HeroLetGoFirst
.L8:
    txa
    inc a
    cmp.b #$03
    bne .L9
    lda.b #$04
.L9:
    sta.b scratch_a
    phb
    lda.b #$7E
    pha
    plb
    lda.b #$00
    jsl low(PartyCanLeadAlone)
    bcc .L12
    lda.b #$02
    jsl low(PartyCanLeadAlone)
    bcc .L11
    lda.b #$04
    jsl low(PartyCanLeadAlone)
    bcc .L10
    lda.b #$00
    jsl low(PartyCanLeadAiling)
    bcc .L12
    lda.b #$02
    jsl low(PartyCanLeadAiling)
    bcc .L11
    lda.b #$04
    jsl low(PartyCanLeadAiling)
    bcc .L10
    plb
    rts
.L10:
    lda.b #$04
    bra .L13
.L11:
    lda.b #$02
    bra .L13
.L12:
    lda.b #$01
.L13:
    sta.b player_hero_bits,x
    cmp.b #$01
    bne .L14
    lda.b #$00
.L14:
    stz.b pads_pressed,x
    xba
    phx
    lda.b #$00
    rep #$10
    tax
    lda.w actor_condition_now+1,x
    and.b #$41
    bne .L15
    lda.w actor_condition_now,x
    and.b #$60
    bne .L15
    lda.b scratch_a
    sta.w object_player,x
    stz.w object_slant,x
    bra .L16
.L15:
    lda.b scratch_a
    sta.w object_player_waits,x
.L16:
    sep #$10
    plx
    plb
    rts

; @routine C0:BF38 HeroShowPlayers
; WHAT IT DOES: Writes for each hero in the status line which player leads him.
; HOW: Nothing while $CF00 is 0. Waits until the interrupt has taken bit 1 of $EC
; and then writes to video memory. The high byte of the place is only set for the
; first of the three; if the first lay in the first $21 words of its page, the
; others would come out a page too low.
; WAITS: for the vertical blank, when $CF00 is set.
; Entry: a its high byte and overflow only handed on. Exit: both as the last step
; left them.
    %at($C0BF38, $C0BF38)
HeroShowPlayers:
    sep #$20
    lda.l event_flags
    bne .L1
    rts
.L1:
    rep #$10
    lda.b #$02
    sta.b blank_wanted
.L2:
    bit.b blank_wanted
    bne .L2
    stz.w VMAIN
    lda.b #$5B
    xba
    lda.w status_line_place
    beq .L3
    ldx.w #$0000
    jsr.w HeroShowPlayer
.L3:
    lda.w recharge_tiles+21
    beq .L4
    ldx.w #$0200
    jsr.w HeroShowPlayer
.L4:
    lda.w recharge_tiles+37
    beq .L5
    ldx.w #$0400
    jsr.w HeroShowPlayer
.L5:
    rts

; @routine C0:BF73 HeroShowPlayer
; WHAT IT DOES: Writes the mark of the player who leads a hero.
; HOW: The place is a row and a column before the hero's hit points. Tiles $21 to
; $23 are the three players, $16 is the frame's own. A hero who waits for his
; player at $E08C has the mark too.
; WAITS: no; the caller has waited for the blank.
; Entry: a the place of the hit points in video memory, x the hero's record. Exit:
; a the high byte of the place, overflow from the subtraction.
    %at($C0BF73, $C0BF73)
HeroShowPlayer:
    rep #$20
    sec
    sbc.w #$0021
    sta.w VMADDL
    sep #$20
    lda.l object_player,x
    bne .L1
    lda.l object_player_waits,x
    beq .L4
.L1:
    lsr a
    bcs .L2
    lsr a
    bcs .L3
    lda.b #$23
    bra .L5
.L2:
    lda.b #$21
    bra .L5
.L3:
    lda.b #$22
    bra .L5
.L4:
    lda.b #$16
.L5:
    sta.w VMDATAL
    rts
