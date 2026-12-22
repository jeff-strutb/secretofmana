; The digits of the numbers in the ring's caption, and the values some of the numbers come from.

; @routine D0:D7F9 RingWriteDigitOf
; WHAT IT DOES: Writes how often a unit (100 or 10) goes into a number, as one digit.
; HOW: Divides and goes on into the routine that writes the digit.
; WAITS: no.
; Entry: the unit, where the digit goes, the number. Exit: where the next one goes, what is left of the
; number.
    %at($D0D7F9, $D0D7EC)
RingWriteDigitOf:
    jsl RingDivide

; @routine D0:D7FD RingWriteDigit
; WHAT IT DOES: Writes one digit into the caption's text, or a blank for a zero in front.
; HOW: Bit 4 of $1802 says that zeros count; the first digit that is not 0 sets it. In English the digits
; are the signs from $B5 on; a value with bit 7 is written as it is. In Japanese a digit is the code $60
; and the digit with bit 7 set, and a blank is one byte.
; WAITS: no.
; Entry: the digit, where it goes. Exit: where the next one goes.
    %at($D0D7FD, $D0D7F0)
RingWriteDigit:
    sep #$20
    pha
    lda.b #$10
    bit.w ring_flags
if !JP == 0
    bne .L2
else
    bne .J1
endif
    lda.b 1,s
    bne .L1
if !JP == 0
    lda.b #$80
else
    lda.b #$FF
endif
    sta.b 1,s
    bra .L2
.L1:
    lda.b #$10
    tsb.w ring_flags
if !JP
.J1:
    lda.b #$60
    sta.b at_pointer,x
    inx
endif
.L2:
    pla
if !JP == 0
    bit.b #$80
    bne .L3
    clc
    adc.b #$B5
else
    ora.b #$80
endif
.L3:
    sta.b at_pointer,x
    inx
    rts

; @routine D0:D9B4 RingItemCount
; WHAT IT DOES: Tells how many of an item the party has.
; HOW: The upper three bits of the pack's byte for it.
; WAITS: no.
; Entry: the slot. Exit: how many.
    %at($D0D9B4, $D0D9B1)
RingItemCount:
    rep #$20
    jsr.w RingItemByte
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    rts

; @routine D0:D9BF RingItemByte
; WHAT IT DOES: Reads the pack's byte for one of the item slots.
; HOW: The items begin at $CC48; the slot counts from 0 to 15.
; WAITS: no.
; Entry: the slot. Exit: the byte: item in the lower five bits, how many in the upper three.
    %at($D0D9BF, $D0D9BC)
RingItemByte:
    sep #$30
    and.b #$0F
    tax
    lda.l pack_items,x
    rep #$30
    and.w #$00FF
    rts

; @routine D0:D9CE RingWorkOutMember
; WHAT IT DOES: Has the numbers of the character whose ring is open worked out anew.
; HOW: A character's record is 512 bytes, so his number, doubled, is the high byte of its place.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0D9CE, $D0D9CB)
RingWorkOutMember:
    rep #$30
    lda.w ring_character
    asl a
    xba
    and.w #$0600
    tax
    jsl StatusDoorActorUpdate
    rts

; @routine D0:D9DE RingArmorDefense
; WHAT IT DOES: Looks up the defense a piece of armor gives.
; HOW: The second of the ten bytes the table at D0:3ED0 has for each piece.
; WAITS: no.
; Entry: the piece's code; the upper two bits do not count. Exit: its defense.
    %at($D0D9DE, $D0D9DB)
RingArmorDefense:
    rep #$30
    phx
    and.w #$003F
    asl a
    pha
    asl a
    asl a
    clc
    adc.b 1,s
    tax
    pla
    lda.l armour_data+1,x
    and.w #$00FF
    plx
    rts
