; The money, and small services of the fighting rules: two actors' numbers, and a sound.

; @routine C0:395E StatusTakePairFar
; WHAT IT DOES: Puts two actors down as the ones the fighting rules work on; the far way in.
; HOW: A call.
; WAITS: no.
; Entry: the two actor records. Exit: as StatusTakePair.
    %at($C0395E, $C03956)
StatusTakePairFar:
    jsr.w StatusTakePair
    rtl

; @routine C0:3962 StatusTakePair
; WHAT IT DOES: Puts two actors down as the ones the fighting rules work on.
; HOW: Keeps the offset of each record from $E000 and from it, a record being $200 bytes, the actor's
; number. The offsets are handed back the other way round.
; WAITS: no.
; Entry: the two actor records, as addresses or offsets. Exit: X the second's offset, Y the first's; only
; the high byte of A means anything, the second's.
    %at($C03962, $C0395A)
StatusTakePair:
    rep #$30
    lda.w #$0300
    tcd
    txa
    and.w #$1FFF
    sta.b rules_first
    tya
    and.w #$1FFF
    sta.b rules_second
    sep #$20
    lda.b rules_first+1
    lsr a
    sta.b rules_first_number
    lda.b rules_second+1
    lsr a
    sta.b rules_second_number
    lda.b #$7E
    pha
    plb
    ldx.b rules_second
    ldy.b rules_first
    rts

; @routine C0:3989 StatusPlaySoundFar
; WHAT IT DOES: Plays a sound effect; the far way in.
; HOW: A call.
; WAITS: as the sound code does.
; Entry: the sound's number. Exit: nothing.
    %at($C03989, $C03981)
StatusPlaySoundFar:
    jsr.w StatusPlaySound
    rtl

; @routine C0:398D StatusPlaySound
; WHAT IT DOES: Plays a sound effect in full loudness.
; HOW: Fills the sound code's four request bytes: order 2, the sound, $0F and 0.
; WAITS: as the sound code does.
; Entry: the sound's number. Exit: nothing.
    %at($C0398D, $C03985)
StatusPlaySound:
    sta.w sound_request_number
    lda.b #$02
    sta.w sound_order
    lda.b #$0F
    sta.w sound_request_loudness
    lda.b #$00
    sta.w sound_request_side
    jsl SoundOrderDoor
    rts

; @routine C0:39A4 StatusCapSum
; WHAT IT DOES: Keeps a sum of money or experience from going over 9,999,999.
; HOW: Compares the high byte, then the low word, of the three bytes at $03D0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C039A4, $C0399C)
StatusCapSum:
    lda.b rules_sum+2
    cmp.b #$98
    rep #$20
    bcc .L3
    beq .L1
    bcs .L2
.L1:
    lda.w #$967F
    cmp.b rules_sum
    bcs .L3
    lda.w #$967F
    sta.b rules_sum
    sep #$20
    rts
.L2:
    sep #$20
    lda.b #$98
    sta.b rules_sum+2
    rep #$20
    lda.w #$967F
    sta.b rules_sum
.L3:
    sep #$20
    rts

; @routine C0:39CF StatusMoneyChange
; WHAT IT DOES: Adds to the party's money, or pays from it.
; HOW: Money is three bytes. A sum is capped. When there is not enough to pay, nothing is taken and
; $CF0F is set to 1.
; WAITS: no.
; Entry: the amount, and $37 to pay or anything else to add. Exit: nothing.
    %at($C039CF, $C039C7)
StatusMoneyChange:
    phd
    phb
    php
    rep #$10
    sep #$20
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    pha
    lda.w #$0300
    tcd
    pla
    cpx.w #$0037
    beq .L1
    clc
    adc.w party_money
    sta.b rules_sum
    sep #$20
    lda.b #$00
    adc.w party_money+2
    sta.b rules_sum+2
    jsr.w StatusCapSum
    rep #$20
    lda.b rules_sum
    sta.w party_money
    sep #$20
    lda.b rules_sum+2
    sta.w party_money+2
    plp
    plb
    pld
    rtl
.L1:
    sta.b rules_share
    lda.w party_money
    sec
    sbc.b rules_share
    sta.b rules_scratch_second
    sep #$20
    lda.w party_money+2
    sbc.b #$00
    bcs .L2
    lda.b #$01
    sta.w pack_or_money_refusal
    lda.b #$FF
    bra .L3
.L2:
    sta.w party_money+2
    lda.b rules_scratch_second
    sta.w party_money
    lda.b rules_scratch_second+1
    sta.w party_money+1
.L3:
    plp
    plb
    pld
    rtl
