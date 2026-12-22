; The title program's threads: their records, making and ending one, and finding one by its number.

; @routine E0:AAD7 TitleThreadGiveRecord
; WHAT IT DOES: Gives back the record and the stack of a thread that has ended.
; HOW: The high byte of the kept stack pointer, less 2, says which of the 20 stacks it had; that stack's
; mark is cleared. The record goes to the head of the list of free ones.
; WAITS: no.
; Entry: the record's address in bank 7F. Exit: nothing.
    %title_at($E0AAD7, $E0AAD7)
TitleThreadGiveRecord:
    phd
    php
    rep #$30
    txy
    lda.w title_record_head+6,x
    sec
    sbc.w #$0200
    and.w #$FF00
    xba
    clc
    adc.w #$00AA
    tax
    sep #$20
    stz.w title_record_head,x
    rep #$20
    lda.w title_threads_free
    sta.w title_record_head,y
    sty.w title_threads_free
    plp
    pld
    rts

; @routine E0:AAFF TitleThreadMake
; WHAT IT DOES: Makes a thread from its plan, without putting it in the list of those ready to run.
; HOW: The plan is ten bytes: the 24-bit address where it starts, its priority, the address of what it does
; at its end, two bytes not used here, and how much memory it wants. It is copied to the stack, since the
; helpers read it there. The record comes off the free list; the parent is the running thread, or 1 when
; none runs yet; TitleThreadTakeStack finds a stack and a number. The thread gets a timer and, if it wants some, memory.
; That memory is filled with the low byte of the timer's address, which is what A happens to hold. If no
; stack is free the address handed back by TitleThreadTakeStack is 0, and state and priority land at $7F:0002.
; WAITS: no.
; Entry: the plan's bank in the low byte, its address. Exit: the record's address in bank 7F, or 0 if no
; record is free.
    %title_at($E0AAFF, $E0AAFF)
TitleThreadMake:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$000B
    tcd
    tcs
    lda.b 12,s
    sep #$20
    ldy.w #$000A
    phy
    pha
    phx
    lda.b #$00
    pha
    rep #$20
    tdc
    clc
    adc.w #$0004
    pha
    jsr.w TitleMemoryCopyFar
    tsc
    clc
    adc.w #$0008
    tcs
    ldx.w title_threads_free
    beq .L3
    stx.b fp+2
    ldy.w title_record_head,x
    sty.w title_threads_free
    stz.w title_record_head,x
    sep #$20
    lda.b #$01
    ldx.w title_thread_running
    beq .L1
    lda.w title_record_head+4,x
.L1:
    ldx.b fp+2
    sta.w title_record_head+5,x
    rep #$20
    tdc
    clc
    adc.w #$0004
    tay
    sep #$20
    lda.w title_record_head+5,x
    jsr.w TitleThreadTakeStack
    lda.b fp+7
    sta.w title_record_head+3,x
    lda.b #$08
    sta.w title_record_head+2,x
    lda.w title_record_head+4,x
    rep #$20
    jsr.w TitleTimerTake
    txa
    ldx.b fp+2
    sta.w title_record_head+12,x
    ldx.b fp+12
    beq .L2
    jsr.w TitleMemoryTakeFilled
.L2:
    txa
    ldx.b fp+2
    sta.w title_record_head+8,x
.L3:
    tsc
    clc
    adc.w #$000D
    tcs
    plp
    pld
    rts

; @routine E0:AB88 TitleThreadStart
; WHAT IT DOES: Makes a thread and lets it run when its turn comes.
; HOW: TitleThreadMake makes it, TitleThreadMakeReady puts it in the list of the ready by its priority, and the count of
; threads goes up. Interrupts are off meanwhile.
; WAITS: no.
; Entry: the plan's bank in the low byte, its address. Exit: A the thread's number, with its parent's in the
; high byte, and X the record's address; both 0 if no record was free.
    %title_at($E0AB88, $E0AB88)
TitleThreadStart:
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
    php
    sei
    jsr.w TitleThreadMake
    txa
    beq .L1
    jsr.w TitleThreadMakeReady
    lda.w title_record_head+4,x
    inc.w title_threads_alive
.L1:
    plp
    plb
    plp
    pld
    rts

; @routine E0:AC69 TitleThreadWake
; WHAT IT DOES: Makes a thread ready to run if it waits for a message.
; HOW: Looks it up in the list of the waiting, takes it out and puts it among the ready. A thread that
; should be in the list and is not is marked $80 and left alone.
; WAITS: no.
; Entry: A, handed back in part, and the record's address in bank 7F. Exit: A, of which only the high byte
; means anything, and the record's address.
    %title_at($E0AC69, $E0AC69)
TitleThreadWake:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.w title_record_head+2,x
    cmp.b #$04
    bne .L3
    rep #$20
    txa
    ldx.w #$00A2
.L1:
    cmp.w title_record_head,x
    beq .L2
    ldy.w title_record_head,x
    tyx
    bne .L1
    tax
    sep #$20
    lda.b #$80
    sta.w title_record_head+2,x
    bra .L3
.L2:
    tay
    lda.w title_record_head,y
    sta.w title_record_head,x
    sep #$20
    lda.b #$02
    sta.w title_record_head+2,y
    tyx
    jsr.w TitleThreadMakeReady
.L3:
    plb
    plp
    pld
    rts

; @routine E0:ACAC TitleThreadEnd
; WHAT IT DOES: Has a thread end.
; HOW: Finds it by its number, wakes it if it waits, and marks it $10: when its turn comes it goes on with
; the routine its plan names for the end instead of where it left off. Interrupts are off meanwhile.
; WAITS: no.
; Entry: the thread's number in the low byte; X is not used. Exit: A, of which only the high byte means
; anything, and the record's address, or 0 if there is no such thread.
    %title_at($E0ACAC, $E0ACAC)
TitleThreadEnd:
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
    php
    sei
    jsr.w TitleThreadFind
    cpx.w #$0000
    beq .L1
    jsr.w TitleThreadWake
    lda.b #$10
    sta.w title_record_head+2,x
.L1:
    plp
    plb
    plp
    pld
    rts

; @routine E0:ACD0 TitleThreadParent
; WHAT IT DOES: Says which thread started the running one.
; HOW: Reads its record. Before the first thread runs the answer is 1.
; WAITS: no.
; Entry: nothing. Exit: the parent's number, and the running thread's record or 0.
    %title_at($E0ACD0, $E0ACD0)
TitleThreadParent:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$01
    ldx.w title_thread_running
    beq .L1
    lda.w title_record_head+5,x
.L1:
    plb
    plp
    pld
    rts

; @routine E0:ACE9 TitleThreadSelf
; WHAT IT DOES: Gives the number of the running thread.
; HOW: Reads its record. Before the first thread runs the answer is 1.
; WAITS: no.
; Entry: nothing. Exit: the number, and the running thread's record or 0.
    %title_at($E0ACE9, $E0ACE9)
TitleThreadSelf:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$01
    ldx.w title_thread_running
    beq .L1
    lda.w title_record_head+4,x
.L1:
    plb
    plp
    pld
    rts

; @routine E0:AD02 TitleThreadFind
; WHAT IT DOES: Finds a thread's record by its number.
; HOW: Looks through all 20. Number 0 is nobody's, a free record has it.
; WAITS: no.
; Entry: the number in the low byte; X is not used. Exit: A, of which only the high byte means anything, and
; the record's address in bank 7F, or 0 if there is no such thread.
    %title_at($E0AD02, $E0AD02)
TitleThreadFind:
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
    beq .L2
    sta.b fp+1
    ldy.w #$0014
    ldx.w title_threads
.L1:
    lda.w title_record_head+4,x
    and.w #$00FF
    cmp.b fp+1
    beq .L3
    clc
    txa
    adc.w #$0010
    tax
    dey
    bne .L1
.L2:
    ldx.w #$0000
.L3:
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:AD41 TitleThreadOwnDirectPage
; WHAT IT DOES: Gives the running thread the page of its own stack as its direct page.
; HOW: The original sets D to the stack pointer's page. In the C the callers hand the direct page on, so
; nothing is left to do here.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0AD41, $E0AD41)
TitleThreadOwnDirectPage:
    php
    rep #$20
    tsc
    and.w #$1F00
    tcd
    plp
    rts

; @routine E0:AD4B TitleThreadOwnMemory
; WHAT IT DOES: Looks up the memory the running thread got when it was made.
; HOW: Reads it from the record; the original has its address in X at the end. Nothing in the program calls
; it.
; WAITS: no.
; Entry: nothing. Exit: nothing that anybody uses.
    %title_at($E0AD4B, $E0AD4B)
TitleThreadOwnMemory:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldy.w title_thread_running
    ldx.w title_record_head+8,y
    plb
    plp
    pld
    rts

; @routine E0:AD60 TitleThreadOwnTimer
; WHAT IT DOES: Looks up the running thread's timer.
; HOW: Reads it from the record; the original has its address in X at the end. Nothing in the program calls
; it.
; WAITS: no.
; Entry: nothing. Exit: nothing that anybody uses.
    %title_at($E0AD60, $E0AD60)
TitleThreadOwnTimer:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldy.w title_thread_running
    ldx.w title_record_head+12,y
    plb
    plp
    pld
    rts
