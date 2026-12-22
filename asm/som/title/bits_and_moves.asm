; The title program's helpers for bits and for filling and moving memory.

; @routine E0:C34D TitleBitOfNumber
; WHAT IT DOES: Makes the word in which one bit is set.
; HOW: Shifts a 1 up as many times as the number's low four bits say.
; WAITS: no.
; Entry: the bit's number. Exit: the word.
    %title_at($E0C34D, $E0C34D)
TitleBitOfNumber:
    phd
    php
    rep #$30
    and.w #$000F
    tax
    lda.w #$0001
    cpx.w #$0000
    beq .L2
.L1:
    asl a
    dex
    bne .L1
.L2:
    tax
    plp
    pld
    rts

; @routine E0:C365 TitleHighestBit
; WHAT IT DOES: Finds the highest bit that is set in a word.
; HOW: Shifts the word up until a 1 falls out.
; WAITS: no.
; Entry: the word. Exit: the bit's number, or $FF for a word of 0.
    %title_at($E0C365, $E0C365)
TitleHighestBit:
    phd
    php
    rep #$30
    txa
    ldx.w #$0010
.L1:
    asl a
    bcs .L2
    dex
    bne .L1
    lda.w #$00FF
    bra .L3
.L2:
    txa
    dec a
.L3:
    plp
    pld
    rts

; @routine E0:C37D TitleMemoryFill
; WHAT IT DOES: Fills a stretch of bank 7F with one byte.
; HOW: Sets the first byte. More than 128 are filled by copying the stretch onto itself one byte further
; on; fewer in words, after the first byte if the number is odd.
; WAITS: no.
; Entry: the byte, the address in bank 7F, how many bytes. Exit: nothing.
    %title_at($E0C37D, $E0C37D)
TitleMemoryFill:
    phd
    php
    rep #$30
    sep #$20
    cpy.w #$0000
    beq .L4
    sta.w title_record_head,x
    cpy.w #$0081
    bcc .L1
    rep #$20
    tya
    txy
    iny
    dec a
    sep #$20
    beq .L4
    jsr.w TitleMemoryCopyUp
    bra .L4
.L1:
    pha
    tya
    and.b #$01
    beq .L2
    pla
    inx
    dey
    beq .L4
    pha
.L2:
    lda.b 1,s
    xba
    pla
    rep #$20
.L3:
    sta.w title_record_head,x
    inx
    inx
    dey
    dey
    bne .L3
    sep #$20
.L4:
    plp
    pld
    rts

; @routine E0:C3BF TitleMemoryCopyUp
; WHAT IT DOES: Copies a stretch of bank 7F, from its first byte on.
; HOW: 21 bytes and more with a block move that the original puts together on the stack and makes in pieces
; of up to 256 bytes, with interrupts off during each. Fewer in words, after one single byte if the number is
; odd.
; WAITS: no.
; Entry: how many bytes, from where, to where, both in bank 7F. Exit: the address behind the source.
    %title_at($E0C3BF, $E0C3BF)
TitleMemoryCopyUp:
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
    cmp.w #$0000
    bne .L1
    jmp.w .L6
.L1:
    cmp.w #$0015
    bcc .L3
    phb
    dec a
    sta.b fp+5
    sep #$20
    lda.b #$54
    sta.b fp+1
    lda.b 1,s
    sta.b fp+2
    lda.b 1,s
    sta.b fp+3
    lda.b #$6B
    sta.b fp+4
    inc.b fp+6
.L2:
    php
    lda.b #$7E
    pha
    rep #$20
    lda.w #$C411
    pha
    sep #$20
    lda.b #$00
    pha
    rep #$20
    tdc
    clc
    adc.w #$0000
    pha
    sep #$20
    lda.b #$00
    xba
    lda.b fp+5
    sei
    rtl
    plp
    sta.b fp+5
    dec.b fp+6
    bne .L2
    plb
    rep #$20
    bra .L6
.L3:
    bit.w #$0001
    beq .L4
    pha
    sep #$20
    lda.w title_record_head,x
    sta.w title_record_head,y
    rep #$20
    inx
    iny
    pla
    dec a
    beq .L6
.L4:
    lsr a
    sta.b fp+5
.L5:
    lda.w title_record_head,x
    sta.w title_record_head,y
    inx
    inx
    iny
    iny
    dec.b fp+5
    bne .L5
.L6:
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine E0:C44E TitleMemoryCopyFar
; WHAT IT DOES: Copies a stretch of memory from any bank to any other.
; HOW: 17 bytes and more with a block move that the original puts together on the stack and makes in pieces
; of up to 256 bytes, with interrupts off during each; it stays inside the two banks. Fewer in words, after
; one single byte if the number is odd. An original bug: that byte is loaded over the count, so that what
; follows goes by its value and not by the number asked for: 1 ends the copy, any other has half of the value
; less 1 copied in words, where 2 stands for 65,536 and 0 for 32,767.
; WAITS: no.
; Entry: to where and its bank, from where and its bank, how many bytes. Exit: nothing.
    %title_at($E0C44E, $E0C44E)
TitleMemoryCopyFar:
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
    lda.b #$00
    pha
    plb
    rep #$20
    lda.b fp+16
    beq .L5
    cmp.w #$0011
    bcc .L2
    dec a
    sta.b fp+16
    sep #$20
    lda.b #$54
    sta.b fp+1
    lda.b fp+12
    sta.b fp+2
    lda.b fp+15
    sta.b fp+3
    lda.b #$6B
    sta.b fp+4
    ldy.b fp+10
    ldx.b fp+13
    inc.b fp+17
.L1:
    php
    lda.b #$7E
    pha
    rep #$20
    lda.w #$C4A5
    pha
    sep #$20
    lda.b #$00
    pha
    rep #$20
    tdc
    clc
    adc.w #$0000
    pha
    sep #$20
    lda.b #$00
    xba
    lda.b fp+16
    sei
    rtl
    xba
    plp
    xba
    sta.b fp+16
    dec.b fp+17
    bne .L1
    rep #$20
    bra .L5
.L2:
    ldy.w #$0000
    bit.w #$0001
    beq .L3
    sep #$20
    lda.b [fp+13],y
    sta.b [fp+10],y
    rep #$20
    iny
    dec a
    beq .L5
.L3:
    lsr a
    tax
.L4:
    lda.b [fp+13],y
    sta.b [fp+10],y
    iny
    iny
    dex
    bne .L4
.L5:
    plb
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:C4DC TitleMemoryCopyDown
; WHAT IT DOES: Copies a stretch of bank 7F, from its last byte back, so that it can be moved up onto itself.
; HOW: 21 bytes and more with a block move that the original puts together on the stack and makes in pieces
; of up to 256 bytes, with interrupts off during each. Fewer in words, after one single byte if the number is
; odd.
; WAITS: no.
; Entry: how many bytes, from where, to where, both the first byte's address in bank 7F. Exit: nothing.
    %title_at($E0C4DC, $E0C4DC)
TitleMemoryCopyDown:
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
    cmp.w #$0000
    bne .L1
    jmp.w .L6
.L1:
    cmp.w #$0015
    bcc .L3
    phb
    dec a
    sta.b fp+5
    sep #$20
    lda.b #$44
    sta.b fp+1
    lda.b 1,s
    sta.b fp+2
    lda.b 1,s
    sta.b fp+3
    lda.b #$60
    sta.b fp+4
    clc
    rep #$20
    txa
    adc.b fp+5
    tax
    sep #$20
    clc
    rep #$20
    tya
    adc.b fp+5
    tay
    sep #$20
    inc.b fp+6
.L2:
    php
    rep #$20
    lda.w #$C536
    pha
    tdc
    clc
    adc.w #$0000
    pha
    sep #$20
    lda.b #$00
    xba
    lda.b fp+5
    sei
    rts
    xba
    plp
    xba
    sta.b fp+5
    dec.b fp+6
    bne .L2
    plb
    rep #$20
    bra .L6
.L3:
    sta.b fp+5
    clc
    txa
    adc.b fp+5
    tax
    clc
    tya
    adc.b fp+5
    tay
    lda.b fp+5
    bit.w #$0001
    beq .L4
    dex
    dey
    sep #$20
    lda.w title_record_head,x
    sta.w title_record_head,y
    rep #$20
    lda.b fp+5
    dec a
    beq .L6
.L4:
    lsr a
    sta.b fp+5
.L5:
    dex
    dex
    dey
    dey
    lda.w title_record_head,x
    sta.w title_record_head,y
    dec.b fp+5
    bne .L5
.L6:
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts
