; The moving tiles of a map: making the frames of a pair of tiles that ripples.

; @routine C1:B5AD MapTileWaveUpright
; WHAT IT DOES: Makes the 16 frames of a pair of tiles whose columns sway up and
; down.
; HOW: Lays the pair on its side, has the frames made with rows that sway to the
; left and right, and then turns every frame back.
; WAITS: no.
; Entry: the pair in $06. Exit: the place behind the frames in $06 and as the result.
    %at($C1B5AD, $C1B5AD)
MapTileWaveUpright:
    rep #$20
    lda.b scratch_g
    pha
    jsr.w MapTilePairTranspose
    jsr.w MapTileWave
    rep #$20
    pla
    sta.b scratch_g
    sep #$30
    ldx.b #$10
.L1:
    jsr.w MapTilePairTranspose
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0040
    sta.b scratch_g
    sep #$20
    dex
    bne .L1
    rts

; @routine C1:B5D4 MapTilePairTranspose
; WHAT IT DOES: Mirrors both tiles of a pair along their diagonal, so that rows
; become columns.
; HOW: Does the eight bit planes one after the other. Two planes lie byte by byte
; between each other, and 16 bytes on come the next two.
; WAITS: no.
; Entry: the pair in $06. Exit: nothing.
    %at($C1B5D4, $C1B5D4)
MapTilePairTranspose:
    sep #$30
    ldy.b #$00
    jsr.w MapTilePlaneTranspose
    iny
    jsr.w MapTilePlaneTranspose
    tya
    clc
    adc.b #$0F
    tay
    jsr.w MapTilePlaneTranspose
    iny
    jsr.w MapTilePlaneTranspose
    tya
    clc
    adc.b #$0F
    tay
    jsr.w MapTilePlaneTranspose
    iny
    jsr.w MapTilePlaneTranspose
    tya
    clc
    adc.b #$0F
    tay
    jsr.w MapTilePlaneTranspose
    iny
    jsr.w MapTilePlaneTranspose
    tya
    sec
    sbc.b #$31
    tay
    rts

; @routine C1:B609 MapTilePlaneTranspose
; WHAT IT DOES: Mirrors one bit plane of a tile along the diagonal.
; HOW: Feeds its eight rows, top to bottom, to a routine that deals the bits of
; each out to $08 to $0F. Those then hold the columns, and are written back as
; the rows, from the last to the first.
; WAITS: no.
; Entry: the tile in $06, the offset of the plane's first row. Exit: the same offset.
    %at($C1B609, $C1B609)
MapTilePlaneTranspose:
    lda.b (scratch_g),y
    jsr.w MapTileDealBits
    iny
    iny
    lda.b (scratch_g),y
    jsr.w MapTileDealBits
    iny
    iny
    lda.b (scratch_g),y
    jsr.w MapTileDealBits
    iny
    iny
    lda.b (scratch_g),y
    jsr.w MapTileDealBits
    iny
    iny
    lda.b (scratch_g),y
    jsr.w MapTileDealBits
    iny
    iny
    lda.b (scratch_g),y
    jsr.w MapTileDealBits
    iny
    iny
    lda.b (scratch_g),y
    jsr.w MapTileDealBits
    iny
    iny
    lda.b (scratch_g),y
    jsr.w MapTileDealBits
    lda.b scratch_p
    sta.b (scratch_g),y
    dey
    dey
    lda.b scratch_o
    sta.b (scratch_g),y
    dey
    dey
    lda.b scratch_n
    sta.b (scratch_g),y
    dey
    dey
    lda.b scratch_m
    sta.b (scratch_g),y
    dey
    dey
    lda.b scratch_k+1
    sta.b (scratch_g),y
    dey
    dey
    lda.b scratch_k
    sta.b (scratch_g),y
    dey
    dey
    lda.b scratch_i+1
    sta.b (scratch_g),y
    dey
    dey
    lda.b scratch_i
    sta.b (scratch_g),y
    rts

; @routine C1:B66E MapTileDealBits
; WHAT IT DOES: Deals the eight dots of a row out to eight columns.
; HOW: Shifts the bits, the highest first, into the low ends of $08 to $0F.
; WAITS: no.
; Entry: the row. Exit: nothing.
    %at($C1B66E, $C1B66E)
MapTileDealBits:
    asl a
    rol.b scratch_i
    asl a
    rol.b scratch_i+1
    asl a
    rol.b scratch_k
    asl a
    rol.b scratch_k+1
    asl a
    rol.b scratch_m
    asl a
    rol.b scratch_n
    asl a
    rol.b scratch_o
    asl a
    rol.b scratch_p
    rts

; @routine C1:B687 MapTileWave
; WHAT IT DOES: Makes the 16 frames of a pair of tiles whose rows sway to the left
; and right in a wave.
; HOW: Fills 15 more frames with the picture by a block move that reads what it
; has just written; it goes one byte too far. Then it warps every frame, each
; starting one row further into the wave than the one before. The second tile of
; the pair is half a wave, 8 rows, ahead of the first.
; WAITS: no.
; Entry: the pair in $06. Exit: the place behind the frames in $06 and as the result.
    %at($C1B687, $C1B687)
MapTileWave:
    rep #$30
    lda.b scratch_g
    tax
    clc
    adc.w #$0040
    tay
    lda.w #$03C0
    mvn $7F,$7F
    sep #$30
    ldx.b #$00
.L1:
    jsr.w MapTileWarp
    phx
    txa
    clc
    adc.b #$08
    cmp.b #$10
    bcc .L2
    and.b #$0F
.L2:
    tax
    jsr.w MapTileWarp
    plx
    inx
    cpx.b #$10
    bcc .L1
    rts

; @routine C1:B6B4 MapTileWarp
; WHAT IT DOES: Bends the rows of one tile into the wave.
; HOW: Does the first two bit planes and then the other two, both from the same
; point of the wave.
; WAITS: no.
; Entry: the tile in $06, the point of the wave (0 to 15). Exit: the next tile in
; $06 and as the result.
    %at($C1B6B4, $C1B6B4)
MapTileWarp:
    phx
    jsr.w MapTileWarpPlanes
    plx
    phx
    jsr.w MapTileWarpPlanes
    plx
    rts

; @routine C1:B6BF MapTileWarpPlanes
; WHAT IT DOES: Bends the eight rows of two bit planes into the wave.
; HOW: Each row goes sideways as far as its point of the wave says; the next row
; is one point on, and after point 15 comes 0.
; WAITS: no.
; Entry: the planes in $06, the point of the wave for the first row. Exit: the
; place 16 bytes on in $06 and as the result.
    %at($C1B6BF, $C1B6BF)
MapTileWarpPlanes:
    ldy.b #$00
.L1:
    lda.b (scratch_g),y
    jsr.w MapTileWarpRow
    sta.b (scratch_g),y
    iny
    lda.b (scratch_g),y
    jsr.w MapTileWarpRow
    sta.b (scratch_g),y
    inx
    cpx.b #$10
    bcc .L2
    ldx.b #$00
.L2:
    iny
    cpy.b #$10
    bcc .L1
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0010
    sta.b scratch_g
    sep #$20
    rts

; @routine C1:B6E9 MapTileWarpRow
; WHAT IT DOES: Turns one byte of a row as far as its point of the wave says.
; HOW: Points 1 to 7 go right by 1, 2, 2, 3, 2, 2, 1 dots, points 9 to 15 the same
; to the left, 0 and 8 not at all. To the right a second copy of the byte in $00
; is shifted along, whose lowest bit comes back in at the top.
; WAITS: no.
; Entry: the byte, the point of the wave. Exit: the byte turned.
    %at($C1B6E9, $C1B6E9)
MapTileWarpRow:
    sta.b scratch_a
    cpx.b #$08
    bcs .L5
    cpx.b #$00
    beq .L4
    cpx.b #$01
    bne .L2
.L1:
    lsr.b scratch_a
    ror a
    rts
.L2:
    cpx.b #$07
    beq .L1
    cpx.b #$04
    bne .L3
    lsr.b scratch_a
    ror a
.L3:
    lsr.b scratch_a
    ror a
    lsr.b scratch_a
    ror a
.L4:
    rts
.L5:
    beq .L4
    cpx.b #$09
    bne .L7
.L6:
    cmp.b #$80
    rol a
    rts
.L7:
    cpx.b #$0F
    beq .L6
    cpx.b #$0C
    bne .L8
    cmp.b #$80
    rol a
.L8:
    cmp.b #$80
    rol a
    cmp.b #$80
    rol a
    rts
