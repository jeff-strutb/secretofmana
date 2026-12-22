; Sending the tiles of the actors' pictures to video memory in the vertical blank.
; 
; Not every actor has its turn in every blank: $56 counts five frames, three for an enemy each, one for the three
; heroes' bodies and what the first holds, one for what the other two hold.
; 
; A picture is made of pieces of 16 by 16 dots, and two pieces make a block: 16 bytes of its list, the addresses of
; eight tiles, four for the upper row (words 0, 1, 4, 5) and four for the lower ($100 words further on in video
; memory). Channels 4 to 7 carry a tile each and are started together.

; @routine C1:950D ScreenSendObjectTiles
; WHAT IT DOES: Sends new tiles to video memory for the actors whose turn it is in this vertical blank.
; HOW: Gets channels 4 to 7 ready for words to the video memory port, then jumps by the count of frames in $56.
; There are three tables: one while $ED is 0, one while a boss is in play (bit 7 of $5C), whose body bank C2
; draws, and one for a fight without one.
; WAITS: no; it must be called in the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C1950D, $C1950D)
ScreenSendObjectTiles:
    rep #$20
    sep #$10
    phd
    lda.w #$4300
    tcd
    ldx.b #$00
    stx.b DAS4H
    stx.b DAS5H
    stx.b DAS6H
    stx.b DAS7H
    lda.w #$1801
    sta.b DMAP4
    sta.b DMAP5
    sta.b DMAP6
    sta.b DMAP7
    ldx.b #$80
    stx.w VMAIN
    lda.w frame_turn
    asl a
    tax
    ldy.w map_has_fights
    bne .L1
    jmp.w (ScreenSendTilesPeaceTable,x)
.L1:
    ldy.w boss_flags
    bpl .L2
    jmp.w (ScreenSendTilesBossTable,x)
.L2:
    jmp.w (ScreenSendTilesFightTable,x)

; @routine C1:9566 ScreenSendBossFirst
; WHAT IT DOES: The first enemy record's turn while a boss is in play.
; HOW: ScreenSendBossRecord with its offset.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19566, $C19566)
ScreenSendBossFirst:
    rep #$10
    ldx.w #$0600
    bra ScreenSendBossRecord

; @routine C1:956D ScreenSendBossSecond
; WHAT IT DOES: The second enemy record's turn while a boss is in play.
; HOW: ScreenSendBossRecord with its offset.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1956D, $C1956D)
ScreenSendBossSecond:
    rep #$10
    ldx.w #$0800
    bra ScreenSendBossRecord

; @routine C1:9574 ScreenSendBossThird
; WHAT IT DOES: The third enemy record's turn while a boss is in play.
; HOW: ScreenSendBossRecord with its offset.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19574, $C19574)
ScreenSendBossThird:
    rep #$10
    ldx.w #$0A00

; @routine C1:9579 ScreenSendBossRecord
; WHAT IT DOES: Shares a blank between a boss's own pictures and the effect one of its records is under.
; HOW: Without an effect ($E060 is 0) only what bank C2 has to send goes out. An effect with bit 7 set, a spell, has
; its tiles sent. One below $80 does so only when $E061 asks for it, which is cleared, and then bank C2's
; pictures go first.
; WAITS: no.
; Entry: x the record, $0600, $0800 or $0A00. Exit: nothing.
    %at($C19579, $C19579)
ScreenSendBossRecord:
    sep #$20
    lda.l object_effect,x
    beq .L4
    bmi .L1
    lda.l object_missiles_fly,x
    beq .L4
    lda.b #$00
    sta.l object_missiles_fly,x
    phx
    jsl ActorDoorBlank
    plx
.L1:
    cpx.w #$0600
    beq .L3
    cpx.w #$0800
    beq .L2
    rep #$20
    sep #$10
    brl EnemyTilesSendThirdHeld
.L2:
    rep #$20
    sep #$10
    brl EnemyTilesSendSecondHeld
.L3:
    rep #$20
    sep #$10
    brl ScreenSendEnemyFirstHeld
.L4:
    pld
    rep #$30
    jsl ActorDoorBlank
    rtl

; @routine C1:95BC ScreenSendHeroBodies
; WHAT IT DOES: The fourth frame's turn: the bodies of the three heroes and what the first one holds.
; HOW: A body has at most two blocks, from the list at $0C00 to $7C00 in video memory; what is held has up to five,
; from the list at $0C60 to $7440. The fifth can be asked for alone in $E08D.
; WAITS: no; it must be called in the vertical blank.
; Entry: channels 4 to 7 made ready. Exit: nothing.
    %at($C195BC, $C195BC)
ScreenSendHeroBodies:
    lda.l object_body_pieces
    tax
    bne .L1
    brl .L2
.L1:
    lda.w #$7C00
    sta.w VMADDL
    lda.w hero_body_tile_lists
    sta.b A1T4L
    lda.w hero_body_tile_lists+2
    sta.b A1T5L
    lda.w hero_body_tile_lists+8
    sta.b A1T6L
    lda.w hero_body_tile_lists+10
    sta.b A1T7L
    lda.l object_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7D00
    sta.w VMADDL
    lda.w hero_body_tile_lists+4
    sta.b A1T4L
    lda.w hero_body_tile_lists+6
    sta.b A1T5L
    lda.w hero_body_tile_lists+12
    sta.b A1T6L
    lda.w hero_body_tile_lists+14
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
    lda.w #$7C40
    sta.w VMADDL
    lda.w hero_body_tile_lists+16
    sta.b A1T4L
    lda.w hero_body_tile_lists+18
    sta.b A1T5L
    lda.w hero_body_tile_lists+24
    sta.b A1T6L
    lda.w hero_body_tile_lists+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7D40
    sta.w VMADDL
    lda.w hero_body_tile_lists+20
    sta.b A1T4L
    lda.w hero_body_tile_lists+22
    sta.b A1T5L
    lda.w hero_body_tile_lists+28
    sta.b A1T6L
    lda.w hero_body_tile_lists+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L2:
    lda.l girl_body_pieces
    tax
    bne .L3
    brl .L4
.L3:
    lda.w #$7C80
    sta.w VMADDL
    lda.w hero_body_tile_lists+32
    sta.b A1T4L
    lda.w hero_body_tile_lists+34
    sta.b A1T5L
    lda.w hero_body_tile_lists+40
    sta.b A1T6L
    lda.w hero_body_tile_lists+42
    sta.b A1T7L
    lda.l girl_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7D80
    sta.w VMADDL
    lda.w hero_body_tile_lists+36
    sta.b A1T4L
    lda.w hero_body_tile_lists+38
    sta.b A1T5L
    lda.w hero_body_tile_lists+44
    sta.b A1T6L
    lda.w hero_body_tile_lists+46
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
    lda.w #$7CC0
    sta.w VMADDL
    lda.w hero_body_tile_lists+48
    sta.b A1T4L
    lda.w hero_body_tile_lists+50
    sta.b A1T5L
    lda.w hero_body_tile_lists+56
    sta.b A1T6L
    lda.w hero_body_tile_lists+58
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7DC0
    sta.w VMADDL
    lda.w hero_body_tile_lists+52
    sta.b A1T4L
    lda.w hero_body_tile_lists+54
    sta.b A1T5L
    lda.w hero_body_tile_lists+60
    sta.b A1T6L
    lda.w hero_body_tile_lists+62
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L4:
    lda.l sprite_child_body_pieces
    tax
    bne .L5
    brl .L6
.L5:
    lda.w #$7E00
    sta.w VMADDL
    lda.w ground_sines_low
    sta.b A1T4L
    lda.w ground_sines_low+2
    sta.b A1T5L
    lda.w ground_sines_low+8
    sta.b A1T6L
    lda.w ground_sines_low+10
    sta.b A1T7L
    lda.l sprite_child_body_tile_bank
    and.w #$00FF
    ora.w #$2000
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7F00
    sta.w VMADDL
    lda.w ground_sines_low+4
    sta.b A1T4L
    lda.w ground_sines_low+6
    sta.b A1T5L
    lda.w ground_sines_low+12
    sta.b A1T6L
    lda.w ground_sines_low+14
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
    lda.w #$7E40
    sta.w VMADDL
    lda.w ground_sines_low+16
    sta.b A1T4L
    lda.w ground_sines_low+18
    sta.b A1T5L
    lda.w ground_sines_low+24
    sta.b A1T6L
    lda.w ground_sines_low+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7F40
    sta.w VMADDL
    lda.w ground_sines_low+20
    sta.b A1T4L
    lda.w ground_sines_low+22
    sta.b A1T5L
    lda.w ground_sines_low+28
    sta.b A1T6L
    lda.w ground_sines_low+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L6:
    lda.l object_held_pieces
    tax
    bne .L7
    brl .L15
.L7:
    lda.w #$7440
    sta.w VMADDL
    lda.w hero_held_tile_lists
    sta.b A1T4L
    lda.w hero_held_tile_lists+2
    sta.b A1T5L
    lda.w hero_held_tile_lists+8
    sta.b A1T6L
    lda.w hero_held_tile_lists+10
    sta.b A1T7L
    lda.w #$207E
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7540
    sta.w VMADDL
    lda.w hero_held_tile_lists+4
    sta.b A1T4L
    lda.w hero_held_tile_lists+6
    sta.b A1T5L
    lda.w hero_held_tile_lists+12
    sta.b A1T6L
    lda.w hero_held_tile_lists+14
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
    brl .L15
.L9:
    dex
    beq .L8
    lda.w #$7480
    sta.w VMADDL
    lda.w hero_held_tile_lists+16
    sta.b A1T4L
    lda.w hero_held_tile_lists+18
    sta.b A1T5L
    lda.w hero_held_tile_lists+24
    sta.b A1T6L
    lda.w hero_held_tile_lists+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7580
    sta.w VMADDL
    lda.w hero_held_tile_lists+20
    sta.b A1T4L
    lda.w hero_held_tile_lists+22
    sta.b A1T5L
    lda.w hero_held_tile_lists+28
    sta.b A1T6L
    lda.w hero_held_tile_lists+30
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
    brl .L15
.L11:
    dex
    beq .L10
    lda.w #$74C0
    sta.w VMADDL
    lda.w ground_sines_negated_low
    sta.b A1T4L
    lda.w ground_sines_negated_low+2
    sta.b A1T5L
    lda.w ground_sines_negated_low+8
    sta.b A1T6L
    lda.w ground_sines_negated_low+10
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$75C0
    sta.w VMADDL
    lda.w ground_sines_negated_low+4
    sta.b A1T4L
    lda.w ground_sines_negated_low+6
    sta.b A1T5L
    lda.w ground_sines_negated_low+12
    sta.b A1T6L
    lda.w ground_sines_negated_low+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L13
.L12:
    brl .L15
.L13:
    dex
    beq .L12
    lda.w #$7600
    sta.w VMADDL
    lda.w ground_sines_negated_low+16
    sta.b A1T4L
    lda.w ground_sines_negated_low+18
    sta.b A1T5L
    lda.w ground_sines_negated_low+24
    sta.b A1T6L
    lda.w ground_sines_negated_low+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7700
    sta.w VMADDL
    lda.w ground_sines_negated_low+20
    sta.b A1T4L
    lda.w ground_sines_negated_low+22
    sta.b A1T5L
    lda.w ground_sines_negated_low+28
    sta.b A1T6L
    lda.w ground_sines_negated_low+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    beq .L15
    dex
    beq .L15
.L14:
    lda.w #$7640
    sta.w VMADDL
    lda.w ground_sines_negated_low+32
    sta.b A1T4L
    lda.w ground_sines_negated_low+34
    sta.b A1T5L
    lda.w ground_sines_negated_low+40
    sta.b A1T6L
    lda.w ground_sines_negated_low+42
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7740
    sta.w VMADDL
    lda.w ground_sines_negated_low+36
    sta.b A1T4L
    lda.w ground_sines_negated_low+38
    sta.b A1T5L
    lda.w ground_sines_negated_low+44
    sta.b A1T6L
    lda.w ground_sines_negated_low+46
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L15:
    lda.l object_held_last_block
    tax
    beq .L16
    and.w #$FF00
    sta.l object_held_last_block
    ldx.b #$04
    brl .L14
.L16:
    pld
    rtl

; @routine C1:99CB ScreenSendHeroHeld
; WHAT IT DOES: The fifth frame's turn: what the second and the third hero hold.
; HOW: Up to five blocks each, from the lists at $0CB0 and $0D00 to $7680 and $78C0 in video memory. The fifth can
; be asked for alone in $E28D and $E48D.
; WAITS: no; it must be called in the vertical blank.
; Entry: channels 4 to 7 made ready. Exit: nothing.
    %at($C199CB, $C199CB)
ScreenSendHeroHeld:
    lda.l girl_held_pieces
    tax
    bne .L1
    brl .L9
.L1:
    lda.w #$7680
    sta.w VMADDL
    lda.w ground_sines_negated_low+48
    sta.b A1T4L
    lda.w ground_sines_negated_low+50
    sta.b A1T5L
    lda.w ground_sines_negated_low+56
    sta.b A1T6L
    lda.w ground_sines_negated_low+58
    sta.b A1T7L
    lda.w #$207E
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7780
    sta.w VMADDL
    lda.w ground_sines_negated_low+52
    sta.b A1T4L
    lda.w ground_sines_negated_low+54
    sta.b A1T5L
    lda.w ground_sines_negated_low+60
    sta.b A1T6L
    lda.w ground_sines_negated_low+62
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
    lda.w #$76C0
    sta.w VMADDL
    lda.w ground_rows_low
    sta.b A1T4L
    lda.w ground_rows_low+2
    sta.b A1T5L
    lda.w ground_rows_low+8
    sta.b A1T6L
    lda.w ground_rows_low+10
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$77C0
    sta.w VMADDL
    lda.w ground_rows_low+4
    sta.b A1T4L
    lda.w ground_rows_low+6
    sta.b A1T5L
    lda.w ground_rows_low+12
    sta.b A1T6L
    lda.w ground_rows_low+14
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
    lda.w #$7800
    sta.w VMADDL
    lda.w ground_rows_low+16
    sta.b A1T4L
    lda.w ground_rows_low+18
    sta.b A1T5L
    lda.w ground_rows_low+24
    sta.b A1T6L
    lda.w ground_rows_low+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7900
    sta.w VMADDL
    lda.w ground_rows_low+20
    sta.b A1T4L
    lda.w ground_rows_low+22
    sta.b A1T5L
    lda.w ground_rows_low+28
    sta.b A1T6L
    lda.w ground_rows_low+30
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
    lda.w #$7840
    sta.w VMADDL
    lda.w ground_rows_low+32
    sta.b A1T4L
    lda.w ground_rows_low+34
    sta.b A1T5L
    lda.w ground_rows_low+40
    sta.b A1T6L
    lda.w ground_rows_low+42
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7940
    sta.w VMADDL
    lda.w ground_rows_low+36
    sta.b A1T4L
    lda.w ground_rows_low+38
    sta.b A1T5L
    lda.w ground_rows_low+44
    sta.b A1T6L
    lda.w ground_rows_low+46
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
    lda.w #$7880
    sta.w VMADDL
    lda.w ground_rows_low+48
    sta.b A1T4L
    lda.w ground_rows_low+50
    sta.b A1T5L
    lda.w ground_rows_low+56
    sta.b A1T6L
    lda.w ground_rows_low+58
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7980
    sta.w VMADDL
    lda.w ground_rows_low+52
    sta.b A1T4L
    lda.w ground_rows_low+54
    sta.b A1T5L
    lda.w ground_rows_low+60
    sta.b A1T6L
    lda.w ground_rows_low+62
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L9:
    lda.l girl_held_last_block
    tax
    beq .L10
    and.w #$FF00
    sta.l girl_held_last_block
    ldx.b #$04
    brl .L8
.L10:
    lda.l sprite_child_held_pieces
    tax
    bne .L11
    brl .L19
.L11:
    lda.w #$78C0
    sta.w VMADDL
    lda.w ground_cosines_low_second
    sta.b A1T4L
    lda.w ground_cosines_low_second+2
    sta.b A1T5L
    lda.w ground_cosines_low_second+8
    sta.b A1T6L
    lda.w ground_cosines_low_second+10
    sta.b A1T7L
    lda.w #$207E
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$79C0
    sta.w VMADDL
    lda.w ground_cosines_low_second+4
    sta.b A1T4L
    lda.w ground_cosines_low_second+6
    sta.b A1T5L
    lda.w ground_cosines_low_second+12
    sta.b A1T6L
    lda.w ground_cosines_low_second+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L13
.L12:
    brl .L19
.L13:
    dex
    beq .L12
    lda.w #$7A00
    sta.w VMADDL
    lda.w ground_cosines_low_second+16
    sta.b A1T4L
    lda.w ground_cosines_low_second+18
    sta.b A1T5L
    lda.w ground_cosines_low_second+24
    sta.b A1T6L
    lda.w ground_cosines_low_second+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7B00
    sta.w VMADDL
    lda.w ground_cosines_low_second+20
    sta.b A1T4L
    lda.w ground_cosines_low_second+22
    sta.b A1T5L
    lda.w ground_cosines_low_second+28
    sta.b A1T6L
    lda.w ground_cosines_low_second+30
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L15
.L14:
    brl .L19
.L15:
    dex
    beq .L14
    lda.w #$7A40
    sta.w VMADDL
    lda.w ground_cosines_low_second+32
    sta.b A1T4L
    lda.w ground_cosines_low_second+34
    sta.b A1T5L
    lda.w ground_cosines_low_second+40
    sta.b A1T6L
    lda.w ground_cosines_low_second+42
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7B40
    sta.w VMADDL
    lda.w ground_cosines_low_second+36
    sta.b A1T4L
    lda.w ground_cosines_low_second+38
    sta.b A1T5L
    lda.w ground_cosines_low_second+44
    sta.b A1T6L
    lda.w ground_cosines_low_second+46
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    bne .L17
.L16:
    brl .L19
.L17:
    dex
    beq .L16
    lda.w #$7A80
    sta.w VMADDL
    lda.w ground_cosines_low_second+48
    sta.b A1T4L
    lda.w ground_cosines_low_second+50
    sta.b A1T5L
    lda.w ground_cosines_low_second+56
    sta.b A1T6L
    lda.w ground_cosines_low_second+58
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7B80
    sta.w VMADDL
    lda.w ground_cosines_low_second+52
    sta.b A1T4L
    lda.w ground_cosines_low_second+54
    sta.b A1T5L
    lda.w ground_cosines_low_second+60
    sta.b A1T6L
    lda.w ground_cosines_low_second+62
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    dex
    beq .L19
    dex
    beq .L19
.L18:
    lda.w #$7AC0
    sta.w VMADDL
    lda.w ground_sines_low_second
    sta.b A1T4L
    lda.w ground_sines_low_second+2
    sta.b A1T5L
    lda.w ground_sines_low_second+8
    sta.b A1T6L
    lda.w ground_sines_low_second+10
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$7BC0
    sta.w VMADDL
    lda.w ground_sines_low_second+4
    sta.b A1T4L
    lda.w ground_sines_low_second+6
    sta.b A1T5L
    lda.w ground_sines_low_second+12
    sta.b A1T6L
    lda.w ground_sines_low_second+14
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L19:
    lda.l sprite_child_held_last_block
    tax
    beq .L20
    and.w #$FF00
    sta.l sprite_child_held_last_block
    ldx.b #$04
    brl .L18
.L20:
    pld
    rtl

; @routine C1:9D7F ScreenSendEnemyFirst
; WHAT IT DOES: The first frame's turn in a fight: the first enemy, its body and what it holds.
; HOW: An enemy's body has up to six blocks, from the list at $0E60 to $6400 in video memory. ScreenSendEnemyFirstHeld
; does the rest.
; WAITS: no; it must be called in the vertical blank.
; Entry: channels 4 to 7 made ready. Exit: nothing.
    %at($C19D7F, $C19D7F)
ScreenSendEnemyFirst:
    lda.l first_enemy_body_pieces
    tax
    bne .L1
    brl ScreenSendEnemyFirstHeld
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
    bne .L3
.L2:
    brl ScreenSendEnemyFirstHeld
.L3:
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
    dex
    bne .L5
.L4:
    brl ScreenSendEnemyFirstHeld
.L5:
    dex
    beq .L4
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
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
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
    bne .L7
.L6:
    brl ScreenSendEnemyFirstHeld
.L7:
    dex
    beq .L6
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
    dex
    bne .L9
.L8:
    brl ScreenSendEnemyFirstHeld
.L9:
    dex
    beq .L8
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
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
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
    bne .L11
.L10:
    brl ScreenSendEnemyFirstHeld
.L11:
    dex
    beq .L10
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

; @routine C1:9FAA ScreenSendEnemyFirstHeld
; WHAT IT DOES: Sends what the first enemy holds, or the picture of the effect it is under.
; HOW: Up to five blocks from the list at $0D60 to $6C80 in video memory. The fifth can be asked for alone in $E68D.
; WAITS: no; it must be called in the vertical blank.
; Entry: channels 4 to 7 made ready. Exit: nothing.
    %at($C19FAA, $C19FAA)
ScreenSendEnemyFirstHeld:
    lda.l first_enemy_held_pieces
    tax
    bne .L1
    brl .L9
.L1:
    lda.w #$6C80
    sta.w VMADDL
    lda.w enemy_held_tile_list
    sta.b A1T4L
    lda.w enemy_held_tile_list+2
    sta.b A1T5L
    lda.w enemy_held_tile_list+8
    sta.b A1T6L
    lda.w enemy_held_tile_list+10
    sta.b A1T7L
    lda.w #$207E
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6D80
    sta.w VMADDL
    lda.w enemy_held_tile_list+4
    sta.b A1T4L
    lda.w enemy_held_tile_list+6
    sta.b A1T5L
    lda.w enemy_held_tile_list+12
    sta.b A1T6L
    lda.w enemy_held_tile_list+14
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
    lda.w #$6CC0
    sta.w VMADDL
    lda.w enemy_held_tile_list+16
    sta.b A1T4L
    lda.w enemy_held_tile_list+18
    sta.b A1T5L
    lda.w enemy_held_tile_list+24
    sta.b A1T6L
    lda.w enemy_held_tile_list+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6DC0
    sta.w VMADDL
    lda.w enemy_held_tile_list+20
    sta.b A1T4L
    lda.w enemy_held_tile_list+22
    sta.b A1T5L
    lda.w enemy_held_tile_list+28
    sta.b A1T6L
    lda.w enemy_held_tile_list+30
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
    lda.w #$6E00
    sta.w VMADDL
    lda.w ground_sines_negated_low_second
    sta.b A1T4L
    lda.w ground_sines_negated_low_second+2
    sta.b A1T5L
    lda.w ground_sines_negated_low_second+8
    sta.b A1T6L
    lda.w ground_sines_negated_low_second+10
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6F00
    sta.w VMADDL
    lda.w ground_sines_negated_low_second+4
    sta.b A1T4L
    lda.w ground_sines_negated_low_second+6
    sta.b A1T5L
    lda.w ground_sines_negated_low_second+12
    sta.b A1T6L
    lda.w ground_sines_negated_low_second+14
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
    lda.w #$6E40
    sta.w VMADDL
    lda.w ground_sines_negated_low_second+16
    sta.b A1T4L
    lda.w ground_sines_negated_low_second+18
    sta.b A1T5L
    lda.w ground_sines_negated_low_second+24
    sta.b A1T6L
    lda.w ground_sines_negated_low_second+26
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6F40
    sta.w VMADDL
    lda.w ground_sines_negated_low_second+20
    sta.b A1T4L
    lda.w ground_sines_negated_low_second+22
    sta.b A1T5L
    lda.w ground_sines_negated_low_second+28
    sta.b A1T6L
    lda.w ground_sines_negated_low_second+30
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
    lda.w #$6E80
    sta.w VMADDL
    lda.w ground_sines_negated_low_second+32
    sta.b A1T4L
    lda.w ground_sines_negated_low_second+34
    sta.b A1T5L
    lda.w ground_sines_negated_low_second+40
    sta.b A1T6L
    lda.w ground_sines_negated_low_second+42
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
    lda.w #$6F80
    sta.w VMADDL
    lda.w ground_sines_negated_low_second+36
    sta.b A1T4L
    lda.w ground_sines_negated_low_second+38
    sta.b A1T5L
    lda.w ground_sines_negated_low_second+44
    sta.b A1T6L
    lda.w ground_sines_negated_low_second+46
    sta.b A1T7L
    ldy.b #$20
    sty.b DAS4L
    sty.b DAS5L
    sty.b DAS6L
    sty.b DAS7L
    ldy.b #$F0
    sty.w MDMAEN
.L9:
    lda.l first_enemy_held_last_block
    tax
    beq .L10
    and.w #$FF00
    sta.l first_enemy_held_last_block
    ldx.b #$04
    brl .L8
.L10:
    pld
    rtl

; The jump table of ScreenSendObjectTiles.
    %at($C19548, $C19548)
ScreenSendTilesFightTable:
    dw lo16(ScreenSendEnemyFirst)
    dw lo16(EnemyTilesSendSecondBig)
    dw lo16(EnemyTilesSendThirdBig)
    dw lo16(ScreenSendHeroBodies)
    dw lo16(ScreenSendHeroHeld)

; The jump table of ScreenSendObjectTiles.
    %at($C19552, $C19552)
ScreenSendTilesBossTable:
    dw lo16(ScreenSendBossFirst)
    dw lo16(ScreenSendBossSecond)
    dw lo16(ScreenSendBossThird)
    dw lo16(ScreenSendHeroBodies)
    dw lo16(ScreenSendHeroHeld)

; The jump table of ScreenSendObjectTiles.
    %at($C1955C, $C1955C)
ScreenSendTilesPeaceTable:
    dw lo16(EnemyTilesSendSmallFirst)
    dw lo16(EnemyTilesSendSmallMiddle)
    dw lo16(EnemyTilesSendSmallLast)
    dw lo16(ScreenSendHeroBodies)
    dw lo16(ScreenSendHeroHeld)
