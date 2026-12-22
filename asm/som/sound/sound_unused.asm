; A routine in the sound bank that nothing uses.

; @routine C3:05E0 SoundUnusedSum
; WHAT IT DOES: Changes the word at $15 by the word at $FA. Nothing is known to call it, and what it was for
; does not show; it has nothing to do with sound.
; HOW: The word less its lower seven bits, less the word at $FA, is added to the word itself. It ends by
; pulling processor flags it has not pushed, so it was the tail of some other routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C305E0, $C305E0)
SoundUnusedSum:
    rep #$20
    pha
    lda.b unused_sum
    and.w #$FF80
    sec
    sbc.b unused_sum_part
    clc
    adc.b unused_sum
    sta.b unused_sum
    pla
    plp
    rts
