; The fighting rules' random numbers, and the clearing of their variables.

; @routine C0:3872 StatusRandomFar
; WHAT IT DOES: Gives a random number to callers outside the fighting rules.
; HOW: Goes over to the rules' direct page for the call.
; WAITS: no.
; Entry: nothing. Exit: the number in the low byte; the high byte is always $0F.
    %at($C03872, $C0386A)
StatusRandomFar:
    phd
    phb
    php
    rep #$30
    lda.w #$0300
    tcd
    sep #$20
    jsr.w StatusRandom
    plp
    plb
    pld
    rtl

; @routine C0:3884 StatusRandomBelowFar
; WHAT IT DOES: Gives a random number below a limit; the far way in.
; HOW: A call.
; WAITS: no.
; Entry: the limit. Exit: 0 to the limit less one.
    %at($C03884, $C0387C)
StatusRandomBelowFar:
    jsr.w StatusRandomBelow
    rtl

; @routine C0:3888 StatusRandomBelow
; WHAT IT DOES: Gives a random number below a limit.
; HOW: The high byte of the limit times a random byte.
; WAITS: no.
; Entry: the limit. Exit: 0 to the limit less one.
    %at($C03888, $C03880)
StatusRandomBelow:
    sta.l WRMPYA
    jsr.w StatusRandom
    sta.l WRMPYB
    nop
    nop
    nop
    nop
    lda.l RDMPYH
    rts

; @routine C0:389C StatusRandomByteFar
; WHAT IT DOES: Gives a random byte; the far way in for code that is on the rules' direct page.
; HOW: A call.
; WAITS: no.
; Entry: nothing. Exit: the number.
    %at($C0389C, $C03894)
StatusRandomByteFar:
    jsr.w StatusRandom
    rtl

; @routine C0:38A0 StatusRandom
; WHAT IT DOES: The random number generator of the fighting rules.
; HOW: Fifteen bytes in a ring. The one whose turn it is gets added to the one before it, which keeps
; the sum and is the number; then the next has its turn.
; WAITS: no.
; Entry: nothing. Exit: the number in the low byte; the high byte is always $0F.
    %at($C038A0, $C03898)
StatusRandom:
    phx
    phy
    php
    sep #$10
    ldx.w random_turn
    lda.w random_numbers,x
    sta.b rules_product
    dex
    bpl .L1
    ldx.b #$0E
.L1:
    lda.w random_numbers,x
    clc
    adc.b rules_product
    sta.w random_numbers,x
    xba
    inc.w random_turn
    lda.b #$0F
    cmp.w random_turn
    bne .L2
    stz.w random_turn
.L2:
    xba
    plp
    ply
    plx
    rts

; @routine C0:38CE StatusVariablesClear
; WHAT IT DOES: Clears the fighting rules' variables and the message queue and starts the random numbers.
; HOW: Clears $0380 to $03FF and 198 bytes of the queue. The seed is a shift register: its new top bit is
; the exclusive or of bits 0 and 14. For each of the fifteen numbers it is shifted until its low bit is
; set, and the eight bits above that are the number. If there is a bit that none of the fifteen has set,
; it makes them all over again. A seed of 0 is replaced, since it would never leave 0.
; WAITS: no.
; Entry: the seed, or 0. Exit: nothing.
    %at($C038CE, $C038C6)
StatusVariablesClear:
    phd
    phb
    php
    rep #$30
    pha
    lda.w #$0300
    tcd
    lda.w #$0000
    ldx.w #$0000
    ldy.w #$0010
.L1:
    sta.w rules_flags,x
    sta.w message_wait,x
    sta.w weapon_pointer,x
    sta.w rules_unread_words,x
    inx
    inx
    dey
    bne .L1
    ldx.w #$FE00
    ldy.w #$0063
.L2:
    sta.w at_pointer,x
    inx
    inx
    dey
    bne .L2
    pla
    sta.b rules_seed
    bne .L3
    lda.w #$7524
.L3:
    sta.b rules_seed
.L4:
    ldx.w #$03F1
    sep #$20
    lda.b #$0F
    sta.b rules_count
.L5:
    rep #$20
    lda.b rules_seed
    and.w #$4001
    beq .L6
    eor.w #$4001
    beq .L6
    lda.b rules_seed
    ora.w #$8000
    lsr a
    sta.b rules_seed
    bra .L7
.L6:
    lda.b rules_seed
    lsr a
    sta.b rules_seed
.L7:
    bit.w #$0001
    beq .L5
    lsr a
    sep #$20
    sta.w at_pointer,x
    inx
    dec.b rules_count
    bne .L5
    sep #$20
    ldx.w #$03F1
    lda.b #$0F
    sta.b rules_count
    lda.b #$00
.L8:
    ora.w at_pointer,x
    inx
    dec.b rules_count
    bne .L8
    cmp.b #$FF
    bne .L4
    stz.w random_turn
    plp
    plb
    pld
    rtl
