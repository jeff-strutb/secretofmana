; Small helpers of the sprite programs: a random byte and the highest bit of a word. The
; compiler put a copy into every module; most of the copies are never called.

; @routine C1:26FB SpriteRandom
; WHAT IT DOES: Gives a random byte.
; HOW: Calls the game's own source of them in bank C0.
; WAITS: no.
; Entry: nothing. Exit: the byte.
    %at($C126FB, $C126FB)
SpriteRandom:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    jsl StatusDoorRandom
    plb
    plp
    pld
    rts

; @routine C1:2710 SpriteHighestBit
; WHAT IT DOES: Finds the highest bit that is set in a word.
; HOW: Shifts the word up until a bit falls out.
; WAITS: no.
; Entry: the word. Exit: the bit's number, 0 to 15, or $FF for the word 0.
    %at($C12710, $C12710)
SpriteHighestBit:
    phd
    php
    rep #$30
    txa
    ldx.w #$0010
.L1:
    asl a
    bcs .L2
    dex
    bne .L1
    lda.w #$00FF
    bra .L3
.L2:
    txa
    dec a
.L3:
    plp
    pld
    rts

; @routine C1:2729 SpriteSpareHighestBit1
; WHAT IT DOES: A copy of the search for the highest bit that nothing calls.
; HOW: The same loop.
; WAITS: no.
; Entry: the word. Exit: nothing that anybody reads.
    %at($C12729, $C12729)
SpriteSpareHighestBit1:
    phd
    php
    rep #$30
    txa
    ldx.w #$0010
.L1:
    asl a
    bcs .L2
    dex
    bne .L1
    lda.w #$00FF
    bra .L3
.L2:
    txa
    dec a
.L3:
    plp
    pld
    rts

; @routine C1:275A SpriteSpareRandom1
; WHAT IT DOES: A copy of the random byte that nothing calls.
; HOW: The same call.
; WAITS: no.
; Entry: nothing. Exit: nothing that anybody reads.
    %at($C1275A, $C1275A)
SpriteSpareRandom1:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    jsl StatusDoorRandom
    plb
    plp
    pld
    rts

; @routine C1:276F SpriteSpareHighestBit2
; WHAT IT DOES: A copy of the search for the highest bit that nothing calls.
; HOW: The same loop.
; WAITS: no.
; Entry: the word. Exit: nothing that anybody reads.
    %at($C1276F, $C1276F)
SpriteSpareHighestBit2:
    phd
    php
    rep #$30
    txa
    ldx.w #$0010
.L1:
    asl a
    bcs .L2
    dex
    bne .L1
    lda.w #$00FF
    bra .L3
.L2:
    txa
    dec a
.L3:
    plp
    pld
    rts

; @routine C1:279F SpriteSpareRandom2
; WHAT IT DOES: A copy of the random byte that nothing calls.
; HOW: The same call.
; WAITS: no.
; Entry: nothing. Exit: nothing that anybody reads.
    %at($C1279F, $C1279F)
SpriteSpareRandom2:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    jsl StatusDoorRandom
    plb
    plp
    pld
    rts

; @routine C1:27B4 SpriteSpareHighestBit3
; WHAT IT DOES: A copy of the search for the highest bit that nothing calls.
; HOW: The same loop.
; WAITS: no.
; Entry: the word. Exit: nothing that anybody reads.
    %at($C127B4, $C127B4)
SpriteSpareHighestBit3:
    phd
    php
    rep #$30
    txa
    ldx.w #$0010
.L1:
    asl a
    bcs .L2
    dex
    bne .L1
    lda.w #$00FF
    bra .L3
.L2:
    txa
    dec a
.L3:
    plp
    pld
    rts
