; The little icon beside each hero's hit points: its tiles and its sprite.

; @routine C1:E61D ScreenIconsDrawFar
; WHAT IT DOES: Draws the heroes' icons in the status line.
; HOW: A far door to the routine that follows.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1E61D, $C1E61D)
ScreenIconsDrawFar:
    jsr.w ScreenIconsDraw
    rtl

; @routine C1:E621 ScreenIconsDraw
; WHAT IT DOES: Puts the sprites of the heroes' icons beside their hit points.
; HOW: Nothing before the first flag of the game is set, while $52 is not 0, or while $E8 is 3. Then one
; sprite for every hero that has a place in the status line, with the palette of his body.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1E621, $C1E621)
ScreenIconsDraw:
    sep #$20
    lda.l event_flags
    bne .L1
    rts
.L1:
    rep #$10
    lda.b logo_stage
    beq .L3
.L2:
    rts
.L3:
    lda.b map_arrival_kind
    cmp.b #$03
    beq .L2
    lda.w status_line_place
    beq .L4
    xba
    ldy.w #$01E8
    lda.l object_body_list_made+3
    jsr.w ScreenIconDraw
.L4:
    lda.w recharge_tiles+21
    beq .L5
    xba
    ldy.w #$01EA
    lda.l girl_body_list_made+3
    jsr.w ScreenIconDraw
.L5:
    lda.w recharge_tiles+37
    beq .L6
    xba
    ldy.w #$01EC
    lda.l sprite_child_body_list_made+3
    jsr.w ScreenIconDraw
.L6:
    rts

; @routine C1:E668 ScreenIconDraw
; WHAT IT DOES: Adds the sprite of one hero's icon to the sprite table.
; HOW: Two cells left of the hero's place, on line $C7, in front of everything, with the palette bits of
; the attributes given. Then the next sprite's place, and the next pair of bits in the table's second
; part, are counted on.
; WAITS: no.
; Entry: a high byte the place in the status line, low byte the attributes of the hero's body; y the
; tile. Exit: nothing.
    %at($C1E668, $C1E668)
ScreenIconDraw:
    xba
    and.b #$1F
    dec a
    dec a
    asl a
    asl a
    asl a
    sta.b scratch_c
    lda.b #$C7
    sta.b scratch_d
    rep #$20
    and.w #$0E00
    ora.w #$3000
    sta.b scratch_a
    tya
    ldy.b sprite_next
    ora.b scratch_a
    sta.w sprite_table+2,y
    lda.b scratch_c
    sta.w sprite_table,y
    tya
    clc
    adc.w #$0004
    tay
    sty.b sprite_next
    sep #$20
    lda.b sprite_high_bit
    asl a
    asl a
    bcc .L1
    inc.b sprite_high_byte
    lda.b #$01
.L1:
    sta.b sprite_high_bit
    rts

; @routine C1:E6A4 ScreenIconsSendFar
; WHAT IT DOES: Sends the tiles of the heroes' icons. Nothing calls it.
; HOW: A far door.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1E6A4, $C1E6A4)
ScreenIconsSendFar:
    jsr.w ScreenIconsSend
    rtl

; @routine C1:E6A8 ScreenIconsRefreshFar
; WHAT IT DOES: Sends the tiles of the heroes' icons at the next vertical blank.
; HOW: A far door to the routine that follows.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C1E6A8, $C1E6A8)
ScreenIconsRefreshFar:
    jsr.w ScreenIconsRefresh
    rtl

; @routine C1:E6AC ScreenIconsRefresh
; WHAT IT DOES: Waits for the vertical blank and sends the tiles of the heroes' icons.
; HOW: Sets bit 1 of $EC and waits until the interrupt clears it.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C1E6AC, $C1E6AC)
ScreenIconsRefresh:
    sep #$20
    lda.b #$02
    sta.b blank_wanted
.L1:
    bit.b blank_wanted
    bne .L1

; @routine C1:E6B6 ScreenIconsSend
; WHAT IT DOES: Sends the tiles of the three heroes' icons to video memory.
; HOW: One after another from $7E80, the sprite tiles $1E8, $1EA and $1EC, each by the kind of the hero.
; WAITS: no; the caller sees to the vertical blank.
; Entry: nothing. Exit: a the low byte of the place behind the last icon.
    %at($C1E6B6, $C1E6B6)
ScreenIconsSend:
    sep #$20
    rep #$10
    lda.b #$80
    sta.w VMAIN
    ldy.w #$7E80
    sty.b scratch_a
    lda.l object_body_kind
    jsr.w ScreenIconSend
    lda.l girl_body_kind
    jsr.w ScreenIconSend
    lda.l sprite_child_body_kind
    jsr.w ScreenIconSend
    rts

; @routine C1:E6DA ScreenIconSend
; WHAT IT DOES: Sends one icon of two by two tiles to video memory.
; HOW: The kind chooses a line of four tile words in the table at D2:C600: the low two bits, or for
; kinds from $EC on the lines from 3. The two lower tiles go one row of 16 tiles further.
; WAITS: no.
; Entry: a the hero's kind; $0000 the place in video memory. Exit: a the low byte of the next place.
    %at($C1E6DA, $C1E6DA)
ScreenIconSend:
    cmp.b #$EC
    bcs .L1
    and.b #$03
    bra .L2
.L1:
    sec
    sbc.b #$E9
.L2:
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    tax
    lda.b scratch_a
    sta.w VMADDL
    lda.l status_icon_tiles,x
    jsr.w ScreenIconSendTile
    lda.l status_icon_tiles+2,x
    jsr.w ScreenIconSendTile
    lda.b scratch_a
    clc
    adc.w #$0100
    sta.w VMADDL
    lda.l status_icon_tiles+4,x
    jsr.w ScreenIconSendTile
    lda.l status_icon_tiles+6,x
    jsr.w ScreenIconSendTile
    lda.b scratch_a
    clc
    adc.w #$0020
    sta.b scratch_a
    sep #$20
    rts

; @routine C1:E723 ScreenIconSendTile
; WHAT IT DOES: Sends one tile of 32 bytes from ROM to the place in video memory that is set.
; HOW: DMA channel 7. The low 11 bits of the word are the tile inside a bank, bits 12 to 14 the bank
; from $D5.
; WAITS: no.
; Entry: a the tile word. Exit: nothing.
    %at($C1E723, $C1E723)
ScreenIconSendTile:
    pha
    and.w #$07FF
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.w A1T7L
    lda.w #$1801
    sta.w DMAP7
    lda.w #$0020
    sta.w DAS7L
    pla
    sep #$20
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$07
    clc
    adc.b #$D5
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
    rep #$20
    rts
