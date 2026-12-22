; The title program's timers: each thread has one, counted down once a frame.

; @routine E0:CB57 TitleTimerInit
; WHAT IT DOES: Makes the table of the 32 timers, all free.
; HOW: Takes 128 bytes filled with 0 and keeps their address.
; WAITS: no.
; Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
    %title_at($E0CB57, $E0CB57)
TitleTimerInit:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$00
    ldx.w #$0080
    jsr.w TitleMemoryTakeFilled
    stx.w title_timers
    plb
    plp
    pld
    rts

; @routine E0:CB71 TitleTimerFreeTable
; WHAT IT DOES: Gives back the memory of the timers.
; HOW: Hands the table's address to the memory routine. Nothing in the program calls it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0CB71, $E0CB71)
TitleTimerFreeTable:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_timers
    jsr.w TitleMemoryGive
    plb
    plp
    pld
    rts

; @routine E0:CB86 TitleTimerTake
; WHAT IT DOES: Takes a free timer for a thread.
; HOW: The first one whose state is 0, with interrupts off. It gets the thread's number and is stopped.
; WAITS: no.
; Entry: the thread's number in the low byte. Exit: the timer's address in bank 7F, or 0 if none is free.
    %title_at($E0CB86, $E0CB86)
TitleTimerTake:
    phd
    php
    rep #$30
    pha
    tsc
    inc a
    tcd
    pla
    phb
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    sta.b fp+1
    ldy.w #$0020
    ldx.w title_timers
    php
    sei
.L1:
    lda.w title_record_head,x
    beq .L2
    clc
    rep #$20
    txa
    adc.w #$0004
    tax
    sep #$20
    dey
    bne .L1
    ldx.w #$0000
    bra .L3
.L2:
    lda.b fp+1
    sta.w title_record_head+1,x
    lda.b #$01
    sta.w title_record_head,x
.L3:
    plp
    plb
    pla
    plp
    pld
    rts

; @routine E0:CBCA TitleTimerGive
; WHAT IT DOES: Gives a timer back.
; HOW: Its state becomes 0.
; WAITS: no.
; Entry: the timer's address in bank 7F. Exit: nothing.
    %title_at($E0CBCA, $E0CBCA)
TitleTimerGive:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    stz.w title_record_head,x
    plb
    plp
    pld
    rts

; @routine E0:CBDC TitleTimerGiveThread
; WHAT IT DOES: Gives back all timers of a thread that has ended.
; HOW: Goes through all 32, with interrupts off.
; WAITS: no.
; Entry: the thread's number in the low byte. Exit: nothing.
    %title_at($E0CBDC, $E0CBDC)
TitleTimerGiveThread:
    phd
    php
    rep #$30
    pha
    tsc
    inc a
    tcd
    pla
    phb
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    sta.b fp+1
    ldy.w #$0020
    ldx.w title_timers
    php
    sei
.L1:
    lda.b fp+1
    cmp.w title_record_head+1,x
    bne .L2
    stz.w title_record_head,x
.L2:
    clc
    rep #$20
    txa
    adc.w #$0004
    tax
    sep #$20
    dey
    bne .L1
    plp
    plb
    pla
    plp
    pld
    rts

; @routine E0:CC16 TitleTimerSet
; WHAT IT DOES: Sets a timer to a number of frames and starts it.
; HOW: With 0 frames it is started and stopped again at once.
; WAITS: no.
; Entry: the timer's address in bank 7F, the frames. Exit: nothing.
    %title_at($E0CC16, $E0CC16)
TitleTimerSet:
    phd
    php
    rep #$30
    phb
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    tya
    sta.w title_record_head+2,x
    sep #$20
    xba
    sta.b fp+1
    lda.b #$02
    sta.w title_record_head,x
    tya
    ora.b fp+1
    bne .L1
    lda.b #$01
    sta.w title_record_head,x
.L1:
    plb
    pla
    plp
    pld
    rts

; @routine E0:CC43 TitleTimerStop
; WHAT IT DOES: Stops a timer; the frames it has to go stay.
; HOW: Its state becomes 1.
; WAITS: no.
; Entry: the timer's address in bank 7F. Exit: nothing.
    %title_at($E0CC43, $E0CC43)
TitleTimerStop:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$01
    sta.w title_record_head,x
    plb
    plp
    pld
    rts

; @routine E0:CC57 TitleTimerResume
; WHAT IT DOES: Lets a stopped timer go on.
; HOW: Starts it, and stops it again if it has no frames to go.
; WAITS: no.
; Entry: the timer's address in bank 7F. Exit: nothing.
    %title_at($E0CC57, $E0CC57)
TitleTimerResume:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$02
    sta.w title_record_head,x
    lda.w title_record_head+2,x
    ora.w title_record_head+3,x
    bne .L1
    lda.b #$01
    sta.w title_record_head,x
.L1:
    plb
    plp
    pld
    rts

; @routine E0:CC78 TitleTimerStopAgain
; WHAT IT DOES: Stops a timer: the same routine as TitleTimerStop once more.
; HOW: Its state becomes 1. Nothing in the program calls it.
; WAITS: no.
; Entry: the timer's address in bank 7F. Exit: nothing.
    %title_at($E0CC78, $E0CC78)
TitleTimerStopAgain:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$01
    sta.w title_record_head,x
    plb
    plp
    pld
    rts

; @routine E0:CC8C TitleTimerRunOut
; WHAT IT DOES: Tells a thread that its timer has run out.
; HOW: Sends it a message with sender $FF and the timer's address as its value, then stops the timer.
; WAITS: no.
; Entry: the timer's address in bank 7F. Exit: the same address.
    %title_at($E0CC8C, $E0CC8C)
TitleTimerRunOut:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    ldx.b fp+1
    jsr.w TitleMessageTake
    lda.b fp+1
    sta.w title_record_head+4,x
    tay
    sep #$20
    lda.b #$FF
    sta.w title_record_head+2,x
    lda.w title_record_head+1,y
    jsr.w TitleMessageSend
    ldx.b fp+1
    lda.b #$01
    sta.w title_record_head,x
    pla
    pla
    plp
    pld
    rts

; @routine E0:CCB7 TitleTimerCountEarly
; WHAT IT DOES: Counts timers down in what is left of the picture before the vertical blank.
; HOW: Before each timer it latches the beam's line and leaves off from line $DE on. Only the line's low byte
; is looked at. How many timers it did not get to is kept for TitleTimerCountRest.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0CCB7, $E0CCB7)
TitleTimerCountEarly:
    phd
    php
    rep #$30
    phb
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_timers
    lda.b #$20
    sta.b fp+1
.L1:
    lda.l SLHV
    lda.l OPVCT
    xba
    lda.l OPVCT
    xba
    cmp.b #$DE
    bcs .L3
    lda.w title_record_head,x
    cmp.b #$02
    rep #$20
    bne .L2
    dec.w title_record_head+2,x
    bne .L2
    jsr.w TitleTimerRunOut
.L2:
    clc
    txa
    adc.w #$0004
    tax
    sep #$20
    dec.b fp+1
    bne .L1
.L3:
    lda.b fp+1
    sta.w title_timers_left
    plb
    pla
    plp
    pld
    rts

; @routine E0:CD05 TitleTimerCountRest
; WHAT IT DOES: Counts down the timers that TitleTimerCountEarly did not get to, after the vertical blank's
; work.
; HOW: Starts as many timers before the table's end as are left. The number is read as a word, though only
; its low byte is ever written.
; WAITS: no.
; Entry: X, handed back if nothing is left to do. Exit: X, else the address after the last timer.
    %title_at($E0CD05, $E0CD05)
TitleTimerCountRest:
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
    lda.w title_timers_left
    beq .L3
    sta.b fp+1
    sec
    sbc.w #$0020
    eor.w #$FFFF
    inc a
    asl a
    asl a
    clc
    adc.w title_timers
    tax
.L1:
    lda.w title_record_head,x
    and.w #$00FF
    cmp.w #$0002
    bne .L2
    dec.w title_record_head+2,x
    bne .L2
    jsr.w TitleTimerRunOut
.L2:
    clc
    txa
    adc.w #$0004
    tax
    dec.b fp+1
    bne .L1
.L3:
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts
