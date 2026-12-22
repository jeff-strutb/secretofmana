; What the actors ask of the sound program.

; @routine C2:30C2 SoundActorOrderOne
; WHAT IT DOES: Gives the sound program order 1 with a number.
; HOW: The order's four bytes are 1, the number, 4 and 15.
; WAITS: as the handing over does.
; Entry: number. Exit: nothing.
    %at($C230C2, $C2309F)
SoundActorOrderOne:
    sep #$20
    xba
    lda.b #$01
    sta.l bank0(sound_order)
    xba
    sta.l bank0(sound_order)+1
    lda.b #$04
    sta.l bank0(sound_order)+2
    lda.b #$0F
    sta.l bank0(sound_order)+3
    jsl SoundOrderDoor
    rep #$20
    rts

; @routine C2:30E3 SoundActorEffect
; WHAT IT DOES: Plays one of the sounds the actors make.
; HOW: Order 2, the number of the sound, then the two bytes given with it.
; WAITS: as the handing over does.
; Entry: sound, its number; how, the order's last two bytes. Exit: nothing.
    %at($C230E3, $C230C0)
SoundActorEffect:
    sep #$20
    xba
    lda.b #$02
    sta.l bank0(sound_order)
    xba
    sta.l bank0(sound_order)+1
    rep #$20
    txa
    sta.l bank0(sound_order)+2
    jsl SoundOrderDoor
    rts

; @routine C2:30FD SoundActorOrderPlain
; WHAT IT DOES: Gives the sound program an order that has no numbers with it.
; HOW: Only the first of the four bytes is written. Nothing is known to call this.
; WAITS: as the handing over does.
; Entry: order. Exit: nothing.
    %at($C230FD, $C230DA)
SoundActorOrderPlain:
    sep #$20
    sta.l bank0(sound_order)
    jsl SoundOrderDoor
    rep #$20
    rts

; @routine C2:310A SoundActorOrderEighty
; WHAT IT DOES: Gives the sound program order $80 with a number.
; HOW: The number goes in before the order.
; WAITS: as the handing over does.
; Entry: number. Exit: nothing.
    %at($C2310A, $C230E7)
SoundActorOrderEighty:
    sep #$20
    sta.l bank0(sound_order)+1
    lda.b #$80
    sta.l bank0(sound_order)
    jsl SoundOrderDoor
    rep #$20
    rts
