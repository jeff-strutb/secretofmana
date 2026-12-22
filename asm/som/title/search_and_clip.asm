; Sorted word tables and rectangles in the title program's bank 7F.

; @routine E0:C583 TitleSortedFind
; WHAT IT DOES: Finds a word in a table of words sorted upwards, or the place where it belongs.
; HOW: Halves the stretch between the first and the last place until the word is met or the stretch is
; empty. The middle is made of the sum of two addresses, 17 bits of it, and brought to an even address, so
; the table must start at one. The original also hands back Y, which is the word if it was found and 0 if
; not.
; WAITS: no.
; Entry: how many words, the table's address in bank 7F, the word. Exit: the address where the word is, or
; where it is to go.
    %title_at($E0C583, $E0C583)
TitleSortedFind:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0002
    tcd
    tcs
    lda.b 3,s
    stx.b fp+1
    asl a
    beq .L3
    clc
    adc.b fp+1
    sta.b fp+3
    clc
    adc.b fp+1
.L1:
    ror a
    and.w #$FFFE
    tax
    tya
    cmp.w title_record_head,x
    beq .L4
    bcc .L2
    inx
    inx
    stx.b fp+1
    txa
    cmp.b fp+3
    beq .L3
    clc
    adc.b fp+3
    bra .L1
.L2:
    stx.b fp+3
    txa
    cmp.b fp+1
    beq .L3
    clc
    adc.b fp+1
    bra .L1
.L3:
    ldy.w #$0000
.L4:
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:C5D1 TitleSortedInsert
; WHAT IT DOES: Puts a word into a sorted table of words, making room for it.
; HOW: Looks for the place, moves what lies from there on two bytes up, and stores the word. An empty table
; takes the word at its start, and a word that is larger than all others goes to the end with no move. The
; caller counts the words. Nothing in the program calls it.
; WAITS: no.
; Entry: how many words there are, the table's address in bank 7F, the word. Exit: nothing.
    %title_at($E0C5D1, $E0C5D1)
TitleSortedInsert:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    lda.b 5,s
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    rep #$20
    stx.b fp+1
    sty.b fp+3
    sta.b fp+5
    cmp.w #$0000
    beq .L1
    jsr.w TitleSortedFind
    txa
    sec
    sbc.b fp+1
    lsr a
    sec
    sbc.b fp+5
    beq .L1
    eor.w #$FFFF
    inc a
    asl a
    txy
    iny
    iny
    phx
    jsr.w TitleMemoryCopyDown
    plx
.L1:
    lda.b fp+3
    sta.w title_record_head,x
    plb
    sta.b 5,s
    tsc
    clc
    adc.w #$0004
    tcs
    pla
    plp
    pld
    rts

; @routine E0:C621 TitleRectClip
; WHAT IT DOES: Makes the rectangle that two rectangles have in common.
; HOW: The smaller of the right and bottom edges, the larger of the left and top ones. If nothing is left
; between them all four words become 0. The original leaves 1 in A for a real rectangle and 0 for an empty
; one. Nothing in the program calls it.
; WAITS: no.
; Entry: where the result goes, the two rectangles, all in bank 7F. Exit: nothing.
    %title_at($E0C621, $E0C621)
TitleRectClip:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0008
    tcd
    tcs
    lda.b 9,s
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    rep #$20
    sta.b fp+1
    lda.w title_record_head+4,x
    cmp.w title_record_head+4,y
    bcc .L1
    lda.w title_record_head+4,y
.L1:
    sta.b fp+7
    lda.w title_record_head+6,x
    cmp.w title_record_head+6,y
    bcc .L2
    lda.w title_record_head+6,y
.L2:
    sta.b fp+9
    lda.w title_record_head,x
    cmp.w title_record_head,y
    bcs .L3
    lda.w title_record_head,y
.L3:
    cmp.b fp+7
    bcs .L5
    sta.b fp+3
    lda.w title_record_head+2,x
    cmp.w title_record_head+2,y
    bcs .L4
    lda.w title_record_head+2,y
.L4:
    cmp.b fp+9
    bcs .L5
    sta.b fp+5
    ldx.b fp+1
    lda.b fp+3
    sta.w title_record_head,x
    lda.b fp+5
    sta.w title_record_head+2,x
    lda.b fp+7
    sta.w title_record_head+4,x
    lda.b fp+9
    sta.w title_record_head+6,x
    lda.w #$0001
    bra .L6
.L5:
    ldx.b fp+1
    stz.w title_record_head,x
    stz.w title_record_head+2,x
    stz.w title_record_head+4,x
    stz.w title_record_head+6,x
    lda.w #$0000
.L6:
    plb
    sta.b 9,s
    tsc
    clc
    adc.w #$0008
    tcs
    pla
    plp
    pld
    rts
