; The moving tiles of a map: choosing the frame each one shows and what the screen is sent.

; @routine C1:BFE0 MapAnimateTiles
; WHAT IT DOES: Gives every moving tile of the map its next frame when its time is up.
; HOW: Each record counts frames down; when the count falls below 0 it starts
; again, the record is marked for sending and the next frame is chosen. At the
; end bit 7 of $9A tells the vertical blank to look at the marks. The low four
; bits of $9A are the number of tiles; were they 0 with another bit set, the
; count would run through 256 records.
; WAITS: no.
; Entry: a value to hand on. Exit: that value, or what the last tile's kind left.
    %at($C1BFE0, $C1BFE0)
MapAnimateTiles:
    sep #$30
    lda.b moving_tiles
    bne .L1
    rtl
.L1:
    and.b #$0F
    sta.b scratch_a
    phb
    lda.b #$7F
    sta.b scratch_e
    pha
    plb
    stz.b scratch_b
.L2:
    sep #$30
    ldx.b scratch_b
    lda.b #$00
    sta.w moving_tile_send,x
    dec.w moving_tile_timer,x
    bpl .L3
    lda.w moving_tile_pace,x
    sta.w moving_tile_timer,x
    inc.w moving_tile_send,x
    ldy.w moving_tile_kind,x
    jsr.w MapTileNextFrame
    sep #$30
.L3:
    lda.b scratch_b
    clc
    adc.b #$10
    sta.b scratch_b
    dec.b scratch_a
    bne .L2
    plb
    lda.b moving_tiles
    ora.b #$80
    sta.b moving_tiles
    rtl

; @routine C1:C026 MapTileNextFrame
; WHAT IT DOES: Moves one moving tile on and notes what is to be sent to the screen.
; HOW: The kind of movement says how. Most kinds send a whole new frame of one tile
; or of a pair: 16 frames of one tile (0, 1, 6, 7), 16 of a pair (4, 5 and from
; 14 on), 32 of a pair (8, 9), 4 of a pair (12). The kinds 2, 3 (8 frames of one
; tile), 10, 11 (16 of a pair) and 13 (2 of a pair) send one row each time, so
; that the new frame comes in from top to bottom. Places in the frames wrap by a
; mask.
; WAITS: no.
; Entry: the record's offset, the kind. Exit: the kind, or for those that send rows
; the offset of the last bytes fetched ($10 or $30).
    %at($C1C026, $C1C026)
MapTileNextFrame:
    rep #$20
    cpy.b #$02
    bcs .L3
.L1:
    lda.w moving_tile_at,x
    clc
    adc.w #$0020
    and.w #$01E0
.L2:
    sta.w moving_tile_at,x
    clc
    adc.w moving_tile_frames,x
    sta.w moving_tile_source,x
    lda.w moving_tile_vram,x
    sta.w moving_tile_target,x
    rts
.L3:
    cpy.b #$04
    bcs .L4
    lda.w moving_tile_at,x
    clc
    adc.w #$0002
    pha
    and.w #$0010
    sta.b scratch_c
    pla
    adc.b scratch_c
    and.w #$00FF
    sta.w moving_tile_at,x
    pha
    adc.w moving_tile_frames,x
    sta.b scratch_c
    ldy.b #$00
    lda.b (scratch_c),y
    sta.w moving_row_word_1,x
    ldy.b #$10
    lda.b (scratch_c),y
    sta.w moving_row_word_2,x
    pla
    and.w #$000F
    lsr a
    clc
    adc.w moving_tile_vram,x
    sta.w moving_row_target_1,x
    ora.w #$0008
    sta.w moving_row_target_2,x
    rts
.L4:
    cpy.b #$05
    bcs .L6
.L5:
    lda.w moving_tile_at,x
    clc
    adc.w #$0040
    and.w #$03C0
    jmp.w .L2
.L6:
    cpy.b #$06
    bcs .L7
    bra .L5
.L7:
    cpy.b #$08
    bcs .L8
    jmp.w .L1
.L8:
    cpy.b #$0A
    bcs .L10
    lda.w moving_tile_at,x
    clc
    adc.w #$0040
    and.w #$07C0
.L9:
    sta.w moving_tile_at,x
    clc
    adc.w moving_tile_frames,x
    sta.w moving_tile_source,x
    lda.w moving_tile_vram,x
    sta.w moving_tile_target,x
    rts
.L10:
    cpy.b #$0C
    bcs .L13
    lda.w moving_tile_at,x
    clc
    adc.w #$0002
    pha
    and.w #$0010
    beq .L11
    ora.w #$0020
.L11:
    sta.b scratch_c
    pla
    adc.b scratch_c
    and.w #$03FF
.L12:
    sta.w moving_tile_at,x
    pha
    adc.w moving_tile_frames,x
    sta.b scratch_c
    ldy.b #$00
    lda.b (scratch_c),y
    sta.w moving_row_word_1,x
    ldy.b #$10
    lda.b (scratch_c),y
    sta.w moving_row_word_2,x
    ldy.b #$20
    lda.b (scratch_c),y
    sta.w moving_row_word_3,x
    ldy.b #$30
    lda.b (scratch_c),y
    sta.w moving_row_word_4,x
    pla
    and.w #$000F
    lsr a
    clc
    adc.w moving_tile_vram,x
    sta.w moving_row_target_1,x
    ora.w #$0008
    sta.w moving_row_target_2,x
    eor.w #$0018
    sta.w moving_row_target_3,x
    ora.w #$0008
    sta.w moving_row_target_4,x
    rts
.L13:
    cpy.b #$0D
    bcs .L14
    lda.w moving_tile_at,x
    clc
    adc.w #$0040
    and.w #$00FF
    jmp.w .L9
.L14:
    cpy.b #$0E
    bcs .L16
    lda.w moving_tile_at,x
    clc
    adc.w #$0002
    pha
    and.w #$0010
    beq .L15
    ora.w #$0020
.L15:
    sta.b scratch_c
    pla
    adc.b scratch_c
    and.w #$007F
    jmp.w .L12
.L16:
    lda.w moving_tile_at,x
    clc
    adc.w #$0040
    and.w #$03C0
    jmp.w .L9
