; Sending the enemies' pictures to video memory, in the vertical blank.

; @routine C1:A185 EnemyTilesSendSecondBig
; WHAT IT DOES: Sends the new picture of the second enemy to video memory, with
; all its pieces up to twelve, and then what that enemy holds.
; HOW: The number of pieces is at $E883 and the bank of the tiles at $E882. They
; go to $6680 on in video memory, two pieces at a time; the addresses are in the
; list at $0EC0. Then on into EnemyTilesSendSecondHeld.
; WAITS: no.
; Entry: channels 4 to 7 set up. Exit: nothing.
    %at($C1A185, $C1A185)
EnemyTilesSendSecondBig:
    lda.l second_enemy_body_pieces
    tax
    bne .L1
    brl EnemyTilesSendSecondHeld
.L1:
    lda.w #$6680
    sta.w VMADDL
    lda.w enemy_tiles_4
    sta.b A1T4L
    lda.w enemy_tiles_4+2
    sta.b A1T5L
    lda.w enemy_tiles_4+8
    sta.b A1T6L
    lda.w enemy_tiles_4+10
    sta.b A1T7L
    lda.l second_enemy_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6780
    sta.w VMADDL
    lda.w enemy_tiles_4+4
    sta.b A1T4L
    lda.w enemy_tiles_4+6
    sta.b A1T5L
    lda.w enemy_tiles_4+12
    sta.b A1T6L
    lda.w enemy_tiles_4+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L3
.L2:
    brl EnemyTilesSendSecondHeld
.L3:
    dex
    beq .L2
    lda.w #$66C0
    sta.w VMADDL
    lda.w enemy_tiles_4+16
    sta.b A1T4L
    lda.w enemy_tiles_4+18
    sta.b A1T5L
    lda.w enemy_tiles_4+24
    sta.b A1T6L
    lda.w enemy_tiles_4+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$67C0
    sta.w VMADDL
    lda.w enemy_tiles_4+20
    sta.b A1T4L
    lda.w enemy_tiles_4+22
    sta.b A1T5L
    lda.w enemy_tiles_4+28
    sta.b A1T6L
    lda.w enemy_tiles_4+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L5
.L4:
    brl EnemyTilesSendSecondHeld
.L5:
    dex
    beq .L4
    lda.w #$6800
    sta.w VMADDL
    lda.w enemy_tiles_5
    sta.b A1T4L
    lda.w enemy_tiles_5+2
    sta.b A1T5L
    lda.w enemy_tiles_5+8
    sta.b A1T6L
    lda.w enemy_tiles_5+10
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6900
    sta.w VMADDL
    lda.w enemy_tiles_5+4
    sta.b A1T4L
    lda.w enemy_tiles_5+6
    sta.b A1T5L
    lda.w enemy_tiles_5+12
    sta.b A1T6L
    lda.w enemy_tiles_5+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L7
.L6:
    brl EnemyTilesSendSecondHeld
.L7:
    dex
    beq .L6
    lda.w #$6840
    sta.w VMADDL
    lda.w enemy_tiles_5+16
    sta.b A1T4L
    lda.w enemy_tiles_5+18
    sta.b A1T5L
    lda.w enemy_tiles_5+24
    sta.b A1T6L
    lda.w enemy_tiles_5+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6940
    sta.w VMADDL
    lda.w enemy_tiles_5+20
    sta.b A1T4L
    lda.w enemy_tiles_5+22
    sta.b A1T5L
    lda.w enemy_tiles_5+28
    sta.b A1T6L
    lda.w enemy_tiles_5+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L9
.L8:
    brl EnemyTilesSendSecondHeld
.L9:
    dex
    beq .L8
    lda.w #$6880
    sta.w VMADDL
    lda.w enemy_tiles_6_or_haze_head
    sta.b A1T4L
    lda.w enemy_tiles_6_or_haze_head+2
    sta.b A1T5L
    lda.w haze_lines
    sta.b A1T6L
    lda.w haze_lines+2
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6980
    sta.w VMADDL
    lda.w enemy_tiles_6_or_haze_head+4
    sta.b A1T4L
    lda.w enemy_tiles_6_or_haze_head+6
    sta.b A1T5L
    lda.w haze_lines+4
    sta.b A1T6L
    lda.w haze_lines+6
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L11
.L10:
    brl EnemyTilesSendSecondHeld
.L11:
    dex
    beq .L10
    lda.w #$68C0
    sta.w VMADDL
    lda.w haze_lines+8
    sta.b A1T4L
    lda.w haze_lines+10
    sta.b A1T5L
    lda.w haze_lines+16
    sta.b A1T6L
    lda.w haze_lines+18
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$69C0
    sta.w VMADDL
    lda.w haze_lines+12
    sta.b A1T4L
    lda.w haze_lines+14
    sta.b A1T5L
    lda.w haze_lines+20
    sta.b A1T6L
    lda.w haze_lines+22
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN

; @routine C1:A3B0 EnemyTilesSendSecondHeld
; WHAT IT DOES: Sends the tiles of what the second enemy holds, or of the effect
; it is under, to video memory.
; HOW: The number of pieces is at $E884, ten at the most; the tiles are in work
; RAM, their addresses in the list at $0DB0, their place $6EC0. When $E88D is not
; 0 it is cleared and the fifth pair is sent, whatever the number of pieces. That
; does not set the banks: with no piece at $E884 they are still those of the
; picture sent before.
; WAITS: no.
; Entry: channels 4 to 7 set up. Exit: nothing.
    %at($C1A3B0, $C1A3B0)
EnemyTilesSendSecondHeld:
    lda.l second_enemy_held_pieces
    tax
    bne .L1
    brl .L9
.L1:
    lda.w #$6EC0
    sta.w VMADDL
    lda.w enemy_held_tiles_2
    sta.b A1T4L
    lda.w enemy_held_tiles_2+2
    sta.b A1T5L
    lda.w enemy_held_tiles_2+8
    sta.b A1T6L
    lda.w enemy_held_tiles_2+10
    sta.b A1T7L
    lda.w #$207E
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6FC0
    sta.w VMADDL
    lda.w enemy_held_tiles_2+4
    sta.b A1T4L
    lda.w enemy_held_tiles_2+6
    sta.b A1T5L
    lda.w enemy_held_tiles_2+12
    sta.b A1T6L
    lda.w enemy_held_tiles_2+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L3
.L2:
    brl .L9
.L3:
    dex
    beq .L2
    lda.w #$7000
    sta.w VMADDL
    lda.w ground_rows_low_second
    sta.b A1T4L
    lda.w ground_rows_low_second+2
    sta.b A1T5L
    lda.w ground_rows_low_second+8
    sta.b A1T6L
    lda.w ground_rows_low_second+10
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7100
    sta.w VMADDL
    lda.w ground_rows_low_second+4
    sta.b A1T4L
    lda.w ground_rows_low_second+6
    sta.b A1T5L
    lda.w ground_rows_low_second+12
    sta.b A1T6L
    lda.w ground_rows_low_second+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L5
.L4:
    brl .L9
.L5:
    dex
    beq .L4
    lda.w #$7040
    sta.w VMADDL
    lda.w ground_rows_low_second+16
    sta.b A1T4L
    lda.w ground_rows_low_second+18
    sta.b A1T5L
    lda.w ground_rows_low_second+24
    sta.b A1T6L
    lda.w ground_rows_low_second+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7140
    sta.w VMADDL
    lda.w ground_rows_low_second+20
    sta.b A1T4L
    lda.w ground_rows_low_second+22
    sta.b A1T5L
    lda.w ground_rows_low_second+28
    sta.b A1T6L
    lda.w ground_rows_low_second+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L7
.L6:
    brl .L9
.L7:
    dex
    beq .L6
    lda.w #$7080
    sta.w VMADDL
    lda.w ground_rows_low_second+32
    sta.b A1T4L
    lda.w ground_rows_low_second+34
    sta.b A1T5L
    lda.w ground_rows_low_second+40
    sta.b A1T6L
    lda.w ground_rows_low_second+42
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7180
    sta.w VMADDL
    lda.w ground_rows_low_second+36
    sta.b A1T4L
    lda.w ground_rows_low_second+38
    sta.b A1T5L
    lda.w ground_rows_low_second+44
    sta.b A1T6L
    lda.w ground_rows_low_second+46
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    beq .L9
    dex
    beq .L9
.L8:
    lda.w #$70C0
    sta.w VMADDL
    lda.w ground_rows_low_second+48
    sta.b A1T4L
    lda.w ground_rows_low_second+50
    sta.b A1T5L
    lda.w ground_rows_low_second+56
    sta.b A1T6L
    lda.w ground_rows_low_second+58
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$71C0
    sta.w VMADDL
    lda.w ground_rows_low_second+52
    sta.b A1T4L
    lda.w ground_rows_low_second+54
    sta.b A1T5L
    lda.w ground_rows_low_second+60
    sta.b A1T6L
    lda.w ground_rows_low_second+62
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L9:
    lda.l second_enemy_held_last_block
    tax
    beq .L10
    and.w #$FF00
    sta.l second_enemy_held_last_block
    ldx.b #$04
    brl .L8
.L10:
    pld
    rtl

; @routine C1:A58B EnemyTilesSendThirdBig
; WHAT IT DOES: Sends the new picture of the third enemy to video memory, with
; all its pieces up to twelve, and then what that enemy holds.
; HOW: As EnemyTilesSendSecondBig: pieces at $EA83, bank at $EA82, addresses at
; $0F20, place $6A00. Then on into EnemyTilesSendThirdHeld.
; WAITS: no.
; Entry: channels 4 to 7 set up. Exit: nothing.
    %at($C1A58B, $C1A58B)
EnemyTilesSendThirdBig:
    lda.l third_enemy_body_pieces
    tax
    bne .L1
    brl EnemyTilesSendThirdHeld
.L1:
    lda.w #$6A00
    sta.w VMADDL
    lda.w enemy_tiles_7
    sta.b A1T4L
    lda.w enemy_tiles_7+2
    sta.b A1T5L
    lda.w enemy_tiles_7+8
    sta.b A1T6L
    lda.w enemy_tiles_7+10
    sta.b A1T7L
    lda.l third_enemy_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6B00
    sta.w VMADDL
    lda.w enemy_tiles_7+4
    sta.b A1T4L
    lda.w enemy_tiles_7+6
    sta.b A1T5L
    lda.w enemy_tiles_7+12
    sta.b A1T6L
    lda.w enemy_tiles_7+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L3
.L2:
    brl EnemyTilesSendThirdHeld
.L3:
    dex
    beq .L2
    lda.w #$6A40
    sta.w VMADDL
    lda.w enemy_tiles_7+16
    sta.b A1T4L
    lda.w enemy_tiles_7+18
    sta.b A1T5L
    lda.w enemy_tiles_7+24
    sta.b A1T6L
    lda.w enemy_tiles_7+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6B40
    sta.w VMADDL
    lda.w enemy_tiles_7+20
    sta.b A1T4L
    lda.w enemy_tiles_7+22
    sta.b A1T5L
    lda.w enemy_tiles_7+28
    sta.b A1T6L
    lda.w enemy_tiles_7+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L5
.L4:
    brl EnemyTilesSendThirdHeld
.L5:
    dex
    beq .L4
    lda.w #$6A80
    sta.w VMADDL
    lda.w enemy_tiles_8
    sta.b A1T4L
    lda.w enemy_tiles_8+2
    sta.b A1T5L
    lda.w enemy_tiles_8+8
    sta.b A1T6L
    lda.w enemy_tiles_8+10
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6B80
    sta.w VMADDL
    lda.w enemy_tiles_8+4
    sta.b A1T4L
    lda.w enemy_tiles_8+6
    sta.b A1T5L
    lda.w enemy_tiles_8+12
    sta.b A1T6L
    lda.w enemy_tiles_8+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L7
.L6:
    brl EnemyTilesSendThirdHeld
.L7:
    dex
    beq .L6
    lda.w #$6AC0
    sta.w VMADDL
    lda.w enemy_tiles_8+16
    sta.b A1T4L
    lda.w enemy_tiles_8+18
    sta.b A1T5L
    lda.w enemy_tiles_8+24
    sta.b A1T6L
    lda.w enemy_tiles_8+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6BC0
    sta.w VMADDL
    lda.w enemy_tiles_8+20
    sta.b A1T4L
    lda.w enemy_tiles_8+22
    sta.b A1T5L
    lda.w enemy_tiles_8+28
    sta.b A1T6L
    lda.w enemy_tiles_8+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L9
.L8:
    brl EnemyTilesSendThirdHeld
.L9:
    dex
    beq .L8
    lda.w #$6C00
    sta.w VMADDL
    lda.w enemy_tiles_9
    sta.b A1T4L
    lda.w enemy_tiles_9+2
    sta.b A1T5L
    lda.w enemy_tiles_9+8
    sta.b A1T6L
    lda.w enemy_tiles_9+10
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6D00
    sta.w VMADDL
    lda.w enemy_tiles_9+4
    sta.b A1T4L
    lda.w enemy_tiles_9+6
    sta.b A1T5L
    lda.w enemy_tiles_9+12
    sta.b A1T6L
    lda.w enemy_tiles_9+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L11
.L10:
    brl EnemyTilesSendThirdHeld
.L11:
    dex
    beq .L10
    lda.w #$6C40
    sta.w VMADDL
    lda.w enemy_tiles_9+16
    sta.b A1T4L
    lda.w enemy_tiles_9+18
    sta.b A1T5L
    lda.w enemy_tiles_9+24
    sta.b A1T6L
    lda.w enemy_tiles_9+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6D40
    sta.w VMADDL
    lda.w enemy_tiles_9+20
    sta.b A1T4L
    lda.w enemy_tiles_9+22
    sta.b A1T5L
    lda.w enemy_tiles_9+28
    sta.b A1T6L
    lda.w enemy_tiles_9+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN

; @routine C1:A7B6 EnemyTilesSendThirdHeld
; WHAT IT DOES: Sends the tiles of what the third enemy holds, or of the effect
; it is under, to video memory.
; HOW: As EnemyTilesSendSecondHeld: pieces at $EA84, addresses at $0E00, place
; $7200; the fifth pair is asked for at $EA8D.
; WAITS: no.
; Entry: channels 4 to 7 set up. Exit: nothing.
    %at($C1A7B6, $C1A7B6)
EnemyTilesSendThirdHeld:
    lda.l third_enemy_held_pieces
    tax
    bne .L1
    brl .L9
.L1:
    lda.w #$7200
    sta.w VMADDL
    lda.w enemy_held_tiles_3
    sta.b A1T4L
    lda.w enemy_held_tiles_3+2
    sta.b A1T5L
    lda.w enemy_held_tiles_3+8
    sta.b A1T6L
    lda.w enemy_held_tiles_3+10
    sta.b A1T7L
    lda.w #$207E
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7300
    sta.w VMADDL
    lda.w enemy_held_tiles_3+4
    sta.b A1T4L
    lda.w enemy_held_tiles_3+6
    sta.b A1T5L
    lda.w enemy_held_tiles_3+12
    sta.b A1T6L
    lda.w enemy_held_tiles_3+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L3
.L2:
    brl .L9
.L3:
    dex
    beq .L2
    lda.w #$7240
    sta.w VMADDL
    lda.w enemy_held_tiles_3+16
    sta.b A1T4L
    lda.w enemy_held_tiles_3+18
    sta.b A1T5L
    lda.w enemy_held_tiles_3+24
    sta.b A1T6L
    lda.w enemy_held_tiles_3+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7340
    sta.w VMADDL
    lda.w enemy_held_tiles_3+20
    sta.b A1T4L
    lda.w enemy_held_tiles_3+22
    sta.b A1T5L
    lda.w enemy_held_tiles_3+28
    sta.b A1T6L
    lda.w enemy_held_tiles_3+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L5
.L4:
    brl .L9
.L5:
    dex
    beq .L4
    lda.w #$7280
    sta.w VMADDL
    lda.w enemy_held_tiles_3+32
    sta.b A1T4L
    lda.w enemy_held_tiles_3+34
    sta.b A1T5L
    lda.w enemy_held_tiles_3+40
    sta.b A1T6L
    lda.w enemy_held_tiles_3+42
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7380
    sta.w VMADDL
    lda.w enemy_held_tiles_3+36
    sta.b A1T4L
    lda.w enemy_held_tiles_3+38
    sta.b A1T5L
    lda.w enemy_held_tiles_3+44
    sta.b A1T6L
    lda.w enemy_held_tiles_3+46
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L7
.L6:
    brl .L9
.L7:
    dex
    beq .L6
    lda.w #$72C0
    sta.w VMADDL
    lda.w enemy_held_tiles_3+48
    sta.b A1T4L
    lda.w enemy_held_tiles_3+50
    sta.b A1T5L
    lda.w enemy_held_tiles_3+56
    sta.b A1T6L
    lda.w enemy_held_tiles_3+58
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$73C0
    sta.w VMADDL
    lda.w enemy_held_tiles_3+52
    sta.b A1T4L
    lda.w enemy_held_tiles_3+54
    sta.b A1T5L
    lda.w enemy_held_tiles_3+60
    sta.b A1T6L
    lda.w enemy_held_tiles_3+62
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    beq .L9
    dex
    beq .L9
.L8:
    lda.w #$7400
    sta.w VMADDL
    lda.w enemy_held_tiles_3+64
    sta.b A1T4L
    lda.w enemy_held_tiles_3+66
    sta.b A1T5L
    lda.w enemy_held_tiles_3+72
    sta.b A1T6L
    lda.w enemy_held_tiles_3+74
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7500
    sta.w VMADDL
    lda.w enemy_held_tiles_3+68
    sta.b A1T4L
    lda.w enemy_held_tiles_3+70
    sta.b A1T5L
    lda.w enemy_held_tiles_3+76
    sta.b A1T6L
    lda.w enemy_held_tiles_3+78
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L9:
    lda.l third_enemy_held_last_block
    tax
    beq .L10
    and.w #$FF00
    sta.l third_enemy_held_last_block
    ldx.b #$04
    brl .L8
.L10:
    pld
    rtl

; @routine C1:A991 EnemyTilesSendSmallFirst
; WHAT IT DOES: Sends the new pictures of the first three enemies to video memory
; when the enemies are small, up to four pieces each.
; HOW: Their records are at $E600, $E800 and $EA00. Each enemy has eight tiles in
; each of two rows, from $6400, $6480 and $6600 on.
; WAITS: no.
; Entry: channels 4 to 7 set up. Exit: nothing.
    %at($C1A991, $C1A991)
EnemyTilesSendSmallFirst:
    lda.l first_enemy_body_pieces
    tax
    bne .L1
    brl .L2
.L1:
    lda.w #$6400
    sta.w VMADDL
    lda.w enemy_tiles_1
    sta.b A1T4L
    lda.w enemy_tiles_1+2
    sta.b A1T5L
    lda.w enemy_tiles_1+8
    sta.b A1T6L
    lda.w enemy_tiles_1+10
    sta.b A1T7L
    lda.l first_enemy_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6500
    sta.w VMADDL
    lda.w enemy_tiles_1+4
    sta.b A1T4L
    lda.w enemy_tiles_1+6
    sta.b A1T5L
    lda.w enemy_tiles_1+12
    sta.b A1T6L
    lda.w enemy_tiles_1+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    beq .L2
    dex
    beq .L2
    lda.w #$6440
    sta.w VMADDL
    lda.w enemy_tiles_1+16
    sta.b A1T4L
    lda.w enemy_tiles_1+18
    sta.b A1T5L
    lda.w enemy_tiles_1+24
    sta.b A1T6L
    lda.w enemy_tiles_1+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6540
    sta.w VMADDL
    lda.w enemy_tiles_1+20
    sta.b A1T4L
    lda.w enemy_tiles_1+22
    sta.b A1T5L
    lda.w enemy_tiles_1+28
    sta.b A1T6L
    lda.w enemy_tiles_1+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L2:
    lda.l second_enemy_body_pieces
    tax
    bne .L3
    brl .L4
.L3:
    lda.w #$6480
    sta.w VMADDL
    lda.w enemy_tiles_2
    sta.b A1T4L
    lda.w enemy_tiles_2+2
    sta.b A1T5L
    lda.w enemy_tiles_2+8
    sta.b A1T6L
    lda.w enemy_tiles_2+10
    sta.b A1T7L
    lda.l second_enemy_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6580
    sta.w VMADDL
    lda.w enemy_tiles_2+4
    sta.b A1T4L
    lda.w enemy_tiles_2+6
    sta.b A1T5L
    lda.w enemy_tiles_2+12
    sta.b A1T6L
    lda.w enemy_tiles_2+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    beq .L4
    dex
    beq .L4
    lda.w #$64C0
    sta.w VMADDL
    lda.w enemy_tiles_2+16
    sta.b A1T4L
    lda.w enemy_tiles_2+18
    sta.b A1T5L
    lda.w enemy_tiles_2+24
    sta.b A1T6L
    lda.w enemy_tiles_2+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$65C0
    sta.w VMADDL
    lda.w enemy_tiles_2+20
    sta.b A1T4L
    lda.w enemy_tiles_2+22
    sta.b A1T5L
    lda.w enemy_tiles_2+28
    sta.b A1T6L
    lda.w enemy_tiles_2+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L4:
    lda.l third_enemy_body_pieces
    tax
    bne .L5
    brl .L6
.L5:
    lda.w #$6600
    sta.w VMADDL
    lda.w enemy_tiles_3
    sta.b A1T4L
    lda.w enemy_tiles_3+2
    sta.b A1T5L
    lda.w enemy_tiles_3+8
    sta.b A1T6L
    lda.w enemy_tiles_3+10
    sta.b A1T7L
    lda.l third_enemy_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6700
    sta.w VMADDL
    lda.w enemy_tiles_3+4
    sta.b A1T4L
    lda.w enemy_tiles_3+6
    sta.b A1T5L
    lda.w enemy_tiles_3+12
    sta.b A1T6L
    lda.w enemy_tiles_3+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    beq .L6
    dex
    beq .L6
    lda.w #$6640
    sta.w VMADDL
    lda.w enemy_tiles_3+16
    sta.b A1T4L
    lda.w enemy_tiles_3+18
    sta.b A1T5L
    lda.w enemy_tiles_3+24
    sta.b A1T6L
    lda.w enemy_tiles_3+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6740
    sta.w VMADDL
    lda.w enemy_tiles_3+20
    sta.b A1T4L
    lda.w enemy_tiles_3+22
    sta.b A1T5L
    lda.w enemy_tiles_3+28
    sta.b A1T6L
    lda.w enemy_tiles_3+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L6:
    pld
    rtl

; @routine C1:ABC7 EnemyTilesSendSmallMiddle
; WHAT IT DOES: Sends the new pictures of the fourth to the sixth enemy to video
; memory when the enemies are small, up to four pieces each.
; HOW: As EnemyTilesSendSmallFirst, with the records at $EC00, $EE00 and $F000 and
; the places $6680, $6800 and $6880.
; WAITS: no.
; Entry: channels 4 to 7 set up. Exit: nothing.
    %at($C1ABC7, $C1ABC7)
EnemyTilesSendSmallMiddle:
    lda.l fourth_enemy_body_pieces
    tax
    bne .L1
    brl .L2
.L1:
    lda.w #$6680
    sta.w VMADDL
    lda.w enemy_tiles_4
    sta.b A1T4L
    lda.w enemy_tiles_4+2
    sta.b A1T5L
    lda.w enemy_tiles_4+8
    sta.b A1T6L
    lda.w enemy_tiles_4+10
    sta.b A1T7L
    lda.l fourth_enemy_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6780
    sta.w VMADDL
    lda.w enemy_tiles_4+4
    sta.b A1T4L
    lda.w enemy_tiles_4+6
    sta.b A1T5L
    lda.w enemy_tiles_4+12
    sta.b A1T6L
    lda.w enemy_tiles_4+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    beq .L2
    dex
    beq .L2
    lda.w #$66C0
    sta.w VMADDL
    lda.w enemy_tiles_4+16
    sta.b A1T4L
    lda.w enemy_tiles_4+18
    sta.b A1T5L
    lda.w enemy_tiles_4+24
    sta.b A1T6L
    lda.w enemy_tiles_4+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$67C0
    sta.w VMADDL
    lda.w enemy_tiles_4+20
    sta.b A1T4L
    lda.w enemy_tiles_4+22
    sta.b A1T5L
    lda.w enemy_tiles_4+28
    sta.b A1T6L
    lda.w enemy_tiles_4+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L2:
    lda.l fifth_enemy_body_pieces
    tax
    bne .L3
    brl .L4
.L3:
    lda.w #$6800
    sta.w VMADDL
    lda.w enemy_tiles_5
    sta.b A1T4L
    lda.w enemy_tiles_5+2
    sta.b A1T5L
    lda.w enemy_tiles_5+8
    sta.b A1T6L
    lda.w enemy_tiles_5+10
    sta.b A1T7L
    lda.l fifth_enemy_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6900
    sta.w VMADDL
    lda.w enemy_tiles_5+4
    sta.b A1T4L
    lda.w enemy_tiles_5+6
    sta.b A1T5L
    lda.w enemy_tiles_5+12
    sta.b A1T6L
    lda.w enemy_tiles_5+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    beq .L4
    dex
    beq .L4
    lda.w #$6840
    sta.w VMADDL
    lda.w enemy_tiles_5+16
    sta.b A1T4L
    lda.w enemy_tiles_5+18
    sta.b A1T5L
    lda.w enemy_tiles_5+24
    sta.b A1T6L
    lda.w enemy_tiles_5+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6940
    sta.w VMADDL
    lda.w enemy_tiles_5+20
    sta.b A1T4L
    lda.w enemy_tiles_5+22
    sta.b A1T5L
    lda.w enemy_tiles_5+28
    sta.b A1T6L
    lda.w enemy_tiles_5+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L4:
    lda.l sixth_enemy_body_pieces
    tax
    bne .L5
    brl .L6
.L5:
    lda.w #$6880
    sta.w VMADDL
    lda.w enemy_tiles_6_or_haze_head
    sta.b A1T4L
    lda.w enemy_tiles_6_or_haze_head+2
    sta.b A1T5L
    lda.w haze_lines
    sta.b A1T6L
    lda.w haze_lines+2
    sta.b A1T7L
    lda.l sixth_enemy_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6980
    sta.w VMADDL
    lda.w enemy_tiles_6_or_haze_head+4
    sta.b A1T4L
    lda.w enemy_tiles_6_or_haze_head+6
    sta.b A1T5L
    lda.w haze_lines+4
    sta.b A1T6L
    lda.w haze_lines+6
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    beq .L6
    dex
    beq .L6
    lda.w #$68C0
    sta.w VMADDL
    lda.w haze_lines+8
    sta.b A1T4L
    lda.w haze_lines+10
    sta.b A1T5L
    lda.w haze_lines+16
    sta.b A1T6L
    lda.w haze_lines+18
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$69C0
    sta.w VMADDL
    lda.w haze_lines+12
    sta.b A1T4L
    lda.w haze_lines+14
    sta.b A1T5L
    lda.w haze_lines+20
    sta.b A1T6L
    lda.w haze_lines+22
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L6:
    pld
    rtl

; @routine C1:ADFD EnemyTilesSendSmallLast
; WHAT IT DOES: Sends the new pictures of the seventh to the ninth enemy to video
; memory when the enemies are small, up to four pieces each.
; HOW: As EnemyTilesSendSmallFirst, with the records at $F200, $F400 and $F600 and
; the places $6A00, $6A80 and $6C00.
; WAITS: no.
; Entry: channels 4 to 7 set up. Exit: nothing.
    %at($C1ADFD, $C1ADFD)
EnemyTilesSendSmallLast:
    lda.l seventh_enemy_body_pieces
    tax
    bne .L1
    brl .L2
.L1:
    lda.w #$6A00
    sta.w VMADDL
    lda.w enemy_tiles_7
    sta.b A1T4L
    lda.w enemy_tiles_7+2
    sta.b A1T5L
    lda.w enemy_tiles_7+8
    sta.b A1T6L
    lda.w enemy_tiles_7+10
    sta.b A1T7L
    lda.l seventh_enemy_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6B00
    sta.w VMADDL
    lda.w enemy_tiles_7+4
    sta.b A1T4L
    lda.w enemy_tiles_7+6
    sta.b A1T5L
    lda.w enemy_tiles_7+12
    sta.b A1T6L
    lda.w enemy_tiles_7+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    beq .L2
    dex
    beq .L2
    lda.w #$6A40
    sta.w VMADDL
    lda.w enemy_tiles_7+16
    sta.b A1T4L
    lda.w enemy_tiles_7+18
    sta.b A1T5L
    lda.w enemy_tiles_7+24
    sta.b A1T6L
    lda.w enemy_tiles_7+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6B40
    sta.w VMADDL
    lda.w enemy_tiles_7+20
    sta.b A1T4L
    lda.w enemy_tiles_7+22
    sta.b A1T5L
    lda.w enemy_tiles_7+28
    sta.b A1T6L
    lda.w enemy_tiles_7+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L2:
    lda.l eighth_enemy_body_pieces
    tax
    bne .L3
    brl .L4
.L3:
    lda.w #$6A80
    sta.w VMADDL
    lda.w enemy_tiles_8
    sta.b A1T4L
    lda.w enemy_tiles_8+2
    sta.b A1T5L
    lda.w enemy_tiles_8+8
    sta.b A1T6L
    lda.w enemy_tiles_8+10
    sta.b A1T7L
    lda.l eighth_enemy_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6B80
    sta.w VMADDL
    lda.w enemy_tiles_8+4
    sta.b A1T4L
    lda.w enemy_tiles_8+6
    sta.b A1T5L
    lda.w enemy_tiles_8+12
    sta.b A1T6L
    lda.w enemy_tiles_8+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    beq .L4
    dex
    beq .L4
    lda.w #$6AC0
    sta.w VMADDL
    lda.w enemy_tiles_8+16
    sta.b A1T4L
    lda.w enemy_tiles_8+18
    sta.b A1T5L
    lda.w enemy_tiles_8+24
    sta.b A1T6L
    lda.w enemy_tiles_8+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6BC0
    sta.w VMADDL
    lda.w enemy_tiles_8+20
    sta.b A1T4L
    lda.w enemy_tiles_8+22
    sta.b A1T5L
    lda.w enemy_tiles_8+28
    sta.b A1T6L
    lda.w enemy_tiles_8+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L4:
    lda.l ninth_enemy_body_pieces
    tax
    bne .L5
    brl .L6
.L5:
    lda.w #$6C00
    sta.w VMADDL
    lda.w enemy_tiles_9
    sta.b A1T4L
    lda.w enemy_tiles_9+2
    sta.b A1T5L
    lda.w enemy_tiles_9+8
    sta.b A1T6L
    lda.w enemy_tiles_9+10
    sta.b A1T7L
    lda.l ninth_enemy_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6D00
    sta.w VMADDL
    lda.w enemy_tiles_9+4
    sta.b A1T4L
    lda.w enemy_tiles_9+6
    sta.b A1T5L
    lda.w enemy_tiles_9+12
    sta.b A1T6L
    lda.w enemy_tiles_9+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    beq .L6
    dex
    beq .L6
    lda.w #$6C40
    sta.w VMADDL
    lda.w enemy_tiles_9+16
    sta.b A1T4L
    lda.w enemy_tiles_9+18
    sta.b A1T5L
    lda.w enemy_tiles_9+24
    sta.b A1T6L
    lda.w enemy_tiles_9+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6D40
    sta.w VMADDL
    lda.w enemy_tiles_9+20
    sta.b A1T4L
    lda.w enemy_tiles_9+22
    sta.b A1T5L
    lda.w enemy_tiles_9+28
    sta.b A1T6L
    lda.w enemy_tiles_9+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L6:
    pld
    rtl
