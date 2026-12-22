; The pads: reading them, and the adapter for more pads on the second port.

; @routine CF:FE00 ScreenFetchPadWords
; WHAT IT DOES: Gets the words of the three pads into $42, $44 and $46.
; HOW: Looks for an adapter on the second port. With one, the third pad is its second
; plug; without, only the two words the console has read are taken and the third is 0.
; WAITS: until the console has read the pads.
; Entry: y only handed on. Exit: a $FF with the adapter, 0 without; y 0 with it, else as
; given.
    %at($CFFE00, $CFFE00)
ScreenFetchPadWords:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0014
    tcd
    tcs
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    jsr.w ScreenFindPadAdapter
    lda.b fp+1
    bit.b #$40
    rep #$20
    beq .L1
    jsr.w ScreenReadPadAdapter
    lda.b fp+10
    sta.w pads_held
    lda.b fp+8
    sta.w pads_held+2
    lda.b fp+6
    sta.w pads_held+4
    lda.w #$FFFF
    bra .L2
.L1:
    lda.w JOY1L
    sta.w pads_held
    lda.w JOY2L
    sta.w pads_held+2
    lda.w #$0000
    sta.w pads_held+4
.L2:
    plb
    sta.b 19,s
    tsc
    clc
    adc.w #$0012
    tcs
    pla
    plp
    pld
    rtl

; @routine CF:FE70 ScreenFindPadAdapter
; WHAT IT DOES: Tells on which ports an adapter for more pads is plugged in.
; HOW: Reads data line 1 of both ports eight times with the latch up and eight times with
; it down. An adapter answers ones only while the latch is up; a line that gives ones both
; times is no adapter.
; WAITS: until the console has read the pads.
; Entry: the four bytes the bits are gathered in; what was in them is shifted out. Exit:
; those bytes: first port latch down and up, second port latch down and up; then the
; answer, bit 7 for the first port, bit 6 for the second.
    %at($CFFE70, $CFFE70)
ScreenFindPadAdapter:
    php
    sep #$30
    stz.b fp+1
.L1:
    lda.w HVBJOY
    and.b #$01
    bne .L1
    stz.w JOYSER0
    lda.b #$01
    sta.w JOYSER0
    ldx.b #$08
.L2:
    lda.w JOYSER0
    lsr a
    lsr a
    rol.b fp+18
    lda.w JOYSER1
    lsr a
    lsr a
    rol.b fp+20
    dex
    bne .L2
    stz.w JOYSER0
    ldx.b #$08
.L3:
    lda.w JOYSER0
    lsr a
    lsr a
    rol.b fp+17
    lda.w JOYSER1
    lsr a
    lsr a
    rol.b fp+19
    dex
    bne .L3
    lda.b fp+18
    cmp.b #$FF
    bne .L4
    lda.b fp+17
    cmp.b #$FF
    beq .L4
    lda.b #$80
    sta.b fp+1
.L4:
    lda.b fp+20
    cmp.b #$FF
    bne .L5
    lda.b fp+19
    cmp.b #$FF
    beq .L5
    lda.b #$40
    ora.b fp+1
    sta.b fp+1
.L5:
    plp
    rts

; @routine CF:FF2A ScreenReadPadAdapter
; WHAT IT DOES: Reads five pads, one on the first port and four on an adapter in the second.
; HOW: The console has read the first three by itself: pad 1, and on the two data lines of
; the second port pads 2 and 3. The one bit behind each word is read by hand; it is 1
; where a pad is plugged in, and goes in below the word's four lowest bits. Setting the
; programmable port to 0 turns the adapter to its other two pads, whose 16 bits and one
; more come one by one. The game uses only the first three words.
; WAITS: until the console has read the pads.
; Entry: a is not used; the words the bits of pads 5 and 4 are gathered in, what was in
; them is shifted out. Exit: y 0; pads 3, 2 and 1 in stack9 to stack14, low byte first;
; the lowest bits with the plug bit of pads 5, 4, 3, 2 and 1 in stack15 to stack19; the
; words of pads 5 and 4 in stack5 and stack7; 0 in stack4.
    %at($CFFF2A, $CFFF2A)
ScreenReadPadAdapter:
    php
    sep #$30
    stz.b fp+1
.L1:
    lda.w HVBJOY
    and.b #$01
    bne .L1
    lda.w JOY1H
    sta.b fp+11
    lda.w JOY1L
    sta.b fp+10
    and.b #$0F
    sta.b fp+16
    lda.w JOYSER0
    lsr a
    rol.b fp+16
    lda.w JOY2H
    sta.b fp+9
    lda.w JOY2L
    sta.b fp+8
    and.b #$0F
    sta.b fp+15
    lda.w JOY4H
    sta.b fp+7
    lda.w JOY4L
    sta.b fp+6
    and.b #$0F
    sta.b fp+14
    lda.w JOYSER1
    lsr a
    rol.b fp+15
    lsr a
    rol.b fp+14
    stz.w WRIO
    ldy.b #$10
.L2:
    lda.w JOYSER1
    rep #$20
    lsr a
    rol.b fp+4
    lsr a
    rol.b fp+2
    sep #$20
    dey
    bne .L2
    lda.b fp+4
    and.b #$0F
    sta.b fp+13
    lda.b fp+2
    and.b #$0F
    sta.b fp+12
    lda.w JOYSER1
    lsr a
    rol.b fp+13
    lsr a
    rol.b fp+12
    lda.b #$80
    sta.w WRIO
    plp
    rts
