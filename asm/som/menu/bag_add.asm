; Putting a thing into the party's bags.

; @routine C0:6420 SaveBagAddDoor
; WHAT IT DOES: Door to the routine that puts a thing into the bags.
; HOW: A jump.
; WAITS: no.
; Entry: the thing's number. Exit: the place looked at last.
    %at($C06420, $C06420)
SaveBagAddDoor:
    jmp.w SaveBagAdd

; @routine C0:6423 SaveBagAddMarkedDoor
; WHAT IT DOES: Door to the routine that puts a thing into the bags with a mark.
; HOW: A jump.
; WAITS: no.
; Entry: the thing's number and the mark. Exit: nothing.
    %at($C06423, $C06423)
SaveBagAddMarkedDoor:
    jmp.w SaveBagAddMarked

; @routine C0:64B3 SaveBagAddMarked
; WHAT IT DOES: Puts a thing into the bags with a mark in its two top bits, for
; who has it on.
; HOW: Notes the mark and goes on as for a thing without one.
; WAITS: no.
; Entry: the thing's number and the mark (0 to 3). Exit: nothing.
    %at($C064B3, $C064B3)
SaveBagAddMarked:
    php
    phb
    phd
    sep #$30
    stx.w ring_scratch_word+1
    bra SaveBagAddNoted

; @routine C0:64BD SaveBagAdd
; WHAT IT DOES: Puts a thing into the bags without a mark.
; HOW: Mark 0, then as with one.
; WAITS: no.
; Entry: the thing's number. Exit: the place looked at last.
    %at($C064BD, $C064BD)
SaveBagAdd:
    php
    phb
    phd
    sep #$20
    stz.w ring_scratch_word+1

; @routine C0:64C5 SaveBagAddNoted
; WHAT IT DOES: Notes the thing's number and puts it into the bags.
; HOW: Two calls and the common way out.
; WAITS: no.
; Entry: the thing's number; the mark at $1821. Exit: the place looked at last.
    %at($C064C5, $C064C5)
SaveBagAddNoted:
    sta.w ring_scratch_word
    jsl RingSetBanks
    jsr.w SaveBagPlace
    bra RingFarReturn

; @routine C0:64D1 SaveBagPlace
; WHAT IT DOES: Finds the place for a thing in the bags and writes it there.
; HOW: The number says which row: helmets (1 to $14), armor ($16 to $29) and
; accessories ($2B to $3E), of 11 places each, take the number in the first
; empty one, with the mark in the top two bits. Items ($40 to $4B) have 12
; places; one that is there already is counted up in the top three bits, from 1
; to 4. A weapon ($80 to $C7, nine for each kind) replaces what its kind's
; place holds and keeps that byte's top two bits. The first number of each
; armor row and numbers outside all rows do nothing. The outcome is at $CF0F: 0
; done, 1 no room for armor, 2 no room for the item. An item clears the mark.
; WAITS: no.
; Entry: the number at $1820, the mark at $1821. Exit: the place looked at last
; within the row.
    %at($C064D1, $C064D1)
SaveBagPlace:
    rep #$10
    sep #$20
    ldy.w #$0000
    lda.w ring_scratch_word
    beq .L1
    cmp.b #$15
    beq .L1
    cmp.b #$2A
    beq .L1
    ldx.w #$0024
    cmp.b #$15
    bcc .L2
    ldx.w #$0030
    cmp.b #$2A
    bcc .L2
    ldx.w #$003C
    cmp.b #$3F
    bcc .L2
    sec
    sbc.b #$40
    sta.w ring_scratch_word
    ldx.w #$0048
    cmp.b #$0C
    bcc .L4
    sec
    sbc.b #$40
    sta.w ring_scratch_word
    ldx.w #$0054
    cmp.b #$48
    bcc .L8
.L1:
    bra .L11
.L2:
    lda.l names_and_pack,x
    cmp.b #$FF
    beq .L3
    inx
    iny
    cpy.w #$000B
    bcc .L2
    lda.b #$01
    bra .L12
.L3:
    lda.w ring_scratch_word
    bra .L10
.L4:
    stz.w ring_scratch_word+1
    lda.l names_and_pack,x
    cmp.b #$FF
    beq .L6
    and.b #$1F
    cmp.w ring_scratch_word
    beq .L7
    inx
    iny
    cpy.w #$000C
    bcc .L4
.L5:
    lda.b #$02
    bra .L12
.L6:
    lda.w ring_scratch_word
    ora.b #$20
    bra .L10
.L7:
    lda.l names_and_pack,x
    clc
    adc.b #$20
    cmp.b #$9F
    bcs .L5
    bra .L10
.L8:
    sec
    sbc.b #$09
    bmi .L9
    inx
    bra .L8
.L9:
    clc
    adc.b #$09
    sta.w ring_scratch_word
    lda.l names_and_pack,x
    cmp.b #$FF
    beq .L3
    and.b #$C0
    ora.w ring_scratch_word
.L10:
    pha
    lda.w ring_scratch_word+1
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    ora.b 1,s
    sta.b 1,s
    pla
    sta.l names_and_pack,x
.L11:
    lda.b #$00
.L12:
    sta.l pack_or_money_refusal
    rts
