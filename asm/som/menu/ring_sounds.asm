; The sounds of the ring menu.

; @routine D0:CEDF RingSoundPlay
; WHAT IT DOES: Plays a sound of the ring menu.
; HOW: Writes the order for the sound program: 2, play an effect; the number; $0F; 0. The accumulator that
; the jumping routine had saved comes back at the end, which changes nothing here.
; WAITS: as the sound program's door does.
; Entry: the sound's number, the saved low byte of A. Exit: nothing.
    %at($D0CEDF, $D0CEDF)
RingSoundPlay:
    sep #$20
    sta.w sound_request_number
    lda.b #$02
    sta.w sound_order
    lda.b #$0F
    sta.w sound_request_loudness
    stz.w sound_request_side
    jsl SoundOrderDoor
    plp
    pla
    rtl

; @routine D0:CEF8 RingSoundTarget
; WHAT IT DOES: Plays the sound of moving on to another target.
; HOW: Sound $0C.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: nothing.
    %at($D0CEF8, $D0CEF8)
RingSoundTarget:
    pha
    php
    sep #$20
    lda.b #$0C
    bra RingSoundPlay

; @routine D0:CF00 RingSoundRefuse
; WHAT IT DOES: Plays the sound of a choice that is refused.
; HOW: Sound $0D. The other width does the same.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: nothing.
    %at($D0CF00, $D0CF00)
RingSoundRefuse:
    pha
    php
    sep #$20
    lda.b #$0D
    bra RingSoundPlay

; @routine D0:CF08 RingSoundAccept
; WHAT IT DOES: Plays the sound of a choice that is taken.
; HOW: Sound $0E. The other width does the same.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: nothing.
    %at($D0CF08, $D0CF08)
RingSoundAccept:
    pha
    php
    sep #$20
    lda.b #$0E
    bra RingSoundPlay

; @routine D0:CF10 RingSoundTurn
; WHAT IT DOES: Plays the sound of the ring turning on to another entry.
; HOW: Sound $29.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: nothing.
    %at($D0CF10, $D0CF10)
RingSoundTurn:
    pha
    php
    sep #$20
    lda.b #$29
    bra RingSoundPlay

; @routine D0:CF18 RingSoundOpen
; WHAT IT DOES: Plays the sound of the ring opening or closing.
; HOW: Sound $2A. The other width does the same.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: nothing.
    %at($D0CF18, $D0CF18)
RingSoundOpen:
    pha
    php
    sep #$20
    lda.b #$2A
    bra RingSoundPlay

; @routine D0:CF20 RingSoundComeIn
; WHAT IT DOES: Plays the sound of the ring coming in from outside the screen.
; HOW: Sound $2B.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: nothing.
    %at($D0CF20, $D0CF20)
RingSoundComeIn:
    pha
    php
    sep #$20
    lda.b #$2B
    bra RingSoundPlay

; @routine D0:CF28 ShopRingSoundTrade
; WHAT IT DOES: Plays the sound of a trade in a shop.
; HOW: Sound $2C. The other width does the same.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: nothing.
    %at($D0CF28, $D0CF28)
ShopRingSoundTrade:
    pha
    php
    sep #$20
    lda.b #$2C
    bra RingSoundPlay

; @routine D0:CF30 RingSoundEndIn
; WHAT IT DOES: Plays the sound of the two numbers that can be shown at the end of the menu coming up.
; HOW: Sound $4B.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: nothing.
    %at($D0CF30, $D0CF30)
RingSoundEndIn:
    pha
    php
    sep #$20
    lda.b #$4B
    bra RingSoundPlay

; @routine D0:CF38 RingSoundEndOut
; WHAT IT DOES: Plays the sound of those two numbers going away again.
; HOW: Sound $28.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: nothing.
    %at($D0CF38, $D0CF38)
RingSoundEndOut:
    pha
    php
    sep #$20
    lda.b #$28
    bra RingSoundPlay

; @routine D0:CF40 RingSoundEnemyMarked
; WHAT IT DOES: Plays the sound of an enemy marked for a character to go for.
; HOW: Sound $A3.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: nothing.
    %at($D0CF40, $D0CF40)
RingSoundEnemyMarked:
    pha
    php
    sep #$20
    lda.b #$A3
    bra RingSoundPlay
