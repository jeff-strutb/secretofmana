; Moving map tiles: each picture is made from the one before, moved by a dot or turned over.

; @routine C1:C162 MapTilesSwayLeft
; WHAT IT DOES: Makes the pictures of a moving map tile whose rows go to the left by turns.
; HOW: Fifteen times a picture with the even rows a dot further and one with
; the odd rows, then the even rows once more: 31 pictures.
; WAITS: no.
; Entry: $06 the first picture in bank 7F. Exit: the place behind the pictures.
    %at($C1C162, $C1C162)
MapTilesSwayLeft:
    sep #$30
    ldx.b #$0F
.L1:
    jsr.w MapTileEvenRowsLeft
    jsr.w MapTileOddRowsLeft
    dex
    bne .L1
    jsr.w MapTileEvenRowsLeft
    jmp.w MapTilesCloseList

; @routine C1:C175 MapTilesSwayRight
; WHAT IT DOES: Makes the pictures of a moving map tile whose rows go to the right by turns.
; HOW: As MapTilesSwayLeft, the other way.
; WAITS: no.
; Entry: $06 the first picture in bank 7F. Exit: the place behind the pictures.
    %at($C1C175, $C1C175)
MapTilesSwayRight:
    sep #$30
    ldx.b #$0F
.L1:
    jsr.w MapTileEvenRowsRight
    jsr.w MapTileOddRowsRight
    dex
    bne .L1
    jsr.w MapTileEvenRowsRight
    jmp.w MapTilesCloseList

; @routine C1:C188 MapTilesAllLeft
; WHAT IT DOES: Makes the pictures of a map tile that moves to the left as a whole.
; HOW: Fifteen pictures, each a dot further than the one before.
; WAITS: no.
; Entry: $06 the first picture in bank 7F. Exit: the place behind the pictures.
    %at($C1C188, $C1C188)
MapTilesAllLeft:
    sep #$30
    ldx.b #$0F
.L1:
    jsr.w MapTileAllRowsLeft
    dex
    bne .L1
    jmp.w MapTilesCloseList

; @routine C1:C195 MapTilesAllRight
; WHAT IT DOES: Makes the pictures of a map tile that moves to the right as a whole.
; HOW: Meant as fifteen steps like MapTilesAllLeft, but the count is never
; taken down: the loop goes by the zero flag the step leaves, which is that of
; the new picture's place. An original bug: it writes pictures up to the end of
; the bank and stops when the place comes round to 0.
; WAITS: no.
; Entry: $06 the first picture in bank 7F. Exit: the place behind the pictures.
    %at($C1C195, $C1C195)
MapTilesAllRight:
    sep #$30
    ldx.b #$0F
.L1:
    jsr.w MapTileAllRowsRight
    bne .L1
    jmp.w MapTilesCloseList

; @routine C1:C1A1 MapTilesMoveByKind
; WHAT IT DOES: Makes the pictures of a 16-dot moving map tile, by its kind of movement.
; HOW: 8 and 9 rows by turns to the left or right, 10 and 11 the whole tile,
; 12 every second row turned over by turns, 13 the whole tile turned over, 14
; and 15 rolling up or down, fifteen steps each.
; WAITS: no.
; Entry: the kind, 8 to 15; $06 the first picture in bank 7F. Exit: the place
; behind the pictures.
    %at($C1C1A1, $C1C1A1)
MapTilesMoveByKind:
    cmp.b #$0C
    bcs .L1
    cmp.b #$08
    beq MapTilesSwayLeft
    cmp.b #$09
    beq MapTilesSwayRight
    cmp.b #$0A
    beq MapTilesAllLeft
    bra MapTilesAllRight
.L1:
    beq .L2
    cmp.b #$0D
    beq .L3
    cmp.b #$0E
    beq .L4
    bra .L6
.L2:
    sep #$30
    jsr.w MapTileEvenRowsMirror
    jsr.w MapTileOddRowsMirror
    jsr.w MapTileEvenRowsMirror
    jmp.w MapTilesCloseList
.L3:
    sep #$30
    jsr.w MapTileAllRowsMirror
    jmp.w MapTilesCloseList
.L4:
    sep #$30
    ldx.b #$0F
.L5:
    jsr.w MapTileRollUp
    dex
    bne .L5
    jmp.w MapTilesCloseList
.L6:
    sep #$30
    ldx.b #$0F
.L7:
    jsr.w MapTileRollDown
    dex
    bne .L7
    jmp.w MapTilesCloseList

; @routine C1:C1EF MapTileEvenRowsLeft
; WHAT IT DOES: Makes the next picture with the even rows a dot further to the left.
; HOW: Each plane of a row is 16 bits in two bytes that are turned round; the
; odd rows are copied.
; WAITS: no.
; Entry: $06 the last picture. Exit: $06 the new one.
    %at($C1C1EF, $C1C1EF)
MapTileEvenRowsLeft:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_k
    adc.w #$0020
    sta.b scratch_i
    adc.w #$0020
    sta.b scratch_m
    sep #$30
    ldy.b #$00
.L1:
    lda.b (scratch_g),y
    cmp.b #$80
    lda.b (scratch_k),y
    rol a
    sta.b (scratch_m),y
    lda.b (scratch_g),y
    rol a
    sta.b (scratch_i),y
    iny
    lda.b (scratch_g),y
    cmp.b #$80
    lda.b (scratch_k),y
    rol a
    sta.b (scratch_m),y
    lda.b (scratch_g),y
    rol a
    sta.b (scratch_i),y
    iny
    rep #$20
    lda.b (scratch_g),y
    sta.b (scratch_i),y
    lda.b (scratch_k),y
    sta.b (scratch_m),y
    sep #$20
    iny
    iny
    cpy.b #$20
    bcc .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:C23E MapTileEvenRowsRight
; WHAT IT DOES: Makes the next picture with the even rows a dot further to the right.
; HOW: As MapTileEvenRowsLeft, the other way.
; WAITS: no.
; Entry: $06 the last picture. Exit: $06 the new one.
    %at($C1C23E, $C1C23E)
MapTileEvenRowsRight:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_k
    adc.w #$0020
    sta.b scratch_i
    adc.w #$0020
    sta.b scratch_m
    sep #$30
    ldy.b #$00
.L1:
    lda.b (scratch_k),y
    pha
    lsr a
    lda.b (scratch_g),y
    ror a
    sta.b (scratch_i),y
    pla
    ror a
    sta.b (scratch_m),y
    iny
    lda.b (scratch_k),y
    pha
    lsr a
    lda.b (scratch_g),y
    ror a
    sta.b (scratch_i),y
    pla
    ror a
    sta.b (scratch_m),y
    iny
    rep #$20
    lda.b (scratch_g),y
    sta.b (scratch_i),y
    lda.b (scratch_k),y
    sta.b (scratch_m),y
    sep #$20
    iny
    iny
    cpy.b #$20
    bcc .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:C28B MapTileOddRowsLeft
; WHAT IT DOES: Makes the next picture with the odd rows a dot further to the left.
; HOW: As MapTileEvenRowsLeft, the copied and the moved rows changed about.
; WAITS: no.
; Entry: $06 the last picture. Exit: $06 the new one.
    %at($C1C28B, $C1C28B)
MapTileOddRowsLeft:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_k
    adc.w #$0020
    sta.b scratch_i
    adc.w #$0020
    sta.b scratch_m
    sep #$30
    ldy.b #$00
.L1:
    rep #$20
    lda.b (scratch_g),y
    sta.b (scratch_i),y
    lda.b (scratch_k),y
    sta.b (scratch_m),y
    sep #$20
    iny
    iny
    lda.b (scratch_g),y
    cmp.b #$80
    lda.b (scratch_k),y
    rol a
    sta.b (scratch_m),y
    lda.b (scratch_g),y
    rol a
    sta.b (scratch_i),y
    iny
    lda.b (scratch_g),y
    cmp.b #$80
    lda.b (scratch_k),y
    rol a
    sta.b (scratch_m),y
    lda.b (scratch_g),y
    rol a
    sta.b (scratch_i),y
    iny
    cpy.b #$20
    bcc .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:C2DA MapTileOddRowsRight
; WHAT IT DOES: Makes the next picture with the odd rows a dot further to the right.
; HOW: As MapTileOddRowsLeft, the other way.
; WAITS: no.
; Entry: $06 the last picture. Exit: $06 the new one.
    %at($C1C2DA, $C1C2DA)
MapTileOddRowsRight:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_k
    adc.w #$0020
    sta.b scratch_i
    adc.w #$0020
    sta.b scratch_m
    sep #$30
    ldy.b #$00
.L1:
    rep #$20
    lda.b (scratch_g),y
    sta.b (scratch_i),y
    lda.b (scratch_k),y
    sta.b (scratch_m),y
    sep #$20
    iny
    iny
    lda.b (scratch_k),y
    pha
    lsr a
    lda.b (scratch_g),y
    ror a
    sta.b (scratch_i),y
    pla
    ror a
    sta.b (scratch_m),y
    iny
    lda.b (scratch_k),y
    pha
    lsr a
    lda.b (scratch_g),y
    ror a
    sta.b (scratch_i),y
    pla
    ror a
    sta.b (scratch_m),y
    iny
    cpy.b #$20
    bcc .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:C327 MapTileAllRowsLeft
; WHAT IT DOES: Makes the next picture a dot further to the left.
; HOW: All 32 pairs of bytes are turned round, from the last to the first.
; WAITS: no.
; Entry: $06 the last picture. Exit: $06 the new one.
    %at($C1C327, $C1C327)
MapTileAllRowsLeft:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_k
    adc.w #$0020
    sta.b scratch_i
    adc.w #$0020
    sta.b scratch_m
    sep #$30
    ldy.b #$1F
.L1:
    lda.b (scratch_g),y
    cmp.b #$80
    lda.b (scratch_k),y
    rol a
    sta.b (scratch_m),y
    lda.b (scratch_g),y
    rol a
    sta.b (scratch_i),y
    dey
    bpl .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:C357 MapTileAllRowsRight
; WHAT IT DOES: Makes the next picture a dot further to the right.
; HOW: As MapTileAllRowsLeft, the other way.
; WAITS: no.
; Entry: $06 the last picture. Exit: $06 the new one; true when that lies at
; address 0 of the bank (the zero flag, which its caller takes for a count).
    %at($C1C357, $C1C357)
MapTileAllRowsRight:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_k
    adc.w #$0020
    sta.b scratch_i
    adc.w #$0020
    sta.b scratch_m
    sep #$30
    ldy.b #$1F
.L1:
    lda.b (scratch_k),y
    pha
    lsr a
    lda.b (scratch_g),y
    ror a
    sta.b (scratch_i),y
    pla
    ror a
    sta.b (scratch_m),y
    dey
    bpl .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:C386 MapTileEvenRowsMirror
; WHAT IT DOES: Makes the next picture with the even rows turned over, left for right.
; HOW: The 16 bits of each plane are put in the opposite order; the odd rows
; are copied.
; WAITS: no.
; Entry: $06 the last picture. Exit: $06 the new one.
    %at($C1C386, $C1C386)
MapTileEvenRowsMirror:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_k
    adc.w #$0020
    sta.b scratch_i
    adc.w #$0020
    sta.b scratch_m
    sep #$30
    ldy.b #$00
.L1:
    lda.b (scratch_g),y
    xba
    lda.b (scratch_k),y
    jsr.w MapTileMirrorBits
    sta.b (scratch_m),y
    xba
    sta.b (scratch_i),y
    iny
    lda.b (scratch_g),y
    xba
    lda.b (scratch_k),y
    jsr.w MapTileMirrorBits
    sta.b (scratch_m),y
    xba
    sta.b (scratch_i),y
    iny
    rep #$20
    lda.b (scratch_g),y
    sta.b (scratch_i),y
    lda.b (scratch_k),y
    sta.b (scratch_m),y
    sep #$20
    iny
    iny
    cpy.b #$20
    bcc .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:C3D3 MapTileOddRowsMirror
; WHAT IT DOES: Makes the next picture with the odd rows turned over, left for right.
; HOW: As MapTileEvenRowsMirror, the copied and the turned rows changed about.
; WAITS: no.
; Entry: $06 the last picture. Exit: $06 the new one.
    %at($C1C3D3, $C1C3D3)
MapTileOddRowsMirror:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_k
    adc.w #$0020
    sta.b scratch_i
    adc.w #$0020
    sta.b scratch_m
    sep #$30
    ldy.b #$00
.L1:
    rep #$20
    lda.b (scratch_g),y
    sta.b (scratch_i),y
    lda.b (scratch_k),y
    sta.b (scratch_m),y
    sep #$20
    iny
    iny
    lda.b (scratch_g),y
    xba
    lda.b (scratch_k),y
    jsr.w MapTileMirrorBits
    sta.b (scratch_m),y
    xba
    sta.b (scratch_i),y
    iny
    lda.b (scratch_g),y
    xba
    lda.b (scratch_k),y
    jsr.w MapTileMirrorBits
    sta.b (scratch_m),y
    xba
    sta.b (scratch_i),y
    iny
    cpy.b #$20
    bcc .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:C420 MapTileAllRowsMirror
; WHAT IT DOES: Makes the next picture turned over as a whole, left for right.
; HOW: All 32 pairs of bytes, from the last to the first.
; WAITS: no.
; Entry: $06 the last picture. Exit: $06 the new one.
    %at($C1C420, $C1C420)
MapTileAllRowsMirror:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_k
    adc.w #$0020
    sta.b scratch_i
    adc.w #$0020
    sta.b scratch_m
    sep #$30
    ldy.b #$1F
.L1:
    lda.b (scratch_g),y
    xba
    lda.b (scratch_k),y
    jsr.w MapTileMirrorBits
    sta.b (scratch_m),y
    xba
    sta.b (scratch_i),y
    dey
    bpl .L1
    rep #$20
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:C44F MapTileMirrorBits
; WHAT IT DOES: Puts the bits of a word in the opposite order.
; HOW: Sixteen times the lowest bit goes out and into the word at $00 from
; below; what lay there before is pushed out.
; WAITS: no.
; Entry: the word. Exit: the word turned over, also at $00.
    %at($C1C44F, $C1C44F)
MapTileMirrorBits:
    rep #$20
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lsr a
    rol.b scratch_a
    lda.b scratch_a
    sep #$20
    rts

; @routine C1:C486 MapTilesCloseList
; WHAT IT DOES: Goes past the last picture made, to where the next tile's first one goes.
; HOW: 64 bytes further.
; WAITS: no.
; Entry: $06 the last picture. Exit: $06 the place behind it, also handed back.
    %at($C1C486, $C1C486)
MapTilesCloseList:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0040
    sta.b scratch_g
    rts

; @routine C1:C491 MapTileRollUp
; WHAT IT DOES: Makes the next picture of two tiles one above the other, a row further up.
; HOW: First planes 0 and 1, then 2 and 3; the row that leaves at the top comes
; in at the bottom.
; WAITS: no.
; Entry: $06 the last picture. Exit: $06 the new one.
    %at($C1C491, $C1C491)
MapTileRollUp:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_k
    adc.w #$0020
    sta.b scratch_i
    adc.w #$0020
    sta.b scratch_m
    ldy.b #$00
    lda.b (scratch_g),y
    sta.b scratch_c
.L1:
    iny
    iny
    lda.b (scratch_g),y
    dey
    dey
    sta.b (scratch_i),y
    iny
    iny
    cpy.b #$0E
    bcc .L1
    ldy.b #$00
    lda.b (scratch_k),y
    ldy.b #$0E
    sta.b (scratch_i),y
    ldy.b #$00
.L2:
    iny
    iny
    lda.b (scratch_k),y
    dey
    dey
    sta.b (scratch_m),y
    iny
    iny
    cpy.b #$0E
    bcc .L2
    lda.b scratch_c
    sta.b (scratch_m),y
    iny
    iny
    lda.b (scratch_g),y
    sta.b scratch_c
.L3:
    iny
    iny
    lda.b (scratch_g),y
    dey
    dey
    sta.b (scratch_i),y
    iny
    iny
    cpy.b #$1E
    bcc .L3
    ldy.b #$10
    lda.b (scratch_k),y
    ldy.b #$1E
    sta.b (scratch_i),y
    ldy.b #$10
.L4:
    iny
    iny
    lda.b (scratch_k),y
    dey
    dey
    sta.b (scratch_m),y
    iny
    iny
    cpy.b #$1E
    bcc .L4
    lda.b scratch_c
    sta.b (scratch_m),y
    lda.b scratch_i
    sta.b scratch_g
    rts

; @routine C1:C50A MapTileRollDown
; WHAT IT DOES: Makes the next picture of two tiles one above the other, a row further down.
; HOW: As MapTileRollUp the other way, from the last byte to the first: planes
; 2 and 3 before 0 and 1.
; WAITS: no.
; Entry: $06 the last picture. Exit: $06 the new one.
    %at($C1C50A, $C1C50A)
MapTileRollDown:
    rep #$20
    lda.b scratch_g
    clc
    adc.w #$0020
    sta.b scratch_k
    adc.w #$0020
    sta.b scratch_i
    adc.w #$0020
    sta.b scratch_m
    ldy.b #$1E
    lda.b (scratch_k),y
    sta.b scratch_c
.L1:
    dey
    dey
    lda.b (scratch_k),y
    iny
    iny
    sta.b (scratch_m),y
    dey
    dey
    cpy.b #$12
    bcs .L1
    ldy.b #$1E
    lda.b (scratch_g),y
    ldy.b #$10
    sta.b (scratch_m),y
    ldy.b #$1E
.L2:
    dey
    dey
    lda.b (scratch_g),y
    iny
    iny
    sta.b (scratch_i),y
    dey
    dey
    cpy.b #$12
    bcs .L2
    lda.b scratch_c
    sta.b (scratch_i),y
    dey
    dey
    lda.b (scratch_k),y
    sta.b scratch_c
.L3:
    dey
    dey
    lda.b (scratch_k),y
    iny
    iny
    sta.b (scratch_m),y
    dey
    dey
    cpy.b #$02
    bcs .L3
    ldy.b #$0E
    lda.b (scratch_g),y
    ldy.b #$00
    sta.b (scratch_m),y
    ldy.b #$0E
.L4:
    dey
    dey
    lda.b (scratch_g),y
    iny
    iny
    sta.b (scratch_i),y
    dey
    dey
    cpy.b #$02
    bcs .L4
    lda.b scratch_c
    sta.b (scratch_i),y
    lda.b scratch_i
    sta.b scratch_g
    rts
