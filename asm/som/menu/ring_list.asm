; What is on a ring: the list of its icons for each kind of ring, and the marks of its entries.

; @routine D0:C800 RingGearPlaces
; WHAT IT DOES: Tells where the things of the armor ring that is open are kept.
; HOW: By the ring in $1809: helmets, body armor, accessories; any other gives the weapons' places. Ring 7
; counts as body armor.
; WAITS: no.
; Entry: nothing. Exit: the number of the kind's first thing, its first place in the bags at $CC00, and
; where in a character's numbers the worn one is.
    %at($D0C800, $D0C800)
RingGearPlaces:
    rep #$30
    lda.w ring_kind
    and.w #$00FF
    sec
    sbc.w #$0004
    beq .L1
    dec a
    beq .L2
    dec a
    beq .L3
    dec a
    beq .L2
    ldx.w #$0054
    ldy.w #$0063
    lda.w #$0000
    rtl
.L1:
    ldx.w #$0024
    ldy.w #$0060
    lda.w #$0000
    rtl
.L2:
    ldx.w #$0030
    ldy.w #$0061
    lda.w #$0015
    rtl
.L3:
    ldx.w #$003C
    ldy.w #$0062
    lda.w #$002A
    rtl

; @routine D0:C83F RingHideSprites
; WHAT IT DOES: Puts all of the ring's sprites off the screen.
; HOW: Line $E8 for the nineteen from $082C on: three marks, the frame's four corners, twelve entries.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0C83F, $D0C83F)
RingHideSprites:
    rep #$30
    ldx.w #$082D
    sep #$20
    lda.b #$E8
.L1:
    sta.b at_pointer,x
    inx
    inx
    inx
    inx
    cpx.w #$0878
    bcc .L1
    rep #$30
    rtl

; @routine D0:CE5D RingChosenSpell
; WHAT IT DOES: Works out the number of the spell that is chosen, and looks up its cost and its targets.
; HOW: Six spells for each element, the sprite child's three first, then the girl's. The spell chosen in
; an element is remembered at $1878, the girl's in bits 4 and 5, the sprite child's in bits 0 and 1. The
; girl's last element is number 7, but its spells stand with the ones of the sprite child's number 6.
; WAITS: no.
; Entry: nothing. Exit: the spell's number, also at $1839 and $19F1.
    %at($D0CE5D, $D0CE5D)
RingChosenSpell:
    rep #$30
    sep #$20
    lda.w ring_character
    and.b #$01
    beq .L2
    jsl RingGirlElement
    rep #$20
    txa
    and.w #$00FF
    tax
    sep #$20
    asl a
    pha
    asl a
    clc
    adc.b 1,s
    cmp.b #$2A
    bcc .L1
    sec
    sbc.b #$06
.L1:
    sta.b 1,s
    lda.w ring_spell_entries,x
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$03
    clc
    adc.b #$03
    bra .L3
.L2:
    jsl RingSpriteElement
    rep #$20
    txa
    and.w #$00FF
    tax
    sep #$20
    asl a
    pha
    asl a
    clc
    adc.b 1,s
    sta.b 1,s
    lda.w ring_spell_entries,x
    and.b #$03
.L3:
    clc
    adc.b 1,s
    sta.b 1,s
    pla
    sta.w ring_spell
    sta.w menu_action_what
    txa
    sta.w ring_element
    lda.w ring_spell

; @routine D0:CEBF RingSpellData
; WHAT IT DOES: Looks up what a spell costs and at whom it can go.
; HOW: Records of 64 bytes from D0:2AC0 on. The cost goes to $1843, the targets to $1842.
; WAITS: no.
; Entry: the spell's number. Exit: the number of the chosen spell.
    %at($D0CEBF, $D0CEBF)
RingSpellData:
    rep #$30
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    sep #$20
    lda.l spell_record_cost,x
    sta.w spell_cost
    lda.l spell_targets,x
    sta.w target_kind
    lda.w ring_spell
    rtl

; @routine D0:CF48 RingMakeList
; WHAT IT DOES: Makes the list of the icons of the ring that is to open.
; HOW: A shop's goods have a list of their own; all other rings are made from what the party has.
; WAITS: no.
; Entry: nothing. Exit: the list at $1880, ending with $FFFF.
    %at($D0CF48, $D0CF48)
RingMakeList:
    rep #$30
    stz.w ring_turned
    sep #$20
    stz.w ring_entry
    lda.w ring_menu_kind
    cmp.b #$01
    beq .L1
    jsr.w RingListOwned
    rtl
.L1:
    jsr.w ShopRingGoods
    rtl

; @routine D0:CF61 ShopRingGoods
; WHAT IT DOES: Makes the list of a shop's goods.
; HOW: The shop's list has one byte for each thing, counted from 1, and ends with $FF or after twelve. The
; things' icons are in the table at D8:FD7E.
; WAITS: no.
; Entry: the list's place in $183C. Exit: nothing.
    %at($D0CF61, $D0CF61)
ShopRingGoods:
    rep #$30
    jsr.w RingClearMarks
    ldx.w ring_goods
    ldy.w #$1880
.L1:
    txa
    sec
    sbc.w ring_goods
    cmp.w #$000C
    beq .L2
    lda.l ring_data_bank,x
    inx
    and.w #$00FF
    cmp.w #$00FF
    beq .L2
    phx
    dec a
    asl a
    tax
    lda.l thing_icons,x
    sta.w at_pointer,y
    iny
    iny
    plx
    bra .L1
.L2:
    lda.w #$FFFF
    sta.w at_pointer,y
    jmp.w RingTurnList

; @routine D0:CF9C RingListOwned
; WHAT IT DOES: Makes the list of a ring from what the party has.
; HOW: The table at D8:FD60 begins with a word for each ring that says where its icons are; it goes to
; $1828. Then the list, its end, and the turning to the entry that was chosen last.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0CF9C, $D0CF9C)
RingListOwned:
    sep #$30
    lda.w ring_kind
    asl a
    tax
    rep #$30
    lda.l ring_icon_tables,x
    sta.w ring_icons_place
    ldy.w #$1880
    jsr.w RingListEntries
    rep #$30
    lda.w #$FFFF
    sta.w at_pointer,y
    jsl RingMarkRefusedFar
    jmp.w RingTurnList

; @routine D0:CFC1 RingListEntries
; WHAT IT DOES: Puts the entries of a ring on the list.
; HOW: Through the table at D0:CFEC by the ring; an open element's three spells here. When selling, the
; rings of magic, settings and weapons have nothing to offer. The entry to open the ring at goes to $182E.
; The spells' icons are found through D8:FD70 by the element, the last two sharing a place.
; WAITS: no.
; Entry: where the first entry goes. Exit: where the end mark goes.
    %at($D0CFC1, $D0CFC1)
RingListEntries:
    sep #$20
    lda.w ring_menu_kind
    cmp.b #$02
    bne .L1
    lda.w ring_kind
    beq .L1
    cmp.b #$04
    bcs .L1
    rts
.L1:
    jsr.w RingClearMarks
    rep #$30
    lda.w ring_pick_flags
    bit.w #$0080
    bne .L2
    lda.w ring_kind
    and.w #$00FF
    asl a
    tax
    jmp.w (RingListTable,x)
    %at($D0CFFA, $D0CFFA)
.L2:
    lda.w ring_character
    and.w #$00FF
    dec a
    bne .L3
    jsl RingGirlElement
    pha
    lda.w ring_spell_entries,x
    and.w #$00F0
    lsr a
    lsr a
    lsr a
    lsr a
    bra .L4
.L3:
    jsl RingSpriteElement
    pha
    lda.w ring_spell_entries,x
    and.w #$000F
.L4:
    sta.w ring_turned
    cpx.w #$0007
    bne .L5
    dex
.L5:
    txa
    asl a
    pha
    asl a
    clc
    adc.b 1,s
    sta.b 1,s
    lda.w ring_character
    bit.w #$0001
    beq .L6
    lda.b 1,s
    inc a
    inc a
    inc a
    sta.b 1,s
.L6:
    pla
    sta.w swap_first_record
    txa
    asl a
    tax
    lda.l spell_icon_tables,x
    sta.w ring_icons_place
    pla
    ldx.w #$0000
    jsr.w RingListSpell
    jsr.w RingListSpell

; @routine D0:D058 RingListSpell
; WHAT IT DOES: Puts one spell of an element on the list if it is known.
; HOW: An element has six words, the sprite child's three and the girl's. Bit 7 of a word says that the
; spell's icon has two pictures; it becomes bit 15 of the entry's word at $18A0. Bit 14 of that word is
; set if the character cannot cast the spell now.
; WAITS: no.
; Entry: a bit for each spell, this one's lowest; twice its number in the element; where the entry goes.
; Exit: all three for the next spell.
    %at($D0D058, $D0D058)
RingListSpell:
    pha
    phx
    and.w #$0001
    beq .L3
    lda.w ring_character
    and.w #$00FF
    dec a
    bne .L1
    txa
    clc
    adc.w #$0006
    tax
.L1:
    txa
    clc
    adc.w ring_icons_place
    tax
if !JP == 0
    lda.l ring_data_bank,x
else
    lda.l ring_tables_bank,x
endif
    and.w #$FF7F
    sta.w at_pointer,y
    sep #$20
if !JP == 0
    lda.l ring_data_bank,x
else
    lda.l ring_tables_bank,x
endif
    and.b #$80
    sta.w at_pointer+33,y
    lda.w swap_first_record
    jsl RingSpellData
    rep #$30
    jsl RingCheckMagicPoints
    bcs .L2
    rep #$30
    lda.w at_pointer+32,y
    ora.w #$4000
    sta.w at_pointer+32,y
.L2:
    rep #$30
    iny
    iny
.L3:
    inc.w swap_first_record
    plx
    inx
    inx
    pla
    lsr a
    rts

; @routine D0:D0B0 RingGirlElement
; WHAT IT DOES: Finds the element at which the girl's magic ring stands.
; HOW: $1874 counts only the elements of which she has spells: bits 3 to 5 of the bytes at $E3C8. More
; than seven are never counted.
; WAITS: no.
; Entry: nothing. Exit: her spells of the element in bits 0 to 2, and the element's number.
    %at($D0D0B0, $D0D0B0)
RingGirlElement:
    rep #$10
    sep #$20
    ldx.w #$0000
    lda.w ring_girl_entry
    inc a
    cmp.b #$07
    bcc .L1
    lda.b #$07
.L1:
    pha
.L2:
    lda.l girl_spells,x
    inx
    and.b #$38
    beq .L2
    pla
    dec a
    bne .L1
    dex
    lda.l girl_spells,x
    lsr a
    lsr a
    lsr a
    rep #$20
    rtl

; @routine D0:D0DA RingSpriteElement
; WHAT IT DOES: Finds the element at which the sprite child's magic ring stands.
; HOW: $1875 counts only the elements of which the child has spells: bits 0 to 2 of the bytes at $E5C8.
; WAITS: no.
; Entry: nothing. Exit: the element's byte, and the element's number.
    %at($D0D0DA, $D0D0DA)
RingSpriteElement:
    rep #$10
    sep #$20
    ldx.w #$0000
    lda.w ring_sprite_entry
    inc a
.L1:
    pha
.L2:
    lda.l sprite_spells,x
    inx
    and.b #$07
    beq .L2
    pla
    dec a
    bne .L1
    dex
    lda.l sprite_spells,x
    rep #$20
    rtl

; @routine D0:D0FB RingListItems
; WHAT IT DOES: Puts the items of the pack on the list.
; HOW: The twelve bytes at $CC48 hold the item in the low five bits; $FF is an empty place, and numbers
; from 13 on are passed over. The ring opens at the entry in $1873.
; WAITS: no.
; Entry: where the first entry goes. Exit: where the next one would.
    %at($D0D0FB, $D0D0FB)
RingListItems:
    ldx.w #$0000
    lda.w #$000C
.L1:
    pha
    lda.l pack_items,x
    and.w #$00FF
    cmp.w #$00FF
    beq .L2
    and.w #$001F
    cmp.w #$000D
    bcs .L2
    jsr.w RingListAdd
.L2:
    inx
    pla
    dec a
    bne .L1
    lda.w ring_items_entry
    and.w #$00FF
    sta.w ring_turned

; @routine D0:D127 RingListReturn
; WHAT IT DOES: Nothing.
; HOW: The return that two of the lists share.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0D127, $D0D127)
RingListReturn:
    rts

; @routine D0:D128 RingListMagic
; WHAT IT DOES: Puts the elements of which the character has spells on the list.
; HOW: Seven elements, from the bytes at $E3C8 for the girl and $E5C8 for the sprite child; the girl's
; seventh is the byte after it. The icons have a place more for that, so hers is one further on. The boy
; has no magic. The ring opens at the entry in $1874 or $1875.
; WAITS: no.
; Entry: where the first entry goes. Exit: where the next one would.
    %at($D0D128, $D0D128)
RingListMagic:
    lda.w ring_character
    and.w #$00FF
    ora.w #$0000
    beq RingListReturn
    ldx.w #$0000
    lda.w #$0007
.L1:
    pha
    sep #$20
    lda.w ring_character
    dec a
    bne .L2
    lda.l girl_spells,x
    cpx.w #$0006
    bne .L3
    lda.l girl_spells+1,x
    bra .L3
.L2:
    lda.l sprite_spells,x
.L3:
    inx
    rep #$20
    and.w #$00FF
    beq .L5
    phx
    txa
    dec a
    pha
    asl a
    clc
    adc.w ring_icons_place
    tax
    lda.b 1,s
    cmp.w #$0006
    bcc .L4
    inx
    inx
    lda.w ring_character
    and.w #$00FF
    cmp.w #$0002
    bne .L4
    lda.b 1,s
    cmp.w #$0006
    bne .L4
    dex
    dex
.L4:
    lda.l ring_icon_tables,x
    sta.w at_pointer,y
    iny
    iny
    plx
    plx
.L5:
    pla
    dec a
    bne .L1
    lda.w ring_girl_entry
    tax
    lda.w ring_character
    and.w #$00FF
    cmp.w #$0001
    beq .L6
    lda.w ring_sprite_entry
    tax
.L6:
    txa
    and.w #$00FF
    sta.w ring_turned
    rts

; @routine D0:D1AE RingListSettings
; WHAT IT DOES: Puts the seven settings on the list.
; HOW: All of them, always. The ring opens at the entry in $1876.
; WAITS: no.
; Entry: where the first entry goes. Exit: where the next one would.
    %at($D0D1AE, $D0D1AE)
RingListSettings:
    lda.w ring_icons_place
    tax
    lda.w #$0007
.L1:
    pha
    lda.l ring_icon_tables,x
    sta.w at_pointer,y
    iny
    iny
    inx
    inx
    pla
    dec a
    bne .L1
    lda.w ring_settings_entry
    and.w #$00FF
    sta.w ring_turned
    rts

; @routine D0:D1CF RingListWeapons
; WHAT IT DOES: Puts the party's weapons on the list, each with the mark of who holds it.
; HOW: Eight places in the bags, one for each kind. $182A gets where in a character's numbers the weapon
; is, $182C the first place.
; WAITS: no.
; Entry: where the first entry goes. Exit: where the next one would.
    %at($D0D1CF, $D0D1CF)
RingListWeapons:
    lda.w #$0063
    sta.w ring_worn_place
    ldx.w #$0054
    stx.w ring_first_place
    lda.w #$0008
.L1:
    pha
    lda.l names_and_pack,x
    and.w #$00FF
    cmp.w #$00FF
    beq .L2
    jsl RingThingNumber
    jsr.w RingNoteWearer
    jsr.w RingListAdd
.L2:
    inx
    pla
    dec a
    bne .L1
    rts

; @routine D0:D1FB RingThingNumber
; WHAT IT DOES: Gives the number of a thing from its byte in the bags.
; HOW: The low six bits. For the weapon ring they are only the weapon's form, and nine times the kind,
; which is the place's number among the weapons, is added.
; WAITS: no.
; Entry: the byte, its place in the bags. Exit: the number.
    %at($D0D1FB, $D0D1FB)
RingThingNumber:
    php
    rep #$30
    and.w #$003F
    phx
    pha
    lda.w ring_kind
    and.w #$00FF
    cmp.w #$0003
    bne .L1
    pla
    pha
    txa
    sec
    sbc.w #$0054
    sep #$20
    pha
    asl a
    asl a
    asl a
    clc
    adc.b 1,s
    sta.b 1,s
    pla
    rep #$20
    and.w #$00FF
    clc
    adc.b 1,s
    sta.b 1,s
.L1:
    pla
    plx
    plp
    rtl

; @routine D0:D22F RingListGear
; WHAT IT DOES: Puts the helmets, the body armor or the accessories on the list, each with its wearer's
; mark.
; HOW: The kind's places come from RingGearPlaces. Only eleven of the twelve are looked at. The icons are
; counted from the kind's first thing.
; WAITS: no.
; Entry: where the first entry goes. Exit: where the next one would.
    %at($D0D22F, $D0D22F)
RingListGear:
    rep #$30
    phy
    jsl RingGearPlaces
    stx.w ring_first_place
    sty.w ring_worn_place
    sta.w ring_goods
    ply
    lda.w #$000B
.L1:
    pha
    lda.l names_and_pack,x
    and.w #$00FF
    cmp.w #$00FF
    beq .L2
    and.w #$003F
    jsr.w RingNoteWearer
    sec
    sbc.w ring_goods
    jsr.w RingListAdd
.L2:
    inx
    pla
    dec a
    bne .L1
    rts

; @routine D0:D263 RingListAdd
; WHAT IT DOES: Puts an icon on the list.
; HOW: From the ring's icons, whose place behind D8:FD60 is in $1828.
; WAITS: no.
; Entry: the icon's number in the ring, where the entry goes. Exit: where the next one goes.
    %at($D0D263, $D0D263)
RingListAdd:
    phx
    asl a
    clc
    adc.w ring_icons_place
    tax
    lda.l ring_icon_tables,x
    sta.w at_pointer,y
    iny
    iny
    plx
    rts

; @routine D0:D275 RingNoteWearerFar
; WHAT IT DOES: RingNoteWearer for the other banks.
; HOW: A call with a far return.
; WAITS: no.
; Entry: the thing's place in the bags. Exit: nothing.
    %at($D0D275, $D0D275)
RingNoteWearerFar:
    jsr.w RingNoteWearer
    rtl

; @routine D0:D279 RingNoteWearer
; WHAT IT DOES: Notes in the list who has a thing equipped, and opens the ring at it if it is the
; character whose ring it is.
; HOW: The wearer, counted from 1, is in the top two bits of the thing's byte and goes into the entry's
; word at $18A0. Weapons may have gaps between them, so their entry is counted out. After an exchange,
; with the ring open and bit 1 of $1803 set, the entry is found as the ring stands turned now, and $182E
; is left alone.
; WAITS: no.
; Entry: the thing's place in the bags; the first place of the kind in $182C. Exit: nothing.
    %at($D0D279, $D0D279)
RingNoteWearer:
    php
    rep #$30
    phy
    pha
    phx
    txa
    sec
    sbc.w ring_first_place
    asl a
    tay
    sep #$20
    lda.l names_and_pack,x
    pha
    tyx
    lda.w ring_kind
    cmp.b #$03
    bne .L3
    ldx.w ring_first_place
    ldy.w #$0000
.L1:
    rep #$20
    txa
    cmp.b 2,s
    beq .L2
    sep #$20
    lda.l names_and_pack,x
    inx
    cmp.b #$FF
    beq .L1
    iny
    bra .L1
.L2:
    rep #$30
    tya
    asl a
    tax
.L3:
    sep #$20
    pla
    ldy.w #$0000
    and.b #$C0
    beq .L4
    rep #$20
    and.w #$00C0
    asl a
    asl a
    xba
    tay
    sep #$20
    dec a
    cmp.w ring_character
    bne .L4
    lda.b #$02
    bit.w ring_pick_flags
    bne .L4
    rep #$30
    txa
    lsr a
    sta.w ring_turned
    bra .L6
.L4:
    sep #$20
    lda.b #$02
    bit.w ring_pick_flags
    beq .L6
    txa
    lsr a
    sec
    sbc.w ring_turned
    bpl .L5
    clc
    adc.w ring_count
    dec a
.L5:
    rep #$30
    and.w #$00FF
    asl a
    tax
.L6:
    rep #$30
    tya
    sta.w ring_entry_marks,x
    plx
    pla
    ply
    plp
    rts

; @routine D0:D308 RingClearMarks
; WHAT IT DOES: Clears the words that go with the entries of the list.
; HOW: Sixteen words at $18A0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0D308, $D0D308)
RingClearMarks:
    rep #$30
    lda.w #$0000
    tax
.L1:
    sta.w ring_entry_marks,x
    inx
    inx
    cpx.w #$0020
    bcc .L1
    rts

; @routine D0:D319 RingTurnList
; WHAT IT DOES: Turns the list so that the ring opens at the right entry, and adds the bin to the armor
; rings.
; HOW: One entry at a time, as often as $182E says; at the smith's as often as $1846 says. The bin is the
; icon at D8:FF16, always the last entry, and only in a character's own menu.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0D319, $D0D319)
RingTurnList:
    sep #$20
    lda.w ring_menu_kind
    cmp.b #$03
    bne .L1
    lda.w ring_element
    rep #$30
    and.w #$00FF
    sta.w ring_turned
.L1:
    rep #$30
    lda.w ring_turned
    beq .L5
    lda.w ring_turned
.L2:
    pha
    ldx.w #$0000
    lda.w ring_icon_list,x
    pha
    lda.w ring_entry_marks,x
    pha
.L3:
    lda.w ring_icon_list+2,x
    cmp.w #$FFFF
    beq .L4
    sta.w ring_icon_list,x
    lda.w ring_entry_marks+2,x
    sta.w ring_entry_marks,x
    inx
    inx
    bra .L3
.L4:
    pla
    sta.w ring_entry_marks,x
    pla
    sta.w ring_icon_list,x
    pla
    dec a
    bne .L2
.L5:
    lda.w ring_kind
    and.w #$00FF
    cmp.w #$0004
    bcc .L8
    lda.w ring_menu_kind
    and.w #$00FF
    bne .L8
    ldx.w #$0000
.L6:
    lda.w ring_icon_list,x
    cmp.w #$FFFF
    beq .L7
    inx
    inx
    bra .L6
.L7:
    sta.w ring_icon_list+2,x
    lda.l ring_bin_picture
    sta.w ring_icon_list,x
    lda.w #$FFFF
    sta.w ring_icon_list+2,x
.L8:
    rts

; The jump table of RingListEntries.
    %at($D0CFEC, $D0CFEC)
RingListTable:
    dw lo16(RingListItems)
    dw lo16(RingListMagic)
    dw lo16(RingListSettings)
    dw lo16(RingListWeapons)
    dw lo16(RingListGear)
    dw lo16(RingListGear)
    dw lo16(RingListGear)
