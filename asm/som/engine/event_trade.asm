; Event orders for the shops: the rings they open, things given and money.

; @routine C1:EAC1 EventOrderRingSecond
; WHAT IT DOES: Event order $0E: opens the ring menu in its second special use.
; HOW: The screen is made ready before and the actors are drawn again after it. The event's actor and
; the byte at $99 are handed on.
; WAITS: as the ring does.
; Entry: y handed on. Exit: nothing.
    %at($C1EAC1, $C1EAC1)
EventOrderRingSecond:
    rep #$30
    inc.b event_pointer
    ldx.b event_object
    jsr.w ScreenBeforeRing
    lda.b object_tiles_flip+1
    and.w #$00FF
    jsl RingDoorEventSecond
    brl ScreenAfterRing

; @routine C1:EAD6 EventOrderRingThird
; WHAT IT DOES: Event order $0F: opens the ring menu in its third special use.
; HOW: As the order before it.
; WAITS: as the ring does.
; Entry: y handed on. Exit: nothing.
    %at($C1EAD6, $C1EAD6)
EventOrderRingThird:
    rep #$30
    inc.b event_pointer
    ldx.b event_object
    jsr.w ScreenBeforeRing
    lda.b object_tiles_flip+1
    and.w #$00FF
    jsl RingDoorEventThird
    brl ScreenAfterRing

; @routine C1:EB50 EventOrderGive
; WHAT IT DOES: Event order $1E: puts a thing into the party's bags.
; HOW: The byte behind the order is the thing. The bag routine leaves a note whether there was room.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EB50, $C1EB50)
EventOrderGive:
    rep #$10
    ldx.b event_pointer
    inx
    inx
    stx.b event_pointer
    ldx.b led_hero
    lda.b scratch_f
    jsl RingDoorDirectAction
    brl EventRun

; @routine C1:EDD2 EventOrderShop
; WHAT IT DOES: Event order $2E: opens the ring menu in its first special use, which takes a number.
; HOW: As the two orders above; the number is the byte behind the order.
; WAITS: as the ring does.
; Entry: nothing. Exit: nothing.
    %at($C1EDD2, $C1EDD2)
EventOrderShop:
    rep #$30
    inc.b event_pointer
    inc.b event_pointer
    lda.b scratch_f
    and.w #$00FF
    tay
    ldx.b event_object
    jsr.w ScreenBeforeRing
    lda.b object_tiles_flip+1
    and.w #$00FF
    jsl RingDoorEventFirst
    brl ScreenAfterRing

; @routine C1:EFE7 EventOrderMoney
; WHAT IT DOES: Event orders $36 and $37: gives the party money or takes it.
; HOW: The word behind the order is the amount; the order itself tells the far routine which of the two.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EFE7, $C1EFE7)
EventOrderMoney:
    rep #$20
    ldy.b #$01
    lda.b [event_pointer],y
    inc.b event_pointer
    inc.b event_pointer
    inc.b event_pointer
    ldx.b scratch_e
    jsl StatusDoorMoney
    rts
