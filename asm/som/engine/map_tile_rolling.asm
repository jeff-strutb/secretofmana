; The moving tiles of a map: making the frames that roll a tile left, right, up or down.

; @routine C1:B2F7 MapTileRollLeftFirstBytes
; WHAT IT DOES: Makes the next frame of a tile that rolls to the left, moving only
; half of its bytes.
; HOW: Of every four bytes the first two are turned left by a dot and the other
; two are copied. MapTileRollLeftLastBytes then moves the others, so that the
; rows take turns and the tile goes half a dot a frame.
; WAITS: no.
; Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
    %at($C1B2F7, $C1B2F7)
MapTileRollLeftFirstBytes:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_i
    sep #$30
    ldy.b #$00
.L1:
    lda.b (scratch_g),y
    cmp.b #$80
    rol a
    sta.b (scratch_i),y
    iny
    lda.b (scratch_g),y
    cmp.b #$80
    rol a
    sta.b (scratch_i),y
    iny
    rep #$20
    lda.b (scratch_g),y
    sta.b (scratch_i),y
    sep #$20
    iny
    iny
    cpy.b #$20
    bcc .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:B32A MapTileRollRightFirstBytes
; WHAT IT DOES: Makes the next frame of a tile that rolls to the right, moving
; only half of its bytes.
; HOW: Of every four bytes the first two are turned right by a dot and the other
; two are copied.
; WAITS: no.
; Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
    %at($C1B32A, $C1B32A)
MapTileRollRightFirstBytes:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_i
    sep #$30
    ldy.b #$00
.L1:
    lda.b (scratch_g),y
    pha
    lsr a
    pla
    ror a
    sta.b (scratch_i),y
    iny
    lda.b (scratch_g),y
    pha
    lsr a
    pla
    ror a
    sta.b (scratch_i),y
    iny
    rep #$20
    lda.b (scratch_g),y
    sta.b (scratch_i),y
    sep #$20
    iny
    iny
    cpy.b #$20
    bcc .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:B35F MapTileRollLeftLastBytes
; WHAT IT DOES: Makes the frame after that of MapTileRollLeftFirstBytes, moving
; the other half of the bytes.
; HOW: Of every four bytes the first two are copied and the other two are turned
; left by a dot.
; WAITS: no.
; Entry: the frame at hand in $06. Exit: the new frame in $06 and $08, and as the
; result.
    %at($C1B35F, $C1B35F)
MapTileRollLeftLastBytes:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_i
    sep #$30
    ldy.b #$00
.L1:
    rep #$20
    lda.b (scratch_g),y
    sta.b (scratch_i),y
    sep #$20
    iny
    iny
    lda.b (scratch_g),y
    cmp.b #$80
    rol a
    sta.b (scratch_i),y
    iny
    lda.b (scratch_g),y
    cmp.b #$80
    rol a
    sta.b (scratch_i),y
    iny
    cpy.b #$20
    bcc .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:B392 MapTileRollRightLastBytes
; WHAT IT DOES: Makes the frame after that of MapTileRollRightFirstBytes, moving
; the other half of the bytes.
; HOW: Of every four bytes the first two are copied and the other two are turned
; right by a dot.
; WAITS: no.
; Entry: the frame at hand in $06. Exit: the new frame in $06 and $08, and as the
; result.
    %at($C1B392, $C1B392)
MapTileRollRightLastBytes:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_i
    sep #$30
    ldy.b #$00
.L1:
    rep #$20
    lda.b (scratch_g),y
    sta.b (scratch_i),y
    sep #$20
    iny
    iny
    lda.b (scratch_g),y
    pha
    lsr a
    pla
    ror a
    sta.b (scratch_i),y
    iny
    lda.b (scratch_g),y
    pha
    lsr a
    pla
    ror a
    sta.b (scratch_i),y
    iny
    cpy.b #$20
    bcc .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:B3C7 MapTileRollLeft
; WHAT IT DOES: Makes the next frame of a tile that rolls to the left by a whole
; dot a frame.
; HOW: Turns each of the 32 bytes left by one, from the last to the first.
; WAITS: no.
; Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
    %at($C1B3C7, $C1B3C7)
MapTileRollLeft:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_i
    sep #$30
    ldy.b #$1F
.L1:
    lda.b (scratch_g),y
    cmp.b #$80
    rol a
    sta.b (scratch_i),y
    dey
    bpl .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:B3E6 MapTileRollRight
; WHAT IT DOES: Makes the next frame of a tile that rolls to the right by a whole
; dot a frame.
; HOW: Turns each of the 32 bytes right by one, from the last to the first.
; WAITS: no.
; Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
    %at($C1B3E6, $C1B3E6)
MapTileRollRight:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_i
    sep #$30
    ldy.b #$1F
.L1:
    lda.b (scratch_g),y
    pha
    lsr a
    pla
    ror a
    sta.b (scratch_i),y
    dey
    bpl .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:B406 MapTileFramesEnd
; WHAT IT DOES: Steps over the last frame of a tile, to where the next moving
; tile's frames go.
; HOW: Adds the 32 bytes of a tile to $06.
; WAITS: no.
; Entry: the last frame in $06. Exit: the free place in $06 and as the result.
    %at($C1B406, $C1B406)
MapTileFramesEnd:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_g
    rts

; @routine C1:B411 MapTileRollUpOddDots
; WHAT IT DOES: Makes the next frame of a tile that rolls upwards, moving only
; every second column.
; HOW: Each row keeps the dots of mask $AAAA and takes those of $5555 from the row
; below; the lowest takes them from the topmost. First for the first two bit
; planes, then for the other two. MapTileRollUpEvenDots moves the other columns,
; so the tile goes half a dot a frame.
; WAITS: no.
; Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
    %at($C1B411, $C1B411)
MapTileRollUpOddDots:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_i
    ldy.b #$00
    lda.b (scratch_g),y
    and.w #$5555
    sta.b scratch_k
.L1:
    iny
    iny
    lda.b (scratch_g),y
    and.w #$5555
    sta.b scratch_m
    dey
    dey
    lda.b (scratch_g),y
    and.w #$AAAA
    ora.b scratch_m
    sta.b (scratch_i),y
    iny
    iny
    cpy.b #$0E
    bcc .L1
    lda.b (scratch_g),y
    and.w #$AAAA
    ora.b scratch_k
    sta.b (scratch_i),y
    iny
    iny
    lda.b (scratch_g),y
    and.w #$5555
    sta.b scratch_k
.L2:
    iny
    iny
    lda.b (scratch_g),y
    and.w #$5555
    sta.b scratch_m
    dey
    dey
    lda.b (scratch_g),y
    and.w #$AAAA
    ora.b scratch_m
    sta.b (scratch_i),y
    iny
    iny
    cpy.b #$1E
    bcc .L2
    lda.b (scratch_g),y
    and.w #$AAAA
    ora.b scratch_k
    sta.b (scratch_i),y
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:B478 MapTileRollUpEvenDots
; WHAT IT DOES: Makes the frame after that of MapTileRollUpOddDots, moving the
; other columns.
; HOW: The same with the masks changed over.
; WAITS: no.
; Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
    %at($C1B478, $C1B478)
MapTileRollUpEvenDots:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_i
    ldy.b #$00
    lda.b (scratch_g),y
    and.w #$AAAA
    sta.b scratch_k
.L1:
    iny
    iny
    lda.b (scratch_g),y
    and.w #$AAAA
    sta.b scratch_m
    dey
    dey
    lda.b (scratch_g),y
    and.w #$5555
    ora.b scratch_m
    sta.b (scratch_i),y
    iny
    iny
    cpy.b #$0E
    bcc .L1
    lda.b (scratch_g),y
    and.w #$5555
    ora.b scratch_k
    sta.b (scratch_i),y
    iny
    iny
    lda.b (scratch_g),y
    and.w #$AAAA
    sta.b scratch_k
.L2:
    iny
    iny
    lda.b (scratch_g),y
    and.w #$AAAA
    sta.b scratch_m
    dey
    dey
    lda.b (scratch_g),y
    and.w #$5555
    ora.b scratch_m
    sta.b (scratch_i),y
    iny
    iny
    cpy.b #$1E
    bcc .L2
    lda.b (scratch_g),y
    and.w #$5555
    ora.b scratch_k
    sta.b (scratch_i),y
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:B4DF MapTileRollDownOddDots
; WHAT IT DOES: Makes the next frame of a tile that rolls downwards, moving only
; every second column.
; HOW: Goes from the lowest row to the topmost; each takes the dots of mask $5555
; from the row above, the topmost from the lowest. Here the last two bit planes
; come first.
; WAITS: no.
; Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
    %at($C1B4DF, $C1B4DF)
MapTileRollDownOddDots:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_i
    ldy.b #$1E
    lda.b (scratch_g),y
    and.w #$5555
    sta.b scratch_k
.L1:
    dey
    dey
    lda.b (scratch_g),y
    and.w #$5555
    sta.b scratch_m
    iny
    iny
    lda.b (scratch_g),y
    and.w #$AAAA
    ora.b scratch_m
    sta.b (scratch_i),y
    dey
    dey
    cpy.b #$12
    bcs .L1
    lda.b (scratch_g),y
    and.w #$AAAA
    ora.b scratch_k
    sta.b (scratch_i),y
    dey
    dey
    lda.b (scratch_g),y
    and.w #$5555
    sta.b scratch_k
.L2:
    dey
    dey
    lda.b (scratch_g),y
    and.w #$5555
    sta.b scratch_m
    iny
    iny
    lda.b (scratch_g),y
    and.w #$AAAA
    ora.b scratch_m
    sta.b (scratch_i),y
    dey
    dey
    cpy.b #$02
    bcs .L2
    lda.b (scratch_g),y
    and.w #$AAAA
    ora.b scratch_k
    sta.b (scratch_i),y
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:B546 MapTileRollDownEvenDots
; WHAT IT DOES: Makes the frame after that of MapTileRollDownOddDots, moving the
; other columns.
; HOW: The same with the masks changed over.
; WAITS: no.
; Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
    %at($C1B546, $C1B546)
MapTileRollDownEvenDots:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_i
    ldy.b #$1E
    lda.b (scratch_g),y
    and.w #$AAAA
    sta.b scratch_k
.L1:
    dey
    dey
    lda.b (scratch_g),y
    and.w #$AAAA
    sta.b scratch_m
    iny
    iny
    lda.b (scratch_g),y
    and.w #$5555
    ora.b scratch_m
    sta.b (scratch_i),y
    dey
    dey
    cpy.b #$12
    bcs .L1
    lda.b (scratch_g),y
    and.w #$5555
    ora.b scratch_k
    sta.b (scratch_i),y
    dey
    dey
    lda.b (scratch_g),y
    and.w #$AAAA
    sta.b scratch_k
.L2:
    dey
    dey
    lda.b (scratch_g),y
    and.w #$AAAA
    sta.b scratch_m
    iny
    iny
    lda.b (scratch_g),y
    and.w #$5555
    ora.b scratch_m
    sta.b (scratch_i),y
    dey
    dey
    cpy.b #$02
    bcs .L2
    lda.b (scratch_g),y
    and.w #$5555
    ora.b scratch_k
    sta.b (scratch_i),y
    lda.b scratch_i
    sta.b scratch_g
    rts
