; Bringing a save slot back into work RAM, and starting a new game without one.

; @routine C7:51C2 SaveClearGame
; WHAT IT DOES: Sets the characters' values, the money and the settings to those of a new game.
; HOW: Clears $180 bytes from the saved part of each character's record on; the two bytes of the
; record that tell the characters apart get $80, $81 and $82. The word at $7E:A25A starts as $75, and
; the three grid settings as 15.
; WAITS: no.
; Entry: nothing. Exit: Y, the bytes left to clear: 0.
    %at($C751C2, $C75276)
SaveClearGame:
    phb
    lda.b #$7E
    pha
    plb
    ldx.w #$0000
    ldy.w #$0180
.L1:
    stz.w member_kind,x
    stz.w girl_body_kind,x
    stz.w sprite_child_body_kind,x
    inx
    dey
    bne .L1
    lda.b #$80
    sta.w member_kind
    sta.w actor_name
    inc a
    sta.w girl_body_kind
    sta.w girl_name_number
    inc a
    sta.w sprite_child_body_kind
    sta.w sprite_child_name_number
    stz.w party_money
    stz.w party_money+1
    stz.w party_money+2
    stz.w unread_after_pad_setups
    lda.b #$75
    sta.w saved_map
    stz.w saved_map+1
    lda.b #$0F
    sta.w member_grid_square
    sta.w member_grid_square+1
    sta.w member_grid_square+2
    stz.b pad_layouts
    stz.b pad_layouts+1
    stz.b pad_layouts+2
    plb
    rts

; @routine C7:557A SaveLoadSlot
; WHAT IT DOES: Loads the game from the slot chosen.
; HOW: Remembers the choice in the last byte of save memory, takes the good copy, and brings
; everything back in the order the slot keeps it; then the field code goes on with the
; loaded values, and the checksum is kept. Nothing happens when both copies are bad.
; WAITS: no.
; Entry: Y, kept for the caller. Exit: the field code's Y, or as it came for a bad slot.
    %at($C7557A, $C75621)
SaveLoadSlot:
    lda.w menu_choice
    sta.l saved_last_file
    jsr.w SavePickCopy
    lda.w menu_state
    bit.b #$04
    bne .L1
    inx
    phx
    inx
    inx
    ldy.w #$CC00
    jsr.w SaveLoadBlock
    ldy.w #$CF00
    jsr.w SaveLoadFlags
    ldy.w #$E180
    jsr.w SaveLoadBlock
    ldy.w #$E380
    jsr.w SaveLoadBlock
    ldy.w #$E580
    jsr.w SaveLoadBlock
    jsr.w SaveLoadHeads
    jsr.w SaveLoadThree
    jsr.w SaveLoadLeader
    jsr.w SaveLoadSeventeen
    jsr.w SaveLoadPair
    jsr.w SaveLoadEight
    jsr.w SaveLoadGrids
    jsr.w SaveLoadLastWord
    plx
    phx
    jsl StatusDoorPartyClear
    lda.b #$FE
    sta.l bank0(place_forbids)
    plx
    jsr.w SaveLoadSum
.L1:
    rtl

; @routine C7:583C SavePickCopy
; WHAT IT DOES: Finds the good copy of the slot chosen.
; HOW: Moves a copy of the marks down to this slot's two bits. First copy good: that one. Only the
; first bad: the second one. Both bad: bit 2 of $7E:A212 says so, and the place is the first one's.
; WAITS: no.
; Entry: nothing. Exit: where the copy starts, counted from $30:6000.
    %at($C7583C, $C758E3)
SavePickCopy:
    lda.w save_bad_copies
    sta.w save_bad_copies_shifted
    lda.w menu_choice
    pha
    rep #$20
    and.w #$00FF
    xba
    asl a
    asl a
    tax
    sep #$20
    pla
    beq .L2
.L1:
    lsr.w save_bad_copies_shifted
    lsr.w save_bad_copies_shifted
    dec a
    bne .L1
.L2:
    lda.w save_bad_copies_shifted
    bit.b #$01
    beq .L4
    bit.b #$02
    bne .L3
    rep #$20
    txa
    clc
    adc.w #$1000
    tax
    sep #$20
    bra .L4
.L3:
    lda.b #$04
    tsb.w menu_state
.L4:
    rts

; @routine C7:587A SaveLoadBlock
; WHAT IT DOES: Loads $80 bytes into work RAM.
; HOW: Byte by byte.
; WAITS: no.
; Entry: the place in the slot; the address in bank 7E. Exit: the next place.
    %at($C7587A, $C75921)
SaveLoadBlock:
    lda.b #$80
.L1:
    xba
    lda.l save_memory,x
    sta.w at_pointer,y
    inx
    iny
    xba
    dec a
    bne .L1
    rts

; @routine C7:588B SaveLoadFlags
; WHAT IT DOES: Loads the 256 event flags.
; HOW: One byte holds two flags, the first one on top; each gets a byte of its own again.
; WAITS: no.
; Entry: the place in the slot; the flags' address in bank 7E. Exit: the next place.
    %at($C7588B, $C75932)
SaveLoadFlags:
    lda.b #$80
.L1:
    xba
    lda.l save_memory,x
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w at_pointer,y
    iny
    pla
    and.b #$0F
    sta.w at_pointer,y
    iny
    inx
    xba
    dec a
    bne .L1
    rts

; @routine C7:58A8 SaveLoadHeads
; WHAT IT DOES: Loads the first six bytes of the three characters' records.
; HOW: The records are $200 bytes apart.
; WAITS: no.
; Entry: the place in the slot. Exit: the next place.
    %at($C758A8, $C7594F)
SaveLoadHeads:
    ldy.w #$E000
    lda.b #$03
    sta.w menu_count_rows
.L1:
    lda.b #$06
    phy
.L2:
    xba
    lda.l save_memory,x
    sta.w at_pointer,y
    inx
    iny
    xba
    dec a
    bne .L2
    rep #$20
    pla
    clc
    adc.w #$0200
    tay
    sep #$20
    dec.w menu_count_rows
    bne .L1
    rts

; @routine C7:58D1 SaveLoadThree
; WHAT IT DOES: Loads the three bytes at $7E:00EE.
; HOW: Byte by byte.
; WAITS: no.
; Entry: the place in the slot. Exit: the next place.
    %at($C758D1, $C75978)
SaveLoadThree:
    phb
    lda.b #$00
    pha
    plb
    ldy.w #$0000
    lda.b #$03
.L1:
    xba
    lda.l save_memory,x
    sta.w pad_layouts,y
    inx
    iny
    xba
    dec a
    bne .L1
    plb
    rts

; @routine C7:58EB SaveLoadLastWord
; WHAT IT DOES: Loads the word at $7E:0108.
; HOW: Steps over the two save numbers first.
; WAITS: no.
; Entry: the place in the slot. Exit: nothing.
    %at($C758EB, $C75992)
SaveLoadLastWord:
    inx
    inx
    rep #$20
    lda.l save_memory,x
    sta.l bank0(door_kept)
    sep #$20
    rts

; @routine C7:58FA SaveLoadLeader
; WHAT IT DOES: Gives the first player the character the leading player had when saving.
; HOW: The bit of the character goes into the first of the three players' bytes; the other two are
; cleared.
; WAITS: no.
; Entry: the place in the slot. Exit: the next place.
    %at($C758FA, $C759A1)
SaveLoadLeader:
    lda.l save_memory,x
    inx
    sta.b player_hero_bits
    stz.b player_hero_bits+1
    stz.b player_hero_bits+2
    rts

; @routine C7:5906 SaveLoadSeventeen
; WHAT IT DOES: Loads the 17 bytes at $7E:A23E.
; HOW: Byte by byte.
; WAITS: no.
; Entry: the place in the slot. Exit: the next place.
    %at($C75906, $C759AD)
SaveLoadSeventeen:
    ldy.w #$0000
    lda.b #$11
.L1:
    xba
    lda.l save_memory,x
    sta.w skin_main_colour,y
    inx
    iny
    xba
    dec a
    bne .L1
    rts

; @routine C7:591A SaveLoadEight
; WHAT IT DOES: Loads the eight bytes at $7E:A24F.
; HOW: Byte by byte.
; WAITS: no.
; Entry: the place in the slot. Exit: the next place.
    %at($C7591A, $C759C1)
SaveLoadEight:
    ldy.w #$0000
    lda.b #$08
.L1:
    xba
    lda.l save_memory,x
    sta.w skin_backgrounds,y
    inx
    iny
    xba
    dec a
    bne .L1
    rts

; @routine C7:592E SaveLoadPair
; WHAT IT DOES: Loads the word at $7E:A25A.
; HOW: One word.
; WAITS: no.
; Entry: the place in the slot. Exit: the next place.
    %at($C7592E, $C759D5)
SaveLoadPair:
    rep #$20
    lda.l save_memory,x
    sta.w saved_map
    sep #$20
    inx
    inx
    rts

; @routine C7:593C SaveLoadSum
; WHAT IT DOES: Keeps the checksum of the slot loaded.
; HOW: One word, to $7E:A23C.
; WAITS: no.
; Entry: where the sum lies in the slot. Exit: nothing.
    %at($C7593C, $C759E3)
SaveLoadSum:
    rep #$20
    lda.l save_memory,x
    sta.w save_loaded_checksum
    sep #$20
    rts

; @routine C7:5948 SaveLoadGrids
; WHAT IT DOES: Loads the three characters' grid settings.
; HOW: Byte by byte.
; WAITS: no.
; Entry: the place in the slot. Exit: the next place.
    %at($C75948, $C759EF)
SaveLoadGrids:
    ldy.w #$0000
    lda.b #$03
.L1:
    xba
    lda.l save_memory,x
    sta.w member_grid_square,y
    inx
    iny
    xba
    dec a
    bne .L1
    rts

; @routine C7:5F4A SaveStartNewGame
; WHAT IT DOES: Starts a new game from the list of save slots.
; HOW: Sets the characters to their start, puts the remembered choice right if it is no
; slot's, and with choice 0 also clears the 256 event flags and has the field code set up
; its part. The result, 3 for that and 2 for any other choice, goes to $7E:A210, the
; choice goes back to 0 and the menu is told to close.
; WAITS: no.
; Entry: nothing. Exit: Y, 0 on both ways.
    %at($C75F4A, $C75FF3)
SaveStartNewGame:
    jsr.w SaveClearGame
    lda.l saved_last_file
    cmp.b #$04
    bcc .L1
    lda.b #$00
    sta.l saved_last_file
.L1:
    lda.b #$02
    xba
    lda.w menu_choice
    bne .L3
    ldx.w #$0100
    lda.b #$00
.L2:
    sta.w event_flags_from_one,x
    dex
    bne .L2
    php
    jsl StatusDoorNewGame
    plp
    ldy.w #$0000
    lda.b #$03
    xba
.L3:
    xba
    sta.w menu_next_screen
    stz.w menu_choice
    lda.b #$01
    tsb.w menu_flags
    rtl
