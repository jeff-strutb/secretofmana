; The title program's controllers: five pads, their buttons, and the threads that want to hear of them.

; @routine E0:A2EB TitlePadInit
; WHAT IT DOES: Gets the controllers ready.
; HOW: Five records of 0, a first look for adapters, and the hardware set to read the pads each frame.
; WAITS: no.
; Entry: A, whose high byte goes on to the memory routine. Exit: A, of which only the high byte means
; anything.
    %title_at($E0A2EB, $E0A2EB)
TitlePadInit:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$00
    ldx.w #$0050
    jsr.w TitleMemoryTakeFilled
    stx.w title_pads
    jsr.w TitlePadFindAdapters
    lda.w title_nmitimen
    ora.b #$01
    sta.w title_nmitimen
    sta.l NMITIMEN
    plb
    plp
    pld
    rts

; @routine E0:A314 TitlePadFree
; WHAT IT DOES: Gives the memory of the controllers back and stops their reading.
; HOW: The reverse of TitlePadInit. Nothing in the program calls it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0A314, $E0A314)
TitlePadFree:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_pads
    jsr.w TitleMemoryGive
    lda.w title_nmitimen
    and.b #$FE
    sta.w title_nmitimen
    sta.l NMITIMEN
    plb
    plp
    pld
    rts

; @routine E0:A335 TitlePadTakeOne
; WHAT IT DOES: Gives a pad to the running thread.
; HOW: Writes the thread's number in the pad's record. Nothing in the program calls it.
; WAITS: no.
; Entry: the pad's number in the low three bits. Exit: nothing.
    %title_at($E0A335, $E0A335)
TitlePadTakeOne:
    phd
    php
    rep #$30
    and.w #$0007
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w title_pads
    pha
    sep #$20
    jsr.w TitleThreadSelf
    plx
    sta.w title_record_head+1,x
    plp
    pld
    rts

; @routine E0:A351 TitlePadTake
; WHAT IT DOES: Gives a pad, or all five, to the running thread.
; HOW: Writes the thread's number in the records.
; WAITS: no.
; Entry: the pad's number in the low byte, 5 or more for all; X is not used. Exit: A, of which only the
; high byte means anything, that of the last address worked out.
    %title_at($E0A351, $E0A351)
TitlePadTake:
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
    pha
    jsr.w TitleThreadSelf
    sta.b fp+2
    pla
    cmp.b #$05
    bcs .L1
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w title_pads
    tax
    sep #$20
    lda.b fp+2
    sta.w title_record_head+1,x
    bra .L3
.L1:
    lda.b #$05
    sta.b fp+1
    ldx.w title_pads
.L2:
    lda.b fp+2
    sta.w title_record_head+1,x
    clc
    rep #$20
    txa
    adc.w #$0010
    tax
    sep #$20
    dec.b fp+1
    bne .L2
.L3:
    plb
    pla
    pla
    plp
    pld
    rts

; @routine E0:A3A5 TitlePadGive
; WHAT IT DOES: Takes a pad from its thread, or from the running thread all it has.
; HOW: Writes 0 as the thread's number. A single pad is not asked whose it is.
; WAITS: no.
; Entry: the pad's number in the low byte, 5 or more for all; X is not used. Exit: the last address worked
; out, in A only its high byte means anything.
    %title_at($E0A3A5, $E0A3A5)
TitlePadGive:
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
    pha
    jsr.w TitleThreadSelf
    sta.b fp+2
    pla
    cmp.b #$05
    bcs .L1
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w title_pads
    tax
    sep #$20
    stz.w title_record_head+1,x
    bra .L4
.L1:
    lda.b #$05
    sta.b fp+1
    ldx.w title_pads
.L2:
    lda.b fp+2
    cmp.w title_record_head+1,x
    bne .L3
    stz.w title_record_head+1,x
.L3:
    clc
    rep #$20
    txa
    adc.w #$0010
    tax
    sep #$20
    dec.b fp+1
    bne .L2
.L4:
    plb
    pla
    pla
    plp
    pld
    rts

; @routine E0:A3FC TitlePadWantPressed
; WHAT IT DOES: Says which buttons a pad's thread wants to hear of when they are pressed.
; HOW: Writes them in the record of one pad, or of all that belong to the running thread.
; WAITS: no.
; Entry: the pad's number in the low byte, 5 or more for all; the buttons. Exit: nothing.
    %title_at($E0A3FC, $E0A3FC)
TitlePadWantPressed:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0002
    tcd
    tcs
    lda.b 3,s
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    rep #$20
    stx.b fp+1
    and.w #$00FF
    cmp.w #$0005
    bcs .L1
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w title_pads
    tax
    lda.b fp+1
    sta.w title_record_head+8,x
    bra .L4
.L1:
    jsr.w TitleThreadSelf
    and.w #$00FF
    sta.b fp+3
    ldy.w #$0005
    ldx.w title_pads
.L2:
    lda.w title_record_head+1,x
    and.w #$00FF
    cmp.b fp+3
    bne .L3
    lda.b fp+1
    sta.w title_record_head+8,x
.L3:
    clc
    txa
    adc.w #$0010
    tax
    dey
    bne .L2
.L4:
    plb
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:A45F TitlePadWantReleased
; WHAT IT DOES: Says which buttons a pad's thread wants to hear of when they are let go.
; HOW: As TitlePadWantPressed, with the other word of the record. Nothing in the program calls it.
; WAITS: no.
; Entry: the pad's number in the low byte, 5 or more for all; the buttons. Exit: nothing.
    %title_at($E0A45F, $E0A45F)
TitlePadWantReleased:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0002
    tcd
    tcs
    lda.b 3,s
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    rep #$20
    stx.b fp+1
    and.w #$00FF
    cmp.w #$0005
    bcs .L1
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w title_pads
    tax
    lda.b fp+1
    sta.w title_record_head+10,x
    bra .L4
.L1:
    jsr.w TitleThreadSelf
    and.w #$00FF
    sta.b fp+3
    ldy.w #$0005
    ldx.w title_pads
.L2:
    lda.w title_record_head+1,x
    and.w #$00FF
    cmp.b fp+3
    bne .L3
    lda.b fp+1
    sta.w title_record_head+10,x
.L3:
    clc
    txa
    adc.w #$0010
    tax
    dey
    bne .L2
.L4:
    plb
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:A4C2 TitlePadWatchAdapters
; WHAT IT DOES: Has the running thread told when an adapter is put on a controller port or taken off.
; HOW: Writes down the thread's number.
; WAITS: no.
; Entry: nothing. Exit: the running thread's record.
    %title_at($E0A4C2, $E0A4C2)
TitlePadWatchAdapters:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    jsr.w TitleThreadSelf
    sta.w title_pad_adapter_thread
    plb
    plp
    pld
    rts

; @routine E0:A4D7 TitlePadWatchAdaptersEnd
; WHAT IT DOES: Ends the messages about adapters.
; HOW: Writes 0 as the number of the thread to be told.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0A4D7, $E0A4D7)
TitlePadWatchAdaptersEnd:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    stz.w title_pad_adapter_thread
    plb
    plp
    pld
    rts

; @routine E0:A6FF TitlePadReadAll
; WHAT IT DOES: Reads the five pads, finds what was pressed and let go since the last frame, and sends
; messages about it to the threads the pads belong to.
; HOW: Looks for adapters first. The low four bits of a pad's word are 0 for an ordinary pad; if not, it
; counts as not there, with no buttons held. L, R, Select and Start together, and nothing else, start the
; game again through the reset vector, C0:8004, whichever pad it is. A message, kind 1 for pressing and 2
; for letting go, has the pad's number and the buttons.
; WAITS: no.
; Entry: X, handed back if the pads are not read. Exit: X, else twice the number of pads.
    %title_at($E0A6FF, $E0A6FF)
TitlePadReadAll:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$000A
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.w title_nmitimen
    and.w #$0001
    bne .L1
    jmp.w .L9
.L1:
    jsr.w TitlePadFindAdapters
    lda.w #$0005
    sta.b fp+1
    ldx.w #$0000
    ldy.w title_pads
.L2:
    stx.b fp+7
    sty.b fp+9
    jsr.w TitlePadRead
    cmp.w #$3030
    beq .L3
    bit.w #$000F
    beq .L4
    jmp.w .L7
.L3:
    lda.w #$0000
    pha
    lda.l bank0(reset_vector)
    dec a
    pha
    rtl
.L4:
    sta.b fp+5
    eor.w #$FFF0
    sta.b fp+3
    lda.w title_record_head+2,y
    eor.b fp+5
    and.b fp+5
    sta.w title_record_head+4,y
    and.w title_record_head+8,y
    beq .L5
    lda.w title_record_head+1,y
    and.w #$00FF
    cmp.w #$0002
    bcc .L5
    jsr.w TitleMessageTake
    sep #$20
    lda.b #$FE
    sta.w title_record_head+2,x
    lda.b #$01
    sta.w title_record_head+4,x
    lda.b #$05
    sec
    sbc.b fp+1
    sta.w title_record_head+5,x
    rep #$20
    ldy.b fp+9
    lda.w title_record_head+4,y
    and.w title_record_head+8,y
    sta.w title_record_head+6,x
    lda.w title_record_head+1,y
    jsr.w TitleMessageSend
    ldy.b fp+9
.L5:
    lda.w title_record_head+2,y
    eor.b fp+5
    and.b fp+3
    sta.w title_record_head+6,y
    and.w title_record_head+10,y
    beq .L6
    lda.w title_record_head+1,y
    and.w #$00FF
    cmp.w #$0002
    bcc .L6
    jsr.w TitleMessageTake
    sep #$20
    lda.b #$FE
    sta.w title_record_head+2,x
    lda.b #$02
    sta.w title_record_head+4,x
    lda.b #$05
    sec
    sbc.b fp+1
    sta.w title_record_head+5,x
    rep #$20
    ldy.b fp+9
    lda.w title_record_head+6,y
    and.w title_record_head+10,y
    sta.w title_record_head+6,x
    lda.w title_record_head+1,y
    jsr.w TitleMessageSend
    ldy.b fp+9
.L6:
    sep #$20
    lda.b #$01
    sta.w title_record_head,y
    rep #$20
    bra .L8
.L7:
    stz.b fp+5
    sep #$20
    lda.b #$00
    sta.w title_record_head,y
    rep #$20
.L8:
    lda.b fp+5
    sta.w title_record_head+2,y
    ldx.b fp+7
    inx
    inx
    clc
    tya
    adc.w #$0010
    tay
    dec.b fp+1
    beq .L9
    jmp.w .L2
.L9:
    plb
    tsc
    clc
    adc.w #$000A
    tcs
    plp
    pld
    rts
