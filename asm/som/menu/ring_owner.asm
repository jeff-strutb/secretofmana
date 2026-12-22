; Whose ring menu it is: the player who opened it, the character it is for, and the entry it remembers.

; @routine C0:6A5B RingNoteFirstOwner
; WHAT IT DOES: Notes in the ring's flags whether owner number 0 opened it; the sprites' colours go by it.
; HOW: Bit 0 of $1802 is set when $1820 is 0 and cleared otherwise.
; WAITS: no.
; Entry: the owner's number in $1820. Exit: nothing.
    %at($C06A5B, $C06A5B)
RingNoteFirstOwner:
    sep #$30
    phx
    lda.w ring_flags
    ldx.w ring_scratch_word
    cpx.b #$00
    bne .L1
    ora.b #$01
    bra .L2
.L1:
    and.b #$FE
.L2:
    sta.w ring_flags
    plx
    rts

; @routine C0:6A73 RingFindPad
; WHAT IT DOES: Finds which player drives a character and keeps that player's number for the ring.
; HOW: Compares the character's bit with the first two players' bytes; if neither has it, it is the third.
; The player goes as a bit into the top three bits of $1802 and as a number into $1836.
; WAITS: no.
; Entry: the character's bit (1, 2 or 4). Exit: nothing.
    %at($C06A73, $C06A73)
RingFindPad:
    sep #$30
    pha
    ldx.b #$01
    lda.b player_hero_bits
    and.b #$07
    cmp.b 1,s
    beq .L1
    ldx.b #$02
    lda.b player_hero_bits+1
    and.b #$07
    cmp.b 1,s
    beq .L1
    ldx.b #$04
.L1:
    pla
    txa
    asl a
    asl a
    asl a
    asl a
    asl a
    pha
    lda.w ring_flags
    and.b #$1F
    ora.b 1,s
    sta.w ring_flags
    pla
    txa
    lsr a
    sta.w ring_pad_number
    rts

; @routine C0:6AA5 ShopRingFindCustomer
; WHAT IT DOES: Sets the ring up for a shop: the customer is the character of the player who asked, and
; the shop's list of goods is looked up.
; HOW: The first player's byte with bit 7 set names the character (the third player's is taken without a
; look). The shop's number in $1840 leads through the table at D8:FB80 to its list, whose address goes to
; $183C.
; WAITS: no.
; Entry: the shop's number in $1840, the owner's number in $1820. Exit: nothing.
    %at($C06AA5, $C06AA5)
ShopRingFindCustomer:
    sep #$30
    stz.w ring_kind
    jsr.w RingNoteFirstOwner
    lda.b player_hero_bits
    bmi .L1
    lda.b player_hero_bits+1
    bmi .L1
    lda.b player_hero_bits+2
.L1:
    and.b #$07
    lsr a
    sta.w ring_character
    sta.w ring_opener
    asl a
    bne .L2
    inc a
.L2:
    jsr.w RingFindPad
    rep #$30
    lda.w ring_opener_record
    and.w #$00FF
    asl a
    clc
    adc.l shop_lists_pointer
    tax
    lda.l ring_data_bank,x
    sta.w ring_goods
    rts

; @routine C0:6ADE RingPickOther
; WHAT IT DOES: When the ring was asked for another character than the opener's own, picks the one it
; shows.
; HOW: The character the last ring was for is tried first, then the next one in the table at C0:6B46; if
; neither is free, the table's entry after that is taken as it is. The character's bit becomes its number
; in $1808.
; WAITS: no.
; Entry: the two characters' codes. Exit: the second code if they are the same, else what the last test
; left.
    %at($C06ADE, $C06ADE)
RingPickOther:
    sep #$30
    txa
    sta.w ring_scratch_word
    tya
    cmp.w ring_scratch_word
    bne .L1
    rts
.L1:
    lda.w ring_other_character
    tax
    jsr.w RingIsCharacterFree
    bne .L2
    inx
    jsr.w RingIsCharacterFree
    bne .L2
    lda.l ring_other_bits+1,x
.L2:
    lsr a
    sta.w ring_character
    rts

; @routine C0:6B03 RingDrivenCharacters
; WHAT IT DOES: Tells which characters are driven by a player.
; HOW: The three players' bytes, put together.
; WAITS: no.
; Entry: nothing. Exit: a bit for each character that a player has.
    %at($C06B03, $C06B03)
RingDrivenCharacters:
    lda.b player_hero_bits
    ora.b player_hero_bits+1
    ora.b player_hero_bits+2
    rts

; @routine C0:6B0A RingIsCharacterFree
; WHAT IT DOES: Tests whether a character can be given a ring by somebody else: no player drives it, it is
; there, and it is not down.
; HOW: The character's bit comes from C0:6B46. Its record at $E000, $E200 or $E400 must begin with 1, and
; bit 7 of its byte $191 must be clear; that bit is left in $1821.
; WAITS: no.
; Entry: the place in the table; a value that is handed back when the first test fails. Exit: the
; character's bit, or 0 with `z` set; and the value the last test looked at.
    %at($C06B0A, $C06B0A)
RingIsCharacterFree:
    jsr.w RingDrivenCharacters
    eor.b #$FF
    and.l ring_other_bits,x
    beq .L1
    pha
    phx
    rep #$30
    and.w #$0006
    xba
    clc
    adc.w #$E000
    tax
    lda.l at_pointer,x
    tay
    lda.l actor_condition,x
    and.w #$8000
    sta.w ring_scratch_word
    sep #$30
    plx
    pla
    cpy.b #$01
    bne .L1
    ldy.w ring_scratch_word+1
    cpy.b #$00
    bne .L1
    ora.b #$00
    rts
.L1:
    lda.b #$00
    rts

; @routine C0:6B4C RingRemember
; WHAT IT DOES: Remembers where the ring stands, so that it opens there again: the character's ring, and
; the entry chosen in it.
; HOW: $1870 to $1872 keep each character's ring; $1873, $1874 and $1875 the entry of the items, the
; girl's and the sprite's magic, $1876 the one of the settings. With an element's spells open, the spell
; goes into the element's byte at $1878: the girl's in bits 4 and 5, the sprite's in bits 0 and 1. The
; weapon ring keeps no entry, and with the armour rings open nothing is kept. A character that is not the
; opener's own is noted in $1877.
; WAITS: no.
; Entry: nothing. Exit: the high byte of the address where the ring was kept, and the low byte of the last
; slot.
    %at($C06B4C, $C06B4C)
RingRemember:
    rep #$30
    lda.w ring_character
    and.w #$00FF
    clc
    adc.w #$1870
    tax
    sep #$20
    lda.b #$08
    bit.w ring_pick_flags
    beq .L1
    jmp.w .L5
.L1:
    lda.w ring_kind
    sta.b at_pointer,x
    jsl RingEntryNumber
    lda.w ring_kind
    cmp.b #$03
    bcs .L5
    ldx.w #$1873
    ora.b #$00
    beq .L4
    ldx.w #$1876
    dec a
    bne .L4
    lda.w ring_character
    cmp.b #$01
    bne .L2
    ldx.w #$1874
    lda.w ring_pick_flags
    bpl .L4
    rep #$20
    jsl RingGirlElement
    sep #$20
    lda.w ring_entry_number
    and.b #$03
    asl a
    asl a
    asl a
    asl a
    pha
    lda.w ring_spell_entries,x
    and.b #$03
    bra .L3
.L2:
    ldx.w #$1875
    lda.w ring_pick_flags
    bpl .L4
    rep #$20
    jsl RingSpriteElement
    sep #$20
    lda.w ring_entry_number
    and.b #$03
    pha
    lda.w ring_spell_entries,x
    and.b #$30
.L3:
    ora.b 1,s
    sta.w ring_spell_entries,x
    pla
    bra .L5
.L4:
    lda.w ring_entry_number
    sta.b at_pointer,x
.L5:
    sep #$20
    lda.w ring_character
    cmp.w ring_opener
    beq .L6
    sta.w ring_other_character
.L6:
    rep #$20
    rtl

; @routine C0:6BE2 RingEntryNumber
; WHAT IT DOES: Turns the place on the ring into the number of the entry shown there.
; HOW: Adds how far the ring was turned when it opened ($182E) and goes round at the number of entries.
; The result is also kept in $1835.
; WAITS: no.
; Entry: nothing. Exit: the entry's number.
    %at($C06BE2, $C06BE2)
RingEntryNumber:
    sep #$20
    lda.w ring_entry
    clc
    adc.w ring_turned
    cmp.w ring_count
    bcc .L1
    sec
    sbc.w ring_count
.L1:
    sta.w ring_entry_number
    rtl
