; Small copies in work RAM that the title program puts off to the vertical blank.

; @routine E0:C8C8 TitleCopyInit
; WHAT IT DOES: Makes the pool of copy records and the two lists, empty.
; HOW: Takes 256 bytes, chains the 31 records after the first one as free, and sets each list's last place
; to its own head.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0C8C8, $E0C8C8)
TitleCopyInit:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    ldx.w #$0100
    jsr.w TitleMemoryTake
    stx.w title_copy_pool
    txa
    clc
    adc.w #$0008
    sta.w title_copy_free
    tax
    ldy.w #$001E
.L1:
    clc
    adc.w #$0008
    sta.w title_record_head,x
    tax
    dey
    bne .L1
    stz.w title_record_head,x
    stz.w title_copy_once
    lda.w #$02FE
    sta.w title_copy_once_last
    stz.w title_copy_kept
    lda.w #$02FA
    sta.w title_copy_kept_last
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:C915 TitleCopyTake
; WHAT IT DOES: Takes a free copy record.
; HOW: Unhooks the first of the free ones, with interrupts off, and sets its target bank to 7F and its count
; to 0.
; WAITS: no.
; Entry: nothing. Exit: the record's address in bank 7F, or 0 if none is free.
    %title_at($E0C915, $E0C915)
TitleCopyTake:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    ldx.w title_copy_free
    beq .L1
    php
    sei
    lda.w title_record_head,x
    sta.w title_copy_free
    lda.w #$007F
    sta.w title_record_head+3,x
    plp
.L1:
    plb
    plp
    pld
    rts

; @routine E0:C93A TitleCopyGive
; WHAT IT DOES: Gives a copy record back.
; HOW: Hooks it in before the first free one, with interrupts off. 0 is passed over.
; WAITS: no.
; Entry: the record's address in bank 7F. Exit: nothing.
    %title_at($E0C93A, $E0C93A)
TitleCopyGive:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    txa
    beq .L1
    php
    sei
    lda.w title_copy_free
    sta.w title_record_head,x
    stx.w title_copy_free
    plp
.L1:
    plb
    plp
    pld
    rts

; @routine E0:C95A TitleCopyQueue
; WHAT IT DOES: Puts a filled copy record at the end of the list that the next vertical blank works off.
; HOW: Its offset in the pool goes into the link byte of the last one, with interrupts off. 0 is passed over.
; WAITS: no.
; Entry: the record's address in bank 7F. Exit: nothing.
    %title_at($E0C95A, $E0C95A)
TitleCopyQueue:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    txa
    beq .L1
    php
    sei
    sec
    sbc.w title_copy_pool
    sep #$20
    ldy.w title_copy_once_last
    sta.w title_record_head,y
    stz.w title_record_head,x
    rep #$20
    stx.w title_copy_once_last
    plp
.L1:
    plb
    plp
    pld
    rts

; @routine E0:C985 TitleCopyRun
; WHAT IT DOES: Makes one copy.
; HOW: Up to three bytes come out of the record itself. More, up to 256, are moved from the address in the
; record. An original bug lies there: it pushes each 24-bit address with the bank below the address, while
; the mover wants it above, so the mover is given the bank as the address' low byte, and the address one
; byte up. No record in the program is that long, so it does not show.
; WAITS: no.
; Entry: the record's address in bank 7F. Exit: nothing.
    %title_at($E0C985, $E0C985)
TitleCopyRun:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    lda.w title_record_head+4,x
    and.w #$00FF
    bne .L1
    lda.w #$0100
.L1:
    cmp.w #$0004
    bcs .L3
    sta.b fp+1
    lda.w title_record_head+1,x
    sta.b fp+2
    sep #$20
    lda.w title_record_head+3,x
    sta.b fp+4
    ldy.w #$0000
.L2:
    lda.w title_record_head+5,x
    sta.b [fp+2],y
    inx
    iny
    dec.b fp+1
    bne .L2
    bra .L4
.L3:
    pha
    ldy.w title_record_head+5,x
    phy
    sep #$20
    lda.w title_record_head+7,x
    pha
    ldy.w title_record_head+1,x
    phy
    lda.w title_record_head+3,x
    pha
    jsr.w TitleMemoryCopyFar
    rep #$20
    tsc
    clc
    adc.w #$0008
    tcs
    sep #$20
.L4:
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:C9E5 TitleCopyRunAll
; WHAT IT DOES: Makes all copies that are due. The interrupt calls it in the vertical blank.
; HOW: Goes through the list whose records stay and are run every time (nothing in the program ever hooks one
; in), then through the list of those to be made once, giving each record back. That list is then empty.
; WAITS: no.
; Entry: nothing. Exit: the last record's address, or the second list's head if it had none.
    %title_at($E0C9E5, $E0C9E5)
TitleCopyRunAll:
    phd
    php
    rep #$30
    phb
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    ldx.w #$02FA
.L1:
    lda.w title_record_head,x
    and.w #$00FF
    beq .L2
    clc
    adc.w title_copy_pool
    tax
    phx
    jsr.w TitleCopyRun
    plx
    bra .L1
.L2:
    ldx.w #$02FE
    lda.w title_record_head,x
    and.w #$00FF
    beq .L4
.L3:
    clc
    adc.w title_copy_pool
    tax
    phx
    jsr.w TitleCopyRun
    plx
    lda.w title_record_head,x
    pha
    jsr.w TitleCopyGive
    pla
    and.w #$00FF
    bne .L3
.L4:
    stz.w title_copy_once
    lda.w #$02FE
    sta.w title_copy_once_last
    plb
    sep #$20
    pla
    pla
    pla
    plp
    pld
    rts
