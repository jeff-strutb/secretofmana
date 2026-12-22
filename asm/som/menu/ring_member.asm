; Whose ring menu it is: finding the character it opens for, and the next one.

; @routine C0:6986 RingNextMember
; WHAT IT DOES: Goes on to the next character whose menu may be opened.
; HOW: Tries the three one after the other, from the one noted at $1877 on, but
; not the one shown now, one not in play, one who is dead, or one whom another
; pad guides.
; WAITS: no.
; Entry: nothing. Exit: 1 if there is one (now at $1808) and 0 if not, the last
; one tried, and z when there is none.
    %at($C06986, $C06986)
RingNextMember:
    sep #$30
    stz.w ring_scratch_word
    ldy.w ring_other_character
    dey
.L1:
    sep #$30
    iny
    cpy.b #$03
    bcc .L2
    ldy.b #$00
.L2:
    ldx.b #$00
    lda.w ring_scratch_word
    inc.w ring_scratch_word
    cmp.b #$03
    beq .L4
    cpy.w ring_character
    beq .L1
    rep #$30
    tya
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.l at_pointer,x
    and.w #$00FF
    cmp.w #$0001
    bne .L1
    lda.l actor_condition,x
    and.w #$8000
    bne .L1
    sep #$30
    lda.b #$01
    cpy.b #$00
    beq .L3
    asl a
    cpy.b #$01
    beq .L3
    asl a
.L3:
    pha
    jsr.w RingDrivenCharacters
    and.b 1,s
    tax
    pla
    txa
    ora.b #$00
    bne .L1
    ldx.b #$01
    tya
    sta.w ring_character
.L4:
    rep #$30
    txa
    and.w #$00FF
    rts

; @routine C0:69F0 RingFindMember
; WHAT IT DOES: Works out whose menu opens, for whose pad and with which ring.
; HOW: The high bytes of the two record addresses given, 0, 2 or 4, are the
; character and the one whose pad was pressed. The ring is the one that
; character had open last.
; WAITS: no.
; Entry: the two addresses at $183E and $1840. Exit: only the high byte of the
; word means anything; the number the choice of pad left; z when the character
; is alive.
    %at($C069F0, $C069F0)
RingFindMember:
    rep #$30
    lda.w ring_owner_record
    xba
    tax
    lda.w ring_opener_record
    xba
    tay
    jsr.w RingNoteFirstOwner
    sep #$30
    lda.b #$00
    cpx.b #$00
    beq .L1
    inc a
    cpx.b #$02
    beq .L1
    inc a
.L1:
    sta.w ring_character
    phx
    ldx.b #$00
    lda.b #$01
    cpy.b #$00
    beq .L2
    inx
    asl a
    cpy.b #$02
    beq .L2
    inx
    asl a
.L2:
    stx.w ring_opener
    plx
    pha
    jsr.w RingPickOther
    pla
    jsr.w RingFindPad
    rep #$30
    lda.w ring_character
    and.w #$00FF
    clc
    adc.w #$1870
    tax
    sep #$20
    lda.b at_pointer,x
    sta.w ring_kind

; @routine C0:6A41 RingMemberDead
; WHAT IT DOES: Notes where the numbers of the menu's character lie, and tells
; whether he is dead.
; HOW: The address is $E180 and $200 for each character. Death is the top bit
; of the status word 16 bytes on.
; WAITS: no.
; Entry: the character's number at $1808. Exit: the top bit of the status
; word, and z when it is clear.
    %at($C06A41, $C06A41)
RingMemberDead:
    rep #$30
    lda.w ring_character
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E180
    sta.w ring_record
    tax
    lda.l at_pointer+16,x
    and.w #$8000
    rts
