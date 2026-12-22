; The shop: buying, selling, and the smith's work on weapons.

; @routine C0:7AB5 ShopPress
; WHAT IT DOES: Acts on the press of the button in a shop: buys, sells or has a weapon worked on.
; HOW: The sound, then through the table at C0:7ACB by the kind of shop.
; WAITS: while the shopkeeper's texts are shown.
; Entry: nothing. Exit: what the trade leaves.
    %at($C07AB5, $C07AB5)
ShopPress:
    jsl RingSoundAccept
    sep #$30
    lda.b #$40
    tsb.w ring_end_flags
    lda.w ring_menu_kind
    dec a
    asl a
    tax
    rep #$30
    jmp.w (ShopTradeTable,x)

; @routine C0:7AD1 ShopBuy
; WHAT IT DOES: Buys the chosen thing: asks, looks at the money and at the room in the pack, takes the
; price.
; HOW: The shop's list in D8 has a code for each entry.
; WAITS: while the texts are shown and for the answer.
; Entry: nothing. Exit: what the last routine leaves.
    %at($C07AD1, $C07AD1)
ShopBuy:
    jsr.w ShopAsk
    bne ShopReturn
    rep #$30
    lda.w ring_entry
    and.w #$00FF
    clc
    adc.w ring_goods
    tax
    lda.l ring_data_bank,x
    jsr.w ShopCheckPrice
    cpx.w #$0000
    bne ShopNoMoney
    jsr.w ShopPackBought
    bne ShopNoRoom
    jsr.w MoneyPay

; @routine C0:7AF7 ShopThanks
; WHAT IT DOES: Ends a trade: the sound of money, the new sum, the shopkeeper's thanks.
; HOW: The text lies at D9:FE20.
; WAITS: while the text is shown.
; Entry: a value for the text routines. Exit: what they leave.
    %at($C07AF7, $C07AF7)
ShopThanks:
    jsr.w ShopShowMoney
    ldx.w #$FE20
    jmp.w ShopShowText

; @routine C0:7B00 ShopShowMoney
; WHAT IT DOES: Plays the sound of a trade and writes the sum of money anew.
; HOW: The same text is written twice. The other width does the same.
; WAITS: while it is written.
; Entry: a value for the text routines. Exit: what they leave of it.
    %at($C07B00, $C07B00)
ShopShowMoney:
    jsl ShopRingSoundTrade
    jsl ShopRingWriteMoney
    jsl ShopRingWriteMoney

; @routine C0:7B0C ShopReturn
; WHAT IT DOES: Nothing.
; HOW: The return that several routines share.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C07B0C, $C07B0C)
ShopReturn:
    rts

; @routine C0:7B0D ShopNoMoney
; WHAT IT DOES: The shopkeeper says that the money is not enough.
; HOW: Its text, by the way of all refusals.
; WAITS: while the text is shown.
; Entry: a value for the text routines. Exit: what they leave.
    %at($C07B0D, $C07B0D)
ShopNoMoney:
    ldx.w #ver($FE2D,$FE2B)
    bra ShopRefuse

; @routine C0:7B12 ShopNoRoom
; WHAT IT DOES: The shopkeeper says that the pack has no room for more.
; HOW: Its text, by the way of all refusals.
; WAITS: while the text is shown.
; Entry: a value for the text routines. Exit: what they leave.
    %at($C07B12, $C07B12)
ShopNoRoom:
    ldx.w #ver($FE49,$FE39)
    bra ShopRefuse

; @routine C0:7B17 ShopSell
; WHAT IT DOES: Sells the chosen thing out of the pack: asks, takes it out, pays.
; HOW: The slot's byte becomes the shop's code for the thing, armour from $7B, items from $BA. What has no
; price is refused. The ring stays open unless nothing is left to sell.
; WAITS: while the texts are shown and for the answer.
; Entry: nothing. Exit: what the last routine leaves.
    %at($C07B17, $C07B17)
ShopSell:
    jsr.w ShopAsk
    bne ShopReturn
    jsl RingGearPlaces
    rep #$30
    cpx.w #$0054
    bne .L1
    ldx.w #$0048
.L1:
    stx.w ring_opener_record
    sty.w swap_first_record
    phx
    jsl RingEntryNumber
    rep #$20
    and.w #$00FF
    clc
    adc.b 1,s
    plx
    tax
    stx.w ring_owner_record
    sep #$20
    lda.l names_and_pack,x
    and.b #$3F
    clc
    adc.b #$7B
    cpx.w #$0048
    bcc .L2
    lda.l names_and_pack,x
    and.b #$1F
    clc
    adc.b #$BA
.L2:
    rep #$30
    jsr.w ShopPrice
    cmp.w #$FFFF
    beq .L4
    jsr.w ShopTakeSold
    bne .L4
    jsr.w MoneyEarn
    jsl RingAreBagsEmpty
    beq .L3
    jmp.w ShopThanks
.L3:
    stz.w ring_stays_open
    rts
.L4:
    ldx.w #ver($FE65,$FE4A)

; @routine C0:7B7D ShopRefuse
; WHAT IT DOES: Refuses a trade: the sound for it and a text.
; HOW: The sound, then the shopkeeper speaks. The other width does the same.
; WAITS: while the text is shown.
; Entry: the text's address in D9, a value for the text routines. Exit: what they leave.
    %at($C07B7D, $C07B7D)
ShopRefuse:
    jsl RingSoundRefuse

; @routine C0:7B81 ShopSay
; WHAT IT DOES: Lets the shopkeeper speak.
; HOW: A jump to the routine that shows a text and waits.
; WAITS: while the text is shown.
; Entry: the text's address in D9, a value for the text routines. Exit: what they leave.
    %at($C07B81, $C07B81)
ShopSay:
    jmp.w ShopShowText

; @routine C0:7B84 ForgeNoMoney
; WHAT IT DOES: The smith says that the money is not enough.
; HOW: Its text, by the way of all refusals.
; WAITS: while the text is shown.
; Entry: a value for the text routines. Exit: what they leave.
    %at($C07B84, $C07B84)
ForgeNoMoney:
    ldx.w #ver($FE96,$FE6C)
    bra ShopRefuse

; @routine C0:7B89 ForgeNoOrb
; WHAT IT DOES: The smith says that the weapon cannot be raised now, since its level is as high as its
; orbs allow.
; HOW: Its text, by the way of all refusals.
; WAITS: while the text is shown.
; Entry: a value for the text routines. Exit: what they leave.
    %at($C07B89, $C07B89)
ForgeNoOrb:
    rep #$30
    ldx.w #ver($FEB5,$FE78)
    bra ShopRefuse

; @routine C0:7B90 ForgeAtTop
; WHAT IT DOES: The smith says that the weapon is as good as it can be.
; HOW: Its text, by the way of all refusals.
; WAITS: while the text is shown.
; Entry: a value for the text routines. Exit: what they leave.
    %at($C07B90, $C07B90)
ForgeAtTop:
    ldx.w #ver($FED1,$FE8C)
    bra ShopRefuse

; @routine C0:7B95 ForgeWeapon
; WHAT IT DOES: Has the smith raise the chosen weapon by a level: asks, looks at its level, its orbs and
; the money, then does it and opens the ring again.
; HOW: Levels are bytes at $CFB0, orbs at $CFB8. The price is in the list at D8 whose address is at
; D8:FB82, by the weapon's code. The code in the pack goes up by one; if somebody carries the weapon, the
; code in that record too. Action 2 at $19F0 tells the game.
; WAITS: while the texts are shown, for the answer, and while the ring opens.
; Entry: nothing. Exit: what the last routine leaves.
    %at($C07B95, $C07B95)
ForgeWeapon:
    jsr.w ShopAsk
    beq .L1
    rts
.L1:
    rep #$30
    jsl ForgeFindWeapon
    sep #$20
    rep #$10
    lda.l weapon_levels,x
    cmp.b #$08
    bcs ForgeAtTop
    cmp.l weapon_orbs,x
    bcs ForgeNoOrb
    rep #$30
    lda.w target_kind
    and.w #$00FF
    asl a
    clc
    adc.l forge_prices_pointer
    tax
    lda.l ring_data_bank,x
    sta.w ring_scratch
    jsr.w MoneyIsShort
    cpx.w #$0000
    bne ForgeNoMoney
    sep #$30
    ldx.w spell_cost
    lda.l weapon_levels,x
    inc a
    sta.l weapon_levels,x
    lda.b #$02
    sta.w menu_action
    lda.w ring_character
    sta.w menu_action_who
    rep #$10
    ldx.w ring_owner_record
    lda.l names_and_pack,x
    inc a
    sta.l names_and_pack,x
    bit.b #$C0
    beq .L2
    rep #$20
    and.w #$00C0
    pha
    txa
    sec
    sbc.w #$0054
    tay
    jsl RingWeaponNumber
    sta.w ring_spell
    pla
    asl a
    asl a
    sec
    sbc.w #$0100
    and.w #$0300
    asl a
    tax
    sep #$20
    lda.w ring_spell
    sta.l actor_first_weapon,x
    jsl StatusDoorActorUpdate
.L2:
    jsr.w MoneyPay
    jsr.w ShopShowMoney
    sep #$20
    lda.b #$80
    tsb.w ring_end_flags
    rep #$30
    ldx.w #ver($FE7E,$FE59)
    jsr.w ShopShowText
    jsl RingEntryNumber
    sep #$20
    sta.w ring_element
    jsr.w RingMakePlain
    jmp.w RingRunToRest

; @routine C0:7C4C ForgeFindWeapon
; WHAT IT DOES: Finds the weapon that the chosen entry of the ring stands for.
; HOW: Counts through the weapons' slots in the pack, passing over the free ones. The slot goes to $183E,
; the weapon's code to $1842 and its place among the weapons to $1843.
; WAITS: no.
; Entry: nothing. Exit: the place among the weapons; $FF.
    %at($C07C4C, $C07C4C)
ForgeFindWeapon:
    jsl RingEntryNumber
    rep #$30
    and.w #$00FF
    tay
    ldx.w #$0054
    sep #$20
.L1:
    lda.l names_and_pack,x
    inx
    cmp.b #$FF
    beq .L1
    dey
    bpl .L1
    dex
    stx.w ring_owner_record
    sep #$30
    and.b #$3F
    sta.w target_kind
    txa
    sec
    sbc.b #$54
    tax
    stx.w spell_cost
    rtl

; @routine C0:7C7B ShopCheckPrice
; WHAT IT DOES: Looks up what a thing costs and whether the money is enough.
; HOW: The two one after the other; the price stays in $1822.
; WAITS: no.
; Entry: the shop's code for the thing. Exit: 1 if the money is not enough, else 0; the price as it was
; looked up.
    %at($C07C7B, $C07C7B)
ShopCheckPrice:
    rep #$30
    pha
    jsr.w ShopPrice
    jsr.w MoneyIsShort
    pla
    rts

; @routine C0:7C86 MoneyIsShort
; WHAT IT DOES: Tells whether the money is not enough for a price.
; HOW: The money is a number of 24 bits at $CC6A. The lower part is taken first; if it is short and the
; upper byte is 0, the money is.
; WAITS: no.
; Entry: the price. Exit: 1 if it is not enough, else 0.
    %at($C07C86, $C07C86)
MoneyIsShort:
    rep #$30
    pha
    ldx.w #$0000
    lda.l party_money
    sec
    sbc.b 1,s
    bcs .L1
    sep #$20
    lda.l party_money+2
    dec a
    cmp.b #$FF
    bne .L1
    inx
.L1:
    rep #$30
    pla
    rts

; @routine C0:7CA5 ShopPrice
; WHAT IT DOES: Looks up the price of a thing, and makes it the one for this trade.
; HOW: The table at D8:FB84 has six bytes for each kind of thing: its first code and, at 4, the address of
; the kind's prices, words in D8; the kinds stand from the highest code down.
; WAITS: no.
; Entry: the shop's code for the thing. Exit: the price for this trade, the price as it was looked up or
; what was left over by the division.
    %at($C07CA5, $C07CA5)
ShopPrice:
    rep #$30
    and.w #$00FF
    ldx.w #ver($FB84,$7E04)
.L1:
    cmp.l ring_data_bank,x
    bcs .L2
    inx
    inx
    inx
    inx
    inx
    inx
    bra .L1
.L2:
    sec
    sbc.l ring_data_bank,x
    asl a
    pha
    lda.l ring_data_bank+4,x
    clc
    adc.b 1,s
    tax
    pla
    lda.l ring_data_bank,x
    jsl ShopPriceForTrade
    rts

; @routine C0:7CD4 ShopPriceForTrade
; WHAT IT DOES: Makes the listed price the one that is paid.
; HOW: Buying costs the listed price, or twice that when $185B is $99. For something sold the shop gives
; two thirds, rounded down to an even sum. $FFFF, no price, stays as it is, and so do the smith's.
; WAITS: no.
; Entry: the listed price. Exit: the price for this trade, also in $1822; the listed one, or what was left
; over by the division.
    %at($C07CD4, $C07CD4)
ShopPriceForTrade:
    sta.w ring_scratch
    tay
    cmp.w #$FFFF
    beq .L2
    sep #$20
    lda.w ring_menu_kind
    dec a
    bne .L1
    lda.b #$99
    cmp.w shop_price_code
    bne .L2
    rep #$20
    asl.w ring_scratch
    bra .L2
.L1:
    sep #$20
    dec a
    bne .L2
    lda.b #$03
    jsl RingDivide
    rep #$20
    lda.w RDDIVL
    asl a
    sta.w ring_scratch
.L2:
    rep #$20
    lda.w ring_scratch
    rtl

; @routine C0:7D0D MoneyPay
; WHAT IT DOES: Takes the price in $1822 from the money.
; HOW: The lower 16 bits, then the upper byte if something was borrowed.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C07D0D, $C07D0D)
MoneyPay:
    rep #$30
    lda.w ring_scratch
    pha
    ldx.w #$0000
    lda.l party_money
    sec
    sbc.b 1,s
    php
    sta.l party_money
    plp
    bcs .L1
    sep #$20
    lda.l party_money+2
    dec a
    sta.l party_money+2
.L1:
    rep #$30
    pla
    rts

; @routine C0:7D34 MoneyEarn
; WHAT IT DOES: Adds the price in $1822 to the money, up to 9,999,999.
; HOW: The lower 16 bits, then the upper byte if there was a carry; then it is cut at $98967F.
; WAITS: no.
; Entry: nothing. Exit: the price.
    %at($C07D34, $C07D34)
MoneyEarn:
    rep #$30
    lda.w ring_scratch
    pha
    ldx.w #$0000
    lda.l party_money
    clc
    adc.b 1,s
    php
    sta.l party_money
    plp
    bcc .L1
    sep #$20
    lda.l party_money+2
    inc a
    sta.l party_money+2
.L1:
    sep #$20
    lda.l party_money+2
    cmp.b #$98
    bcc .L3
    bne .L2
    rep #$20
    lda.l party_money
    cmp.w #$967F
    bcc .L3
.L2:
    sep #$20
    lda.b #$98
    sta.l party_money+2
    rep #$20
    lda.w #$967F
    sta.l party_money
.L3:
    rep #$30
    pla
    rts

; @routine C0:7D83 ShopPackBought
; WHAT IT DOES: Puts a bought thing into the pack.
; HOW: The shop's code becomes the one of the routine that gives things: armour from 0, items from $40.
; That one leaves in $CF0F whether there was no room; it is cleared for the next time.
; WAITS: no.
; Entry: the shop's code. Exit: what the giving leaves; `z` if there was room.
    %at($C07D83, $C07D83)
ShopPackBought:
    rep #$30
    and.w #$00FF
    sec
    sbc.w #$007B
    cmp.w #$003F
    bcc .L1
    sec
    sbc.w #$003F
    clc
    adc.w #$0040
.L1:
    jsl RingDoorDirectAction
    sep #$20
    lda.l pack_or_money_refusal
    pha
    lda.b #$00
    sta.l pack_or_money_refusal
    pla
    rep #$20
    and.w #$00FF
    rts

; @routine C0:7DB1 ShopTakeSold
; WHAT IT DOES: Takes a sold thing out of the pack, and off whoever wears it.
; HOW: An item's count goes down by one, and nothing more if some are left. Armour with a wearer's mark
; becomes $15 (nothing) in that character's record. Then the slot is closed up by those behind it, eleven
; slots for armour, twelve for items.
; Original: whether something is left is told from the upper four bits, one more than the count has, so
; that the last one of an item numbered 16 or more would stay with a count of 0. Every kind of armour gets
; $15, which is right only for body armour.
; WAITS: no.
; Entry: nothing. Exit: how many slots; `z`, always.
    %at($C07DB1, $C07DB1)
ShopTakeSold:
    rep #$30
    ldy.w #$000B
    ldx.w ring_owner_record
    lda.l names_and_pack,x
    cpx.w #$0048
    bcc .L1
    sep #$20
    sec
    sbc.b #$20
    sta.l names_and_pack,x
    and.b #$F0
    bne PackTaken
    ldy.w #$000C
    bra .L2
.L1:
    sep #$20
    bit.b #$C0
    beq .L2
    sec
    sbc.b #$40
    rep #$20
    phx
    phy
    and.w #$00C0
    asl a
    asl a
    asl a
    clc
    adc.w swap_first_record
    tax
    sep #$20
    lda.b #$15
    sta.l member_kind,x
    rep #$20
    txa
    and.w #$0600
    tax
    jsl StatusDoorActorUpdate
    ply
    plx
.L2:
    sep #$20
    lda.b #$40
    trb.w ring_end_flags
    rep #$30
    tya
    clc
    adc.w ring_opener_record
    sta.w swap_second_record

; @routine C0:7E12 PackCloseUp
; WHAT IT DOES: Closes the gap where a thing was taken from the pack.
; HOW: Every byte behind the slot moves one down until the end in $1851, where a free slot is left. The
; other width counts and compares with 16 bits.
; WAITS: no.
; Entry: the slot. Exit: true, always.
    %at($C07E12, $C07E12)
PackCloseUp:
    sep #$20
    inx
    lda.l names_and_pack,x
    cpx.w swap_second_record
    beq .L1
    sta.l names_and_pack_from_one,x
    bra PackCloseUp
.L1:
    lda.b #$FF
    sta.l names_and_pack_from_one,x

; @routine C0:7E2A PackTaken
; WHAT IT DOES: Says that a thing was taken from the pack.
; HOW: Gives 0.
; WAITS: no.
; Entry: nothing. Exit: true, always.
    %at($C07E2A, $C07E2A)
PackTaken:
    rep #$20
    lda.w #$0000
    rts

; The jump table of ShopPress.
    %at($C07ACB, $C07ACB)
ShopTradeTable:
    dw lo16(ShopBuy)
    dw lo16(ShopSell)
    dw lo16(ForgeWeapon)
