; Writing the game into a save slot, both copies at once.

; @routine C7:55D6 SaveWriteSlot
; WHAT IT DOES: Saves the game in the slot chosen.
; HOW: Writes everything in the order the slot keeps it, each byte into both copies, then the
; save number, the word from $7E:0108, and last the checksum and the two marks.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C755D6, $C7567D)
SaveWriteSlot:
    jsr.w SaveFindChosenSlot
    phx
    inx
    inx
    inx
    ldy.w #$CC00
    jsr.w SaveWriteBlock
    ldy.w #$CF00
    jsr.w SaveWriteFlags
    ldy.w #$E180
    jsr.w SaveWriteBlock
    ldy.w #$E380
    jsr.w SaveWriteBlock
    ldy.w #$E580
    jsr.w SaveWriteBlock
    jsr.w SaveWriteHeads
    jsr.w SaveWriteThree
    jsr.w SaveWriteLeader
    jsr.w SaveWriteSeventeen
    jsr.w SaveWritePair
    jsr.w SaveWriteTwelve
    jsr.w SaveWriteNumber
    jsr.w SaveWriteLastWord
    plx
    jsr.w SaveWriteMarks
    rtl

; @routine C7:5618 SaveWriteNumber
; WHAT IT DOES: Gives the save its number, one more than the last one, and tells all slots.
; HOW: Takes the number kept in the first good slot, adds one (after 99 comes 1), writes it twice
; into the slot chosen and hands it on to every good slot.
; WAITS: no.
; Entry: nothing. Exit: where the slot starts.
    %at($C75618, $C756BF)
SaveWriteNumber:
    lda.w menu_choice
    sta.w menu_work_word
    jsr.w SaveFindNumber
    lda.w menu_count_rows
    inc a
    cmp.b #$64
    bcc .L1
    lda.b #$01
.L1:
    sta.w menu_count_rows
    pha
    lda.w menu_work_word
    sta.w menu_choice
    jsr.w SaveFindChosenSlot
    pla
    sta.l save_memory+695,x
    sta.l save_memory+4791,x
    sta.l save_memory+696,x
    sta.l save_memory+4792,x
    jsr.w SaveShareNumber
    lda.w menu_work_word
    sta.w menu_choice
    rts

; @routine C7:5653 SaveShareNumber
; WHAT IT DOES: Writes the newest save number into every good slot.
; HOW: A slot has two numbers: its own at $2B7, which stays, and the newest of all at $2B8, which is
; written here. The slot's checksum is made again. The choice is used to count the slots.
; WAITS: no.
; Entry: the number at $7E:A175. Exit: nothing.
    %at($C75653, $C756FA)
SaveShareNumber:
    phx
    ldy.w #$0004
    stz.w menu_choice
.L1:
    jsr.w SavePickCopy
    lda.b #$04
    bit.w menu_state
    bne .L2
    jsr.w SaveFindChosenSlot
    lda.w menu_count_rows
    sta.l save_memory+696,x
    sta.l save_memory+4792,x
    jsr.w SaveWriteMarks
.L2:
    lda.b #$04
    trb.w menu_state
    inc.w menu_choice
    dey
    bne .L1
    plx
    rts

; @routine C7:5682 SaveFindNumber
; WHAT IT DOES: Finds the number of the newest save.
; HOW: Every good slot has it, so the first good one will do; 0 when there is none.
; WAITS: no.
; Entry: nothing. Exit: nothing; the number is at $7E:A175.
    %at($C75682, $C75729)
SaveFindNumber:
    stz.w menu_choice
.L1:
    jsr.w SavePickCopy
    lda.b #$04
    bit.w menu_state
    beq .L2
    trb.w menu_state
    lda.w menu_choice
    inc a
    sta.w menu_choice
    cmp.b #$04
    bne .L1
    lda.b #$00
    bra .L3
.L2:
    lda.l save_memory+696,x
.L3:
    sta.w menu_count_rows
    rts

; @routine C7:56A9 SaveWriteMarks
; WHAT IT DOES: Makes a slot good: its two marks and its checksum, in both copies.
; HOW: $C5 at the start, $3A at the end, then the sum of the first copy for both.
; WAITS: no.
; Entry: where the slot starts. Exit: nothing.
    %at($C756A9, $C75750)
SaveWriteMarks:
    lda.b #$C5
    sta.l save_memory,x
    sta.l save_memory+4096,x
    lda.b #$3A
    sta.l save_memory+699,x
    sta.l save_memory+4795,x
    jsr.w SaveAddUp
    rep #$20
    lda.w menu_scratch
    sta.l save_memory+1,x
    sta.l save_memory+4097,x
    sep #$20
    rts

; @routine C7:56D0 SaveWriteLastWord
; WHAT IT DOES: Saves the word at $7E:0108.
; HOW: Into both copies, at $2B9.
; WAITS: no.
; Entry: where the slot starts. Exit: nothing.
    %at($C756D0, $C75777)
SaveWriteLastWord:
    rep #$20
    lda.l bank0(door_kept)
    sta.l save_memory+697,x
    sta.l save_memory+4793,x
    sep #$20
    rts

; @routine C7:56E1 SaveWriteBlock
; WHAT IT DOES: Saves $80 bytes of work RAM.
; HOW: Byte by byte into both copies.
; WAITS: no.
; Entry: the place in the slot; the address in bank 7E. Exit: the next place.
    %at($C756E1, $C75788)
SaveWriteBlock:
    lda.b #$80
.L1:
    xba
    lda.w at_pointer,y
    sta.l save_memory,x
    sta.l save_memory+4096,x
    inx
    iny
    xba
    dec a
    bne .L1
    rts

; @routine C7:56F6 SaveWriteFlags
; WHAT IT DOES: Saves the 256 event flags in half the room.
; HOW: Each flag is four bits in a byte of its own; two go into one byte, the first one on top.
; WAITS: no.
; Entry: the place in the slot; the flags' address in bank 7E. Exit: the next place.
    %at($C756F6, $C7579D)
SaveWriteFlags:
    lda.b #$80
    sta.w menu_count_rows
.L1:
    lda.w at_pointer,y
    asl a
    asl a
    asl a
    asl a
    sta.w pad_setup_bits
    lda.w at_pointer+1,y
    and.b #$0F
    ora.w pad_setup_bits
    sta.l save_memory,x
    sta.l save_memory+4096,x
    iny
    iny
    inx
    dec.w menu_count_rows
    bne .L1
    rts

; @routine C7:571E SaveWriteHeads
; WHAT IT DOES: Saves the first six bytes of the three characters' records.
; HOW: One after the other.
; WAITS: no.
; Entry: the place in the slot. Exit: the next place.
    %at($C7571E, $C757C5)
SaveWriteHeads:
    ldy.w #$E000
    jsr.w SaveWriteSix
    ldy.w #$E200
    jsr.w SaveWriteSix
    ldy.w #$E400
    jsr.w SaveWriteSix
    rts

; @routine C7:5731 SaveWriteThree
; WHAT IT DOES: Saves the three bytes at $7E:00EE.
; HOW: Byte by byte into both copies.
; WAITS: no.
; Entry: the place in the slot. Exit: the next place.
    %at($C75731, $C757D8)
SaveWriteThree:
    phb
    lda.b #$00
    pha
    plb
    lda.b #$03
    ldy.w #$0000
.L1:
    xba
    lda.w pad_layouts,y
    sta.l save_memory,x
    sta.l save_memory+4096,x
    inx
    iny
    xba
    dec a
    bne .L1
    plb
    rts

; @routine C7:574F SaveWriteLeader
; WHAT IT DOES: Saves which character the leading player controls.
; HOW: Takes the first of the three players' bytes whose top bit is set and keeps its low half, the
; bit of the character; 1, the first character, when there is none.
; WAITS: no.
; Entry: the place in the slot. Exit: the next place.
    %at($C7574F, $C757F6)
SaveWriteLeader:
    lda.b player_hero_bits
    bit.b #$80
    bne .L1
    lda.b player_hero_bits+1
    bit.b #$80
    bne .L1
    lda.b player_hero_bits+2
    bit.b #$80
    bne .L1
    lda.b #$01
.L1:
    and.b #$0F
    sta.l save_memory,x
    sta.l save_memory+4096,x
    inx
    rts

; @routine C7:576F SaveWriteSeventeen
; WHAT IT DOES: Saves the 17 bytes at $7E:A23E.
; HOW: Byte by byte into both copies.
; WAITS: no.
; Entry: the place in the slot. Exit: the next place.
    %at($C7576F, $C75816)
SaveWriteSeventeen:
    ldy.w #$0000
    lda.b #$11
.L1:
    xba
    lda.w skin_main_colour,y
    sta.l save_memory,x
    sta.l save_memory+4096,x
    inx
    iny
    xba
    dec a
    bne .L1
    rts

; @routine C7:5787 SaveWriteTwelve
; WHAT IT DOES: Saves the 12 bytes at $7E:A24F, the three grid settings among them.
; HOW: Byte by byte into both copies. The last one lies where the save number goes, which is
; written over it.
; WAITS: no.
; Entry: the place in the slot. Exit: nothing.
    %at($C75787, $C7582E)
SaveWriteTwelve:
    ldy.w #$0000
    lda.b #$0C
.L1:
    xba
    lda.w skin_backgrounds,y
    sta.l save_memory,x
    sta.l save_memory+4096,x
    inx
    iny
    xba
    dec a
    bne .L1
    rts

; @routine C7:579F SaveWritePair
; WHAT IT DOES: Saves the word at $7E:A25A.
; HOW: The whole word into the first copy, then into the second.
; WAITS: no.
; Entry: the place in the slot. Exit: the next place.
    %at($C7579F, $C75846)
SaveWritePair:
    rep #$20
    lda.w saved_map
    sta.l save_memory,x
    sta.l save_memory+4096,x
    inx
    inx
    sep #$20
    rts

; @routine C7:57B1 SaveWriteSix
; WHAT IT DOES: Saves six bytes of work RAM.
; HOW: Byte by byte into both copies.
; WAITS: no.
; Entry: the place in the slot; the address in bank 7E. Exit: the next place.
    %at($C757B1, $C75858)
SaveWriteSix:
    lda.b #$06
.L1:
    xba
    lda.w at_pointer,y
    sta.l save_memory,x
    sta.l save_memory+4096,x
    iny
    inx
    xba
    dec a
    bne .L1
    rts

; @routine C7:57C6 SaveFindChosenSlot
; WHAT IT DOES: Finds the slot chosen.
; HOW: Its number times $400.
; WAITS: no.
; Entry: nothing. Exit: where the slot starts, counted from $30:6000.
    %at($C757C6, $C7586D)
SaveFindChosenSlot:
    rep #$20
    lda.w menu_choice
    and.w #$00FF
    xba
    asl a
    asl a
    tax
    sep #$20
    rts
