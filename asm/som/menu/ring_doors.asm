; Doors to the ring menus from other banks, and what goes with them: the start
; of a game, the colors put away and brought back, a weapon's name number.

; @routine C0:6400 RingStartGameDoor
; WHAT IT DOES: Door to the routine that sets the ring menus up for a new game.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06400, $C06400)
RingStartGameDoor:
    jmp.w RingStartGame

; @routine C0:6403 RingOpenDoor
; WHAT IT DOES: Door to the ring menu of a character.
; HOW: A jump.
; WAITS: as the menu does.
; Entry: a number noted at $1820, and the records of the character and of the
; one whose pad opens the menu. Exit: nothing.
    %at($C06403, $C06403)
RingOpenDoor:
    jmp.w RingOpenMember

; @routine C0:6409 RingLoadIconsDoor
; WHAT IT DOES: Door to the routine that loads the icons of a ring.
; HOW: A jump.
; WAITS: no.
; Entry: where in video memory the icons go. Exit: nothing.
    %at($C06409, $C06409)
RingLoadIconsDoor:
    jmp.w RingLoadIcons

; @routine C0:6411 RingShopBuyDoor
; WHAT IT DOES: Door to the ring menu of a shop that sells.
; HOW: A jump.
; WAITS: as the menu does.
; Entry: a number noted at $1820, a word kept at $183E and the shop's number.
; Exit: nothing.
    %at($C06411, $C06411)
RingShopBuyDoor:
    jmp.w RingShopBuy

; @routine C0:6414 RingShopSellDoor
; WHAT IT DOES: Door to the ring menu of a shop that buys.
; HOW: A jump.
; WAITS: as the menu does.
; Entry: a number noted at $1820, a word kept at $183E and the shop's number.
; Exit: nothing.
    %at($C06414, $C06414)
RingShopSellDoor:
    jmp.w RingShopSell

; @routine C0:6417 RingForgeDoor
; WHAT IT DOES: Door to the ring menu of the smith who tempers weapons.
; HOW: A jump.
; WAITS: as the menu does.
; Entry: a number noted at $1820, a word kept at $183E and the shop's number.
; Exit: nothing.
    %at($C06417, $C06417)
RingForgeDoor:
    jmp.w RingForge

; @routine C0:641A RingScreenPutAwayDoor
; WHAT IT DOES: Door to the routine that saves the screen's colors.
; HOW: A jump.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C0641A, $C0641A)
RingScreenPutAwayDoor:
    jmp.w RingScreenPutAway

; @routine C0:641D RingScreenBringBackDoor
; WHAT IT DOES: Door to the routine that brings the screen's colors back.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0641D, $C0641D)
RingScreenBringBackDoor:
    jmp.w RingScreenBringBack

; @routine C0:6426 RingWeaponNumberDoor
; WHAT IT DOES: Door to the routine that works out the number of a weapon.
; HOW: A jump.
; WAITS: no.
; Entry: the kind of weapon. Exit: the number.
    %at($C06426, $C06426)
RingWeaponNumberDoor:
    jmp.w RingWeaponNumber

; @routine C0:6429 RingLoadIcons
; WHAT IT DOES: Loads the twelve icons listed at $18C0 and their colors.
; HOW: A far call into bank D0.
; WAITS: no.
; Entry: where in video memory the icons go. Exit: nothing.
    %at($C06429, $C06429)
RingLoadIcons:
    jsl RingLoadTwelveIcons
    rtl

; @routine C0:642E RingLoadColors
; WHAT IT DOES: Calls the routine of bank D0 that fetches a set of colors.
; HOW: A far call. Nothing found calls this door.
; WAITS: no.
; Entry: what the routine takes. Exit: nothing.
    %at($C0642E, $C0642E)
RingLoadColors:
    jsl RingUnpackTile
    rtl

; @routine C0:6433 RingStartGame
; WHAT IT DOES: Sets the ring menus up for a new game.
; HOW: Stops the turning, clears the 16 bytes that remember where each menu was
; left, and gives each of the three characters ring 3 to begin with.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06433, $C06433)
RingStartGame:
    php
    phb
    phd
    jsl RingSetBanks
    rep #$30
    lda.w #$0000
    tax
    sep #$20
    sta.w ring_turn
    sta.w ring_turning
.L1:
    sta.w ring_remembered,x
    inx
    cpx.w #$0010
    bcc .L1
    lda.b #$03
    sta.w ring_remembered
    sta.w ring_remembered+1
    sta.w ring_remembered+2

; @routine C0:645C RingFarReturn
; WHAT IT DOES: The common way out of the menus' far routines.
; HOW: The original pulls the direct page, the data bank and the flags saved at
; the start. Nothing of that is left in the C.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0645C, $C0645C)
RingFarReturn:
    pld
    plb
    plp
    rtl

; @routine C0:6460 RingScreenPutAway
; WHAT IT DOES: Saves the screen's colors for a menu and waits a frame.
; HOW: Sets bit 0 of $1803, then a call into bank D0.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C06460, $C06460)
RingScreenPutAway:
    php
    phb
    phd
    jsl RingSetBanks
    sep #$20
    lda.b #$01
    tsb.w ring_pick_flags
    jsl RingDarkenScreen
    bra RingFarReturn

; @routine C0:6474 RingScreenBringBack
; WHAT IT DOES: Brings back the screen's colors that were saved for a menu.
; HOW: A call into bank D0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06474, $C06474)
RingScreenBringBack:
    php
    phb
    phd
    jsl RingSetBanks
    jsl RingLightenScreen
    bra RingFarReturn

; @routine C0:6481 RingWeaponNumber
; WHAT IT DOES: The number of the weapon the party has of a kind.
; HOW: Sets the menu to ring 3, for which the routine called turns a weapon's
; form into nine times the kind and the form.
; WAITS: no.
; Entry: the kind of weapon. Exit: the number.
    %at($C06481, $C06481)
RingWeaponNumber:
    phx
    phy
    php
    phb
    phd
    jsl RingSetBanks
    sep #$30
    lda.b #$03
    sta.w ring_kind
    tya
    clc
    adc.b #$54
    tax
    lda.l names_and_pack,x
    jsl RingThingNumber
    pld
    plb
    plp
    ply
    plx
    rtl

; @routine C0:64A4 RingSetBanks
; WHAT IT DOES: Gets the processor ready for the menus' code.
; HOW: Sets the direct page and the data bank to 0. The C names its places in
; full, so nothing is left to do.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C064A4, $C064A4)
RingSetBanks:
    rep #$30
    pha
    lda.w #$0000
    tcd
    sep #$20
    pha
    plb
    rep #$30
    pla
    rtl
