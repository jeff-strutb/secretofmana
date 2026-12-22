; The title program's transfers: taking a record, asking for it to be sent, giving it back.

; @routine E0:8F08 TitleTransferInit
; WHAT IT DOES: Gets the memory for the transfers.
; HOW: 512 bytes of 0 for the 32 records, and 96 bytes of 0: first the queue, 64 bytes on the owners'
; counters. Another 192 bytes are taken that nothing uses. The queue is empty.
; WAITS: no.
; Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
    %title_at($E08F08, $E08F08)
TitleTransferInit:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w #$0200
    lda.b #$00
    jsr.w TitleMemoryTakeFilled
    stx.w title_transfers
    lda.b #$00
    ldx.w #$0060
    jsr.w TitleMemoryTakeFilled
    stx.w title_transfer_queue
    rep #$20
    clc
    txa
    adc.w #$0040
    tax
    stx.w title_transfer_counters
    ldx.w #$00C0
    jsr.w TitleMemoryTake
    stx.w title_transfer_spare
    stz.w title_transfers_queued
    plb
    plp
    pld
    rts

; @routine E0:8F44 TitleTransferFreeAll
; WHAT IT DOES: Gives back the memory of the transfers.
; HOW: The three blocks one after the other. Nothing in the program calls it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E08F44, $E08F44)
TitleTransferFreeAll:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_transfers
    jsr.w TitleMemoryGive
    ldx.w title_transfer_queue
    jsr.w TitleMemoryGive
    ldx.w title_transfer_spare
    jsr.w TitleMemoryGive
    plb
    plp
    pld
    rts

; @routine E0:8F65 TitleTransferTakeCounter
; WHAT IT DOES: Meant to find a free one among the owners' counters and count it up to 1.
; HOW: It never steps on to the next counter: it reads the first one up to 32 times, and counts it up if
; it is 0. The original leaves the counter's number, from 1, or 33 for none, in A's low byte. Nothing in
; the program calls it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E08F65, $E08F65)
TitleTransferTakeCounter:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_transfer_counters
    ldy.w #$0020
.L1:
    lda.w title_record_head,x
    beq .L2
    dey
    bne .L1
.L2:
    tya
    beq .L3
    inc.w title_record_head,x
.L3:
    sec
    sbc.b #$20
    eor.b #$FF
    inc a
    inc a
    plb
    plp
    pld
    rts

; @routine E0:8F8F TitleTransferTakeChannel
; WHAT IT DOES: Finds a DMA channel for a transfer made line by line.
; HOW: Looks from channel 7 down to channel 0 for one without an owner, writes down the running thread's
; number as its owner and the channel's bit in the record. If all are in use the record is freed again.
; WAITS: no.
; Entry: the record's address in bank 7F. Exit: the same, or 0 if there is no channel.
    %title_at($E08F8F, $E08F8F)
TitleTransferTakeChannel:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    stx.b fp+1
    ldx.w #$0008
.L1:
    lda.w title_before_channel_owners,x
    beq .L2
    dex
    bne .L1
    ldx.b fp+1
    stz.w title_record_head+15,x
    ldx.w #$0000
    bra .L3
.L2:
    phx
    jsr.w TitleThreadSelf
    plx
    sta.w title_before_channel_owners,x
    txa
    dec a
    jsr.w TitleBitOfNumber
    txa
    ldx.b fp+1
    sta.w title_record_head+9,x
.L3:
    pla
    pla
    plp
    pld
    rts

; @routine E0:8FC7 TitleTransferTake
; WHAT IT DOES: Takes a free transfer record and fills in what its kind settles: the DMA mode, the
; register it goes to and the step of the video memory's address.
; HOW: Kinds in bits 0 to 2: 1 video memory, 2 colors, 3 work RAM, 4 sprites, 5 line by line, the last
; with a channel of its own; bit 3 asks for the source's memory to be given back once it is sent. An owner
; from 1 to 32 has its counter raised. When no record is free it has the queue sent and tries again a
; frame later; with owner $FF it gives up at once. A table for each of the settings has five entries, one
; a kind.
; WAITS: for a free record, a frame at a time, unless the owner is $FF.
; Entry: the kind and its bits in the low byte, the owner in the high byte. Exit: the record's address in
; bank 7F, or 0 if there is none.
    %title_at($E08FC7, $E08FC7)
TitleTransferTake:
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
    rep #$20
    pha
    sep #$20
.L1:
    ldx.w title_transfers
    ldy.w #$0020
.L2:
    lda.w title_record_head+15,x
    beq .L4
    clc
    rep #$20
    txa
    adc.w #$0010
    tax
    sep #$20
    dey
    bne .L2
    lda.b 2,s
    inc a
    beq .L3
    jsr.w TitleTransferSend
    ldx.w #$0001
    jsr.w TitleThreadWait
    bra .L1
.L3:
    ldx.w #$0000
    pla
    pla
    bra .L7
.L4:
    rep #$20
    pla
    sep #$20
    sta.w title_record_head+15,x
    xba
    sta.w title_record_head+13,x
    phx
    cmp.b #$00
    beq .L6
    cmp.b #$20
    beq .L5
    bcs .L6
.L5:
    dec a
    rep #$20
    and.w #$00FF
    clc
    adc.w title_transfer_counters
    tax
    sep #$20
    inc.w title_record_head,x
.L6:
    plx
    lda.b #$00
    xba
    lda.w title_record_head+15,x
    and.b #$07
    dec a
    txy
    tax
    lda.l title_transfer_modes,x
    sta.w title_record_head,y
    lda.l title_transfer_steps,x
    sta.w title_record_head+9,y
    lda.l title_transfer_registers,x
    sta.w title_record_head+1,y
    tyx
    lda.w title_record_head+15,x
    cmp.b #$05
    bne .L7
    jsr.w TitleTransferTakeChannel
.L7:
    plb
    pla
    pla
    plp
    pld
    rts

; @routine E0:9066 TitleTransferGive
; WHAT IT DOES: Gives a transfer record back.
; HOW: Its owner's counter goes down; an original slip makes it 0 from 2 as well as from 1. A transfer
; line by line is also taken out of the channels in use, its channel loses its owner, and if that is
; channel 0 the note that has it set up again after each vertical blank is cleared.
; WAITS: no.
; Entry: the record's address in bank 7F; 0 does nothing. Exit: nothing.
    %title_at($E09066, $E09066)
TitleTransferGive:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    cpx.w #$0000
    beq .L6
    lda.w title_record_head+13,x
    beq .L4
    cmp.b #$20
    beq .L1
    bcs .L4
.L1:
    dec a
    rep #$20
    and.w #$00FF
    clc
    adc.w title_transfer_counters
    tay
    sep #$20
    lda.w title_record_head,y
    dec a
    cmp.b #$01
    beq .L2
    bcs .L3
.L2:
    lda.b #$00
.L3:
    sta.w title_record_head,y
.L4:
    lda.w title_record_head+15,x
    cmp.b #$05
    bne .L5
    lda.w title_record_head+9,x
    eor.b #$FF
    and.w title_line_channels
    sta.w title_line_channels
    lda.w title_record_head+9,x
    phx
    rep #$20
    and.w #$00FF
    tax
    jsr.w TitleHighestBit
    and.w #$0007
    tax
    sep #$20
    stz.w title_line_channel_owners,x
    plx
    lda.w title_record_head+9,x
    cmp.b #$01
    bne .L5
    stz.w title_line_channel_0
    stz.w title_line_channel_0+1
.L5:
    stz.w title_record_head+15,x
.L6:
    plb
    plp
    pld
    rts

; @routine E0:90DA TitleTransferAsk
; WHAT IT DOES: Asks for a transfer to be made in the next vertical blank, or starts one that goes line by
; line.
; HOW: The first kind goes at the end of the queue, its record marked with bit 7, with interrupts off. For
; the other the channel's registers are written and its bit joins those that are given to the hardware
; after each vertical blank. One on channel 0 is remembered, for that channel is used in the vertical
; blank too and has to be set up again.
; WAITS: no.
; Entry: the record's address in bank 7F; 0 does nothing. Exit: A, of which only the high byte means
; anything, and X, as they are left: with X the place in the queue, or the offset of the channel's
; registers.
    %title_at($E090DA, $E090DA)
TitleTransferAsk:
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
    cpx.w #$0000
    bne .L1
    jmp.w .L3
.L1:
    stx.b fp+1
    lda.w title_record_head+15,x
    cmp.b #$05
    beq .L2
    ora.b #$80
    sta.w title_record_head+15,x
    php
    sei
    rep #$20
    lda.w title_transfers_queued
    asl a
    clc
    adc.w title_transfer_queue
    tax
    lda.b fp+1
    sta.w title_record_head,x
    sep #$20
    inc.w title_transfers_queued
    plp
    bra .L3
.L2:
    lda.w title_record_head+9,x
    rep #$20
    and.w #$00FF
    tax
    jsr.w TitleHighestBit
    asl a
    asl a
    asl a
    asl a
    tax
    ldy.b fp+1
    lda.w title_record_head,y
    sta.l DMAP0,x
    lda.w title_record_head+1,y
    sta.l BBAD0,x
    lda.w title_record_head+4,y
    sta.l A1B0,x
    rep #$20
    lda.w title_record_head+2,y
    sta.l A1T0L,x
    sep #$20
    lda.w title_record_head+9,y
    ora.w title_line_channels
    sta.w title_line_channels
    lda.w title_record_head+9,y
    cmp.b #$01
    bne .L3
    sty.w title_line_channel_0
.L3:
    plb
    pla
    pla
    plp
    pld
    rts
