; What the ring's caption shows in a shop: the price, the weapon's level at the smith's, and who can
; wear the armor that is for sale.

; @routine D0:D822 ShopRingWritePrice
; WHAT IT DOES: Puts the price of the chosen thing into the caption; at the smith's the weapon's level
; after the work comes before it.
; HOW: An entry that cannot be worked on gets signs in place of the level. A thing without a price gets no
; number. A sign for the money follows the price, in Japanese not at the smith's.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0D822, $D0D815)
ShopRingWritePrice:
    rep #$30
    lda.w #ver($1559,$095C)
    sta.w ring_caption+4
    ldx.w #$19D6
    sep #$20
    lda.w ring_menu_kind
    cmp.b #$03
    bne .L2
    rep #$20
    lda.w #ver($1059,$085C)
    sta.w ring_caption+4
    lda.w #ver($00D0,$FF68)
    sta.w ring_caption+6
    lda.w #ver($BFBF,$8585)
if !JP == 0
    sta.w ring_caption+7
    sta.w ring_caption+9
else
    sta.w ring_caption+8
endif
    lda.w ring_entry
    and.w #$00FF
    asl a
    tax
    lda.l bank0(ring_entry_marks),x
    bit.w #$4000
    bne .L1
    jsl ForgeFindWeapon
    sep #$20
    lda.w target_kind
    inc a
if !JP == 0
    clc
    adc.b #$B5
    sta.w ring_caption+7
else
    ora.b #$80
    xba
    lda.b #$60
endif
    rep #$30
if !JP == 0
    lda.w #$8080
endif
    sta.w ring_caption+8
.L1:
    lda.w #ver($1559,$0B5C)
    sta.w ring_caption+10
    ldx.w #$19DC
.L2:
    rep #$30
    lda.w #$0000
    sta.b at_pointer,x
    jsr.w ShopRingPrice
    cmp.w #$FFFF
    beq .L4
    jsr.w ShopRingWriteNumber
    rep #$20
if !JP
    lda.w ring_menu_kind
    and.w #$00FF
    cmp.w #$0003
    bne .L3
    lda.w #$0000
    sta.b at_pointer,x
    rts
else
.L3:
    lda.w #$AAA1
endif
if !JP
.L3:
    lda.w #$B261
endif
    sta.b at_pointer,x
    lda.w #ver($0000,$0091)
    sta.b at_pointer+2,x
.L4:
    rts

; @routine D0:D89E ShopRingWriteNumber
; WHAT IT DOES: Writes a number of five digits, with blanks for the zeros in front.
; HOW: Digit by digit from ten thousands down. The last digit is written the same way, so that a 0 would
; be blank altogether.
; WAITS: no.
; Entry: the number, where it goes. Exit: behind it.
    %at($D0D89E, $D0D89B)
ShopRingWriteNumber:
    rep #$30
    tay
    sep #$20
    lda.b #$10
    trb.w ring_flags
    rep #$20
    lda.w #$2710
    jsr.w ShopRingWriteDigitOf
    lda.w #$03E8
    jsr.w ShopRingWriteDigitOf
    lda.w #$0064
    jsr.w ShopRingWriteDigitOf
    lda.w #$000A
    jsr.w ShopRingWriteDigitOf
    tya
    jmp.w RingWriteDigit

; @routine D0:D8C6 ShopRingWriteDigitOf
; WHAT IT DOES: Writes how often a unit goes into a number, as one digit.
; HOW: The original takes the unit away until nothing is left to take.
; WAITS: no.
; Entry: the unit, where the digit goes, the number. Exit: where the next one goes, what is left.
    %at($D0D8C6, $D0D8C3)
ShopRingWriteDigitOf:
    pha
    tya
    ldy.w #$FFFF
.L1:
    iny
    sec
    sbc.b 1,s
    bcs .L1
    clc
    adc.b 1,s
    sta.b 1,s
    tya
    ply
    jsr.w RingWriteDigit
    rep #$20
    rts

; @routine D0:D8DE ShopRingPrice
; WHAT IT DOES: Finds the price of the chosen thing.
; HOW: Keeps the registers around the routine that does it.
; WAITS: no.
; Entry: nothing. Exit: the price, $FFFF for none.
    %at($D0D8DE, $D0D8DB)
ShopRingPrice:
    phx
    phy
    php
    jsr.w ShopRingLookUpPrice
    plp
    ply
    plx
    rts

; @routine D0:D8E8 ShopRingLookUpPrice
; WHAT IT DOES: Finds the price of the chosen thing, and for armor on sale marks who can wear it.
; HOW: At the smith's the price is by the weapon's level. Else each kind of thing has six bytes at
; D8:FB84: the first of the shops' codes, the number that one has in the pack, and where its prices
; are. Buying finds the kind by the code, selling by the open ring. The price is then put right for the
; kind of shop.
; WAITS: no.
; Entry: nothing. Exit: the price, $FFFF for none.
    %at($D0D8E8, $D0D8E5)
ShopRingLookUpPrice:
    rep #$30
    sep #$20
    lda.w ring_menu_kind
    dec a
    beq .L4
    dec a
    beq .L1
    sep #$20
    jsl ForgeFindWeapon
    lda.w target_kind
    rep #$30
    and.w #$00FF
    asl a
    clc
    adc.l forge_prices_pointer
    tax
    lda.l ring_data_bank,x
    rts
.L1:
    sep #$20
    lda.w ring_kind
    ldx.w #$0024
    ldy.w #$0012
    cmp.b #$04
    beq .L2
    ldx.w #$0030
    ldy.w #$000C
    cmp.b #$05
    beq .L2
    ldx.w #$003C
    ldy.w #$0006
    cmp.b #$06
    beq .L2
    ldx.w #$0048
    ldy.w #$0000
.L2:
    jsl RingEntryNumber
    rep #$20
    and.w #$00FF
    phx
    clc
    adc.b 1,s
    plx
    tax
    lda.l names_and_pack,x
    and.w #$003F
    tyx
    cpy.w #$0000
    bne .L3
    and.w #$001F
    bra .L7
.L3:
    sec
    sbc.l shop_kind_number,x
    jmp.w .L7
.L4:
    sep #$20
    lda.w ring_entry
    rep #$20
    and.w #$00FF
    clc
    adc.w ring_goods
    tax
    lda.l ring_data_bank,x
    and.w #$00FF
    pha
    jsl RingHideMarks
    ldx.w #$FFFA
.L5:
    inx
    inx
    inx
    inx
    inx
    inx
    lda.l shop_kind_code,x
    cmp.b 1,s
    beq .L6
    bcs .L5
.L6:
    ply
    pha
    tya
    sec
    sbc.b 1,s
    pha
    phx
    php
    clc
    adc.l shop_kind_number,x
    jsr.w ShopMarkWearers
    plp
    plx
    pla
    ply
.L7:
    asl a
    clc
    adc.l shop_kind_prices,x
    tax
    lda.l ring_data_bank,x
    jsl ShopPriceForTrade
    rts

; @routine D0:D9F6 ShopMarkWearers
; WHAT IT DOES: Marks the characters who can wear the armor on sale.
; HOW: Three sprites in a row about the ring's middle, one for each character; bits 6, 5 and 4 of what the
; armor's table tells are the boy, the girl and the sprite child. Items have no wearers.
; WAITS: no.
; Entry: the armor's code, the place of its kind in the table of kinds. Exit: nothing.
    %at($D0D9F6, $D0D9F3)
ShopMarkWearers:
    sep #$30
    cpx.b #$06
    bcc .L1
    jsl GearFlags
    rep #$30
    pha
    sep #$20
    lda.w ring_middle_y
    sec
    sbc.b #$02
    xba
    lda.w ring_middle_x
    sec
    sbc.b #$0C
    rep #$20
    sta.w ring_scratch_word
    ldy.w #$082C
    ldx.w #$E000
    lda.b 1,s
    bit.w #$0040
    jsr.w ShopMarkWearer
    ldx.w #$E200
    lda.b 1,s
    bit.w #$0020
    jsr.w ShopMarkWearer
    ldx.w #$E400
    lda.b 1,s
    bit.w #$0010
    jsr.w ShopMarkWearer
    pla
.L1:
    rts

; @routine D0:DA3D ShopMarkWearer
; WHAT IT DOES: Shows the mark of one character who can wear the armor.
; HOW: Only for a character in play (state 1). The place for the next one is ten dots to the right, also
; when nothing was shown.
; WAITS: no.
; Entry: the character's record, his sprite, whether he cannot wear it. Exit: the next sprite.
    %at($D0DA3D, $D0DA3A)
ShopMarkWearer:
    beq .L1
    lda.l at_pointer,x
    and.w #$00FF
    cmp.w #$0001
    bne .L1
    lda.w ring_scratch_word
    sta.w at_pointer,y
.L1:
    iny
    iny
    iny
    iny
    lda.w ring_scratch_word
    clc
    adc.w #$000A
    sta.w ring_scratch_word
    rts
