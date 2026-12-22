; The title program's screen registers: values set at any time and written in the vertical blank.

; @routine E0:BF6E TitleRegisterInit
; WHAT IT DOES: Gets the memory for the screen registers' last values and for the records of new ones.
; HOW: 96 bytes of 0 for the values, with the brightness, CGWSEL and COLDATA set to what they are at the
; start; 256 bytes for the records, all but the first one chained as free. Both lists are empty.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0BF6E, $E0BF6E)
TitleRegisterInit:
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
    lda.w #$0000
    ldx.w #$0060
    jsr.w TitleMemoryTakeFilled
    stx.w title_register_values
    sep #$20
    lda.b #$0F
    sta.w title_record_head,x
    lda.b #$30
    sta.w title_area_memory,x
    lda.b #$E0
    sta.w title_fixed_color_value,x
    ldx.w #$0100
    jsr.w TitleMemoryTake
    rep #$20
    stx.w title_register_pool
    txa
    clc
    adc.w #$0004
    sta.w title_register_free
    tax
    ldy.w #$003E
.L1:
    clc
    adc.w #$0004
    sta.w title_record_head,x
    tax
    dey
    bne .L1
    stz.w title_record_head,x
    stz.w title_register_once
    lda.w #$02DE
    sta.w title_register_once_last
    stz.w title_register_kept
    lda.w #$02DA
    sta.w title_register_kept_last
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:BFDA TitleRegisterSetStart
; WHAT IT DOES: Sets 38 screen registers to the values the program starts with.
; HOW: A table in bank 7E has pairs of a register's low byte and its value; the value's high byte is 0.
; WAITS: no.
; Entry: nothing. Exit: the address behind the table.
    %title_at($E0BFDA, $E0BFDA)
TitleRegisterSetStart:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w #ver($6072,$6083)
    stx.b fp+2
    lda.b #$7E
    sta.b fp+4
    lda.b #$26
    sta.b fp+1
.L1:
    lda.b [fp+2]
    jsr.w TitleRegisterTake
    ldy.w #$0001
    lda.b [fp+2],y
    sta.w title_record_head+2,x
    stz.w title_record_head+3,x
    jsr.w TitleRegisterQueue
    ldx.b fp+2
    inx
    inx
    stx.b fp+2
    dec.b fp+1
    bne .L1
    plb
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:C01E TitleRegisterValues
; WHAT IT DOES: Tells where the screen registers' last values are. The first is the brightness.
; HOW: Reads the address.
; WAITS: no.
; Entry: nothing. Exit: the address in bank 7F.
    %title_at($E0C01E, $E0C01E)
TitleRegisterValues:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_register_values
    plb
    plp
    pld
    rts

; @routine E0:C030 TitleRegisterTake
; WHAT IT DOES: Takes a record for a new value of a screen register, with the last value in it.
; HOW: Unhooks the first free one, with interrupts off, and writes the register's number into it. A table
; says where the last value is: at the register's own number, or for one that is written twice at a place
; of 16 bits. Always 16 bits are fetched.
; WAITS: no.
; Entry: the register's low byte in the low byte of A. Exit: the record's address in bank 7F in X, or 0 if
; none is free. Of A only the high byte means anything: that of the last value, or as it came if there was
; no record.
    %title_at($E0C030, $E0C030)
TitleRegisterTake:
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
    rep #$20
    ldx.w title_register_free
    beq .L2
    php
    sei
    and.w #$00FF
    pha
    lda.w title_record_head,x
    sta.w title_register_free
    pla
    sta.w title_record_head,x
    txy
    tax
    lda.l title_register_kinds,x
    and.w #$00FF
    beq .L1
    cmp.w #$0001
    beq .L1
    tax
.L1:
    txa
    clc
    adc.w title_register_values
    tax
    lda.w title_record_head,x
    sta.w title_record_head+2,y
    tyx
    plp
.L2:
    plb
    plp
    pld
    rts

; @routine E0:C077 TitleRegisterGive
; WHAT IT DOES: Gives a record back without its value being written.
; HOW: Hooks it in before the first free one, with interrupts off. 0 is passed over. Nothing in the program
; calls it.
; WAITS: no.
; Entry: the record's address in bank 7F. Exit: nothing.
    %title_at($E0C077, $E0C077)
TitleRegisterGive:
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
    lda.w title_register_free
    sta.w title_record_head,x
    stx.w title_register_free
    plp
.L1:
    plb
    plp
    pld
    rts

; @routine E0:C097 TitleRegisterQueue
; WHAT IT DOES: Puts a record with a new value at the end of the list that the next vertical blank writes.
; HOW: Its offset in the pool goes into the link byte of the last one, with interrupts off. 0 is passed over.
; WAITS: no.
; Entry: the record's address in bank 7F. Exit: A, of which only the high byte means anything: that of the
; offset, always 0.
    %title_at($E0C097, $E0C097)
TitleRegisterQueue:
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
    sbc.w title_register_pool
    sep #$20
    ldy.w title_register_once_last
    sta.w title_record_head+1,y
    stz.w title_record_head+1,x
    rep #$20
    stx.w title_register_once_last
    plp
.L1:
    plb
    plp
    pld
    rts

; @routine E0:C0C2 TitleRegisterCount
; WHAT IT DOES: Tells how many registers the coming vertical blank has to write. The interrupt uses it to
; see how much time is left for transfers.
; HOW: Goes through both lists.
; WAITS: no.
; Entry: nothing. Exit: the number.
    %title_at($E0C0C2, $E0C0C2)
TitleRegisterCount:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    ldx.w #$0000
    ldy.w #$02DA
.L1:
    lda.w title_record_head+1,y
    and.w #$00FF
    beq .L2
    clc
    adc.w title_register_pool
    tay
    inx
    bra .L1
.L2:
    ldy.w #$02DE
.L3:
    lda.w title_record_head+1,y
    and.w #$00FF
    beq .L4
    clc
    adc.w title_register_pool
    tay
    inx
    bra .L3
.L4:
    txa
    plb
    plp
    pld
    rts

; @routine E0:C0FD TitleRegisterWrite
; WHAT IT DOES: Writes the new values to the screen registers. The interrupt calls it in the vertical blank.
; HOW: First the list whose records stay (nothing in the program ever hooks one in), then the one of those
; to be written once. A table says for each register if its value is a byte, if the high byte belongs to
; the next register, or if both go to the same one, low byte first.
; WAITS: no.
; Entry: X, which is handed back if there was nothing to write. Exit: the last register's low byte.
    %title_at($E0C0FD, $E0C0FD)
TitleRegisterWrite:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.w #$2100
    sta.b fp+1
    lda.w #$0000
    sta.b fp+3
    ldy.w #$02DA
.L1:
    lda.w title_record_head+1,y
    and.w #$00FF
    beq .L4
    clc
    adc.w title_register_pool
    tay
    pha
    lda.w title_record_head,y
    and.w #$00FF
    tax
    lda.w title_record_head+2,y
    sep #$20
    txy
    sta.b [fp+1],y
    lda.l title_register_kinds,x
    beq .L3
    cmp.b #$01
    bne .L2
    iny
.L2:
    xba
    sta.b [fp+1],y
.L3:
    ply
    rep #$20
    bra .L1
.L4:
    ldy.w #$02DE
.L5:
    lda.w title_record_head+1,y
    and.w #$00FF
    beq .L8
    clc
    adc.w title_register_pool
    tay
    pha
    lda.w title_record_head,y
    and.w #$00FF
    tax
    lda.w title_record_head+2,y
    sep #$20
    txy
    sta.b [fp+1],y
    lda.l title_register_kinds,x
    beq .L7
    cmp.b #$01
    bne .L6
    iny
.L6:
    xba
    sta.b [fp+1],y
.L7:
    ply
    rep #$20
    bra .L5
.L8:
    plb
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:C18B TitleRegisterKeep
; WHAT IT DOES: Notes the values that were just written as the registers' last ones and gives the records
; back. The interrupt calls it after the writing.
; HOW: Goes through both lists as TitleRegisterWrite does. A register that is written twice has its low byte
; at its number and all 16 bits at another place. The second list's records go back one by one, each once
; the next has been found, and the list is then empty.
; WAITS: no.
; Entry: X, which is handed back if there was nothing to note. Exit: the last register's low byte.
    %title_at($E0C18B, $E0C18B)
TitleRegisterKeep:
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
    lda.w title_register_values
    sta.b fp+1
    ldy.w #$02DA
.L1:
    lda.w title_record_head+1,y
    and.w #$00FF
    beq .L4
    clc
    adc.w title_register_pool
    tax
    pha
    lda.w title_record_head,x
    and.w #$00FF
    tay
    lda.w title_record_head+2,x
    sep #$20
    sta.b (fp+1),y
    tyx
    lda.l title_register_kinds,x
    beq .L3
    cmp.b #$01
    bne .L2
    iny
    xba
    sta.b (fp+1),y
    bra .L3
.L2:
    lda.b (fp+1),y
    rep #$20
    pha
    lda.l title_register_kinds,x
    and.w #$00FF
    tay
    pla
    sta.b (fp+1),y
    sep #$20
.L3:
    ply
    rep #$20
    bra .L1
.L4:
    ldy.w #$02DE
.L5:
    lda.w title_record_head+1,y
    and.w #$00FF
    beq .L9
    clc
    adc.w title_register_pool
    tax
    pha
    cpy.w #$02DE
    beq .L6
    lda.w title_register_free
    sta.w title_record_head,y
    sty.w title_register_free
.L6:
    lda.w title_record_head,x
    and.w #$00FF
    tay
    lda.w title_record_head+2,x
    sep #$20
    sta.b (fp+1),y
    tyx
    lda.l title_register_kinds,x
    beq .L8
    cmp.b #$01
    bne .L7
    iny
    xba
    sta.b (fp+1),y
    bra .L8
.L7:
    lda.b (fp+1),y
    rep #$20
    pha
    lda.l title_register_kinds,x
    and.w #$00FF
    tay
    pla
    sta.b (fp+1),y
    sep #$20
.L8:
    ply
    rep #$20
    bra .L5
.L9:
    cpy.w #$02DE
    beq .L10
    lda.w title_register_free
    sta.w title_record_head,y
    sty.w title_register_free
.L10:
    stz.w title_register_once
    lda.w #$02DE
    sta.w title_register_once_last
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts
