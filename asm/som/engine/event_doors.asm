; Event orders that change the map, open menus, or leave the game.

; @routine C1:EAA3 EventOrderKeepDoor
; WHAT IT DOES: Event order $0B: keeps the door last used, to come back to it later.
; HOW: Copies its number from $010E to $0108.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EAA3, $C1EAA3)
EventOrderKeepDoor:
    rep #$20
    lda.w door_number
    sta.w door_kept
    bra EventPassDoorOrder

; @routine C1:EAAD EventOrderForgetDoor
; WHAT IT DOES: Event order $0C: forgets the door that was kept.
; HOW: Its number becomes 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EAAD, $C1EAAD)
EventOrderForgetDoor:
    rep #$20
    stz.w door_kept
    bra EventPassDoorOrder

; @routine C1:EAB4 EventOrderKeptDoor
; WHAT IT DOES: Event order $0D: through the door that was kept.
; HOW: Doors are numbers from $800 for the start routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EAB4, $C1EAB4)
EventOrderKeptDoor:
    rep #$20
    inc.b event_pointer
    lda.w door_kept
    ora.w #$0800
    brl EventStart

; @routine C1:EAEB EventPassDoorOrder
; WHAT IT DOES: Passes one of the orders about the kept door and ends the event's turn.
; HOW: Counts the pointer up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EAEB, $C1EAEB)
EventPassDoorOrder:
    rep #$20
    inc.b event_pointer
    rts

; @routine C1:EB07 EventOrderDoor
; WHAT IT DOES: Event orders $18 to $1B: through a door to another map.
; HOW: The door's number is the low two bits of the order and the byte behind it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EB07, $C1EB07)
EventOrderDoor:
    rep #$20
    inc.b event_pointer
    inc.b event_pointer
    lda.b scratch_e
    xba
    and.w #$03FF
    ora.w #$0800
    brl EventStart

; @routine C1:EB19 EventOrderPlaceAndEnd
; WHAT IT DOES: Event order $1C: starts one of the changes with numbers from $C00 and ends the event.
; HOW: The byte behind the order is the number.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EB19, $C1EB19)
EventOrderPlaceAndEnd:
    rep #$20
    inc.b event_pointer
    inc.b event_pointer
    lda.b scratch_f
    and.w #$00FF
    ora.w #$0C00
    jsr.w EventStart
    sep #$20
    brl EventOrderEnd

; @routine C1:EB2F EventOrderPlace
; WHAT IT DOES: Event order $1D: starts one of the changes with numbers from $D00.
; HOW: The low six bits of the byte behind the order are the number; its bit 6 goes into the lowest bit
; of $E3, whose other low bits are cleared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EB2F, $C1EB2F)
EventOrderPlace:
    rep #$20
    inc.b event_pointer
    inc.b event_pointer
    sep #$20
    lda.b flight_kind
    and.b #$F0
    bit.b scratch_f
    bvc .L1
    ora.b #$01
.L1:
    sta.b flight_kind
    rep #$20
    lda.b scratch_f
    and.w #$003F
    ora.w #$0D00
    brl EventStart

; @routine C1:EB63 EventOrderSpecial
; WHAT IT DOES: Event order $1F: the menus and other things that happen rarely.
; HOW: By the byte behind it. 0 to 2 open a menu screen, 6 the one for saving, with the door last used;
; after both the screen is set up again. 3 and 4 leave for a fixed place, with mode $02 or $84. 7 and
; all from $0D on but $10 leave the game for the title program. 8 to $0B go through the party's
; weapons, $0C sets the led hero and the event's actor up, $10 looks at the players again. 5 does
; nothing.
; WAITS: as the menus do.
; Entry: x handed on to the menu for saving. Exit: nothing.
    %at($C1EB63, $C1EB63)
EventOrderSpecial:
    rep #$20
    inc.b event_pointer
    inc.b event_pointer
    sep #$20
    lda.b scratch_f
    cmp.b #$03
    bcs .L1
    tax
    lda.b #$00
    jsl MenuDoorOpen
    jsr.w ScreenAfterMenu
    rts
.L1:
    cmp.b #$05
    bcs .L4
    cmp.b #$03
    bne .L2
    rep #$20
    lda.w #$0D80
    sta.b world_x
    lda.w #$0D80
    sta.b world_y
    sep #$20
    lda.b #$02
    bra .L3
.L2:
    rep #$20
    lda.w #$0D80
    sta.b world_x
    lda.w #$0D80
    sta.b world_y
    sep #$20
    lda.b #$84
.L3:
    sta.b flight_kind
    jsl low(MapLeaveForFlight)
    brl EventOrderEnd
.L4:
    bne .L5
    rts
.L5:
    cmp.b #$06
    bne .L6
    rep #$20
    lda.w door_number
    jsl SaveDoorMenu
    jsr.w ScreenAfterMenu
    rts
.L6:
    cmp.b #$07
    bne .L7
    jml low(BootRestartFar)
.L7:
    cmp.b #$0C
    bcs .L8
    jsl StatusDoorPartyWeapons
    rts
.L8:
    bne .L9
    rep #$30
    lda.b led_hero
    ldx.b event_object
    jsl StatusDoorActorCopy
    rts
.L9:
    cmp.b #$10
    bne .L10
    rep #$30
    lda.b led_hero
    jsl StatusDoorPlayers
    rts
.L10:
    jml TitleDoorFromEvent
