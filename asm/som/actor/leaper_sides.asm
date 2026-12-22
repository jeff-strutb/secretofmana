; The two parts at the sides of the leaping boss, which stay with it and look as it does.

; @routine C2:6A11 EnemyLeaperSideUpdate
; WHAT IT DOES: Runs the state of a part at the boss's side.
; HOW: The state number ($94) picks one of two routines: start, follow.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the part may go.
    %at($C26A11, $C26A24)
EnemyLeaperSideUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyLeaperSideStateTable,x)

; @routine C2:6A1D EnemyLeaperSideStart
; WHAT IT DOES: State 0: brings the part into play.
; HOW: Animation $14A and the movement that keeps it at the boss's side, then the next state's work at once.
; The American version also sets $A2 of the record first.
; WAITS: no.
; Entry: nothing. Exit: true when the part may go.
    %at($C26A1D, $C26A30)
EnemyLeaperSideStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    lda.w #$0001
    sta.w actor_in_use,x
    inc.w actor_state,x
    lda.w #$014A
    jsr.w ActorSetAnimation
    lda.w #lo16(EnemyLeaperSideMove)
    sta.w actor_move_routine,x

; @routine C2:6A37 EnemyLeaperSideFollow
; WHAT IT DOES: State 1: mirrors the part as the boss is and gives it the animation for the boss's picture.
; HOW: When the byte at $89 of the boss's record is not the one seen last ($B4), it is looked up in a list of
; four and its position picks the animation; a byte not in the list gets the fifth entry, animation 0. The
; part goes when the boss is in state 6 or later.
; WAITS: no.
; Entry: nothing. Exit: true when the part may go.
    %at($C26A37, $C26A47)
EnemyLeaperSideFollow:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_state,y
    cmp.w #$0006
    bcs .L4
    ldy.w actor_owner,x
    lda.w actor_look,y
    and.w #$0040
    sta.b actor_scratch_1
    lda.w actor_look,x
    and.w #$FFBF
    ora.b actor_scratch_1
    sta.w actor_look,x
    sep #$20
    lda.w actor_picture_shift+1,y
    cmp.w actor_start_routine,x
    beq .L3
    sta.w actor_start_routine,x
    ldx.w #$0000
.L1:
    cmp.l leaper_side_pictures,x
    beq .L2
    inx
    cpx.w #$0004
    bcc .L1
.L2:
    rep #$20
    txa
    asl a
    tax
    lda.l leaper_side_animations,x
    ldx.b actor_now
    jsr.w ActorSetAnimation
.L3:
    rep #$20
    clc
    rts
.L4:
    sec
    rts

; @routine C2:6A98 EnemyLeaperSideMove
; WHAT IT DOES: Keeps the part at its side of the boss, at his height and drawn before or behind him.
; HOW: Each side ($B2) has an offset across and down; with the boss mirrored the one across changes its sign.
; The place down also gets the byte at $89 of the boss's record, and one dot more when the sum with the
; offset carries. The drawing place ($22) is the boss's plus 8 for the first side, minus 8 for the second.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26A98, $C26AA8)
EnemyLeaperSideMove:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_script_place,x
    asl a
    asl a
    tax
    lda.w actor_map_x,y
    sta.b actor_scratch_1
    lda.w actor_map_y,y
    sta.b actor_scratch_2
    lda.w actor_altitude,y
    sta.b actor_scratch_3
    lda.w actor_screen_y,y
    sta.b actor_scratch_4
    lda.l leaper_side_offsets,x
    sta.b actor_scratch_5
    lda.l leaper_side_offsets+2,x
    sta.b actor_scratch_6
    lda.w actor_look,y
    bit.w #$0040
    beq .L1
    lda.b actor_scratch_5
    eor.b word_ones
    inc a
    sta.b actor_scratch_5
.L1:
    ldx.b actor_now
    sep #$20
    stz.b actor_scratch_7+1
    lda.w actor_picture_shift+1,y
    sta.b actor_scratch_7
    rep #$20
    lda.b actor_scratch_1
    clc
    adc.b actor_scratch_5
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    clc
    adc.b actor_scratch_6
    adc.b actor_scratch_7
    sta.w actor_map_y,x
    lda.b actor_scratch_3
    sta.w actor_altitude,x
    lda.w actor_plane,y
    sta.w actor_plane,x
    lda.w actor_script_place,x
    bne .L2
    lda.b actor_scratch_4
    clc
    adc.w #$0008
    bra .L3
.L2:
    lda.b actor_scratch_4
    sec
    sbc.w #$0008
.L3:
    sta.w actor_screen_y,x
    rts

; The jump table of EnemyLeaperSideUpdate.
    %at($C26A19, $C26A2C)
EnemyLeaperSideStateTable:
    dw lo16(EnemyLeaperSideStart)
    dw lo16(EnemyLeaperSideFollow)
