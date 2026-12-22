; The unpacker of the cartridge's packed data, and the way into the title program.

; @routine C1:4C06 UnpackPieceRepeat
; WHAT IT DOES: a piece of BootUnpack: the unpacker's copy loop, a repeat of earlier bytes: C1:4C55 copies $29 bytes from here.
; HOW: it only runs as the copy that routine makes in its stack frame; the C of that routine does its work.
; WAITS: no.
; Entry: the frame and the registers as the copied loop has them. Exit: the same.
    %at($C14C06, $C14C06)
UnpackPieceRepeat:
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b #$02
    sta.b fp+1
    rep #$20
    tya
    sec
    sbc.b fp+3
    phx
    tax
    lda.b fp+1
    mvn $00,$00
    plx
    inc a
    sep #$20

; @routine C1:4C21 UnpackPieceBank
; WHAT IT DOES: a piece of BootUnpack: the same loop: the data bank back.
; HOW: it only runs as the copy that routine makes in its stack frame; the C of that routine does its work.
; WAITS: no.
; Entry: the frame and the registers as the copied loop has them. Exit: the same.
    %at($C14C21, $C14C21)
UnpackPieceBank:
    plb

; @routine C1:4C22 UnpackPieceNext
; WHAT IT DOES: a piece of BootUnpack: the same loop: the next control byte and plain bytes.
; HOW: it only runs as the copy that routine makes in its stack frame; the C of that routine does its work.
; WAITS: no.
; Entry: the frame and the registers as the copied loop has them. Exit: the same.
    %at($C14C22, $C14C22)
UnpackPieceNext:
    jsl UnpackPieceControl
    phb
    bne UnpackPieceRepeat
    mvn $00,$00
    inc a
    xba
    bra UnpackPieceBank

; @routine C1:4C30 BootUnpack
; WHAT IT DOES: Unpacks a block of data into work RAM.
; HOW: The block's first byte, 0 to 5, tells how the codes are cut; the second is skipped; then
; comes the length, high byte first. A code below $80 is followed by that many bytes and one
; more, to be copied as they are. A code from $80 on repeats bytes that were unpacked before:
; its low bits (the mask at C1:4C00) and the next byte tell how far back, less one, and the
; bits above them how many, less three. The original copies its loop into the stack, puts both
; banks into the block moves there and the first byte into a branch over the shifts. It
; compares with the end only before each code, so the last one may write past it, and it reads
; one byte more than it needs.
; WAITS: no.
; Entry: the packed block's bank in A's low byte and the destination's in the high one, the
; block's address, the destination's. Exit: nothing.
    %at($C14C30, $C14C30)
BootUnpack:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0031
    tcd
    tcs
    lda.b 50,s
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    rep #$20
    phy
    phx
    pha
    tdc
    clc
    adc.w #$0008
    tay
    ldx.w #$4C06
    lda.w #$0029
    mvn $00,$C1
    pla
    sep #$20
    pha
    plb
    sta.b fp+45
    xba
    sta.b fp+44
    sta.b fp+29
    sta.b fp+30
    stz.b fp+2
    rep #$20
    lda.b 1,s
    tax
    lda.w record_head+2,x
    xba
    clc
    adc.b 3,s
    sta.b fp+5
    sep #$20
    lda.w record_head,x
    clc
    adc.b fp+42
    sta.b fp+42
    lda.b #$00
    xba
    lda.w record_head,x
    tax
    lda.l unpack_masks,x
    sta.b fp+7
    plx
    ply
    lda.b #$C1
    pha
    rep #$20
    clc
    txa
    adc.w #$0004
    tax
    lda.w #$4CB3
    pha
    sep #$20
    lda.b #$00
    pha
    rep #$20
    tdc
    clc
    adc.w #$0023
    pha
    sep #$20
    lda.b #$00
    xba
    rtl
    plb
    rep #$20
    tsc
    clc
    adc.w #$0033
    tcs
    plp
    pld
    rts

; @routine C1:4CC0 UnpackPieceControl
; WHAT IT DOES: a piece of BootUnpack: called from the copied loop: reads a control byte and what goes with it.
; HOW: it only runs as the copy that routine makes in its stack frame; the C of that routine does its work.
; WAITS: no.
; Entry: the frame and the registers as the copied loop has them. Exit: the same.
    %at($C14CC0, $C14CC0)
UnpackPieceControl:
    lda.w record_head,x
    inx
    cpy.b fp+5
    bcs .L2
    bit.b #$80
    beq .L1
    and.b #$7F
    pha
    and.b fp+7
    xba
    lda.w record_head,x
    inx
    rep #$20
    inc a
    sta.b fp+3
    sep #$20
    pla
    rep #$02
.L1:
    rtl
.L2:
    pla
    pla
    pla
    rtl

; @routine C1:4CE5 BootTitleFirst
; WHAT IT DOES: Brings in the title program and starts it at its first entry.
; HOW: Starts the stack afresh, unpacks the program and jumps into it.
; WAITS: as the title program does.
; Entry: nothing. Exit: does not come back.
    %at($C14CE5, $C14CE5)
BootTitleFirst:
    rep #$10
    rep #$20
    lda.w #$01FF
    tcs
    sep #$20
    lda.b #$00
    pha
    plb
    jsr.w BootTitleUnpack
    jml TitleProgramIntro

; @routine C1:4CFA BootTitleSecond
; WHAT IT DOES: Brings in the title program and starts it at its second entry.
; HOW: As BootTitleFirst.
; WAITS: as the title program does.
; Entry: nothing. Exit: does not come back.
    %at($C14CFA, $C14CFA)
BootTitleSecond:
    rep #$10
    rep #$20
    lda.w #$01FF
    tcs
    sep #$20
    lda.b #$00
    pha
    plb
    jsr.w BootTitleUnpack
    jml TitleProgramSky

; @routine C1:4D0F BootTitleUnpack
; WHAT IT DOES: Turns the screen and the interrupts off and unpacks the title program.
; HOW: Both interrupts' places in work RAM get an RTI, the 14 registers from $4200 are cleared
; and the port at $4201 is set back to $FF. The program goes from C7:7C00 to $7E:8000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C14D0F, $C14D0F)
BootTitleUnpack:
    lda.b #$00
    sta.w NMITIMEN
    lda.b #$80
    sta.w INIDISP
    lda.b #$40
    sta.w line_interrupt_jump
    sta.w vertical_blank_jump
    ldx.w #$4200
    ldy.w #$000E
    lda.b #$00
.L1:
    sta.w record_head,x
    inx
    dey
    bne .L1
    lda.b #$FF
    sta.w WRIO
    lda.b #$7E
    ldy.w #$8000
    xba
    lda.b #$C7
    ldx.w #$7C00
    jsr.w BootUnpack
    rts
