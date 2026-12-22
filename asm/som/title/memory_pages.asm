; The title program's memory: bank 7F from $0000 to $7FFF in 256 pages of 128 bytes.

; @routine E0:AF3C TitleMemoryInit
; WHAT IT DOES: Clears the start of bank 7F, where the program's variables are, and sets it apart from the
; memory that is given out.
; HOW: Fills it with 0, the page tables too, and takes its pages as the first block.
; WAITS: no.
; Entry: how many bytes the variables have. Exit: nothing.
    %title_at($E0AF3C, $E0AF3C)
TitleMemoryInit:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    phx
    txy
    ldx.w #$0000
    lda.b #$00
    jsr.w TitleMemoryFill
    plx
    jsr.w TitleMemoryTake
    plb
    plp
    pld
    rts

; @routine E0:AF59 TitleMemoryTakePages
; WHAT IT DOES: Takes a run of free pages for the running thread.
; HOW: Looks from the first free page on for enough free ones in a row. The highest page ever used is kept.
; If the run begins at the first free page, the next free one behind it is looked for; else the run begins
; after the last used page that was met. The pages get the numbers of pages left, down to 1, and the thread's
; number.
; WAITS: no.
; Entry: how many pages, in the low byte. Exit: the address in bank 7F, or 0 if there is no such run.
    %title_at($E0AF59, $E0AF59)
TitleMemoryTakePages:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0005
    tcd
    tcs
    lda.b 6,s
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    sta.b fp+2
    stz.b fp+3
    jsr.w TitleThreadSelf
    sta.b fp+7
    ldx.w title_page_first_free
    stx.b fp+4
    lda.b #$00
    sec
    sbc.w title_page_first_free
    sta.b fp+1
    lda.b fp+2
    sta.b fp+6
.L1:
    lda.w title_pages_left,x
    bne .L2
    dec.b fp+6
    beq .L4
    bra .L3
.L2:
    lda.b fp+2
    sta.b fp+6
    stx.b fp+4
.L3:
    inx
    dec.b fp+1
    bne .L1
    ldx.w #$0000
    bra .L10
.L4:
    lda.b #$00
    sec
    sbc.b fp+1
    cmp.w title_page_highest
    beq .L5
    bcc .L5
    sta.w title_page_highest
.L5:
    rep #$20
    lda.b fp+4
    cmp.w title_page_first_free
    bne .L8
    clc
    adc.b fp+2
    tay
    sep #$20
.L6:
    lda.w title_pages_left,y
    beq .L7
    iny
    dec.b fp+1
    bne .L6
    ldy.w #$0000
.L7:
    sty.w title_page_first_free
    rep #$20
    lda.b fp+4
    dec a
.L8:
    inc a
    tax
    sta.b fp+4
    sep #$20
    lda.b fp+2
    sta.b fp+1
.L9:
    lda.b fp+1
    sta.w title_pages_left,x
    lda.b fp+7
    sta.w title_page_owners,x
    inx
    dec.b fp+1
    bne .L9
    rep #$20
    lda.b fp+4
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$0000
    tax
    sep #$20
.L10:
    plb
    rep #$20
    tsc
    clc
    adc.w #$0007
    tcs
    plp
    pld
    rts

; @routine E0:B00F TitleMemoryGivePages
; WHAT IT DOES: Gives back a block of memory.
; HOW: Frees its pages by the number that stands at the first one. If the address lies inside a block, only
; the pages from there on are freed and the numbers of the pages before are lowered to fit. Address 0, an
; address inside a page and a free page are passed over. A page before the first free one becomes that.
; WAITS: no.
; Entry: the address in bank 7F. Exit: nothing.
    %title_at($E0B00F, $E0B00F)
TitleMemoryGivePages:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    stx.b fp+2
    txa
    beq .L5
    sec
    sbc.w #$0000
    and.w #$007F
    bne .L5
    lda.b fp+2
    sec
    sbc.w #$0000
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.b fp+1
    rep #$20
    and.w #$00FF
    tax
    sep #$20
    lda.w title_pages_left,x
    sta.b fp+4
    beq .L4
    lda.w title_pages_left,x
    sta.b fp+6
    phx
.L1:
    stz.w title_pages_left,x
    stz.w title_page_owners,x
    inx
    dec.b fp+6
    bne .L1
    plx
    lda.b fp+4
.L2:
    dex
    lda.w title_pages_left,x
    sec
    sbc.b fp+4
    beq .L3
    bcc .L3
    sta.w title_pages_left,x
    bra .L2
.L3:
    lda.b fp+1
    cmp.w title_page_first_free
    bcs .L4
    sta.w title_page_first_free
.L4:
    rep #$20
.L5:
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine E0:B081 TitleMemoryTake
; WHAT IT DOES: Takes memory for the running thread, as it is.
; HOW: Turns the bytes into pages, rounded up.
; WAITS: no.
; Entry: how many bytes. Exit: the address in bank 7F, or 0 if there is no room.
    %title_at($E0B081, $E0B081)
TitleMemoryTake:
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
    clc
    adc.w #$007F
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    jsr.w TitleMemoryTakePages
    plb
    plp
    pld
    rts

; @routine E0:B0A1 TitleMemoryTakeFilled
; WHAT IT DOES: Takes memory for the running thread and fills it.
; HOW: Fills as many bytes as were asked for. If there was no room it fills from address 0 all the same.
; WAITS: no.
; Entry: the byte to fill with, in the low byte of A, and how many bytes. Exit: the address in bank 7F, or 0
; if there is no room.
    %title_at($E0B0A1, $E0B0A1)
TitleMemoryTakeFilled:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0003
    tcd
    tcs
    lda.b 4,s
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    sta.b fp+1
    stx.b fp+4
    jsr.w TitleMemoryTake
    stx.b fp+2
    lda.b fp+1
    ldy.b fp+4
    jsr.w TitleMemoryFill
    ldx.b fp+2
    plb
    rep #$20
    tsc
    clc
    adc.w #$0005
    tcs
    plp
    pld
    rts

; @routine E0:B0D6 TitleMemoryGive
; WHAT IT DOES: Gives back memory.
; HOW: TitleMemoryGivePages does it.
; WAITS: no.
; Entry: the address in bank 7F. Exit: nothing.
    %title_at($E0B0D6, $E0B0D6)
TitleMemoryGive:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    jsr.w TitleMemoryGivePages
    plb
    plp
    pld
    rts

; @routine E0:B0E8 TitleMemoryGiveThread
; WHAT IT DOES: Gives back all memory of a thread that has ended.
; HOW: Goes through the table of owners from its end and frees each of its pages. The lowest one becomes the
; first free page if it lies before that.
; WAITS: no.
; Entry: the thread's number in the low byte; X is not used. Exit: nothing.
    %title_at($E0B0E8, $E0B0E8)
TitleMemoryGiveThread:
    phd
    php
    rep #$30
    pha
    tsc
    tcd
    pla
    phx
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    xba
    lda.b #$00
    sta.b fp+1
    xba
    ldx.w #$0100
    txy
.L1:
    dex
    cmp.w title_page_owners,x
    bne .L2
    stz.w title_pages_left,x
    stz.w title_page_owners,x
    txy
.L2:
    dec.b fp+1
    bne .L1
    cpy.w #$0100
    beq .L3
    tya
    cmp.w title_page_first_free
    bcs .L3
    sta.w title_page_first_free
.L3:
    plb
    pla
    pla
    plp
    pld
    rts
