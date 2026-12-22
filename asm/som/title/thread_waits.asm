; How a thread of the title program waits: for a message, for its timer, or only for the others' turn.

; @routine E0:ABAD TitleThreadWaitMessage
; WHAT IT DOES: Puts the running thread to sleep until a message comes or what its timer had left is over.
; HOW: Lets the timer go on, gives way to the other threads and stops the timer when it is back. The message
; of a timer is given back to the pool at once.
; WAITS: for a message or the timer.
; Entry: nothing. Exit: A, of which only the high byte means anything, and the message's address in bank 7F,
; or 0 if it was the timer's or none.
    %title_at($E0ABAD, $E0ABAD)
TitleThreadWaitMessage:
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
    ldy.w title_thread_running
    ldx.w title_record_head+12,y
    jsr.w TitleTimerResume
    jsr.w TitleThreadSwitch
    phx
    ldy.w title_thread_running
    ldx.w title_record_head+12,y
    jsr.w TitleTimerStop
    plx
    beq TitleThreadWaitTail
    lda.w title_record_head+2,x
    and.b #$FF
    cmp.b #$FF
    bne .L1
    jsr.w TitleMessageGive
    ldx.w #$0000
.L1:
    plp
    plb
    plp
    pld
    rts

; @routine E0:ABE7 TitleThreadWait
; WHAT IT DOES: Puts the running thread to sleep for a number of frames, or until a message comes.
; HOW: Sets its timer and gives way to the others. With 0 frames it does not sleep: it marks itself as
; woken, so that it only lets the others have their turn. Back again it stops the timer. The message of its
; own timer is given back to the pool; one of another timer is handed on like any other.
; WAITS: for the frames or a message.
; Entry: the frames, or 0. Exit: A, of which only the high byte means anything, and the message's address in
; bank 7F, or 0 if the time is up or there was none.
    %title_at($E0ABE7, $E0ABE7)
TitleThreadWait:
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
    txa
    bne .L1
    ldx.w title_thread_running
    lda.w title_record_head+10,x
    bne .L2
    lda.w #$FFFF
    sta.w title_record_head+10,x
    bra .L2
.L1:
    ldy.w title_thread_running
    ldx.w title_record_head+12,y
    tay
    jsr.w TitleTimerSet
.L2:
    jsr.w TitleThreadSwitch
    phx
    ldy.w title_thread_running
    ldx.w title_record_head+12,y
    jsr.w TitleTimerStop
    plx
    beq TitleThreadWaitTail
    lda.w title_record_head+2,x
    and.w #$00FF
    cmp.w #$00FF
    bne TitleThreadWaitTail
    ldy.w title_thread_running
    lda.w title_record_head+12,y
    cmp.w title_record_head+4,x
    bne TitleThreadWaitTail
    jsr.w TitleMessageGive
    ldx.w #$0000

; @routine E0:AC3F TitleThreadWaitTail
; WHAT IT DOES: The common end of the two waits.
; HOW: The original pulls back the registers that both have pushed; the C has nothing to do.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0AC3F, $E0AC3F)
TitleThreadWaitTail:
    plp
    plb
    plp
    pld
    rts

; @routine E0:AC44 TitleThreadGiveWay
; WHAT IT DOES: Lets the other threads run without putting the running one to sleep. The interrupt does this
; once a frame.
; HOW: Without a message the thread is marked as woken, so it stays among the ready.
; WAITS: for the thread's next turn.
; Entry: nothing. Exit: A, of which only the high byte means anything, and a message that was there, or 0.
    %title_at($E0AC44, $E0AC44)
TitleThreadGiveWay:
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
    lda.w title_record_head+10,x
    bne .L1
    lda.w #$FFFF
    sta.w title_record_head+10,x
.L1:
    jsr.w TitleThreadSwitch
    plp
    plb
    plp
    pld
    rts

; @routine E0:AE37 TitleAdapterPause
; WHAT IT DOES: Holds the intro as long as an adapter for more controllers is found on the first port, and
; blinks the line about the error.
; HOW: Only when the program's copy of the brightness register is at full. The sound is paused; a timer of
; its own changes between the line and a blank one every 48 frames. All other messages are sent once more to
; the thread itself, so none is lost; news of the pads are dropped. At the end the line is blanked, the timer
; given back and the sound goes on.
; WAITS: for the adapter to be taken off.
; Entry: X, not used. Exit: nothing.
    %title_at($E0AE37, $E0AE37)
TitleAdapterPause:
    phd
    php
    rep #$30
    phb
    phx
    tsc
    tcd
    sep #$20
    phx
    jsr.w TitlePadAdapters
    and.b #$40
    beq .L7
    jsr.w TitleRegisterValues
    lda.w title_record_head,x
    cmp.b #$0F
    bne .L7
    lda.b #$F6
    sta.l bank0(sound_order)
    jsl SoundOrderDoor
    jsr.w TitleThreadSelf
    jsr.w TitleTimerTake
    stx.b fp+2
    lda.b #$FF
    sta.b fp+1
.L1:
    lda.b fp+1
    jsr.w TitleIntroAdapterLine
    ldy.w #$0030
    ldx.b fp+2
    jsr.w TitleTimerSet
.L2:
    jsr.w TitlePadAdapters
    and.b #$40
    beq .L5
    jsr.w TitleMessageWait
    lda.w title_record_head+2,x
    cmp.b #$FF
    beq .L4
    cmp.b #$FE
    beq .L3
    phx
    jsr.w TitleThreadSelf
    plx
    jsr.w TitleMessageSend
    bra .L2
.L3:
    jsr.w TitleMessageGive
    bra .L2
.L4:
    jsr.w TitleMessageGive
    lda.b fp+1
    eor.b #$FF
    sta.b fp+1
    bra .L1
.L5:
    lda.b fp+1
    beq .L6
    eor.b #$FF
    jsr.w TitleIntroAdapterLine
.L6:
    ldx.b fp+2
    jsr.w TitleTimerGive
    lda.b #$F7
    sta.l bank0(sound_order)
    jsl SoundOrderDoor
.L7:
    plx
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:AEC4 TitleWaitOrButton
; WHAT IT DOES: Waits like TitleThreadWait, but sorts out the messages of the pads.
; HOW: First TitleAdapterPause. With 0 frames it goes on with what the timer had left. Of the pads' messages
; only the one with the value 1 ends the wait; the others are thrown away and the wait goes on with the time
; that is left.
; WAITS: for the frames, a message or a button, and for an adapter to be taken off.
; Entry: the frames, or 0. Exit: X the message and A's low byte its sender less $FE; or X 0 and A's low byte
; 1 if the time is up, 0 for the pads' message.
    %title_at($E0AEC4, $E0AEC4)
TitleWaitOrButton:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
.L1:
    jsr.w TitleAdapterPause
    cpx.w #$0000
    beq .L2
    jsr.w TitleThreadWait
    bra .L3
.L2:
    jsr.w TitleThreadWaitMessage
.L3:
    cpx.w #$0000
    beq .L5
    lda.w title_record_head+2,x
    sec
    sbc.b #$FE
    bne .L6
    lda.w title_record_head+4,x
    cmp.b #$01
    beq .L4
    jsr.w TitleMessageGive
    ldx.w #$0000
    bra .L1
.L4:
    jsr.w TitleMessageGive
    ldx.w #$0000
    lda.b #$00
    bra .L6
.L5:
    lda.b #$01
.L6:
    plb
    plp
    pld
    rts
