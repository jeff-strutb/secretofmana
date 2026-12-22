; Which save slots are good: the mark, the checksum and the second copy of each.

; @routine C7:5BCA SaveCheckSlots
; WHAT IT DOES: Finds out which copies of the four save slots can be used.
; HOW: Clears both bytes of marks, looks for the two fixed marks in every copy, compares the
; copies, and last checks the sums. The last step pushes out everything the comparison
; wrote, so only the marks and the sums count.
; WAITS: no.
; Entry: Y, kept for the caller. Exit: Y, what the comparison left. The marks are at $7E:A215.
    %at($C75BCA, $C75C70)
SaveCheckSlots:
    stz.w save_bad_copies
    stz.w save_bad_copies_shifted
    jsr.w SaveCheckMarks
    jsr.w SaveCompareCopies
    jsr.w SaveCheckSums
    rts

; @routine C7:5BDA SaveCheckMarks
; WHAT IT DOES: Looks for the fixed marks in both copies of all four slots.
; HOW: First copy, second copy, next slot; each adds its bit to $7E:A216 from the top.
; WAITS: no.
; Entry: nothing. Exit: the carry, always clear: the last sum, $C00 + $400, does not overflow.
    %at($C75BDA, $C75C80)
SaveCheckMarks:
    lda.b #$04
    sta.w menu_count_rows
    ldx.w #$0000
.L1:
    phx
    phx
    jsr.w SaveCheckMark
    rep #$20
    pla
    clc
    adc.w #$1000
    tax
    sep #$20
    jsr.w SaveCheckMark
    rep #$20
    pla
    clc
    adc.w #$0400
    tax
    sep #$20
    dec.w menu_count_rows
    bne .L1
    rts

; @routine C7:5C04 SaveCheckMark
; WHAT IT DOES: Looks for the fixed marks in one copy of a slot.
; HOW: The first byte must be $C5 and the last one $3A. The answer goes into $7E:A216 from the
; top: 1 for a copy without the marks.
; WAITS: no.
; Entry: where the copy starts, counted from $30:6000. Exit: nothing.
    %at($C75C04, $C75CAA)
SaveCheckMark:
    lda.l save_memory,x
    cmp.b #$C5
    bne .L1
    lda.l save_memory+699,x
    cmp.b #$3A
    beq .L2
.L1:
    sec
    ror.w save_bad_copies_shifted
    bra .L3
.L2:
    clc
    ror.w save_bad_copies_shifted
.L3:
    rts

; @routine C7:5C1F SaveCheckSums
; WHAT IT DOES: Checks the sums of all four slots.
; HOW: Slot by slot, both copies each time.
; WAITS: no.
; Entry: the carry, which the first rotation takes in. Exit: nothing.
    %at($C75C1F, $C75CC5)
SaveCheckSums:
    ldx.w #$0000
    lda.b #$04
    sta.w menu_count_rows
.L1:
    phx
    jsr.w SaveCheckSum
    rep #$20
    pla
    clc
    adc.w #$0400
    tax
    sep #$20
    dec.w menu_count_rows
    bne .L1
    rts

; @routine C7:5C3B SaveCheckSum
; WHAT IT DOES: Checks the sums of both copies of one slot.
; HOW: Takes the copy's bit out of $7E:A216; a copy that has its marks is added up and the sum
; compared with the one stored. The answer goes into $7E:A215 from the top: 1 for a bad copy.
; WAITS: no.
; Entry: where the slot starts; the carry, which goes in at the top of $7E:A216. Exit: nothing.
    %at($C75C3B, $C75CE1)
SaveCheckSum:
    lda.b #$02
.L1:
    pha
    ror.w save_bad_copies_shifted
    bcs .L2
    jsr.w SaveAddUp
    lda.w menu_scratch
    cmp.l save_memory+1,x
    bne .L2
    lda.w menu_scratch+1
    cmp.l save_memory+2,x
    bne .L2
    clc
    bra .L3
.L2:
    sec
    ror.w save_bad_copies
    bra .L4
.L3:
    clc
    ror.w save_bad_copies
.L4:
    rep #$20
    txa
    clc
    adc.w #$1000
    tax
    sep #$20
    pla
    dec a
    bne .L1
    rts

; @routine C7:5C74 SaveCompareCopies
; WHAT IT DOES: Compares the first $2BB bytes of the two copies of each slot.
; HOW: Only where both copies have their marks. Two bits go into $7E:A215 from the top. Both are 1
; for a slot with a bad copy or with a difference. For two equal copies the compare
; has left the carry set and nothing clears it, so a 1 goes in there too, with the byte's old
; low bit above it; no harm, since the check of the sums that follows writes all eight bits
; again. $7E:A216 is used up on the way and put back.
; WAITS: no.
; Entry: Y, kept for the caller; the carry, which the first rotation takes in. Exit: Y, the
; bytes left of the last comparison, or as it came if there was none; the carry, always clear.
    %at($C75C74, $C75D1A)
SaveCompareCopies:
    lda.w save_bad_copies_shifted
    pha
    phb
    lda.b #$30
    pha
    plb
    ldx.w #$0000
    lda.b #$04
    sta.l menu_count_rows
.L1:
    phx
    lda.l save_bad_copies_shifted
    ror a
    bcs .L3
    ror a
    sta.l save_bad_copies_shifted
    bcs .L4
    ldy.w #$02BB
.L2:
    lda.w save_memory,x
    cmp.w save_memory+4096,x
    bne .L4
    inx
    dey
    bne .L2
    lda.l save_bad_copies
    ror a
    ror a
    sta.l save_bad_copies
    bra .L5
.L3:
    ror a
    sta.l save_bad_copies_shifted
.L4:
    lda.l save_bad_copies
    sec
    ror a
    sec
    ror a
    sta.l save_bad_copies
.L5:
    rep #$20
    pla
    clc
    adc.w #$0400
    tax
    sep #$20
    lda.l menu_count_rows
    dec a
    sta.l menu_count_rows
    bne .L1
    plb
    pla
    sta.w save_bad_copies_shifted
    rts

; @routine C7:5CDC SaveAddUp
; WHAT IT DOES: Makes the checksum of one copy of a slot.
; HOW: Adds the $2B8 bytes after the sum's own place, as 16 bits.
; WAITS: no.
; Entry: where the copy starts, counted from $30:6000. Exit: nothing; the sum is at $7E:A173.
    %at($C75CDC, $C75D82)
SaveAddUp:
    phx
    rep #$20
    lda.w #$02B8
    sta.w menu_count_inner
    stz.w menu_scratch
.L1:
    lda.l save_memory+3,x
    and.w #$00FF
    clc
    adc.w menu_scratch
    sta.w menu_scratch
    inx
    dec.w menu_count_inner
    bne .L1
    sep #$20
    plx
    rts

; @routine C7:5D00 SaveFindShownSlot
; WHAT IT DOES: Finds the slot the screen shows, in the copy to be read.
; HOW: The slot's number times $400; $1000 more when the lowest mark says the first copy is bad.
; The marks have been moved down to this slot before.
; WAITS: no.
; Entry: nothing. Exit: where the copy starts, counted from $30:6000.
    %at($C75D00, $C75DA6)
SaveFindShownSlot:
    lda.w window_kind
    and.w #$00FF
    xba
    asl a
    asl a
    tax
    lda.w save_bad_copies_shifted
    lsr a
    bcc .L1
    txa
    clc
    adc.w #$1000
    tax
.L1:
    rts
