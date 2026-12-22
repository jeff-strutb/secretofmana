; The title program's interrupt, once a frame: transfers, timers, controllers, and the change of threads.

; @routine E0:A1E2 TitleInterruptStart
; WHAT IT DOES: Switches the program's interrupt on.
; HOW: The interrupt comes at line 192, before the vertical blank, and jumps through $0104 to E0:A266 at
; its place in work RAM; the one of the vertical blank finds a bare return at $0100. title_interrupt_wanted counts how
; often the interrupt was asked for. It begins right at the start of a vertical blank.
; WAITS: for the end of a vertical blank and the start of the next.
; Entry: nothing. Exit: nothing.
    %title_at($E0A1E2, $E0A1E2)
TitleInterruptStart:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.w #$00C0
    sta.l VTIMEL
    sep #$20
    lda.b #$5C
    sta.l bank0(line_interrupt_jump)
    lda.b #$66
    sta.l bank0(line_interrupt_jump)+1
    lda.b #$A2
    sta.l bank0(line_interrupt_jump)+2
    lda.b #$7E
    sta.l bank0(line_interrupt_jump)+3
    lda.b #$40
    sta.l bank0(vertical_blank_jump)
    inc.w title_interrupt_wanted
    lda.l TIMEUP
    lda.l RDNMI
.L1:
    lda.l HVBJOY
    bit.b #$80
    bne .L1
.L2:
    lda.l HVBJOY
    bit.b #$80
    beq .L2
    lda.w title_nmitimen
    ora.b #$20
    sta.w title_nmitimen
    sta.l NMITIMEN
    plb
    plp
    pld
    rts

; @routine E0:A241 TitleInterruptStop
; WHAT IT DOES: Switches the program's interrupt off, if nobody else wants it.
; HOW: Counts title_interrupt_wanted down; at 0 the interrupt by line is taken out of NMITIMEN.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0A241, $E0A241)
TitleInterruptStop:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.w title_interrupt_wanted
    beq .L1
    dec.w title_interrupt_wanted
    bne .L2
.L1:
    lda.w title_nmitimen
    and.b #$DF
    sta.w title_nmitimen
    sta.l NMITIMEN
.L2:
    plb
    plp
    pld
    rts

; @routine E0:A266 TitleInterrupt
; WHAT IT DOES: The program's work of each frame, and the change to another thread.
; HOW: Comes at line 192. Before the vertical blank it has the sprites' buffer and the queue of transfers
; made ready, counts the registers to be written, each of which costs the transfers two lines, and counts
; timers down. In the blank come the transfers, the registers and the small copies, and after them what
; tidies up: records given back, the timers that are left, the controllers, and what a thread that has
; ended still holds. The interrupt of the blank is
; let through meanwhile, only so that its flag can be read. At last the running thread gives way; when it
; has its turn again and a message woke it, the message is put back at the head of its list.
; WAITS: for the start of the vertical blank, and for the thread's next turn.
; Entry: nothing. Exit: nothing.
    %title_at($E0A266, $E0A266)
TitleInterrupt:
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
    phx
    phy
    lda.w #$4200
    tcd
    sep #$20
    lda.w title_interrupt_wanted
    bne .L1
    jmp.w .L3
.L1:
    lda.b TIMEUP
    lda.w title_nmitimen
    ora.b #$80
    sta.w title_nmitimen
    sta.b NMITIMEN
    jsr.w TitleSpriteSend
    jsr.w TitleTransferSend
    jsr.w TitleRegisterCount
    pha
    jsr.w TitleTimerCountEarly
.L2:
    lda.b RDNMI
    and.b #$80
    beq .L2
    lda.b RDNMI
    lda.b #$00
    xba
    pla
    asl a
    jsr.w TitleTransferRunQueue
    jsr.w TitleRegisterWrite
    jsr.w TitleCopyRunAll
    jsr.w TitleTransferClearSent
    jsr.w TitleRegisterKeep
    jsr.w TitleTimerCountRest
    jsr.w TitlePadReadAll
    jsr.w TitleThreadBury
    lda.b RDNMI
    lda.b TIMEUP
    lda.w title_nmitimen
    and.b #$7F
    sta.w title_nmitimen
    sta.b NMITIMEN
    jsr.w TitleThreadGiveWay
    cpx.w #$0000
    beq .L3
    phx
    jsr.w TitleThreadSelf
    plx
    jsr.w TitleMessageSendFirst
.L3:
    rep #$20
    ply
    plx
    pla
    plb
    plp
    pld
    rti
