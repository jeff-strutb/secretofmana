; The title program's threads: whose turn it is, giving way, and what becomes of a thread that ends.

; @routine E0:A826 TitleThreadInit
; WHAT IT DOES: Gets the memory for the threads and empties all their lists.
; HOW: The 20 records are chained into the list of free ones. A copy of a 0 onto the next byte, 19 times,
; clears the marks of the stacks in use.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0A826, $E0A826)
TitleThreadInit:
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
    ldx.w #$0140
    lda.w #$0000
    jsr.w TitleMemoryTakeFilled
    stx.w title_threads
    stx.w title_threads_free
    ldy.w #$0013
.L1:
    txa
    clc
    adc.w #$0010
    sta.w title_record_head,x
    tax
    dey
    bne .L1
    stz.w title_threads_ready
    stz.w title_threads_waiting
    stz.w title_stacks_used
    ldx.w #$00AA
    ldy.w #$00AB
    lda.w #$0013
    jsr.w TitleMemoryCopyUp
    stz.w title_thread_running
    stz.w title_threads_ready
    stz.w title_threads_waiting
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:A87A TitleThreadFree
; WHAT IT DOES: Gives the memory of the threads back.
; HOW: Hands its address to the memory routine. Nothing in the program calls it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0A87A, $E0A87A)
TitleThreadFree:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_threads
    jsr.w TitleMemoryGive
    plb
    plp
    pld
    rts

; @routine E0:A88F TitleThreadRunAll
; WHAT IT DOES: Runs the threads until the last of them has ended.
; HOW: Switches the interrupt on, keeps the stack pointer, puts a thread that waits for all others in front
; of the ready ones and goes to it. That one comes back here through the kept stack pointer.
; WAITS: until all threads have ended.
; Entry: nothing. Exit: X means nothing; the caller goes on.
    %title_at($E0A88F, $E0A88F)
TitleThreadRunAll:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    jsr.w TitleInterruptStart
    tsc
    sta.w title_main_stack
    sep #$20
    ldx.w #ver($600A,$601B)
    lda.b #$7E
    jsr.w TitleThreadMake
    lda.w title_record_head+4,x
    sta.w title_last_thread
    rep #$20
    lda.w title_threads_ready
    sta.w title_record_head,x
    jmp.w TitleThreadGoOn

; @routine E0:A8BE TitleThreadLast
; WHAT IT DOES: The thread that waits for all others and then ends the program's threads.
; HOW: Gives way as long as title_threads_alive counts any threads. Then it goes back to the stack that
; TitleThreadRunAll kept, switches the interrupt off and returns to that one's caller.
; WAITS: until all threads have ended.
; Entry: nothing. Exit: nothing.
    %title_at($E0A8BE, $E0A8BE)
TitleThreadLast:
    rep #$20
.L1:
    ldx.w #$0000
    jsr.w TitleThreadWait
    lda.w title_threads_alive
    bne .L1
    lda.w title_main_stack
    tcs
    jsr.w TitleInterruptStop
    plb
    plp
    pld
    rts

; @routine E0:A8D6 TitleThreadMakeReady
; WHAT IT DOES: Puts a thread in the list of those that are ready to run.
; HOW: Before the first one whose priority is a higher number, so behind those of its own.
; WAITS: no.
; Entry: the thread's record. Exit: the record after it, of which only the high byte means anything, and
; its own.
    %title_at($E0A8D6, $E0A8D6)
TitleThreadMakeReady:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    lda.w title_record_head+3,x
    phx
    ldx.w #$00A0
.L1:
    stx.b fp+1
    ldy.w title_record_head,x
    beq .L2
    tyx
    cmp.w title_record_head+3,x
    bcs .L1
.L2:
    rep #$20
    ldx.b fp+1
    lda.w title_record_head,x
    sta.b fp+1
    pla
    sta.w title_record_head,x
    tax
    lda.b fp+1
    sta.w title_record_head,x
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:A90D TitleThreadSwitchFar
; WHAT IT DOES: Lets another thread run.
; HOW: A far door to TitleThreadSwitch. Nothing in the program calls it.
; WAITS: for the thread's next turn.
; Entry: nothing. Exit: nothing.
    %title_at($E0A90D, $E0A90D)
TitleThreadSwitchFar:
    jsr.w TitleThreadSwitch
    rtl

; @routine E0:A911 TitleThreadSwitch
; WHAT IT DOES: Lets another thread run, and returns when the running one has its next turn.
; HOW: Keeps its stack pointer. If it has a message, or only wants to be woken, it goes back among the
; ready ones by its priority; if not, it goes to the head of the list of those that wait for a message.
; WAITS: for the thread's next turn.
; Entry: nothing. Exit: X the message, 0 if there was none; A, of which only the high byte means anything.
    %title_at($E0A911, $E0A911)
TitleThreadSwitch:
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
    ldx.w title_thread_running
    tsc
    sta.w title_record_head+6,x
    sep #$20
    ldy.w title_record_head+10,x
    beq .L1
    lda.b #$02
    sta.w title_record_head+2,x
    jsr.w TitleThreadMakeReady
    bra TitleThreadRunNext
.L1:
    lda.b #$04
    sta.w title_record_head+2,x
    rep #$20
    lda.w title_threads_waiting
    sta.w title_record_head,x
    stx.w title_threads_waiting

; @routine E0:A948 TitleThreadRunNext
; WHAT IT DOES: Goes to the first thread that is ready.
; HOW: If none is, it makes one more of the kind that waits for all others.
; WAITS: until the thread that gave way has its next turn.
; Entry: A, whose high byte goes on. Exit: as from TitleThreadGoOn.
    %title_at($E0A948, $E0A948)
TitleThreadRunNext:
    rep #$20
    ldx.w title_threads_ready
    bne TitleThreadGoOn
    sep #$20
    ldx.w #ver($600A,$601B)
    lda.b #$7E
    jsr.w TitleThreadMake
    lda.w title_record_head+4,x
    sta.w title_last_thread
    rep #$20

; @routine E0:A961 TitleThreadGoOn
; WHAT IT DOES: Takes the first thread off the ready list and goes on with it.
; HOW: Changes to its stack. A thread that gave way gets its next message, which leaves its list, and
; returns from where it gave way. A new one is started: its routine's address lies on its stack. One that
; is to end has its end routine's address copied over that, and a fresh stack with it. In both of these
; interrupts are let in and title_interrupts_let_in is raised meanwhile.
; WAITS: until the thread that gave way has its next turn.
; Entry: the thread's record. Exit: X the message, 0 if there was none; A, of which only the high byte
; means anything.
    %title_at($E0A961, $E0A961)
TitleThreadGoOn:
    lda.w title_record_head,x
    sta.w title_threads_ready
    stz.w title_record_head,x
    stx.w title_thread_running
    lda.w title_record_head+6,x
    tcs
    sep #$20
    lda.w title_record_head+2,x
    cmp.b #$08
    beq .L1
    cmp.b #$10
    beq .L2
    lda.b #$01
    sta.w title_record_head+2,x
    rep #$20
    ldy.w title_record_head+10,x
    tyx
    jsr.w TitleMessageUnlink
    ldy.w title_thread_running
    sta.w title_record_head+10,y
    plp
    plb
    plp
    pld
    rts
.L1:
    lda.b #$01
    sta.w title_record_head+2,x
    inc.w title_interrupts_let_in
    cli
    dec.w title_interrupts_let_in
    rtl
.L2:
    rep #$20
    tsc
    and.w #$FF00
    tcd
    clc
    adc.w #$00F6
    tcs
    lda.b dp+253
    sta.b dp+247
    sep #$20
    lda.b dp+255
    sta.b dp+249
    lda.b #$01
    sta.w title_record_head+2,x
    inc.w title_interrupts_let_in
    cli
    dec.w title_interrupts_let_in
    rtl

; @routine E0:A9C7 TitleThreadBury
; WHAT IT DOES: Gives back all that a thread held which has ended, one thread a call.
; HOW: Takes the first off the list of ended ones. Its number is given to the routines that look for what
; belongs to it: memory, timers and messages it had taken. Then the messages sent to it and its own block
; of memory go back, and at last its stack and its record.
; WAITS: no.
; Entry: X is not used. Exit: nothing.
    %title_at($E0A9C7, $E0A9C7)
TitleThreadBury:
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
    ldx.w title_threads_ended
    beq .L2
    lda.w title_record_head,x
    sta.w title_threads_ended
    stx.b fp+1
    lda.w title_record_head+4,x
    jsr.w TitleMemoryGiveThread
    ldx.b fp+1
    lda.w title_record_head+4,x
    jsr.w TitleTimerGiveThread
    ldy.b fp+1
    ldx.w title_record_head+10,y
    jsr.w TitleMessageGiveList
    ldx.b fp+1
    lda.w title_record_head+4,x
    jsr.w TitleMessageGiveThread
    ldy.b fp+1
    ldx.w title_record_head+8,y
    beq .L1
    jsr.w TitleMemoryGive
.L1:
    ldx.b fp+1
    lda.w #$0000
    sta.w title_record_head+2,x
    stz.w title_record_head+4,x
    jsr.w TitleThreadGiveRecord
.L2:
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:AA22 TitleThreadFinished
; WHAT IT DOES: Where a thread's routine returns to: ends the thread and goes on with the next.
; HOW: Its record goes to the head of the list of ended ones, which the interrupt works off, and the count
; of threads goes down. Its address lies on each stack above the routine's own.
; WAITS: it does not come back.
; Entry: nothing. Exit: does not return.
    %title_at($E0AA22, $E0AA22)
TitleThreadFinished:
    sep #$20
    sei
    lda.b #$7F
    pha
    plb
    ldx.w title_thread_running
    lda.b #$10
    sta.w title_record_head+2,x
    rep #$20
    lda.w title_threads_ended
    sta.w title_record_head,x
    stx.w title_threads_ended
    dec.w title_threads_alive
    jmp.w TitleThreadRunNext

; @routine E0:AA42 TitleThreadFillStack
; WHAT IT DOES: Lays the three addresses on a new thread's stack that it returns through.
; HOW: Each is one less than where the return goes: the thread's routine, then TitleThreadFinished in work
; RAM, then the routine that is run if the thread is to end early. The first and the last share their bank.
; WAITS: no.
; Entry: the stack's page; in bank 0 the thread's description: its routine, 24 bits, its priority, and the
; end routine's address. Exit: nothing.
    %title_at($E0AA42, $E0AA42)
TitleThreadFillStack:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    rep #$20
    lda.w #$AA21
    sta.w title_stack_finish,x
    lda.w title_pointed_bytes,y
    dec a
    sta.w title_stack_routine,x
    lda.w title_pointed_bytes+4,y
    dec a
    sta.w title_stack_early_end,x
    sep #$20
    lda.b #$7E
    sta.w title_stack_finish+2,x
    lda.w title_pointed_bytes+2,y
    sta.w title_stack_routine+2,x
    sta.w title_stack_early_end+2,x
    plb
    plp
    pld
    rts

; @routine E0:AA77 TitleThreadTakeStack
; WHAT IT DOES: Gives a new thread a number and a stack.
; HOW: The first of the 20 stacks that is not in use is marked with the number of the thread that asks.
; The new thread's number is 2 for the first stack and so on, and its stack is the page of that number,
; used from $F6 down.
; WAITS: no.
; Entry: the number of the thread that asks, in the low byte; the new thread's record; its description in
; bank 0. Exit: the record, or 0 if all stacks are in use.
    %title_at($E0AA77, $E0AA77)
TitleThreadTakeStack:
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
    sty.b fp+4
    sta.b fp+1
    stx.b fp+2
    ldx.w #$00AA
    ldy.w #$0014
.L1:
    lda.w title_record_head,x
    beq .L2
    inx
    dey
    bne .L1
    ldx.w #$0000
    bra .L3
.L2:
    lda.b fp+1
    sta.w title_record_head,x
    tya
    sec
    sbc.b #$17
    eor.b #$FF
    ldx.b fp+2
    sta.w title_record_head+4,x
    dec a
    xba
    lda.b #$00
    rep #$20
    clc
    adc.w #$01F6
    sta.w title_record_head+6,x
    sec
    sbc.w #$00F6
    tax
    ldy.b fp+4
    jsr.w TitleThreadFillStack
    sep #$20
    ldx.b fp+2
.L3:
    rep #$20
    tsc
    clc
    adc.w #$0005
    tcs
    plp
    pld
    rts
