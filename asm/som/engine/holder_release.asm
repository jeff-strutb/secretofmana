; A boss that holds a character lets him go.

; @routine C2:EFBE EnemyHolderRelease
; WHAT IT DOES: Lets the character go whom the boss holds, when the boss is beaten.
; HOW: The character's number is the word $A9 of the boss's record. His record gets 1 at $01B4 and loses
; bit 7 of $0E.
; WAITS: no.
; Entry: nothing. Exit: the boss's record.
    %at($C2EFBE, $C2EFE2)
EnemyHolderRelease:
    ldx.b actor_now
    lda.w map_scroll_x+1,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    sep #$20
    lda.b #$01
    sta.w actor_held_time,y
    lda.b #$7F
    and.w scratch_o,y
    sta.w scratch_o,y
    rep #$20
    rts
