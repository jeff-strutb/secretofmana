; Opening a ring: which one comes next, its place on the screen, its entries.

; @routine C0:6EF0 RingStepKind
; WHAT IT DOES: Goes on to the next or the last ring when up or down was pressed.
; HOW: $1814 is the step, and $1809 the ring. With the armour rings open it goes round among helmets, body
; armour and accessories; when selling, among the items and those three; otherwise among items, magic,
; settings and weapons. The boy has no magic and going down from the settings skips it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06EF0, $C06EF0)
RingStepKind:
    sep #$30
    lda.b #$08
    bit.w ring_pick_flags
    beq .L1
    lda.w ring_step
    ldx.b #$06
    clc
    adc.w ring_kind
    cmp.b #$04
    bcc .L6
    tax
    cmp.b #$07
    bcc .L6
    ldx.b #$04
    bra .L6
.L1:
    lda.w ring_menu_kind
    cmp.b #$02
    bne .L4
.L2:
    lda.w ring_kind
    ldx.b #$06
    clc
    adc.w ring_step
    bmi .L3
    tax
    cmp.b #$07
    bcc .L3
    ldx.b #$00
.L3:
    stx.w ring_kind
    cpx.b #$00
    beq .L6
    cpx.b #$04
    bcc .L2
    bra .L6
.L4:
    lda.w ring_kind
    ldx.b #$03
    clc
    adc.w ring_step
    bmi .L5
    tax
    cmp.b #$04
    bcc .L5
    ldx.b #$00
.L5:
    lda.w ring_character
    bne .L6
    cpx.b #$01
    bne .L6
    lda.w ring_step
    bpl .L6
    ldx.b #$00
.L6:
    txa
    sta.w ring_kind
    rep #$20
    rts

; @routine C0:6F5E RingOpenSound
; WHAT IT DOES: Plays the sound of the ring opening, one for each way it opens.
; HOW: One sound for the ring that comes in from outside, another for all else.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06F5E, $C06F5E)
RingOpenSound:
    sep #$20
    lda.w ring_motion
    cmp.b #$03
    bne .L1
    jsl RingSoundComeIn
    bra .L2
.L1:
    jsl RingSoundOpen
.L2:
    rts

; @routine C0:6F72 RingOpenSame
; WHAT IT DOES: Opens the ring that is set, with its sound.
; HOW: The sound, then the building of the ring. The other width does the same.
; WAITS: for the frames in which the entries' pictures are sent.
; Entry: nothing. Exit: what the building leaves.
    %at($C06F72, $C06F72)
RingOpenSame:
    jsr.w RingOpenSound
    bra RingBuild

; @routine C0:6F77 RingOpenNext
; WHAT IT DOES: Opens the next ring, with its sound.
; HOW: The sound, then the step to the next ring and its building.
; WAITS: for the frames in which the entries' pictures are sent.
; Entry: nothing. Exit: what the building leaves.
    %at($C06F77, $C06F77)
RingOpenNext:
    jsr.w RingOpenSound

; @routine C0:6F7A RingStepAndBuild
; WHAT IT DOES: Goes on to the next ring and builds it.
; HOW: One after the other. The other width does the same.
; WAITS: for the frames in which the entries' pictures are sent.
; Entry: nothing. Exit: what the building leaves.
    %at($C06F7A, $C06F7A)
RingStepAndBuild:
    jsr.w RingStepKind

; @routine C0:6F7D RingBuild
; WHAT IT DOES: Builds the ring that is set in $1809 for the character in $1808: its list, its pictures
; and all its sprites, ready to open. A ring without entries is passed over for the next one.
; HOW: The list is made at $1880 and the pictures sent to video memory. A ring that opens from the middle
; begins at radius 0 and turned by $48, one from outside at $E8 and turned back by $168, so that both have
; spun into place when they settle. Each entry has a record of 16 bytes at $18C0: flags, place, picture,
; angle, mark. The angles come from a table for the number of entries. An entry whose word at $18A0 has
; bit 15 set blinks. The other width differs only in the routines it calls.
; WAITS: for the frames in which the pictures are sent.
; Entry: nothing. Exit: 0, the low byte of the address behind the last record, and the number of entries.
    %at($C06F7D, $C06F7D)
RingBuild:
    sep #$20
    stz.w ring_turn_delay
    stz.w ring_turn
    jsr.w RingMemberDead
    jsl RingHideSprites
    jsl RingMakeList
    jsr.w RingPlaceAndCount
    beq RingStepAndBuild
    jsr.w RingLoadNewIcons
    rep #$30
    ldx.w #$0000
    ldy.w #$0048
    lda.w ring_motion
    cmp.w #$0001
    beq .L1
    ldx.w #$00E8
    ldy.w #$FE98
.L1:
    stx.w ring_radius
    sty.w ring_spin
    stz.w ring_scratch
    jsl RingHideMarks
    ldx.w #$082C
    lda.w #$0001
    jsr.w RingMarkColours
    clc
    adc.w #$010A
    sta.b at_pointer+2,x
    lda.w #$0002
    jsr.w RingMarkColours
    clc
    adc.w #$010C
    sta.b at_pointer+6,x
    lda.w #$0003
    jsr.w RingMarkColours
    clc
    adc.w #$010E
    sta.b at_pointer+10,x
    ldx.w #$0838
    lda.w ring_middle_x
    and.w #$00FF
    ora.w #$E800
    sec
    sbc.w #$0008
    sta.b at_pointer,x
    sta.b at_pointer+8,x
    clc
    adc.w #$0010
    sta.b at_pointer+4,x
    sta.b at_pointer+12,x
    lda.w ring_character
    and.w #$00FF
    inc a
    jsr.w RingMarkColours
    clc
    adc.w #$0108
    sta.b at_pointer+2,x
    ora.w #$4000
    sta.b at_pointer+6,x
    ora.w #$8000
    sta.b at_pointer+14,x
    and.w #$BFFF
    sta.b at_pointer+10,x
    ldx.w #$18C0
    ldy.w #$0000
    lda.w ring_count
    and.w #$00FF
.L2:
    pha
    stz.b at_pointer,x
    stz.b at_pointer+2,x
    lda.w #$00E8
    sta.b at_pointer+4,x
    jsr.w RingSetMark
    tya
    asl a
    cpy.w #$0008
    bcc .L3
    clc
    adc.w #$0010
.L3:
    clc
    adc.w #$00E0
    pha
    lda.w ring_flags
    and.w #$0001
    beq .L4
    lda.w #$0800
.L4:
    clc
    adc.b 1,s
    ora.w #$3000
    cpy.w #$0003
    jsr.w RingNextColours
    cpy.w #$0006
    jsr.w RingNextColours
    cpy.w #$0009
    jsr.w RingNextColours
    sta.b at_pointer+6,x
    lda.w ring_entry_word
    bpl .L5
    lda.b at_pointer,x
    ora.w #$8000
    sta.b at_pointer,x
.L5:
    pla
    tya
    asl a
    clc
    adc.w ring_angle_list
    phx
    tax
if !JP == 0
    lda.l ring_data_bank,x
else
    lda.l ring_tables_bank,x
endif
    plx
    clc
    adc.w ring_spin
    and.w #$03FF
    sta.b at_pointer+8,x
    txa
    clc
    adc.w #$0010
    tax
    iny
    pla
    dec a
    beq RingReturn
    jmp.w .L2

; @routine C0:709C RingNextColours
; WHAT IT DOES: Goes on to the next set of colours in a sprite's word, if told to.
; HOW: Each three entries share a palette; the caller asks three times, once for each three.
; WAITS: no.
; Entry: the sprite's word; whether to go on. Exit: the word.
    %at($C0709C, $C0709C)
RingNextColours:
    bcc .L1
    clc
    adc.w #$0200
.L1:
    rts

; @routine C0:70A3 RingSetMark
; WHAT IT DOES: Gives an entry the mark of the character who has it equipped, or none.
; HOW: Bits 0 and 1 of the entry's word at $18A0 are the character's number and one. The mark is one of
; the three sprites at $082C, given only if that character's record begins with 1. The entry's word stays
; in $1810.
; WAITS: no.
; Entry: the entry's record, its number. Exit: nothing.
    %at($C070A3, $C070A3)
RingSetMark:
    rep #$30
    stz.b at_pointer+10,x
    phx
    tya
    asl a
    tax
    lda.w ring_entry_marks,x
    sta.w ring_entry_word
    and.w #$0003
    plx
    ora.w #$0000
    beq .L3
    dec a
    asl a
    pha
    xba
    phx
    tax
    lda.l member_in_use,x
    plx
    and.w #$00FF
    dec a
    beq .L1
    lda.w #$0000
    bra .L2
.L1:
    lda.b 1,s
    asl a
    clc
    adc.w #$082C
.L2:
    sta.b at_pointer+10,x
    pla
.L3:
    rts

; @routine C0:70DB RingMarkColoursFar
; WHAT IT DOES: RingMarkColours for the other banks.
; HOW: A call with a far return.
; WAITS: no.
; Entry: the number. Exit: the upper byte of a sprite's word, in place.
    %at($C070DB, $C070DB)
RingMarkColoursFar:
    jsr.w RingMarkColours
    rtl

; @routine C0:70DF RingPaletteFar
; WHAT IT DOES: RingPalette for the other banks.
; HOW: A call with a far return.
; WAITS: no.
; Entry: the number. Exit: the palette.
    %at($C070DF, $C070DF)
RingPaletteFar:
    jsr.w RingPalette
    rtl

; @routine C0:70E3 RingMarkColours
; WHAT IT DOES: Makes the part of a sprite's word that says its colours and that it lies on top.
; HOW: The palette in bits 9 to 11 and the highest priority in bits 12 and 13.
; WAITS: no.
; Entry: the number the palette is taken by. Exit: the word, tile 0.
    %at($C070E3, $C070E3)
RingMarkColours:
    jsr.w RingPalette
    xba
    asl a
    ora.w #$3000

; @routine C0:70EB RingReturn
; WHAT IT DOES: Nothing.
; HOW: The return that two routines share.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C070EB, $C070EB)
RingReturn:
    rts

; @routine C0:70EC RingPalette
; WHAT IT DOES: Gives the sprite palette for a number, in the half that belongs to the ring's owner.
; HOW: Owner number 0 (bit 0 of $1802) has the numbers as they are, any other four more; only three bits
; count.
; WAITS: no.
; Entry: the number. Exit: the palette, 0 to 7.
    %at($C070EC, $C070EC)
RingPalette:
    sep #$20
    pha
    lda.w ring_flags
    and.b #$01
    beq .L1
    lda.b #$00
    bra .L2
.L1:
    lda.b #$04
.L2:
    clc
    adc.b 1,s
    sta.b 1,s
    pla
    rep #$20
    and.w #$0007
    rts

; @routine C0:7108 RingPlaceAndCount
; WHAT IT DOES: Finds where the ring stands on the screen and counts its entries.
; HOW: The middle lies over the character's own sprite, a little higher for the boy and the girl than for
; the sprite child; when selling 8 higher than the character's place, when buying over the shopkeeper.
; WAITS: no.
; Entry: nothing. Exit: a value whose zero (`z`) says that the ring is empty.
    %at($C07108, $C07108)
RingPlaceAndCount:
    rep #$30
    ldy.w #$FFEB
    lda.w ring_character
    and.w #$000F
    xba
    asl a
    tax
    cpx.w #$0400
    bcc .L1
    ldy.w #$FFEE
.L1:
    jsr.w RingSetMiddle
    lda.w ring_menu_kind
    and.w #$00FF
    beq RingCount
    dec a
    beq ShopRingPlace
    ldy.w #$FFF8
    jsr.w RingSetMiddle
    bra RingCount

; @routine C0:7134 RingSetMiddle
; WHAT IT DOES: Puts the ring's middle over somebody on the screen.
; HOW: From the words at $20 and $22 of the record: 8 to the left, and as far down as told.
; WAITS: no.
; Entry: the record's place behind $E000, the distance down (a negative one goes up). Exit: nothing.
    %at($C07134, $C07134)
RingSetMiddle:
    lda.l object_screen_x,x
    sec
    sbc.w #$0008
    sta.w ring_middle_x
    phy
    lda.l object_screen_y,x
    clc
    adc.b 1,s
    sta.w ring_middle_y
    ply
    rts

; @routine C0:714C ShopRingPlace
; WHAT IT DOES: Puts the ring of a shop's goods over the shopkeeper.
; HOW: The shopkeeper's record is in $183E; the address of its second part goes to $1844.
; WAITS: no.
; Entry: nothing. Exit: as RingCount.
    %at($C0714C, $C0714C)
ShopRingPlace:
    ldx.w ring_owner_record
    txa
    clc
    adc.w #$E180
    sta.w ring_record
    ldy.w #$FFCF
    jsr.w RingSetMiddle

; @routine C0:715D RingCount
; WHAT IT DOES: Counts the ring's entries and looks up how they are spread round it.
; HOW: The list at $1880 ends with $FFFF. The table at D8:FF18 gives, for each number of entries, where
; their angles are. A ring whose first entry is the end, or the bin (D8:FF16), counts as empty. The
; character's record as it is counted elsewhere goes to $1849.
; WAITS: no.
; Entry: nothing. Exit: a value whose zero (`z`) says that the ring is empty.
    %at($C0715D, $C0715D)
RingCount:
    ldx.w #$0000
.L1:
    lda.w ring_icon_list,x
    cmp.w #$FFFF
    beq .L2
    inx
    inx
    bra .L1
.L2:
    txa
    lsr a
    sep #$20
    sta.w ring_count
    rep #$20
    and.w #$00FF
    dec a
    asl a
    tax
    lda.l ring_angle_lists,x
    sta.w ring_angle_list
    lda.w ring_character
    and.w #$00FF
    asl a
    xba
    and.w #$0600
    sta.w ring_member_record
    lda.w ring_icon_list
    sec
    sbc.w #$FFFF
    beq .L3
    lda.w ring_icon_list
    sec
    sbc.l ring_bin_picture
.L3:
    rts
