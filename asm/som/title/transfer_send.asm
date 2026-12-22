; The title program's transfers: sending the queue in the vertical blank.

; @routine E0:9164 TitleTransferSend
; WHAT IT DOES: Has the queue sent: by the interrupt as a rule, at once while the program starts.
; HOW: With interrupts off. Nothing happens if there are no records or the queue is empty. At the end
; title_interrupts_let_in is raised for the moment in which interrupts are let in again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E09164, $E09164)
TitleTransferSend:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    php
    sei
    ldx.w title_transfers
    beq .L2
    lda.w title_transfers_queued
    beq .L2
    lda.w title_sends_at_once
    bne .L1
    jsr.w TitleTransferRelease
    bra .L2
.L1:
    jsr.w TitleTransferSendNow
.L2:
    inc.w title_interrupts_let_in
    plp
    dec.w title_interrupts_let_in
    plb
    plp
    pld
    rts

; @routine E0:9193 TitleTransferRelease
; WHAT IT DOES: Lets the next vertical blank send all that is in the queue now.
; HOW: Copies the number of transfers in the queue to the number to be sent.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E09193, $E09193)
TitleTransferRelease:
    phd
    php
    rep #$30
    sep #$20
    lda.w title_transfers_queued
    sta.w title_transfers_to_send
    plp
    pld
    rts

; @routine E0:91A2 TitleTransferSendNow
; WHAT IT DOES: Sends the queue at once, without the interrupt. Meant for the time in which the screen is
; off.
; HOW: The number $0107 makes the limit in lines $FFFF, so that no transfer is held back for want of time.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E091A2, $E091A2)
TitleTransferSendNow:
    phd
    php
    rep #$30
    lda.w title_transfers_queued
    sta.w title_transfers_to_send
    lda.w #$0107
    jsr.w TitleTransferRunQueue
    jsr.w TitleTransferClearSent
    plp
    pld
    rts

; @routine E0:91B8 TitleTransferRunQueue
; WHAT IT DOES: Makes the transfers of the queue, as many as the vertical blank has time for.
; HOW: Transfers line by line are off meanwhile. Before each one it works out on which line it would end,
; at 128 bytes a line, and stops if that is too late. After each one it looks whether the vertical blank
; still lasts and all bytes went; if not, that one counts as not sent and is made again next time.
; title_transfers_to_send is then the number really sent. If the blank ends just after the last one, that one is not
; counted either, except while the program starts. At the end channel 0 is set up again for its transfer
; line by line, if it has one, and those transfers are switched on.
; WAITS: no.
; Entry: how many lines before the end of the frame it must be done. Exit: the first line that is too
; late, or the number it was given if there was nothing to send.
    %title_at($E091B8, $E091B8)
TitleTransferRunQueue:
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
    pha
    lda.w title_transfers_to_send
    bne .L1
    jmp.w .L12
.L1:
    sep #$20
    lda.b #$00
    sta.l HDMAEN
    rep #$20
    lda.w #$0106
    sec
    sbc.b 1,s
    sta.b 1,s
    phd
    lda.w #$4300
    tcd
    lda.w title_transfers_to_send
    ldy.w title_transfer_queue
.L2:
    pha
    phy
    ldx.w title_record_head,y
    sep #$20
    lda.l SLHV
    lda.l OPVCT
    xba
    lda.l OPVCT
    lsr a
    xba
    ror a
    xba
    ror a
    and.b #$80
    rep #$20
    clc
    adc.w title_record_head+5,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b 7,s
    bcc .L3
    ply
    jmp.w .L9
.L3:
    phx
    sep #$20
    lda.b #$00
    sta.l MDMAEN
    lda.w title_record_head,x
    sta.b DMAP0
    rep #$20
    lda.w title_record_head+1,x
    sta.b BBAD0
    lda.w title_record_head+3,x
    sta.b A1T0H
    lda.w title_record_head+5,x
    sta.b DAS0L
    plx
    lda.w #$2100
    tcd
    sep #$20
    lda.w title_record_head+9,x
    sta.b VMAIN
    lda.w title_record_head+15,x
    and.b #$07
    dec a
    beq .L6
    dec a
    beq .L5
    dec a
    beq .L4
    rep #$20
    lda.w title_record_head+10,x
    sta.b OAMADDL
    sep #$20
    bra .L7
.L4:
    lda.w title_record_head+10,x
    sta.b WMADDL
    lda.w title_record_head+11,x
    sta.b WMADDM
    lda.w title_record_head+12,x
    sta.b WMADDH
    bra .L7
.L5:
    lda.w title_record_head+10,x
    sta.b CGADD
    bra .L7
.L6:
    rep #$20
    lda.w title_record_head+10,x
    sta.b VMADDL
    sep #$20
.L7:
    lda.b #$01
    sta.l MDMAEN
    nop
    nop
    nop
    nop
    rep #$20
    ply
    iny
    iny
    lda.w #$4300
    tcd
    lda.l HVBJOY
    bit.w #$0080
    beq .L9
    lda.b DAS0L
    bne .L9
    pla
    dec a
    beq .L8
    jmp.w .L2
.L8:
    pld
    sep #$20
    lda.l HVBJOY
    bit.b #$80
    bne .L10
    lda.w title_sends_at_once
    bne .L10
    dec.w title_transfers_to_send
    lda.b #$00
    sta.l MDMAEN
    bra .L10
.L9:
    stz.b DAS0L
    pla
    sec
    sbc.w title_transfers_to_send
    eor.w #$FFFF
    inc a
    sta.w title_transfers_to_send
    pld
    sep #$20
.L10:
    ldx.w title_line_channel_0
    beq .L11
    jsr.w TitleTransferAsk
.L11:
    lda.w title_line_channels
    sta.l HDMAEN
.L12:
    plx
    plb
    plp
    pld
    rts

; @routine E0:92E9 TitleTransferClearSent
; WHAT IT DOES: Takes the transfers that were sent out of the queue.
; HOW: Each one's record is given back, and the memory it was sent from too if the record asks for it.
; What is left in the queue moves to its start.
; WAITS: no.
; Entry: X, which is handed back if nothing was sent. Exit: X as the copy routine leaves it.
    %title_at($E092E9, $E092E9)
TitleTransferClearSent:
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
    lda.w title_transfers_to_send
    beq .L3
    sta.b fp+1
    ldy.w title_transfer_queue
.L1:
    phy
    ldx.w title_record_head,y
    lda.w title_record_head+15,x
    and.w #$0008
    beq .L2
    ldy.w title_record_head+2,x
    tyx
    jsr.w TitleMemoryGive
    ply
    phy
    ldx.w title_record_head,y
.L2:
    jsr.w TitleTransferGive
    ply
    iny
    iny
    dec.b fp+1
    bne .L1
    lda.w title_transfers_to_send
    asl a
    rep #$20
    and.w #$00FF
    clc
    adc.w title_transfer_queue
    tax
    lda.w title_transfers_queued
    sec
    sbc.w title_transfers_to_send
    sta.w title_transfers_queued
    asl a
    ldy.w title_transfer_queue
    jsr.w TitleMemoryCopyUp
    stz.w title_transfers_to_send
.L3:
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts
