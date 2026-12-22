; The numbers behind a name in the ring's caption: how many, what it costs, what it does.

; @routine D0:D5F3 RingCaptionNumbers
; WHAT IT DOES: Puts the numbers that belong to the chosen entry into the caption.
; HOW: In a shop another routine does it. While a target is picked, and at the bin, there are none. Else
; the ring chooses in the table at D0:D616.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0D5F3, $D0D5F3)
RingCaptionNumbers:
    sep #$30
    lda.w ring_menu_kind
    beq .L1
    jmp.w ShopRingWritePrice
.L1:
    lda.b #$20
    bit.w ring_pick_flags
    bne .L2
    lda.w ring_caption+3
    cmp.b #$9B
    bne .L3
.L2:
    rts
.L3:
    lda.w ring_kind
    asl a
    tax
    rep #$30
    jmp.w (RingCaptionNumbersTable,x)

; @routine D0:D624 RingCaptionItemCount
; WHAT IT DOES: Puts how many of the chosen item there are into the caption.
; HOW: The items 6 to 9, of which there is only ever one, get no number. The number is one digit, written
; behind a sign.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0D624, $D0D624)
RingCaptionItemCount:
    jsl RingEntryNumber
    rep #$30
    and.w #$00FF
    jsr.w RingItemByte
    and.w #$001F
    cmp.w #$0006
    bcc .L1
    cmp.w #$000A
    bcc .L2
.L1:
    lda.w #ver($1A59,$0C5C)
    sta.w ring_caption+4
if !JP == 0
    ldx.w #$19D6
    lda.w #$00CD
    sta.b at_pointer,x
endif
    jsl RingEntryNumber
    rep #$20
    and.w #$00FF
    jsr.w RingItemCount
if !JP == 0
    pha
    lda.w #$0010
    tsb.w ring_flags
    pla
    and.w #$000F
    sep #$20
    ldx.w #$19D7
else
    ldx.w #$19D6
endif
if !JP == 0
    jsr.w RingWriteDigit
else
    jsr.w RingWriteLastNumber
endif
if !JP == 0
    lda.b #$00
    sta.b at_pointer+1,x
else
    rep #$20
    dex
    dex
    lda.w #$9260
    sta.b at_pointer,x
    lda.w #$0000
    sta.b at_pointer+2,x
endif
.L2:
    rts

; @routine D0:D66F RingCaptionMagicPoints
; WHAT IT DOES: Puts the character's magic points, now and at most, into the caption; before them what the
; chosen spell costs.
; HOW: The cost only with an element's spells open. The points are at $E386 for the girl and at $E586 for
; the sprite child, the most in the byte behind.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0D66F, $D0D664)
RingCaptionMagicPoints:
    rep #$30
    lda.w #ver($1559,$0A5C)
    sta.w ring_caption+4
    ldx.w #$19D6
    lda.w ring_pick_flags
    and.w #$0080
    beq .L1
    rep #$20
    lda.w #ver($1359,$085C)
    sta.w ring_caption+4
    lda.w spell_cost
    and.w #$00FF
    jsr.w RingWriteNumber
.L1:
    rep #$20
    lda.w #ver($AAA7,$FB68)
    sta.b at_pointer,x
    inx
    inx
    lda.w ring_character
    and.w #$0001
    beq .L2
    lda.l girl_magic_points
    jsr.w RingWriteFirstNumber
    lda.l girl_magic_points_most
    bra .L3
.L2:
    lda.l sprite_magic_points
    jsr.w RingWriteFirstNumber
    lda.l sprite_magic_points_most
.L3:
    jsr.w RingWriteSecondNumber

; @routine D0:D6BF RingCaptionNoNumbers
; WHAT IT DOES: Nothing: the settings have no numbers.
; HOW: A return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0D6BF, $D0D6B4)
RingCaptionNoNumbers:
    rts

; @routine D0:D6C0 RingCaptionAttack
; WHAT IT DOES: Puts the character's attack into the caption, as it is and as it would be with the chosen
; weapon.
; HOW: The character's numbers are worked out anew, the weapon in his record ($E1E8) is exchanged for the
; chosen one, the numbers are worked out again and read, and then all is put back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0D6C0, $D0D6B5)
RingCaptionAttack:
    jsr.w RingWorkOutMember
    rep #$30
    lda.w #ver($1559,$095C)
    sta.w ring_caption+4
    ldx.w ring_member_record
    lda.l actor_first_weapon,x
    pha
    lda.l actor_attack,x
    ldx.w #$19D6
    jsr.w RingWriteFirstNumber
    phx
    jsl RingEntryNumber
    sep #$30
    tay
    ldx.b #$54
.L1:
    lda.l names_and_pack,x
    inx
    cmp.b #$FF
    beq .L1
    dey
    bpl .L1
    dex
    rep #$10
    jsl RingThingNumber
    ldx.w ring_member_record
    sep #$20
    sta.l actor_first_weapon,x
    jsr.w RingWorkOutMember
    rep #$20
    ldx.w ring_member_record
    lda.l actor_attack,x
    plx
    jsr.w RingWriteSecondNumber
    pla
    ldx.w ring_member_record
    sep #$20
    sta.l actor_first_weapon,x
    jmp.w RingWorkOutMember

; @routine D0:D720 RingCaptionDefense
; WHAT IT DOES: Puts the defense of the armor the character wears and of the chosen one into the caption.
; HOW: The worn one is in the character's numbers at the place RingGearPlaces tells. If the character
; cannot wear the chosen one, two signs stand for its number.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0D720, $D0D715)
RingCaptionDefense:
    jsl RingGearPlaces
    rep #$30
    tya
    clc
    adc.w ring_member_record
    sta.w caption_worn_place
    stx.w caption_first_place
    lda.w #ver($1559,$095C)
    sta.w ring_caption+4
    ldx.w caption_worn_place
    lda.l member_kind,x
    jsr.w RingArmorDefense
    ldx.w #$19D6
    jsr.w RingWriteFirstNumber
    rep #$30
    phx
    lda.w #$0000
    jsr.w RingEntryPlace
    rep #$30
    and.w #$00FF
    clc
    adc.w caption_first_place
    tax
    lda.l names_and_pack,x
    phx
    php
    ldy.w ring_character
    jsl GearMayWear
    plp
    plx
    and.w #$0001
    beq .L1
    lda.l names_and_pack,x
    jsr.w RingArmorDefense
    plx
    bra RingWriteSecondNumber
.L1:
    plx
    rep #$30
    lda.w #ver($BFBF,$8585)
    sta.b at_pointer,x
if !JP == 0
    sta.b at_pointer+2,x
    inx
endif
    inx
    inx
    bra RingWriteEnd

; @routine D0:D787 RingWriteFirstNumber
; WHAT IT DOES: Writes the first of two numbers and the sign between them.
; HOW: One sign for magic points, another between old and new.
; WAITS: no.
; Entry: the number, where it goes. Exit: where the second number goes.
    %at($D0D787, $D0D779)
RingWriteFirstNumber:
    rep #$20
    and.w #$00FF
    jsr.w RingWriteNumber
    sep #$20
    lda.w ring_kind
    cmp.b #$01
    bne .L1
if !JP == 0
    lda.b #$C1
else
    lda.b #$F8
endif
    sta.b at_pointer,x
    inx
    rep #$20
    rts
.L1:
    rep #$20
    lda.w #ver($00D0,$FF68)

; @routine D0:D7A5 RingWriteSign
; WHAT IT DOES: Writes a sign, or the 0 that ends the text.
; HOW: A word is written, but the English signs are one byte, so what follows covers the second.
; WAITS: no.
; Entry: the sign, where it goes. Exit: where the next one goes.
    %at($D0D7A5, $D0D797)
RingWriteSign:
    sta.b at_pointer,x
if !JP
    inx
endif
    inx
    rts

; @routine D0:D7A9 RingWriteSecondNumber
; WHAT IT DOES: Writes the second number and ends the text.
; HOW: Makes the byte a word and goes on.
; WAITS: no.
; Entry: the number, where it goes. Exit: nothing.
    %at($D0D7A9, $D0D79C)
RingWriteSecondNumber:
    rep #$20
    and.w #$00FF

; @routine D0:D7AE RingWriteLastNumber
; WHAT IT DOES: Writes a number and the end of the text.
; HOW: One after the other.
; WAITS: no.
; Entry: the number, where it goes. Exit: behind the end.
    %at($D0D7AE, $D0D7A1)
RingWriteLastNumber:
    jsr.w RingWriteNumber

; @routine D0:D7B1 RingWriteEnd
; WHAT IT DOES: Writes the end of the caption's text.
; HOW: A 0.
; WAITS: no.
; Entry: where it goes. Exit: behind it.
    %at($D0D7B1, $D0D7A4)
RingWriteEnd:
    rep #$20
    lda.w #$0000
    bra RingWriteSign

; @routine D0:D7B8 RingWriteNumber
; WHAT IT DOES: Writes a number of up to three digits; on the magic ring of two.
; HOW: Hundreds, tens, and what is left. The zeros in front are left blank while bit 4 of $1802 is clear;
; for two digits, and for the last one, it is set.
; WAITS: no.
; Entry: the number, where it goes. Exit: behind it.
    %at($D0D7B8, $D0D7AB)
RingWriteNumber:
    tay
    sep #$20
    lda.b #$10
    tsb.w ring_flags
    lda.w ring_kind
    cmp.b #$01
    beq .L1
    lda.b #$10
    trb.w ring_flags
    lda.b #$64
    jsr.w RingWriteDigitOf
.L1:
    sep #$20
    lda.b #$0A
    jsr.w RingWriteDigitOf
    lda.b #$10
    tsb.w ring_flags
    lda.w RDMPYL
    bra RingWriteDigit

; @routine D0:D7E2 RingDivide
; WHAT IT DOES: Divides a word by a byte.
; HOW: The processor's divider; the original waits with eight idle instructions.
; WAITS: no.
; Entry: the divisor, the number. Exit: the low byte of the quotient, the remainder.
    %at($D0D7E2, $D0D7D5)
RingDivide:
    sep #$20
    sty.w WRDIVL
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
    ldy.w RDMPYL
    rtl

; The jump table of RingCaptionNumbers.
    %at($D0D616, $D0D616)
RingCaptionNumbersTable:
    dw lo16(RingCaptionItemCount)
    dw lo16(RingCaptionMagicPoints)
    dw lo16(RingCaptionNoNumbers)
    dw lo16(RingCaptionAttack)
    dw lo16(RingCaptionDefense)
    dw lo16(RingCaptionDefense)
    dw lo16(RingCaptionDefense)
