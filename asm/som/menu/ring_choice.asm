; What a press on the ring does: using an item, casting a spell, a setting.

; @routine C0:71A2 RingPress
; WHAT IT DOES: Acts on the press of the button on the ring: in a shop the trade, on the item, magic and
; settings rings what the entry stands for, on the weapon and armour rings the first or the second pick of
; an exchange.
; HOW: An entry whose word at $18A0 has bit 14 set is refused. The first pick is only kept, in $185C (the
; entry) and $185D (whose it is); all else goes through the table at C0:7204 by the ring. The ring also
; goes to $19F0 as the number of the action.
; WAITS: as what it goes on to does.
; Entry: a value that is handed back on some ways. Exit: what was gone on to left; `drop` when the third
; or a later setting was opened, which ends the whole menu at once.
    %at($C071A2, $C071A2)
RingPress:
    sep #$30
    lda.b #$02
    trb.w ring_pick_flags
    lda.b #$F0
    trb.w ring_end_flags
    lda.w ring_menu_kind
    beq .L1
    jmp.w ShopPress
.L1:
    sep #$30
    lda.w ring_entry
    asl a
    tax
    rep #$30
    lda.w ring_entry_marks,x
    and.w #$4000
    bne .L2
    sep #$20
    lda.w ring_kind
    cmp.b #$03
    bcc .L3
    jsl RingSoundAccept
    lda.b #$40
    bit.w ring_pick_flags
    bne .L3
    tsb.w ring_pick_flags
    lda.w ring_entry
    sta.w first_pick
    jsr.w RingPickEntry
    sta.w first_pick_owner
    rts
.L2:
    jmp.w ExchangeRefuseAloud
.L3:
    sep #$30
    stz.w ring_stays_open
    lda.w ring_kind
    cmp.b #$04
    bcs .L4
    sta.w menu_action
.L4:
    asl a
    tax
    rep #$30
    jmp.w (RingPressTable,x)

; @routine C0:7212 RingUseItem
; WHAT IT DOES: Uses the chosen item: asks for whom, does it, and takes one from the pack.
; HOW: The pack's bytes at $CC48 hold the item in the low five bits and how many in the upper three. The
; magic rope and the flammie drum go another way. With no possible target, or when the choice of one is
; called off, nothing is used. The moogle belt and the midge mallet are not used up.
; WAITS: while a target is chosen.
; Entry: a value of which the high byte is handed on, one that may be handed back. Exit: what the last
; routine leaves.
    %at($C07212, $C07212)
RingUseItem:
    sep #$30
    lda.w ring_character
    sta.w menu_action_who
    ldx.w ring_items_entry
    lda.l pack_items,x
    and.b #$1F
    sta.w menu_action_what
    cmp.b #$06
    beq RingUseRopeOrDrum
    cmp.b #$07
    beq RingUseRopeOrDrum
    sep #$30
    lda.b #$00
    sta.w target_kind
    jsl RingListTargets
    beq RingRefuse
    jsl RingChooseTarget
    bne RingCallOff
    jsl RingSoundAccept
    jsr.w RingNoteTarget
    rep #$30
    ldx.w ring_scratch
    lda.b at_pointer,x
    and.w #$0E00
    tax
    lda.w menu_action_what
    jsl StatusDoorEffectOnActor
    sep #$30
    lda.w menu_action_what
    cmp.b #$08
    beq .L1
    cmp.b #$09
    beq .L1
    ldx.w ring_items_entry
    lda.b #$FF
    jsl ItemCountChange
.L1:
    rts

; @routine C0:7271 RingRefuse
; WHAT IT DOES: Refuses a choice, with the sound for it.
; HOW: The sound, then the end that leaves the ring as it was. The other width does the same.
; WAITS: no.
; Entry: nothing. Exit: what the end leaves.
    %at($C07271, $C07271)
RingRefuse:
    jsl RingSoundRefuse

; @routine C0:7275 RingCallOff
; WHAT IT DOES: Ends a choice without anything done.
; HOW: Bit 4 of $1804 says so; the action waiting at $19F0 is emptied and the menu stays open.
; WAITS: no.
; Entry: nothing. Exit: what the emptying leaves.
    %at($C07275, $C07275)
RingCallOff:
    sep #$20
    lda.b #$10
    tsb.w ring_end_flags
    jmp.w RingClearResult

; @routine C0:727F RingUseRopeOrDrum
; WHAT IT DOES: Uses the magic rope or the flammie drum, or says why not here.
; HOW: The place's flags at $011F allow the rope with bit 6 and the drum with bit 7. When not allowed, a
; text is shown, the item's number and 56 on in the pointers at CA:0B82, and the use is refused. When
; allowed, only the sound is made; the action stands at $19F0 already. Any other item is let through too.
; WAITS: while the text is shown.
; Entry: the item in the low byte, the high one is handed back; another value. Exit: what the last routine
; left.
    %at($C0727F, $C0727F)
RingUseRopeOrDrum:
    sep #$30
    ldx.w menu_action_what
    lda.b #$80
    cpx.b #$07
    beq .L1
    lsr a
    cpx.b #$06
    beq .L1
    bra .L2
.L1:
    bit.w place_forbids
    beq .L3
.L2:
    jsl RingSoundAccept
    rts
.L3:
    lda.w menu_action_what
    clc
    adc.b #$38
    asl a
    tax
    rep #$30
    lda.l place_name_pointers,x
    tax
    lda.w #$00CA
    jsl RingRunTextOf
    bra RingRefuse

; @routine C0:72B3 RingCastSpell
; WHAT IT DOES: Casts the chosen spell: checks the magic points and that the character is free to, asks at
; whom, and hands the spell to the game.
; HOW: The spell's number and cost are looked up, and the character's record at $1844 is filled in.
; Without enough points the ring says no and stays. Without any possible target it says no and waits until
; the button is up. When the choice is called off the ring stays.
; WAITS: while a target is chosen; or until the button is let go.
; Entry: a value that is handed back on some ways. Exit: what the last routine leaves.
    %at($C072B3, $C072B3)
RingCastSpell:
    jsl RingRemember
    jsl RingChosenSpell
    sep #$20
    sta.w ring_caption+3
    rep #$30
    jsl RingCheckMagicPoints
    bcs .L1
    jsl RingSoundRefuse
    jmp.w RingClearResult
.L1:
    sep #$20
    sta.w shop_price_code
    stx.w ring_first_place
    jsl RingListTargets
    beq .L2
    jsl RingChooseTarget
    beq .L4
    jmp.w RingCallOff
.L2:
    jsl RingSoundRefuse
.L3:
    rep #$20
    jsr.w RingFrame
    jsr.w RingMove
    lda.w ring_pad
    and.w #$8000
    bne .L3
    jmp.w RingCallOff
.L4:
    jsl RingSoundAccept
    sep #$20
    lda.w ring_character
    sta.w menu_action_what
    jsr.w RingNoteTarget
    jsr.w RingWriteSpellOrder
    rep #$30
    lda.w ring_character
    and.w #$0003
    xba
    asl a
    tax
    jsl StatusDoorPairHit
    rts

; @routine C0:731F RingWriteSpellOrder
; WHAT IT DOES: Writes down for the caster which spell it casts and at whom.
; HOW: The order lies 16 bytes before the part of the character's record at $1844: the spell, at +6 how
; many targets, at +7 the element's place in the ring, from +8 the targets' numbers, one to three for the
; party and four to six for the enemies. For one target its record's address gives the number; for all,
; those of the three at $1812 that are not zero are listed.
; WAITS: no.
; Entry: a value that is handed back for one target. Exit: that, or the last of the three targets.
    %at($C0731F, $C0731F)
RingWriteSpellOrder:
    rep #$30
    lda.w ring_record
    clc
    adc.w #$FFF0
    tax
    sep #$20
    lda.w ring_spell
    sta.l at_pointer,x
    lda.w ring_element
    sta.l at_pointer+7,x
    lda.b #$00
    sta.l at_pointer+8,x
    sta.l at_pointer+9,x
    sta.l at_pointer+10,x
    sta.w ring_scratch_word
    phx
    ldx.w ring_scratch
    lda.b at_pointer+1,x
    plx
    cmp.b #$FF
    beq .L1
    and.b #$0E
    lsr a
    inc a
    sta.l at_pointer+8,x
    lda.b #$01
    sta.l at_pointer+6,x
    rts
.L1:
    ldy.w #$0000
    lda.w target_kind
    bpl .L2
    iny
    iny
    iny
.L2:
    tya
    phx
    inc a
    ldy.w ring_motion
    cpy.w #$0000
    beq .L3
    sta.l at_pointer+8,x
    inc.w ring_scratch_word
    inx
.L3:
    inc a
    ldy.w ring_step
    cpy.w #$0000
    beq .L4
    sta.l at_pointer+8,x
    inc.w ring_scratch_word
    inx
.L4:
    inc a
    ldy.w ring_spin
    cpy.w #$0000
    beq .L5
    sta.l at_pointer+8,x
    inc.w ring_scratch_word
.L5:
    plx
    lda.w ring_scratch_word
    sta.l at_pointer+6,x
    rts

; @routine C0:73AC RingCheckMagicPoints
; WHAT IT DOES: Tests whether the character can cast: it is not busy, and has the magic points.
; HOW: The byte at $60 of its record must be 0 or $40. The points are the girl's at $E386 or the sprite's
; at $E586; the cost is in $1843.
; WAITS: no.
; Entry: nothing. Exit: true in `c` if it can; the points that are left, and where they are kept behind
; $E200.
    %at($C073AC, $C073AC)
RingCheckMagicPoints:
    rep #$30
    lda.w ring_record
    clc
    adc.w #$FEE0
    tax
    sep #$20
    lda.l at_pointer,x
    beq .L1
    cmp.b #$40
    bne .L3
.L1:
    ldx.w #$0186
    lda.w ring_character
    and.b #$01
    bne .L2
    ldx.w #$0386
.L2:
    lda.l girl_state,x
    sec
    sbc.w spell_cost
    bcs .L4
.L3:
    clc
.L4:
    rtl

; @routine C0:73DB RingOpenSetting
; WHAT IT DOES: Opens the chosen setting: the armour rings, the choice of an enemy for the character to go
; for, or one of the screens.
; HOW: Who asks goes to $19FD: the player, the character, the flags. The first entry turns to the ring of
; helmets and keeps to the three armour rings, unless the pack has no armour. The second lets an enemy be
; picked, notes its number at $2C of the character's record and restarts the character. Any other ends the
; menu: the screen's program runs, then the stack goes back to where it stood when the menu was opened and
; the menu returns from there.
; WAITS: while an enemy is chosen, or as the screen's program does.
; Entry: a value that is handed on. Exit: what the last routine leaves; `drop` after a screen, when the
; whole menu has ended and nothing else counts.
    %at($C073DB, $C073DB)
RingOpenSetting:
    sep #$20
    ldx.w #$19FD
    lda.w ring_pad_number
    sta.b at_pointer,x
    lda.w ring_character
    sta.b at_pointer+1,x
    lda.w ring_flags
    sta.b at_pointer+2,x
    lda.b #$C0
    sta.w menu_action
    lda.w ring_settings_entry
    beq .L1
    dec a
    beq .L2
    jsl RingSoundAccept
    pha
    jsl TextDoorReset
    pla
    jsl MenuDoorOpen
    jsl ActorDoorMarkGone
    rep #$20
    lda.w ring_stack
    tcs
    jmp.w RingFarReturn
.L1:
    jsl RingAreBagsEmpty
    beq .L3
    jsl RingSoundAccept
    jsl RingHideSprites
    jsr.w RingClearResult
    sep #$20
    lda.b #$08
    tsb.w ring_pick_flags
    lda.b #$04
    sta.w ring_kind
    rts
.L2:
    sep #$30
    lda.b #$80
    sta.w menu_action
    lda.b #$80
    sta.w target_kind
    jsl RingListTargets
    beq .L3
    jsl RingChooseTarget
    beq .L4
    jmp.w RingCallOff
.L3:
    jmp.w RingRefuse
.L4:
    jsl RingSoundEnemyMarked
    rep #$30
    jsr.w RingNoteTarget
    rep #$10
    sep #$20
    lda.w menu_action_target
    ldx.w ring_record
    sta.l ordered_target,x
    rep #$30
    txa
    and.w #$0600
    tax
    lda.w #$0000
    jsl ActorDoorScriptInterrupt
    lda.w #$01C0
    sta.w menu_action
    rts

; @routine C0:787E RingNoteTarget
; WHAT IT DOES: Notes for the game at whom the choice goes.
; HOW: $1822 points at the choice. A record's address becomes a number from 0 to 7 in $19F3. All targets
; become a bit for each of the three at $1812, with $40 for the enemies.
; Original: for the whole party, the bits (with $20) are put together but $19F3 gets the byte of $1842
; instead.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0787E, $C0787E)
RingNoteTarget:
    rep #$30
    ldx.w ring_scratch
    lda.b at_pointer,x
    cmp.w #$FFFF
    beq .L1
    and.w #$0E00
    xba
    lsr a
    sep #$20
    sta.w menu_action_target
    rep #$20
    rts
.L1:
    sep #$20
    lda.b #$00
    ldx.w ring_motion
    beq .L2
    ora.b #$01
.L2:
    ldx.w ring_step
    beq .L3
    ora.b #$02
.L3:
    ldx.w ring_spin
    beq .L4
    ora.b #$04
.L4:
    ora.b #$20
    tax
    lda.w target_kind
    bpl .L5
    txa
    and.b #$07
    ora.b #$40
.L5:
    sta.w menu_action_target
    rep #$20
    rts

; @routine C0:78C3 ItemCountChange
; WHAT IT DOES: Adds one to an item in the pack or takes one away; the last one gone, the slot closes up.
; HOW: How many there are stands in bits 5 to 7 of the slot's byte at $CC48. An empty slot is overwritten
; by those behind it, up to the twelfth, which becomes free, and the ring's remembered entry goes back by
; one, but not below 0.
; WAITS: no.
; Entry: a number whose bit 7 means one less; the slot. Exit: the new count, in place.
    %at($C078C3, $C078C3)
ItemCountChange:
    php
    sep #$30
    ldy.b #$20
    ora.b #$00
    bpl .L1
    ldy.b #$E0
.L1:
    phy
    lda.l pack_items,x
    tay
    clc
    adc.b 1,s
    and.b #$E0
    sta.b 1,s
    tya
    and.b #$1F
    ora.b 1,s
    sta.l pack_items,x
    and.b #$E0
    bne .L4
.L2:
    cpx.b #$0B
    bcs .L3
    lda.l pack_items+1,x
    sta.l pack_items,x
    inx
    bra .L2
.L3:
    lda.b #$FF
    sta.l pack_items,x
    dec.w ring_items_entry
    bpl .L4
    stz.w ring_items_entry
.L4:
    ply
    plp
    rtl

; The jump table of RingPress.
    %at($C07204, $C07204)
RingPressTable:
    dw lo16(RingUseItem)
    dw lo16(RingCastSpell)
    dw lo16(RingOpenSetting)
    dw lo16(ExchangePressWeapon)
    dw lo16(ExchangeSecondPick)
    dw lo16(ExchangeSecondPick)
    dw lo16(ExchangeSecondPick)
