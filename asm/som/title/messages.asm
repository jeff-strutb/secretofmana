; The messages the title program's threads send each other.

; @routine E0:B129 TitleMessageInit
; WHAT IT DOES: Makes the pool of 256 messages, all free.
; HOW: Takes 2,048 bytes filled with 0 and links the messages in a row, the last with 0.
; WAITS: no.
; Entry: A, whose high byte goes on to the memory routine. Exit: A, of which only the high byte means
; anything: that of the last message's address.
    %title_at($E0B129, $E0B129)
TitleMessageInit:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$00
    ldx.w #$0800
    jsr.w TitleMemoryTakeFilled
    stx.w title_messages
    stx.w title_messages_free
    ldy.w #$00FF
    rep #$20
.L1:
    txa
    clc
    adc.w #$0008
    sta.w title_record_head,x
    tax
    dey
    bne .L1
    stz.w title_record_head,x
    plb
    plp
    pld
    rts

; @routine E0:B15A TitleMessageFreePool
; WHAT IT DOES: Gives back the memory of the messages.
; HOW: Hands the pool's address to the memory routine. Nothing in the program calls it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0B15A, $E0B15A)
TitleMessageFreePool:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_messages
    jsr.w TitleMemoryGive
    plb
    plp
    pld
    rts

; @routine E0:B16F TitleMessageGiveThread
; WHAT IT DOES: Gives back all messages that a thread had taken and not given back when it ended.
; HOW: Goes through all 256. A message that was taken has its reader's number where the link was.
; WAITS: no.
; Entry: the thread's number in the low byte; X is not used. Exit: nothing.
    %title_at($E0B16F, $E0B16F)
TitleMessageGiveThread:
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
    and.w #$00FF
    sta.b fp+1
    ldy.w #$0100
    ldx.w title_messages
.L1:
    lda.w title_record_head,x
    cmp.b fp+1
    bne .L2
    jsr.w TitleMessageGive
.L2:
    clc
    txa
    adc.w #$0008
    tax
    dey
    bne .L1
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:B1A9 TitleMessageTake
; WHAT IT DOES: Takes a free message and signs it with the running thread's number.
; HOW: The first one of the free list, with interrupts off. The sender is stored as a word whose high byte
; is left over from the link; the word of 0 stored one byte further covers it and clears the value's low
; byte. An empty pool is not noticed: the message is then the one at address 0.
; WAITS: no.
; Entry: X, not used. Exit: A, of which only the high byte means anything, and the message's address in bank
; 7F.
    %title_at($E0B1A9, $E0B1A9)
TitleMessageTake:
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
    php
    sei
    ldx.w title_messages_free
    lda.w title_record_head,x
    sta.w title_messages_free
    stz.w title_record_head,x
    stx.b fp+1
    jsr.w TitleThreadSelf
    ldx.b fp+1
    sta.w title_record_head+2,x
    stz.w title_record_head+3,x
    plp
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:B1DD TitleMessageGive
; WHAT IT DOES: Gives a message back.
; HOW: Puts it at the head of the free list and clears its sender, with interrupts off. Addresses 0 and
; $FFFF, which stand for no message, are passed over.
; WAITS: no.
; Entry: A, handed back if there is nothing to do, and the message's address in bank 7F. Exit: A, of which
; only the high byte means anything.
    %title_at($E0B1DD, $E0B1DD)
TitleMessageGive:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    cpx.w #$0000
    beq .L1
    cpx.w #$FFFF
    beq .L1
    php
    sei
    lda.w title_messages_free
    sta.w title_record_head,x
    sep #$20
    stz.w title_record_head+2,x
    rep #$20
    stx.w title_messages_free
    plp
.L1:
    plb
    plp
    pld
    rts

; @routine E0:B20B TitleMessageUnlink
; WHAT IT DOES: Takes the first message off a list for the running thread.
; HOW: Writes the thread's number over the link to the next one, by which the message is found again if the
; thread ends. $FFFF, the mark of a thread woken without a message, counts as an empty list.
; WAITS: no.
; Entry: the first message's address in bank 7F, 0 or $FFFF. Exit: A the next message or 0, X the message or
; 0.
    %title_at($E0B20B, $E0B20B)
TitleMessageUnlink:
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
    beq .L2
    cpx.w #$FFFF
    beq .L1
    lda.w title_record_head,x
    pha
    phx
    jsr.w TitleThreadSelf
    and.w #$00FF
    plx
    sta.w title_record_head,x
    pla
    bra .L2
.L1:
    ldx.w #$0000
    txa
.L2:
    plb
    plp
    pld
    rts

; @routine E0:B23A TitleMessageGiveList
; WHAT IT DOES: Gives back all messages that wait in a list, for a thread that has ended.
; HOW: Takes them off one by one, with interrupts off.
; WAITS: no.
; Entry: the first message's address in bank 7F, 0 or $FFFF. Exit: nothing.
    %title_at($E0B23A, $E0B23A)
TitleMessageGiveList:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    php
    sei
.L1:
    jsr.w TitleMessageUnlink
    pha
    jsr.w TitleMessageGive
    plx
    bne .L1
    plp
    plb
    plp
    pld
    rts

; @routine E0:B258 TitleMessageSend
; WHAT IT DOES: Sends a message to a thread.
; HOW: Puts it at the end of the thread's list. If the list was empty the thread may be asleep and is woken.
; Interrupts are off meanwhile. A message to a thread that is no more is lost to the pool.
; WAITS: no.
; Entry: the thread's number in the low byte, the message's address in bank 7F. Exit: A $FFFF if it was sent,
; 0 if there is no such thread, and X the woken thread's record or 0.
    %title_at($E0B258, $E0B258)
TitleMessageSend:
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
    php
    sei
    stz.w title_record_head,x
    stx.b fp+1
    jsr.w TitleThreadFind
    txa
    beq .L4
    ldy.w title_record_head+10,x
    beq .L1
    cpy.w #$FFFF
    bne .L2
.L1:
    lda.b fp+1
    sta.w title_record_head+10,x
    jsr.w TitleThreadWake
    lda.w #$FFFF
    bra .L4
.L2:
    ldx.w title_record_head,y
    beq .L3
    txy
    bra .L2
.L3:
    lda.b fp+1
    sta.w title_record_head,y
    lda.w #$FFFF
.L4:
    plp
    plb
    sep #$20
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine E0:B2AB TitleMessageSendFirst
; WHAT IT DOES: Puts a message back at the front of a thread's list. The interrupt does this with one that
; came while it let the threads take turns.
; HOW: As TitleMessageSend, but the message goes before the others.
; WAITS: no.
; Entry: the thread's number in the low byte, the message's address in bank 7F. Exit: nothing.
    %title_at($E0B2AB, $E0B2AB)
TitleMessageSendFirst:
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
    php
    sei
    stz.w title_record_head,x
    stx.b fp+1
    jsr.w TitleThreadFind
    txa
    beq .L3
    ldy.w title_record_head+10,x
    beq .L1
    cpy.w #$FFFF
    bne .L2
.L1:
    lda.b fp+1
    sta.w title_record_head+10,x
    jsr.w TitleThreadWake
    lda.w #$FFFF
    bra .L3
.L2:
    lda.b fp+1
    sta.w title_record_head+10,x
    tax
    tya
    sta.w title_record_head,x
    lda.w #$FFFF
.L3:
    plp
    plb
    sep #$20
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine E0:B2FB TitleMessageWait
; WHAT IT DOES: Puts the running thread to sleep until a message comes.
; HOW: Gives way to the other threads again and again until it comes back with a message.
; WAITS: for a message.
; Entry: nothing. Exit: the message's address in bank 7F, in X and in A.
    %title_at($E0B2FB, $E0B2FB)
TitleMessageWait:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
.L1:
    jsr.w TitleThreadSwitch
    txa
    beq .L1
    plb
    plp
    pld
    rts
