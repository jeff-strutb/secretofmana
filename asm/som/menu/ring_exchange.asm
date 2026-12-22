; Weapons and armour on the ring: two picks change who has what.

; @routine C0:747F ExchangePressWeapon
; WHAT IT DOES: Acts on the second pick on the weapon ring.
; HOW: The sound, and 2 as the number of the action, which the game hears of as soon as the exchange is
; done.
; WAITS: as the exchange does.
; Entry: nothing. Exit: what the exchange leaves.
    %at($C0747F, $C0747F)
ExchangePressWeapon:
    jsl RingSoundAccept
    sep #$20
    lda.b #$02
    sta.w menu_action

; @routine C0:748A ExchangeSecondPick
; WHAT IT DOES: Decides from the two picks what is to be done: put on, take off, swap or throw away.
; HOW: The ring's kind gives its part of the pack, the place in the character's record, and what stands
; for nothing worn. Each pick is sorted into the bin, nobody's, the character's own or another's; the two
; together are the index into the table at C0:74E4.
; WAITS: as what it goes on to does.
; Entry: nothing. Exit: what the last routine leaves.
    %at($C0748A, $C0748A)
ExchangeSecondPick:
    jsl RingGearPlaces
    rep #$30
    stx.w ring_place_x
    sty.w ring_place_y
    sta.w ring_opener_record
    phy
    lda.w ring_character
    and.w #$0003
    xba
    asl a
    clc
    adc.w #$E180
    clc
    adc.b 1,s
    sta.w ring_worn_place
    pla
    stx.w ring_scratch_word
    lda.w ring_entry
    jsr.w ExchangeFindSlot
    sep #$30
    lda.w first_pick_owner
    jsr.w ExchangeSortOwner
    pha
    jsr.w RingPickEntry
    jsr.w ExchangeSortOwner
    asl a
    asl a
    clc
    adc.b 1,s
    ply
    asl a
    tax
    rep #$30
    jmp.w (ExchangePicksTable,x)

; @routine C0:74D2 ExchangeSortOwner
; WHAT IT DOES: Sorts a pick by whose it is.
; HOW: The bin ($FE) gives 0, nobody's ($FF) 1, the character's own 2, another's 3.
; WAITS: no.
; Entry: the owner's number, $FE or $FF. Exit: 0 to 3.
    %at($C074D2, $C074D2)
ExchangeSortOwner:
    sep #$30
    tay
    bit.b #$80
    bne .L1
    lda.b #$00
    cpy.w ring_character
    beq .L1
    inc a
.L1:
    inc a
    inc a
    rts

; @routine C0:7504 ExchangeBothLoose
; WHAT IT DOES: Two picks of things nobody wears: the same one twice puts it on, two different ones only
; make the second the first pick.
; HOW: The blinking goes over to the new entry.
; WAITS: as the putting on does.
; Entry: nothing. Exit: what the last routine leaves.
    %at($C07504, $C07504)
ExchangeBothLoose:
    sep #$20
    lda.w ring_entry
    cmp.w first_pick
    beq ExchangePutOn
    sta.w first_pick
    jsr.w RingStopBlinking
    jsr.w RingPickEntry
    sep #$20
    sta.w first_pick_owner
    jmp.w RingCallOff

; @routine C0:751F ExchangePutOnFirst
; WHAT IT DOES: Puts on what was picked first; the second pick was what the character wears.
; HOW: Finds the first pick's slot in the pack and goes on as for the second.
; WAITS: as the putting on does.
; Entry: nothing. Exit: what the last routine leaves.
    %at($C0751F, $C0751F)
ExchangePutOnFirst:
    rep #$30
    lda.w first_pick
    jsr.w ExchangeFindSlot

; @routine C0:7527 ExchangePutOn
; WHAT IT DOES: Puts on the thing in the slot at $182C, if the character may wear it.
; HOW: What was worn before loses its mark in the pack, the new thing gets the character's, in the upper
; two bits of its byte; its code is written into the character's record.
; WAITS: as the end of the exchange does.
; Entry: nothing. Exit: what the last routine leaves.
    %at($C07527, $C07527)
ExchangePutOn:
    rep #$30
    ldx.w ring_first_place
    lda.l names_and_pack,x
    and.w #$003F
    ldy.w ring_character
    jsl GearMayWear
    beq ExchangeRefuse
    rep #$30
    lda.w ring_character
    jsr.w ExchangeUnmarkWorn
    sep #$20
    pha
    ldx.w ring_first_place
    lda.l names_and_pack,x
    ora.b 1,s
    sta.l names_and_pack,x
    jsl RingThingNumber
    ldx.w ring_worn_place
    jsr.w GearWriteWorn
    pla
    bra ExchangeWeaponValues

; @routine C0:7561 ExchangeThrowAwayWorn
; WHAT IT DOES: Throws away what the character wears.
; HOW: Nothing happens if it may not be parted with. The thing leaves the pack and then the record.
; WAITS: as the end of the exchange does.
; Entry: a value that is handed back on one way. Exit: what the last routine leaves.
    %at($C07561, $C07561)
ExchangeThrowAwayWorn:
    rep #$30
    ldx.w ring_worn_place
    jsr.w GearReadWorn
    jsr.w GearIsFixed
    bne ExchangeRefuse
    jsr.w ExchangeThrowAway

; @routine C0:7571 ExchangeTakeOff
; WHAT IT DOES: Takes off what the character wears. A weapon cannot be taken off.
; HOW: The mark in the pack goes, and the record gets the code that stands for nothing on this ring.
; WAITS: as the end of the exchange does.
; Entry: a value of which the high byte is handed on, one that may be handed back. Exit: what the last
; routine leaves.
    %at($C07571, $C07571)
ExchangeTakeOff:
    sep #$20
    lda.w ring_kind
    cmp.b #$03
    beq ExchangeRefuse
    lda.w ring_character
    jsr.w ExchangeUnmarkWorn
    ldx.w ring_worn_place
    lda.w ring_opener_record
    jsr.w GearWriteWorn

; @routine C0:7589 ExchangeDoneQuietly
; WHAT IT DOES: Ends a throwing away or a taking off.
; HOW: As any exchange, but neither a first pick nor a change is left noted.
; WAITS: as the end of the exchange does.
; Entry: nothing. Exit: what the end leaves.
    %at($C07589, $C07589)
ExchangeDoneQuietly:
    jsr.w ExchangeFinish
    sep #$20
    lda.b #$42
    trb.w ring_pick_flags
    rts

; @routine C0:7594 ExchangeRefuseAloud
; WHAT IT DOES: Refuses a pick, with the sound for it.
; HOW: The sound, then the refusal.
; WAITS: no.
; Entry: nothing. Exit: what the refusal leaves.
    %at($C07594, $C07594)
ExchangeRefuseAloud:
    jsl RingSoundRefuse

; @routine C0:7598 ExchangeRefuse
; WHAT IT DOES: Refuses an exchange; nothing changes hands.
; HOW: No entry blinks any more, and the waiting action is emptied.
; WAITS: no.
; Entry: nothing. Exit: what the emptying leaves.
    %at($C07598, $C07598)
ExchangeRefuse:
    jsr.w RingStopBlinking
    jmp.w ExchangeEmptyAction

; @routine C0:759E ExchangeWeaponValues
; WHAT IT DOES: After something was put on: if it is a weapon, the character's record gets its values.
; HOW: The action number at $19F0 tells: on the armour rings it is empty (bit 7).
; WAITS: as the end of the exchange does.
; Entry: the place in the record. Exit: what the end leaves.
    %at($C0759E, $C0759E)
ExchangeWeaponValues:
    lda.w menu_action
    bmi ExchangeFinish
    lda.w ring_character
    sta.w menu_action_who
    jsr.w ExchangeWeaponLook
    bra ExchangeFinish

; @routine C0:75AE ExchangeThrowAway
; WHAT IT DOES: Throws a thing out of the pack.
; HOW: One of the two picks was the bin; the other one's slot is closed up by those behind it. Nothing
; happens if what the character wears on this ring may not be parted with. Where the second pick was the
; bin, finding the first one's slot has left the index registers at 16 bits, and the closing up counts and
; compares with words.
; WAITS: as the end of the exchange does.
; Entry: a value that is handed back on one way. Exit: what the last routine leaves.
    %at($C075AE, $C075AE)
ExchangeThrowAway:
    rep #$30
    ldx.w ring_worn_place
    jsr.w GearReadWorn
    jsr.w GearIsFixed
    bne ExchangeRefuse
    sep #$20
    lda.w ring_entry
    jsr.w ExchangeFindSlot
    jsr.w RingPickEntry
    cmp.b #$FE
    bne .L1
    lda.w first_pick
    jsr.w ExchangeFindSlot
.L1:
    ldx.w ring_first_place
    rep #$20
    lda.w ring_place_x
    clc
    adc.w #$000B
    sta.w swap_second_record
    jsr.w PackCloseUp
    bra ExchangeDoneQuietly

; @routine C0:75E4 ExchangeFinish
; WHAT IT DOES: After a change of one character's gear: works out its strength anew, shows the ring as it
; is now, and tells the game.
; HOW: The character's bit goes to $19F2.
; WAITS: for a frame.
; Entry: nothing. Exit: what the last routine leaves.
    %at($C075E4, $C075E4)
ExchangeFinish:
    rep #$30
    lda.w ring_character
    asl a
    xba
    and.w #$FF00
    tax
    jsr.w GearWorkOutAgain
    jsr.w ExchangeShowRing
    sep #$20
    lda.w ring_character
    asl a
    bne .L1
    inc a
.L1:
    sta.w menu_action_who

; @routine C0:7601 ExchangeTellGame
; WHAT IT DOES: Leaves a change of weapons waiting for the game, and empties any other action.
; HOW: Action 2 at $19F0 is the change of weapons.
; WAITS: no.
; Entry: a value of which the high byte is handed back. Exit: that, or what the emptying leaves.
    %at($C07601, $C07601)
ExchangeTellGame:
    sep #$20
    lda.w menu_action
    cmp.b #$02
    beq ExchangeForgetPick

; @routine C0:760A ExchangeEmptyAction
; WHAT IT DOES: Empties the waiting action and gets ready for a new first pick.
; HOW: The two one after the other.
; WAITS: no.
; Entry: nothing. Exit: what the emptying leaves.
    %at($C0760A, $C0760A)
ExchangeEmptyAction:
    jsr.w RingClearResult

; @routine C0:760D ExchangeForgetPick
; WHAT IT DOES: Forgets the first pick, and notes that the ring stays where it is.
; HOW: Bit 6 of $1803 off, bit 1 on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0760D, $C0760D)
ExchangeForgetPick:
    sep #$20
    lda.b #$40
    trb.w ring_pick_flags
    lda.b #$02
    tsb.w ring_pick_flags
    rts

; @routine C0:761A ExchangeShowRing
; WHAT IT DOES: Shows the ring as it is after an exchange.
; HOW: No entry blinks, the list is made anew, and the ring drawn once with its text.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: what the drawing leaves.
    %at($C0761A, $C0761A)
ExchangeShowRing:
    sep #$20
    lda.b #$04
    tsb.w ring_flags
    lda.b #$02
    tsb.w ring_pick_flags
    jsr.w RingStopBlinking
    jsr.w RingClearRecords
    jsr.w RingListAgain
    jsr.w RingWaitFrame
    jmp.w RingMove

; @routine C0:7635 ExchangeFindSlot
; WHAT IT DOES: Finds the slot of the pack that an entry of the ring stands for.
; HOW: The entry is counted from where the ring was turned when it opened ($182E). The weapon ring leaves
; out the free slots, so they are passed over in the pack; the armour rings show theirs in order, with the
; bin between the last and the first. The slot goes to $182C.
; WAITS: no.
; Entry: the entry in the low byte. Exit: the slot.
    %at($C07635, $C07635)
ExchangeFindSlot:
    sep #$20
    rep #$10
    phx
    clc
    adc.w ring_turned
    tax
    cmp.w ring_count
    bcc .L1
    sec
    sbc.w ring_count
    tax
    lda.w ring_kind
    cmp.b #$04
    bcc .L1
    inx
.L1:
    lda.w ring_kind
    cmp.b #$03
    bne .L3
    phx
    sep #$10
    txy
    rep #$10
    ldx.w ring_place_x
.L2:
    lda.l names_and_pack,x
    inx
    cmp.b #$FF
    beq .L2
    dey
    bpl .L2
    dex
    rep #$20
    txa
    sec
    sbc.w ring_scratch_word
    sta.b 1,s
    sep #$20
    plx
    bra .L4
.L3:
    cmp.b #$04
    bcc .L4
    txa
    inc a
    cmp.w ring_count
    bne .L4
    ldx.w #$0000
.L4:
    txa
    rep #$30
    and.w #$00FF
    clc
    adc.w ring_scratch_word
    sta.w ring_first_place
    plx
    rts

; @routine C0:7699 ExchangeWeaponLook
; WHAT IT DOES: After a change of weapons, gives the character's record a byte out of the weapons' data
; and starts its two counters at 0.
; HOW: The data are 12 bytes for each weapon at D0:1000. The byte goes behind the weapon's code; the
; counters are at $15 and $1D of that part of the record.
; Original: twelve times the code is worked out, but the four times that was put aside for the sum is
; pulled back over it, so the byte comes from four times the code: a weapon's own first byte only for code
; 0, else one of another weapon's.
; WAITS: no.
; Entry: the weapon's place in the record. Exit: nothing.
    %at($C07699, $C07699)
ExchangeWeaponLook:
    jsr.w GearReadWorn
    rep #$30
    asl a
    asl a
    pha
    asl a
    clc
    adc.b 1,s
    pla
    phx
    tax
    sep #$20
    lda.l kind_look_table,x
    plx
    sta.l at_pointer+1,x
    rep #$30
    txa
    and.w #$FF80
    tax
    sep #$20
    lda.b #$00
    sta.l at_pointer+21,x
    sta.l at_pointer+29,x
    rts

; @routine C0:76C7 ExchangeFindWorn
; WHAT IT DOES: Finds the slot of what a character wears, for this ring; the mark is taken off if $1820 is
; set.
; HOW: Goes on into the search.
; WAITS: no.
; Entry: the character. Exit: the slot.
    %at($C076C7, $C076C7)
ExchangeFindWorn:
    php
    sep #$30
    bra ExchangeSearchWorn

; @routine C0:76CC ExchangeUnmarkWorn
; WHAT IT DOES: Takes a character's mark off what it wears, for this ring.
; HOW: Sets $1820 for the search, so that it clears what it finds.
; WAITS: no.
; Entry: the character. Exit: the character's mark.
    %at($C076CC, $C076CC)
ExchangeUnmarkWorn:
    php
    sep #$30
    stz.w ring_scratch_word
    inc.w ring_scratch_word

; @routine C0:76D5 ExchangeSearchWorn
; WHAT IT DOES: Searches the ring's part of the pack for the thing that bears a character's mark.
; HOW: The mark is the character's number and one in bits 6 and 7. The weapons have eight slots, each kind
; of armour eleven. With $1820 set, the mark is cleared.
; WAITS: no.
; Entry: the character in the low byte. Exit: the mark; the slot, or the one behind the last if there is
; none.
    %at($C076D5, $C076D5)
ExchangeSearchWorn:
    inc a
    rep #$20
    xba
    lsr a
    lsr a
    and.w #$00C0
    sep #$20
    pha
    ldx.w ring_place_x
    ldy.b #$0B
    lda.w ring_kind
    cmp.b #$03
    bne .L1
    ldy.b #$08
.L1:
    lda.l names_and_pack,x
    cmp.b #$FF
    beq .L2
    and.b #$C0
    cmp.b 1,s
    beq .L3
.L2:
    inx
    dey
    bne .L1
    bra .L4
.L3:
    lda.w ring_scratch_word
    beq .L4
    lda.l names_and_pack,x
    and.b #$3F
    sta.l names_and_pack,x
.L4:
    pla
    plp
    rts

; @routine C0:7715 ExchangeSameOther
; WHAT IT DOES: Both picks belong to others: if they are the same one, the character swaps with its
; wearer.
; HOW: The entry that the character itself wears is looked for in the ring's list and becomes the first
; pick.
; WAITS: as the exchange does.
; Entry: a value that is handed back when the picks differ. Exit: what the last routine leaves.
    %at($C07715, $C07715)
ExchangeSameOther:
    sep #$30
    lda.w first_pick
    cmp.w ring_entry
    bne ExchangeCannotSwap
    ldy.w ring_count
    ldx.b #$00
    lda.w ring_character
    inc a
.L1:
    cmp.w ring_entry_marks,x
    beq ExchangeSwapOwn
    inx
    inx
    dey
    bne .L1

; @routine C0:7732 ExchangeNoPartner
; WHAT IT DOES: Refuses a swap.
; HOW: A jump to the refusal.
; WAITS: no.
; Entry: nothing. Exit: what the refusal leaves.
    %at($C07732, $C07732)
ExchangeNoPartner:
    jmp.w ExchangeRefuse

; @routine C0:7735 ExchangeSwapOwn
; WHAT IT DOES: Makes the character's own thing the first pick and swaps.
; HOW: The place in the list of words becomes the entry's number.
; WAITS: as the swap does.
; Entry: the place in the list. Exit: what the swap leaves.
    %at($C07735, $C07735)
ExchangeSwapOwn:
    txa
    lsr a
    sta.w first_pick

; @routine C0:773A ExchangeSwap
; WHAT IT DOES: Swaps what two characters wear, if they may.
; HOW: Both wearers' records and slots are found from the two entries. With weapons, nothing is swapped
; while the byte at $E01C of either record is not 0.
; WAITS: as the end of the exchange does.
; Entry: nothing. Exit: what the last routine leaves.
    %at($C0773A, $C0773A)
ExchangeSwap:
    sep #$20
    lda.b #$20
    tsb.w ring_end_flags
    jsl RingGearPlaces
    rep #$30
    sty.w swap_place
    stz.w ring_scratch_word
    lda.w first_pick
    jsr.w ExchangeFindWearer
    stx.w swap_first_record
    sty.w swap_first_slot
    lda.w ring_entry
    jsr.w ExchangeFindWearer
    stx.w swap_second_record
    sty.w swap_second_slot
    sep #$20
    lda.w menu_action
    cmp.b #$02
    bne ExchangeDoSwap
    lda.l object_deed,x
    bne ExchangeCannotSwap
    ldx.w swap_first_record
    lda.l object_deed,x
    beq ExchangeDoSwap

; @routine C0:777D ExchangeCannotSwap
; WHAT IT DOES: Refuses a swap.
; HOW: A jump to the refusal.
; WAITS: no.
; Entry: nothing. Exit: what the refusal leaves.
    %at($C0777D, $C0777D)
ExchangeCannotSwap:
    bra ExchangeNoPartner

; @routine C0:777F ExchangeDoSwap
; WHAT IT DOES: Swaps what two characters wear, shows the ring and tells the game.
; HOW: Both marks are cleared in the pack, both codes read, each written to the other's record, and the
; marks set the other way round. The bits of both characters go to $19F2.
; WAITS: for a frame.
; Entry: nothing. Exit: what the last routine leaves.
    %at($C0777F, $C0777F)
ExchangeDoSwap:
    rep #$30
    inc.w ring_scratch_word
    lda.w first_pick
    jsr.w ExchangeFindWearer
    lda.w ring_entry
    jsr.w ExchangeFindWearer
    lda.w swap_first_record
    clc
    adc.w swap_place
    tax
    jsr.w GearReadWorn
    pha
    phx
    lda.w swap_second_record
    clc
    adc.w swap_place
    tax
    jsr.w GearReadWorn
    plx
    jsr.w ExchangeGive
    lda.w swap_second_record
    clc
    adc.w swap_place
    tax
    pla
    jsr.w ExchangeGive
    lda.w swap_first_record
    ldy.w swap_second_slot
    jsr.w ExchangeMarkSlot
    lda.w swap_second_record
    ldy.w swap_first_slot
    jsr.w ExchangeMarkSlot
    sep #$20
    lda.w swap_first_record+1
    bne .L1
    inc a
.L1:
    sta.w menu_action_who
    lda.w swap_second_record+1
    bne .L2
    inc a
.L2:
    ora.w menu_action_who
    sta.w menu_action_who
    jsr.w ExchangeShowRing
    jmp.w ExchangeTellGame

; @routine C0:77E7 ExchangeMarkSlot
; WHAT IT DOES: Marks a thing in the pack as worn by a character.
; HOW: The character's number and one go into bits 6 and 7. An armour ring's thing is left unmarked when
; the record has $15, which is written when a character may not wear what it was given.
; WAITS: no.
; Entry: the character's record behind $E000, the slot. Exit: nothing.
    %at($C077E7, $C077E7)
ExchangeMarkSlot:
    rep #$30
    pha
    clc
    adc.w swap_place
    tax
    sep #$20
    jsr.w GearReadWorn
    tyx
    ply
    cmp.b #$15
    bne .L1
    lda.w ring_kind
    cmp.b #$03
    bne .L2
.L1:
    lda.l names_and_pack,x
    pha
    rep #$20
    tya
    lsr a
    clc
    adc.w #$0100
    lsr a
    lsr a
    sep #$20
    ora.b 1,s
    sta.b 1,s
    pla
    sta.l names_and_pack,x
.L2:
    rep #$30
    rts

; @routine C0:781E ExchangeGive
; WHAT IT DOES: Gives a thing to a character, and works out the character's strength anew.
; HOW: Armour it may not wear becomes $15 (nothing). A weapon also gets its values into the record.
; WAITS: no.
; Entry: the thing's code, its place in the character's record. Exit: nothing.
    %at($C0781E, $C0781E)
ExchangeGive:
    rep #$30
    phx
    pha
    pha
    txa
    lsr a
    xba
    tay
    pla
    jsl GearMayWear
    bne .L1
    sep #$20
    lda.w ring_kind
    cmp.b #$03
    beq .L1
    rep #$30
    lda.w #$0015
    sta.b 1,s
.L1:
    rep #$30
    pla
    plx
    sep #$20
    and.b #$7F
    jsr.w GearWriteWorn
    phx
    lda.w ring_kind
    cmp.b #$03
    bne .L2
    rep #$20
    txa
    ora.w #$E180
    tax
    jsr.w ExchangeWeaponLook
.L2:
    rep #$30
    pla
    and.w #$0600
    tax
    jsr.w GearWorkOutAgain
    rts

; @routine C0:7866 ExchangeFindWearer
; WHAT IT DOES: Finds the character who wears an entry of the ring, and the slot in the pack.
; HOW: The entry's word at $18A0 has the wearer's number and one in its low four bits.
; WAITS: no.
; Entry: the entry. Exit: the wearer's record behind $E000; the slot.
    %at($C07866, $C07866)
ExchangeFindWearer:
    rep #$30
    and.w #$00FF
    asl a
    tax
    lda.w ring_entry_marks,x
    and.w #$000F
    dec a
    pha
    jsr.w ExchangeFindWorn
    txy
    pla
    xba
    asl a
    tax
    rts

; @routine C0:7908 RingStopBlinking
; WHAT IT DOES: Lets no entry of the ring blink.
; HOW: Bit 7 of the first byte of all twelve records at $18C0 is cleared.
; WAITS: no.
; Entry: nothing. Exit: $00C0, how far the records go.
    %at($C07908, $C07908)
RingStopBlinking:
    rep #$30
    ldx.w #$0000
.L1:
    lda.w ring_entries,x
    and.w #$FF7F
    sta.w ring_entries,x
    txa
    clc
    adc.w #$0010
    tax
    cpx.w #$00C0
    bcc .L1
    rts

; @routine C0:7922 RingClearRecords
; WHAT IT DOES: Empties the first word of the ring's records and hides the marks.
; HOW: Original: the loop ends at $1C, so only the first two of the twelve records are done.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C07922, $C07922)
RingClearRecords:
    rep #$30
    ldx.w #$0000
.L1:
    lda.w #$0000
    sta.w ring_entries,x
    txa
    clc
    adc.w #$0010
    tax
    cpx.w #$001C
    bcc .L1
    jsl RingHideMarks
    rts

; @routine C0:793D RingHideMarks
; WHAT IT DOES: Takes the three marks of the wearers off the screen.
; HOW: Their sprites go to line $E8, column 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0793D, $C0793D)
RingHideMarks:
    lda.w #$E800
    sta.w ring_mark_sprite_boy
    sta.w ring_mark_sprite_girl
    sta.w ring_mark_sprite_sprite
    rtl

; @routine C0:794A RingPickEntry
; WHAT IT DOES: Lets the chosen entry blink, and tells whose it is.
; HOW: Bit 7 of its record at $18C0 is set. The owner is one less than its byte at $18A0, so $FF is
; nobody; the entry whose picture is that of the bin (D8:FF16) gives $FE.
; WAITS: no.
; Entry: nothing. Exit: the owner, twice; between them the entry's place in the lists of words.
    %at($C0794A, $C0794A)
RingPickEntry:
    sep #$30
    lda.w ring_entry
    asl a
    pha
    asl a
    asl a
    asl a
    tax
    lda.w ring_entries,x
    ora.b #$80
    sta.w ring_entries,x
    pla
    tax
    lda.w ring_entry_marks,x
    dec a
    tay
    lda.w ring_icon_list,x
    cmp.l ring_bin_picture
    bne .L1
    ldy.b #$FE
.L1:
    tya
    rts

; @routine C0:7971 RingListAgain
; WHAT IT DOES: Makes the weapon or armour ring's list anew and gives each entry the mark of its wearer.
; HOW: Goes through the ring's slots in the pack; on the armour rings one fewer than there are entries,
; since the bin has no slot. $182A is used for the place in the record meanwhile and put back.
; WAITS: no.
; Entry: nothing. Exit: the place in the character's record at $182A, the number of entries.
    %at($C07971, $C07971)
RingListAgain:
    rep #$30
    lda.w ring_worn_place
    pha
    lda.w ring_place_x
    sta.w ring_first_place
    lda.w ring_place_y
    sta.w ring_worn_place
    ldx.w ring_first_place
    lda.w ring_kind
    and.w #$00FF
    tay
    lda.w ring_count
    and.w #$00FF
    cpy.w #$0003
    beq .L1
    dec a
.L1:
    pha
    lda.l names_and_pack,x
    jsl RingNoteWearerFar
    inx
    pla
    dec a
    bne .L1
    ldx.w #$18C0
    ldy.w #$0000
    lda.w ring_count
    and.w #$00FF
.L2:
    pha
    jsr.w RingSetMark
    txa
    clc
    adc.w #$0010
    tax
    pla
    iny
    dec a
    bne .L2
    pla
    sta.w ring_worn_place
    rts

; @routine C0:79C7 GearMayWear
; WHAT IT DOES: Tells whether a character may wear a piece of armour, or change its weapon now.
; HOW: Armour has a bit for each character. For weapons the byte at $11 of the second part of the
; character's record must have none of the bits $C7.
; WAITS: no.
; Entry: the thing's code, the character. Exit: 1 if it may, else 0 with `z` set; the character less what
; was counted off.
    %at($C079C7, $C079C7)
GearMayWear:
    sep #$30
    ldx.w ring_kind
    cpx.b #$03
    beq .L3
    jsl GearFlags
    dey
    bmi .L1
    asl a
    dey
    bmi .L1
    asl a
.L1:
    bit.b #$40
    bne .L4
.L2:
    lda.b #$00
    rtl
.L3:
    rep #$30
    lda.w ring_worn_place
    and.w #$FE00
    tax
    sep #$20
    lda.l actor_condition+1,x
    and.b #$C7
    bne .L2
.L4:
    lda.b #$01
    rtl

; @routine C0:79F9 GearIsFixed
; WHAT IT DOES: Tells whether a piece of armour is one that cannot be thrown away.
; HOW: Bit 7 of the first byte of its data.
; WAITS: no.
; Entry: the thing's code. Exit: its flags; `z` if it may be thrown away.
    %at($C079F9, $C079F9)
GearIsFixed:
    sep #$30
    jsl GearFlags
    bit.b #$80
    rts

; @routine C0:7A02 GearFlags
; WHAT IT DOES: Gives a piece of armour's flags: that it cannot be thrown away, and who may wear it.
; HOW: Its data are ten bytes at D0:3ED0. Bit 7 is that of the first byte; bits 4 to 6 are the upper three
; of the sixth, the boy's the highest.
; WAITS: no.
; Entry: the thing's code; the upper two bits do not count. Exit: the flags.
    %at($C07A02, $C07A02)
GearFlags:
    php
    rep #$30
    and.w #$003F
    asl a
    pha
    asl a
    asl a
    clc
    adc.b 1,s
    tax
    pla
    sep #$20
    lda.l armour_data,x
    and.b #$80
    pha
    lda.l armour_data+5,x
    and.b #$E0
    lsr a
    ora.b 1,s
    tax
    pla
    txa
    plp
    rtl

; @routine C0:7A28 GearWorkOutAgain
; WHAT IT DOES: Works out a character's strength after a change of gear, and lets no value stay above its
; limit.
; HOW: The byte for the character at $CC7D is cut to the one at $E19C of its record.
; WAITS: no.
; Entry: the character's record behind $E000. Exit: nothing.
    %at($C07A28, $C07A28)
GearWorkOutAgain:
    php
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$30
    phx
    jsl StatusDoorActorUpdate
    plx
    txa
    xba
    lsr a
    and.w #$0003
    tay
    sep #$20
    lda.w hero_charge_wanted,y
    cmp.l actor_weapon_skill,x
    bcc .L1
    lda.l actor_weapon_skill,x
    sta.w hero_charge_wanted,y
.L1:
    plb
    plp
    rts

; @routine C0:7A54 GearReadWorn
; WHAT IT DOES: Gives the code of what a character wears.
; HOW: From the second part of its record at $E180. A weapon of $F1 or more is only a stand-in; the real
; one is then five bytes further on.
; WAITS: no.
; Entry: the place in the record. Exit: the code.
    %at($C07A54, $C07A54)
GearReadWorn:
    phx
    php
    rep #$30
    txa
    and.w #$067F
    tax
    sep #$20
    cmp.b #$63
    bne .L1
    lda.l member_kind,x
    cmp.b #$F1
    bcc .L2
    lda.l object_hit_points_most+1,x
    bra .L2
.L1:
    lda.l member_kind,x
.L2:
    rep #$20
    and.w #$00FF
    plp
    plx
    rts

; @routine C0:7A7D GearWriteWorn
; WHAT IT DOES: Writes down what a character wears from now on.
; HOW: A weapon goes into two places, the one that is used and, five bytes further on, the real one. While
; a stand-in ($F1 or more) is used, only the real one changes.
; WAITS: no.
; Entry: the code in the low byte, the place in the record. Exit: nothing.
    %at($C07A7D, $C07A7D)
GearWriteWorn:
    phx
    php
    rep #$30
    pha
    txa
    and.w #$067F
    tax
    sep #$20
    cmp.b #$63
    bne .L2
    lda.l member_kind,x
    cmp.b #$F1
    bcc .L1
    lda.b 1,s
    sta.l object_hit_points_most+1,x
    bra .L3
.L1:
    lda.b 1,s
    sta.l member_kind,x
    sta.l object_hit_points_most+1,x
    bra .L3
.L2:
    lda.b 1,s
    sta.l member_kind,x
.L3:
    rep #$30
    pla
    plp
    plx
    rts

; The jump table of ExchangeSecondPick.
    %at($C074E4, $C074E4)
ExchangePicksTable:
    dw lo16(ExchangeRefuse)
    dw lo16(ExchangeThrowAway)
    dw lo16(ExchangeThrowAwayWorn)
    dw lo16(ExchangeRefuse)
    dw lo16(ExchangeThrowAway)
    dw lo16(ExchangeBothLoose)
    dw lo16(ExchangePutOn)
    dw lo16(ExchangeRefuse)
    dw lo16(ExchangeThrowAwayWorn)
    dw lo16(ExchangePutOnFirst)
    dw lo16(ExchangeTakeOff)
    dw lo16(ExchangeSwap)
    dw lo16(ExchangeRefuse)
    dw lo16(ExchangeRefuse)
    dw lo16(ExchangeSwap)
    dw lo16(ExchangeSameOther)
