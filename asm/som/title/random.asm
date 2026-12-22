; The title program's random numbers.

; @routine E0:C25B TitleRandomByte
; WHAT IT DOES: Makes the next random byte.
; HOW: Goes on by one in a ring of fifteen bytes and takes the byte there away from the one before it. The
; result is stored in its place.
; WAITS: no.
; Entry: nothing. Exit: the byte in A, with a high byte of 0, and its place in the ring in X.
    %title_at($E0C25B, $E0C25B)
TitleRandomByte:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$00
    xba
    lda.w title_random_place
    tay
    sep #$20
    inc a
    cmp.b #$0F
    bcc .L1
    lda.b #$00
.L1:
    sta.w title_random_place
    tax
    lda.w title_random_ring,y
    sec
    sbc.w title_random_ring,x
    sta.w title_random_ring,x
    plb
    plp
    pld
    rts

; @routine E0:C288 TitleRandomBelow
; WHAT IT DOES: Makes a random number from 0 to one less than a limit.
; HOW: Cuts random bytes to as many bits as the largest number has, and tries until one is below the limit.
; For a limit of 1 the answer is 0 at once.
; WAITS: no.
; Entry: the limit in the low byte of A, 0 for 256; X, which is handed back when no byte was made. Exit: the
; number in A, with a high byte of 0, and in X the place of the last byte in the ring.
    %title_at($E0C288, $E0C288)
TitleRandomBelow:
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
    and.w #$00FF
    bne .L1
    lda.w #$0100
.L1:
    sta.b fp+1
    dec a
    beq .L4
    tax
    jsr.w TitleHighestBit
    sec
    sbc.w #$0008
    eor.w #$FFFF
    inc a
    tay
    lda.w #$01FF
.L2:
    lsr a
    dey
    bne .L2
    sta.b fp+3
.L3:
    jsr.w TitleRandomByte
    and.b fp+3
    cmp.b fp+1
    bcs .L3
.L4:
    plb
    sep #$20
    sta.b 4,s
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:C2D9 TitleRandomSeed
; WHAT IT DOES: Fills the ring of random bytes from a seed.
; HOW: A shift register of 15 bits, fed at the top with bits 0 and 14 where they differ, runs until its
; lowest bit is 1; the eight bits above that one are the next byte. All fifteen are made again if there is a
; bit that none of them has set.
; WAITS: no.
; Entry: the seed, 0 for a fixed one. Exit: nothing.
    %title_at($E0C2D9, $E0C2D9)
TitleRandomSeed:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    txa
    bne .L1
    lda.w #$7524
.L1:
    sta.b fp+3
.L2:
    ldx.w #$02E5
    sep #$20
    lda.b #$0F
    sta.b fp+1
.L3:
    rep #$20
    lda.b fp+3
    and.w #$4001
    beq .L4
    eor.w #$4001
    beq .L4
    lda.b fp+3
    ora.w #$8000
    lsr a
    sta.b fp+3
    bra .L5
.L4:
    lda.b fp+3
    lsr a
    sta.b fp+3
.L5:
    bit.w #$0001
    beq .L3
    lsr a
    sep #$20
    sta.w title_record_head,x
    inx
    dec.b fp+1
    bne .L3
    sep #$20
    ldx.w #$02E5
    lda.b #$0F
    sta.b fp+1
    lda.b #$00
.L6:
    ora.w title_record_head,x
    inx
    dec.b fp+1
    bne .L6
    cmp.b #$FF
    bne .L2
    stz.w title_random_place
    plb
    pla
    pla
    pla
    pla
    plp
    pld
    rts
