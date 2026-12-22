; The title program's controller ports: up to four pads on an adapter, or one.

; @routine E0:A4E9 TitlePadFindAdapters
; WHAT IT DOES: Finds out whether an adapter for more pads hangs on each controller port.
; HOW: An adapter holds the port's second line up while the pads are latched and lets it go afterwards.
; Eight reads each are made with the latch on and off. If the answer has changed, the thread that asked for
; it is sent a message of kind 3 from sender $FE. An original bug: the message's value should be the new
; answer but is taken from the wrong place in the stack, the processor's flags as they were at the start:
; 5 when the interrupt calls this, which is what stands here.
; WAITS: no.
; Entry: X, which only goes on. Exit: A, of which only the high byte means anything.
    %title_at($E0A4E9, $E0A4E9)
TitlePadFindAdapters:
    phd
    php
    rep #$30
    sep #$20
    lda.b #$40
    xba
    lda.b #$00
    tcd
    lda.b #$FF
    sta.l WRIO
    sta.b JOYSER0
    ldy.w #$0008
.L1:
    lda.b JOYSER0
    and.b #$02
    beq .L2
    dey
    bne .L1
.L2:
    pha
    ldy.w #$0008
.L3:
    lda.b JOYSER1
    and.b #$02
    beq .L4
    dey
    bne .L3
.L4:
    asl a
    ora.b 1,s
    sta.b 1,s
    stz.b JOYSER0
    ldy.w #$0008
.L5:
    lda.b JOYSER0
    and.b #$02
    beq .L6
    dey
    bne .L5
    eor.b #$FF
    and.b 1,s
    sta.b 1,s
.L6:
    ldy.w #$0008
.L7:
    lda.b JOYSER1
    and.b #$02
    beq .L8
    dey
    bne .L7
    asl a
    eor.b #$FF
    and.b 1,s
    sta.b 1,s
.L8:
    pla
    asl a
    asl a
    asl a
    asl a
    asl a
    cmp.w title_pad_adapters
    beq .L9
    sta.w title_pad_adapters
    lda.w title_pad_adapter_thread
    beq .L9
    jsr.w TitleMessageTake
    lda.b #$FE
    sta.w title_record_head+2,x
    lda.b #$03
    sta.w title_record_head+4,x
    lda.b 1,s
    sta.w title_record_head+5,x
    lda.w title_pad_adapter_thread
    jsr.w TitleMessageSend
    lda.w title_pad_adapters
.L9:
    plp
    pld
    rts

; @routine E0:A573 TitlePadPort1First
; WHAT IT DOES: Gives the buttons of the first pad on port 1's adapter.
; HOW: The hardware has read them. A 0 is written as the second pad's word, but to $0094 in bank 0, while
; the next routine looks in bank 7F: an original bug without harm, since nothing is put there.
; WAITS: no.
; Entry: nothing. Exit: the buttons.
    %title_at($E0A573, $E0A573)
TitlePadPort1First:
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
    stz.b fp+2
    stz.b fp+4
    lda.l JOY1L
    sta.b fp+2
    lda.b fp+4
    sta.w title_pad_second_lost
    lda.b fp+2
    plb
    sep #$20
    sta.b 4,s
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:A5A4 TitlePadPort1Second
; WHAT IT DOES: Gives the buttons of the second pad on port 1's adapter.
; HOW: What the hardware has read off the port's second line, together with title_pad_second.
; WAITS: no.
; Entry: nothing. Exit: the buttons.
    %title_at($E0A5A4, $E0A5A4)
TitlePadPort1Second:
    phd
    php
    rep #$30
    lda.l JOY3L
    ora.w title_pad_second
    plp
    pld
    rts

; @routine E0:A5B2 TitlePadPort1Third
; WHAT IT DOES: Gives the buttons of the third pad on port 1's adapter.
; HOW: Has the adapter show its other two pads and reads both bit by bit. The fourth pad's word goes to
; $0094 in bank 0, while the routine for that pad looks in bank 7F: an original bug.
; WAITS: no.
; Entry: nothing. Exit: the buttons.
    %title_at($E0A5B2, $E0A5B2)
TitlePadPort1Third:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0005
    tcd
    tcs
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    rep #$20
    stz.b fp+2
    stz.b fp+4
    sep #$20
    lda.b #$BF
    sta.l WRIO
    lda.b #$10
    sta.b fp+1
.L1:
    lda.w JOYSER0
    ror a
    rep #$20
    rol.b fp+2
    ror a
    rol.b fp+4
    sep #$20
    dec.b fp+1
    bne .L1
    lda.b #$FF
    sta.l WRIO
    rep #$20
    lda.b fp+4
    sta.w title_pad_second_lost
    lda.b fp+2
    plb
    sta.b 4,s
    tsc
    clc
    adc.w #$0003
    tcs
    pla
    plp
    pld
    rts

; @routine E0:A603 TitlePadPort1Fourth
; WHAT IT DOES: Means to give the buttons of the fourth pad on port 1's adapter.
; HOW: Hands back title_pad_second, where nothing has put them.
; WAITS: no.
; Entry: nothing. Exit: that word.
    %title_at($E0A603, $E0A603)
TitlePadPort1Fourth:
    phd
    php
    rep #$30
    lda.w title_pad_second
    plp
    pld
    rts

; @routine E0:A615 TitlePadPort2First
; WHAT IT DOES: Gives the buttons of the first pad on port 2's adapter.
; HOW: As for port 1, with the same 0 written in bank 0.
; WAITS: no.
; Entry: nothing. Exit: the buttons.
    %title_at($E0A615, $E0A615)
TitlePadPort2First:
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
    stz.b fp+2
    stz.b fp+4
    lda.l JOY2L
    sta.b fp+2
    lda.b fp+4
    sta.w title_pad_second_lost
    lda.b fp+2
    plb
    sep #$20
    sta.b 4,s
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:A646 TitlePadPort2Second
; WHAT IT DOES: Gives the buttons of the second pad on port 2's adapter.
; HOW: What the hardware has read off the port's second line, together with title_pad_second.
; WAITS: no.
; Entry: nothing. Exit: the buttons.
    %title_at($E0A646, $E0A646)
TitlePadPort2Second:
    phd
    php
    rep #$30
    lda.l JOY4L
    ora.w title_pad_second
    plp
    pld
    rts

; @routine E0:A654 TitlePadPort2Third
; WHAT IT DOES: Gives the buttons of the third pad on port 2's adapter.
; HOW: As for port 1, with the same bug about the fourth pad.
; WAITS: no.
; Entry: nothing. Exit: the buttons.
    %title_at($E0A654, $E0A654)
TitlePadPort2Third:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0005
    tcd
    tcs
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    rep #$20
    stz.b fp+2
    stz.b fp+4
    sep #$20
    lda.b #$7F
    sta.l WRIO
    lda.b #$10
    sta.b fp+1
.L1:
    lda.w JOYSER1
    ror a
    rep #$20
    rol.b fp+2
    ror a
    rol.b fp+4
    sep #$20
    dec.b fp+1
    bne .L1
    lda.b #$FF
    sta.l WRIO
    rep #$20
    lda.b fp+4
    sta.w title_pad_second_lost
    lda.b fp+2
    plb
    sta.b 4,s
    tsc
    clc
    adc.w #$0003
    tcs
    pla
    plp
    pld
    rts

; @routine E0:A6A5 TitlePadPort2Fourth
; WHAT IT DOES: Means to give the buttons of the fourth pad on port 2's adapter.
; HOW: Hands back title_pad_second, where nothing has put them.
; WAITS: no.
; Entry: nothing. Exit: that word.
    %title_at($E0A6A5, $E0A6A5)
TitlePadPort2Fourth:
    phd
    php
    rep #$30
    lda.w title_pad_second
    plp
    pld
    rts

; @routine E0:A6B7 TitlePadRead
; WHAT IT DOES: Gives the buttons of one of up to five pads.
; HOW: With an adapter on port 1 the first four are its pads and the fifth is the pad on port 2, whose own
; adapter is not asked for then. With one on port 2 alone the first is the pad on port 1 and the others are
; that adapter's. Without any there are two, and for the others it gives 1, which no pad does.
; WAITS: no.
; Entry: twice the pad's number. Exit: the buttons; X as it is counted from the port.
    %title_at($E0A6B7, $E0A6B7)
TitlePadRead:
    phd
    php
    rep #$30
    sep #$20
    lda.w title_pad_adapters
    bit.b #$40
    beq .L2
    cpx.w #$0008
    bcs .L1
    jsr.w (TitlePadPort1Table,x)
    bra .L7
.L1:
    sec
    rep #$20
    txa
    sbc.w #$0006
    tax
    sep #$20
.L2:
    cpx.w #$0000
    beq .L3
    bit.b #$80
    beq .L3
    dex
    dex
    jsr.w (TitlePadPort2Table,x)
    bra .L7
.L3:
    rep #$20
    cpx.w #$0002
    beq .L4
    bcs .L5
.L4:
    lda.l JOY1L,x
    bra .L6
.L5:
    lda.w #$0001
.L6:
    sep #$20
.L7:
    plp
    pld
    rts

; @routine E0:A814 TitlePadAdapters
; WHAT IT DOES: Tells which controller ports have an adapter.
; HOW: Hands back what TitlePadFindAdapters found last.
; WAITS: no.
; Entry: nothing. Exit: bit 6 for port 1, bit 7 for port 2.
    %title_at($E0A814, $E0A814)
TitlePadAdapters:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.w title_pad_adapters
    plb
    plp
    pld
    rts

; The jump table of TitlePadRead.
    %title_at($E0A60D, $E0A60D)
TitlePadPort1Table:
    dw lo16(TitlePadPort1First)
    dw lo16(TitlePadPort1Second)
    dw lo16(TitlePadPort1Third)
    dw lo16(TitlePadPort1Fourth)

; The jump table of TitlePadRead.
    %title_at($E0A6AF, $E0A6AF)
TitlePadPort2Table:
    dw lo16(TitlePadPort2First)
    dw lo16(TitlePadPort2Second)
    dw lo16(TitlePadPort2Third)
    dw lo16(TitlePadPort2Fourth)
