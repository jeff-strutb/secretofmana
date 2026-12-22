; The moving tiles of a map: setting up their records and having their frames made.

; @routine C1:B17E MapTilesSetUp
; WHAT IT DOES: Sets up the moving tiles of a map that is being loaded.
; HOW: $1C is the map's setting: bit 6 says that there are moving tiles, the low
; six bits which set. The table at $C8:0600 gives the offset of each set's
; words in bank $C8, and the set ends where the next one begins. No more than 16
; tiles are taken; their number goes to $9A. An empty set would run through
; 65536 tiles.
; WAITS: no.
; Entry: the setting in $1C; a, of which the high byte is handed on. Exit: a, or what
; the last tile's frames left in it.
    %at($C1B17E, $C1B17E)
MapTilesSetUp:
    sep #$30
    ldx.b work_m
    txa
    and.b #$40
    bne .L1
    stz.b moving_tiles
    rtl
.L1:
    stz.b work_c
    phb
    lda.b #$7F
    pha
    plb
    txa
    rep #$30
    and.w #$003F
    asl a
    tax
    lda.l moving_tile_sets+2,x
    sec
    sbc.l moving_tile_sets,x
    lsr a
    cmp.w #$0011
    bcc .L2
    lda.w #$0010
.L2:
    sta.b work_a
    sep #$20
    sta.b moving_tiles
    rep #$20
    lda.l moving_tile_sets,x
    tax
    lda.w #$8400
    sta.b scratch_g
    stz.b object_now
.L3:
    phx
    jsr.w MapTileSetUp
    rep #$30
    plx
    inx
    inx
    dec.b work_a
    bne .L3
    sep #$30
    plb
    rtl

; @routine C1:B1D0 MapTileSetUp
; WHAT IT DOES: Fills the record of one moving tile and makes all its frames.
; HOW: The tile's word in bank $C8 holds the tile's number (bits 0 to 9), its speed (10
; and 11) and the kind of movement (12 to 15). The speeds take a step every 2, 4, 6 or 8
; frames; the first step comes earlier for some tiles, by their count in $12, so that not
; all move at once. The tile is read back from video memory to $7F, at $06, and the
; routine for its kind makes the other frames behind it and moves $06 on: kinds 0 to 7
; here, the others in MapTilesMoveByKind.
; WAITS: no.
; Entry: the offset of the word; the record's offset in $14, which moves on by 16. Exit:
; what the making of the frames leaves.
    %at($C1B1D0, $C1B1D0)
MapTileSetUp:
    lda.l layer_movements,x
    pha
    ldx.b object_now
    and.w #$03FF
    asl a
    asl a
    asl a
    asl a
    ora.w #$0000
    sta.w moving_tile_vram,x
    pla
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$0F00
    sta.w moving_tile_send,x
    pla
    lsr a
    lsr a
    and.w #$0300
    sep #$20
    bne .L1
    lda.b #$01
    xba
    lda.b work_c
    and.b #$01
    bra .L3
.L1:
    xba
    cmp.b #$03
    bne .L2
    sec
    rol a
    xba
    lda.b work_c
    and.b #$07
    bra .L3
.L2:
    sec
    rol a
    xba
    lda.b work_c
    and.b #$03
.L3:
    inc.b work_c
    rep #$20
    sta.w moving_tile_timer,x
    lda.b scratch_g
    sta.w moving_tile_frames,x
    lda.w #$0000
    sta.w moving_tile_at,x
    lda.b object_now
    clc
    adc.w #$0010
    sta.b object_now
    lda.w moving_tile_vram,x
    sep #$20
    pha
    lda.b #$00
    pha
    plb
    lda.b #$80
    sta.w VMAIN
    pla
    rep #$20
    sta.w VMADDL
    lda.w #$3981
    sta.w DMAP7
    lda.b scratch_g
    sta.w A1T7L
    lda.w #$00C0
    sta.w DAS7L
    lda.w RDVRAML
    sep #$30
    lda.b #$7F
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
    lda.b #$7F
    pha
    plb
    lda.w moving_tile_kind,x
    cmp.b #$08
    bcc .L4
    jmp.w MapTilesMoveByKind
.L4:
    bra .L13
.L5:
    sep #$30
    ldx.b #$08
.L6:
    jsr.w MapTileRollLeftFirstBytes
    jsr.w MapTileRollLeftLastBytes
    dex
    bne .L6
    rts
.L7:
    sep #$30
    ldx.b #$08
.L8:
    jsr.w MapTileRollRightFirstBytes
    jsr.w MapTileRollRightLastBytes
    dex
    bne .L8
    rts
.L9:
    sep #$30
    ldx.b #$07
.L10:
    jsr.w MapTileRollLeft
    dex
    bne .L10
    jmp.w MapTileFramesEnd
.L11:
    sep #$30
    ldx.b #$07
.L12:
    jsr.w MapTileRollRight
    dex
    bne .L12
    jmp.w MapTileFramesEnd
.L13:
    cmp.b #$04
    bcs .L14
    cmp.b #$00
    beq .L5
    cmp.b #$01
    beq .L7
    cmp.b #$02
    beq .L9
    bra .L11
.L14:
    beq .L15
    cmp.b #$05
    beq .L16
    cmp.b #$06
    beq .L17
    bra .L19
.L15:
    jmp.w MapTileWave
.L16:
    jmp.w MapTileWaveUpright
.L17:
    sep #$30
    ldx.b #$07
.L18:
    jsr.w MapTileRollUpOddDots
    jsr.w MapTileRollUpEvenDots
    dex
    bne .L18
    jsr.w MapTileRollUpOddDots
    jmp.w MapTileFramesEnd
.L19:
    sep #$30
    ldx.b #$07
.L20:
    jsr.w MapTileRollDownOddDots
    jsr.w MapTileRollDownEvenDots
    dex
    bne .L20
    jsr.w MapTileRollDownOddDots
    jmp.w MapTileFramesEnd
