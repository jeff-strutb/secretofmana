; Spell effects: small tools for random numbers, bits, and filling and copying work RAM.

; @routine C1:46B0 EffectRandom
; WHAT IT DOES: Hands out a random number.
; HOW: Calls the game's own routine for it, far, at C0:0018.
; WAITS: no.
; Entry: nothing. Exit: the number.
    %at($C146B0, $C146B0)
EffectRandom:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    jsl StatusDoorRandom
    plb
    plp
    pld
    rts

; @routine C1:46C3 EffectRandomBelow
; WHAT IT DOES: Hands out a random number below a limit.
; HOW: Cuts random numbers down to as many bits as the largest result needs, and draws again
; until one is below the limit. With limit 1 none is drawn.
; WAITS: no.
; Entry: the limit in A's low byte, 0 for 256. Exit: the number.
    %at($C146C3, $C146C3)
EffectRandomBelow:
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
    and.w #$00FF
    bne .L1
    lda.w #$0100
.L1:
    sta.b fp+1
    dec a
    beq .L4
    tax
    jsr.w EffectHighestBit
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
    jsr.w EffectRandom
    and.b fp+3
    cmp.b fp+1
    bcs .L3
.L4:
    sep #$20
    sta.b 4,s
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine C1:4708 EffectBitOf
; WHAT IT DOES: Was to make the word with one bit set; nothing calls it.
; HOW: Moves a 1 up by the number's low four bits. The original leaves it in X, which nobody
; reads.
; WAITS: no.
; Entry: the bit's number. Exit: nothing.
    %at($C14708, $C14708)
EffectBitOf:
    phd
    php
    rep #$30
    and.w #$000F
    tax
    lda.w #$0001
    cpx.w #$0000
    beq .L2
.L1:
    asl a
    dex
    bne .L1
.L2:
    tax
    plp
    pld
    rts

; @routine C1:4720 EffectHighestBit
; WHAT IT DOES: Finds the highest bit that is set in a word.
; HOW: Moves the word up until a bit falls out.
; WAITS: no.
; Entry: the word. Exit: the bit's number, 0 to 15, or $FFFF if none is set.
    %at($C14720, $C14720)
EffectHighestBit:
    phd
    php
    rep #$20
    txa
    ldx.w #$0010
.L1:
    asl a
    bcs .L2
    dex
    bne .L1
    lda.w #$FFFF
    bra .L3
.L2:
    txa
    dec a
.L3:
    plp
    pld
    rts

; @routine C1:4738 EffectMemoryFill
; WHAT IT DOES: Fills work RAM with a byte.
; HOW: Writes the first byte alone, then, if the length is odd, goes one on, and fills two
; bytes at a time. Original bug: with length 0 it fills all 64 KB.
; WAITS: no.
; Entry: the byte, the address, the length. Exit: nothing.
    %at($C14738, $C14738)
EffectMemoryFill:
    phd
    php
    rep #$30
    sep #$20
    pha
    sta.w record_head,x
    tya
    and.b #$01
    beq .L1
    inx
    dey
    beq .L3
.L1:
    lda.b 1,s
    xba
    lda.b 1,s
    rep #$20
.L2:
    sta.w record_head,x
    inx
    inx
    dey
    dey
    bne .L2
.L3:
    sep #$20
    pla
    plp
    pld
    rts

; @routine C1:4761 EffectMemoryCopy
; WHAT IT DOES: Copies bytes inside work RAM, from the first to the last.
; HOW: An odd length has one byte copied first, the rest goes two at a time.
; WAITS: no.
; Entry: the length, the source, the destination. Exit: the source's address as far as it got.
    %at($C14761, $C14761)
EffectMemoryCopy:
    phd
    php
    rep #$30
    pha
    tsc
    tcd
    pla
    phx
    cmp.w #$0000
    beq .L3
    bit.w #$0001
    beq .L1
    pha
    sep #$20
    lda.w record_head,x
    sta.w record_head,y
    rep #$20
    inx
    iny
    pla
    dec a
    beq .L3
.L1:
    lsr a
    sta.b fp+1
.L2:
    lda.w record_head,x
    sta.w record_head,y
    inx
    inx
    iny
    iny
    dec.b fp+1
    bne .L2
.L3:
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine C1:479D EffectMemoryCopyFar
; WHAT IT DOES: Copies bytes from any bank to any other; nothing calls it.
; HOW: As EffectMemoryCopy. The two 24-bit addresses lie on the stack one behind the other, so
; the middle word holds the destination's bank and the source's low byte.
; WAITS: no.
; Entry: on the stack, the destination, the source and the length. Exit: nothing.
    %at($C1479D, $C1479D)
EffectMemoryCopyFar:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    rep #$20
    ldx.b fp+18
    beq .L3
    lda.b fp+12
    sta.b fp+1
    lda.b fp+14
    sta.b fp+3
    lda.b fp+16
    sta.b fp+5
    ldy.w #$0000
    txa
    bit.w #$0001
    beq .L1
    sep #$20
    lda.b [fp+4],y
    sta.b [fp+1],y
    rep #$20
    iny
    txa
    dec a
    beq .L3
.L1:
    lsr a
    tax
.L2:
    lda.b [fp+4],y
    sta.b [fp+1],y
    iny
    iny
    dex
    bne .L2
.L3:
    plb
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine C1:47EC EffectSignExtend
; WHAT IT DOES: Was to make a signed byte into a signed word; nothing calls it.
; HOW: Bit 7 decides whether the high byte becomes $FF or 0. The original leaves the word in X,
; which nobody reads.
; WAITS: no.
; Entry: the byte. Exit: nothing.
    %at($C147EC, $C147EC)
EffectSignExtend:
    phd
    php
    rep #$30
    bit.w #$0080
    beq .L1
    ora.w #$FF00
    bra .L2
.L1:
    and.w #$00FF
.L2:
    tax
    plp
    pld
    rts
