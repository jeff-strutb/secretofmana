; Reading the packed picture: codes of different lengths, looked up in a tree bit by bit.

; @routine E0:A061 TitleBitsInit
; WHAT IT DOES: Gets the memory for the tree of the codes.
; HOW: 1536 bytes of 0.
; WAITS: no.
; Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
    %title_at($E0A061, $E0A061)
TitleBitsInit:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$00
    ldx.w #$0600
    jsr.w TitleMemoryTakeFilled
    stx.w title_code_tree
    plb
    plp
    pld
    rts

; @routine E0:A07B TitleBitsFree
; WHAT IT DOES: Gives the memory of the tree back.
; HOW: Hands its address to the memory routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0A07B, $E0A07B)
TitleBitsFree:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_code_tree
    jsr.w TitleMemoryGive
    plb
    plp
    pld
    rts

; @routine E0:A090 TitleBitsMakeTree
; WHAT IT DOES: Builds the tree of the codes from the table at the start of the packed picture.
; HOW: The table's second byte is the number of forks. Each fork has two bytes, how many forks on its two
; branches lead. Then come the values, one more than the forks, a byte each.
; WAITS: no.
; Entry: the table's bank in the low byte, its address. Exit: the table's first word: the first light of
; the picture, and the number of forks in the high byte.
    %title_at($E0A090, $E0A090)
TitleBitsMakeTree:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$000B
    tcd
    tcs
    lda.b 12,s
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    rep #$20
    sta.b fp+3
    stx.b fp+1
    ldy.w #$0000
    lda.b [fp+1],y
    xba
    and.w #$00FF
    inc a
    sta.b fp+6
    dec a
    sta.b fp+4
    iny
    iny
    ldx.w title_code_tree
    txa
    clc
    adc.w #$03FC
    sta.b fp+10
.L1:
    stx.b fp+8
    lda.b [fp+1],y
    iny
    iny
    sta.b fp+12
    and.w #$00FF
    inc a
    asl a
    asl a
    clc
    adc.b fp+8
    cmp.b fp+10
    bcc .L2
    sec
    sbc.b fp+10
    lsr a
    clc
    adc.b fp+10
.L2:
    sta.w title_record_head,x
    lda.b fp+13
    and.w #$00FF
    inc a
    asl a
    asl a
    clc
    adc.b fp+8
    cmp.b fp+10
    bcc .L3
    sec
    sbc.b fp+10
    lsr a
    clc
    adc.b fp+10
.L3:
    sta.w title_record_head+2,x
    clc
    txa
    adc.w #$0004
    tax
    dec.b fp+4
    bne .L1
    lda.b fp+6
    sta.b fp+4
    ldx.b fp+10
.L4:
    lda.b [fp+1],y
    iny
    and.w #$00FF
    sta.w title_record_head,x
    inx
    inx
    dec.b fp+4
    bne .L4
    lda.b [fp+1]
    plb
    sta.b 12,s
    tsc
    clc
    adc.w #$000B
    tcs
    pla
    plp
    pld
    rts

; @routine E0:A12E TitleBitsOpen
; WHAT IT DOES: Sets a reader to the start of packed bits.
; HOW: Writes down the address; no bits are at hand and no zeros to come.
; WAITS: no.
; Entry: the bits' bank, the reader's place in bank 7F, the bits' address. Exit: nothing.
    %title_at($E0A12E, $E0A12E)
TitleBitsOpen:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    sta.w title_record_head+2,x
    rep #$20
    tya
    sta.w title_record_head,x
    stz.w title_record_head+4,x
    stz.w title_record_head+6,x
    plb
    plp
    pld
    rts

; @routine E0:A14E TitleBitsReadCode
; WHAT IT DOES: Reads one code and gives the value it stands for.
; HOW: Starts at the tree's first fork; a 0 bit takes the first branch, a 1 bit the second, until the word
; found is a value. New bits come 16 at a time, the first byte's highest bit first.
; WAITS: no.
; Entry: the reader's place in bank 7F. Exit: the value.
    %title_at($E0A14E, $E0A14E)
TitleBitsReadCode:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    lda.w title_record_head,x
    sta.b fp+1
    lda.w title_record_head+2,x
    sta.b fp+3
    ldy.w title_code_tree
.L1:
    lda.w title_record_head+6,x
    bit.w #$00FF
    bne .L2
    clc
    adc.w #$0010
    sta.w title_record_head+6,x
    lda.b [fp+1]
    xba
    sta.w title_record_head+4,x
    inc.b fp+1
    inc.b fp+1
.L2:
    dec.w title_record_head+6,x
    asl.w title_record_head+4,x
    bcc .L3
    iny
    iny
.L3:
    lda.w title_record_head,y
    tay
    lda.w title_record_head,y
    bit.w #$FF00
    bne .L1
    tay
    lda.b fp+1
    sta.w title_record_head,x
    tya
    sep #$20
    sta.b 4,s
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:A1A7 TitleBitsReadNumber
; WHAT IT DOES: Reads the next number, from -64 to 63.
; HOW: A value with bit 7 stands for a run of zeros, one more than its other bits say; the rest of the run
; is kept in the reader. Otherwise bit 6 is the number's sign.
; WAITS: no.
; Entry: the reader's place in bank 7F. Exit: the number.
    %title_at($E0A1A7, $E0A1A7)
TitleBitsReadNumber:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.w title_record_head+7,x
    bit.b #$80
    bne .L1
    jsr.w TitleBitsReadCode
    sta.w title_record_head+7,x
.L1:
    bit.b #$80
    beq .L2
    dec a
    sta.w title_record_head+7,x
    lda.b #$00
    xba
    lda.b #$00
    bra .L4
.L2:
    bit.b #$40
    beq .L3
    ora.b #$80
    xba
    lda.b #$FF
    xba
    bra .L4
.L3:
    xba
    lda.b #$00
    xba
.L4:
    plb
    plp
    pld
    rts
