; Entering a map: what each of its tiles is like underfoot, and the four small tiles each is drawn with.

; @routine C2:A000 MapLoadTiles
; WHAT IT DOES: Fetches a map's tiles: how each can be walked on and how each is drawn.
; HOW: The kinds of the first layer go to $7F:B800, those of the second to $7F:BC00;
; then the drawing is unpacked. A set's list of kinds is $180 bytes long, and bits 6
; and 7 of $1C choose its half for each layer.
; WAITS: no.
; Entry: the set and the halves in $1C. Exit: nothing.
    %at($C2A000, $C2A000)
MapLoadTiles:
    sep #$30
    phb
    lda.b #$7F
    pha
    plb
    lda.b work_m
    and.b #$3F
    xba
    and.b #$00
    rep #$30
    sta.b work_a
    lsr a
    adc.b work_a
    sta.b work_a
    tax
    clc
    adc.w #$00C0
    sta.b work_c
    lda.w #$B800
    sta.b object_now
    bit.b work_l
    bvc .L1
    ldx.b work_c
.L1:
    jsr.w MapLoadTileKinds
    lda.w #$BC00
    sta.b object_now
    ldx.b work_c
    bit.b work_l
    bmi .L2
    ldx.b work_a
.L2:
    jsr.w MapLoadTileKinds
    jsr.w MapUnpackTiles
    sep #$30
    plb
    rtl

; @routine C2:A043 MapLoadTileKinds
; WHAT IT DOES: Writes the four bytes that tell what a tile is like for 192 tiles.
; HOW: The list names a kind for each tile; a table holds the four bytes of each kind.
; WAITS: no.
; Entry: the place in the lists; the address in bank $7F in $14. Exit: nothing.
    %at($C2A043, $C2A043)
MapLoadTileKinds:
    ldy.w #$0000
.L1:
    lda.l tile_kind_lists,x
    and.w #$00FF
    inx
    asl a
    asl a
    phx
    tax
    lda.l tile_kinds,x
    sta.b (object_now),y
    iny
    iny
    lda.l tile_kinds+2,x
    sta.b (object_now),y
    iny
    iny
    plx
    cpy.w #$0300
    bcc .L1
    rts

; @routine C2:A069 MapUnpackTiles
; WHAT IT DOES: Unpacks how the tiles of a map are drawn, four words for each tile.
; HOW: Each word is told by its difference from the last, with codes of two bits: the
; same, one more, one less, or a long code. A long one adds or subtracts six bits, or
; gives new colours or flips and then a difference of six bits, or a whole new word.
; The words of a half that no layer uses are unpacked and thrown away.
; WAITS: no.
; Entry: the set and the halves in $1C. Exit: nothing.
    %at($C2A069, $C2A069)
MapUnpackTiles:
    sep #$30
    lda.b work_m
    and.b #$3F
    sta.b scratch_a
    asl a
    clc
    adc.b scratch_a
    tax
    rep #$20
    lda.l tile_word_sets,x
    sta.b work_a
    lda.l tile_word_sets+2,x
    ora.w #$00C0
    sta.b work_c
    lda.w #$C000
    sta.b object_now
    lda.w #$C800
    sta.b work_g
    lda.w #$0300
    sta.b work_i
    stz.b scratch_e
    sep #$20
    ldy.b #$00
    lda.b [work_a],y
    sta.b scratch_a
    ldx.b #$04
.L1:
    sep #$20
    asl.b scratch_a
    rol a
    asl.b scratch_a
    rol a
    dex
    bne .L3
    ldx.b #$04
    inc.b work_a
    bne .L2
    inc.b work_b
    bne .L2
    inc.b work_c
.L2:
    pha
    lda.b [work_a],y
    sta.b scratch_a
    pla
.L3:
    and.b #$03
    beq .L5
    cmp.b #$03
    beq .L11
    cmp.b #$01
    bne .L4
    inc.b scratch_e
    bra .L5
.L4:
    dec.b scratch_e
.L5:
    rep #$20
    lda.b scratch_e
    bit.b work_l
    bpl .L9
    bvc .L8
    dec.b work_i
    bpl .L1
.L6:
    sta.b (object_now),y
    inc.b object_now
    inc.b object_now
.L7:
    sta.b (work_g),y
    lda.b work_g
    inc a
    inc a
    sta.b work_g
    cmp.w #$CE00
    bcc .L1
    rts
.L8:
    dec.b work_i
    bmi .L7
    sta.b (object_now),y
    inc.b object_now
    inc.b object_now
    bra .L1
.L9:
    bvc .L6
    dec.b work_i
    bmi .L10
    sta.b (work_g),y
    inc.b work_g
    inc.b work_g
    bra .L1
.L10:
    sta.b (object_now),y
    lda.b object_now
    inc a
    inc a
    sta.b object_now
    cmp.w #$C600
    bcc .L1
    rts
.L11:
    asl.b scratch_a
    rol a
    asl.b scratch_a
    rol a
    dex
    bne .L13
    ldx.b #$04
    inc.b work_a
    bne .L12
    inc.b work_b
    bne .L12
    inc.b work_c
.L12:
    pha
    lda.b [work_a],y
    sta.b scratch_a
    pla
.L13:
    and.b #$03
    cmp.b #$02
    bcs .L14
    sta.b scratch_b
    jsr.w MapTakeSixBits
    jsr.w MapTileWordChange
    jmp.w .L5
.L14:
    bne .L15
    jsr.w MapTileNewLook
    jsr.w MapTakeSixBits
    jsr.w MapTileWordChangeSigned
    jmp.w .L5
.L15:
    jsr.w MapTileWordWhole
    jmp.w .L5

; @routine C2:A15B MapTileWordChange
; WHAT IT DOES: Changes the tile word by up to 63 up or 64 down.
; HOW: The low bit of $01 is the direction. Downwards the number is what six bits lack
; to 64.
; WAITS: no.
; Entry: the six bits; the direction in $01. Exit: the word in $04.
    %at($C2A15B, $C2A15B)
MapTileWordChange:
    sep #$30
    lsr.b scratch_b
    bcs .L2
    clc
    adc.b scratch_e
    sta.b scratch_e
    bcc .L1
    inc.b scratch_f
.L1:
    rts
.L2:
    eor.b #$3F
    inc a
    sta.b scratch_b
    lda.b scratch_e
    sec
    sbc.b scratch_b
    sta.b scratch_e
    bcs .L3
    dec.b scratch_f
.L3:
    rts

; @routine C2:A17C MapTileWordChangeSigned
; WHAT IT DOES: Changes the tile word by up to 31 up or 32 down.
; HOW: The six bits are a number with a sign.
; WAITS: no.
; Entry: the six bits. Exit: the word in $04.
    %at($C2A17C, $C2A17C)
MapTileWordChangeSigned:
    sep #$30
    cmp.b #$20
    bcs .L2
    clc
    adc.b scratch_e
    sta.b scratch_e
    bcc .L1
    inc.b scratch_f
.L1:
    rts
.L2:
    eor.b #$3F
    inc a
    sta.b scratch_b
    lda.b scratch_e
    sec
    sbc.b scratch_b
    sta.b scratch_e
    bcs .L3
    dec.b scratch_f
.L3:
    rts

; @routine C2:A19D MapTileWordWhole
; WHAT IT DOES: Takes a whole new tile word out of the packed bits.
; HOW: The word starts somewhere in the byte at $00, so it is put together from that
; byte and the next two, one way for each number of codes left. As many codes stay
; left in $00 as there were.
; WAITS: no.
; Entry: the codes left in $00, an index of 0. Exit: that index; the word in $04.
    %at($C2A19D, $C2A19D)
MapTileWordWhole:
    lda.b scratch_a
    sta.b scratch_c
    rep #$20
    iny
    lda.b [work_a],y
    xba
    sta.b scratch_a
    dey
    lda.b work_a
    clc
    adc.w #$0002
    sta.b work_a
    bcc .L1
    inc.b work_c
.L1:
    lda.b scratch_b
    sta.b scratch_e
    cpx.b #$04
    bne .L2
    rts
.L2:
    cpx.b #$03
    bne .L3
    sep #$20
    xba
    lsr a
    lsr a
    xba
    rep #$20
    asl a
    asl a
    sta.b scratch_e
    sep #$20
    asl.b scratch_a
    rol a
    asl.b scratch_a
    rol a
    and.b #$03
    ora.b scratch_e
    sta.b scratch_e
    rts
.L3:
    cpx.b #$02
    bne .L4
    sep #$20
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    xba
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.b scratch_e
    sep #$20
    lda.b scratch_a
    asl a
    rol a
    rol a
    rol a
    sta.b scratch_a
    rol a
    and.b #$0F
    ora.b scratch_e
    sta.b scratch_e
    rts
.L4:
    sep #$20
    xba
    asl a
    rol a
    rol a
    xba
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b scratch_e
    sep #$20
    lda.b scratch_a
    lsr a
    ror a
    pha
    ror a
    sta.b scratch_a
    pla
    and.b #$3F
    ora.b scratch_e
    sta.b scratch_e
    rts

; @routine C2:A227 MapTakeSixBits
; WHAT IT DOES: Takes a number of six bits out of the packed bits.
; HOW: With three or four codes left they are the top of $00; else the rest of $00 is
; joined with the top of the next byte.
; WAITS: no.
; Entry: the codes left in $00, an index of 0. Exit: the number, the codes now left.
    %at($C2A227, $C2A227)
MapTakeSixBits:
    cpx.b #$03
    bcc .L3
    lda.b scratch_a
    pha
    lsr a
    ror a
    ror a
    sta.b scratch_a
    dex
    dex
    dex
    bne .L2
    ldx.b #$04
    inc.b work_a
    bne .L1
    inc.b work_b
    bne .L1
    inc.b work_c
.L1:
    lda.b [work_a],y
    sta.b scratch_a
.L2:
    pla
    lsr a
    lsr a
    rts
.L3:
    lda.b scratch_a
    lsr a
    lsr a
    and.b #$3C
    cpx.b #$02
    beq .L4
    and.b #$30
.L4:
    sta.b scratch_c
    inc.b work_a
    bne .L5
    inc.b work_b
    bne .L5
    inc.b work_c
.L5:
    lda.b [work_a],y
    asl a
    rol a
    sta.b scratch_a
    rol a
    cpx.b #$02
    bne .L6
    and.b #$03
    ldx.b #$03
    bra .L7
.L6:
    asl.b scratch_a
    rol a
    asl.b scratch_a
    rol a
    and.b #$0F
    ldx.b #$02
.L7:
    ora.b scratch_c
    rts

; @routine C2:A282 MapTileNewLook
; WHAT IT DOES: Gives the tile word new colours, or a new priority and new flips.
; HOW: Takes four bits. Below 8 they are the palette; else the lower three are the
; priority and the two flips.
; WAITS: no.
; Entry: the codes left in $00, an index of 0. Exit: the codes now left; the high byte
; of the word in $05.
    %at($C2A282, $C2A282)
MapTileNewLook:
    cpx.b #$02
    bcc .L5
    lda.b scratch_a
    asl a
    rol a
    rol a
    rol a
    sta.b scratch_a
    rol a
    pha
    dex
    dex
    bne .L2
    ldx.b #$04
    inc.b work_a
    bne .L1
    inc.b work_b
    bne .L1
    inc.b work_c
.L1:
    lda.b [work_a],y
    sta.b scratch_a
.L2:
    pla
.L3:
    and.b #$0F
    asl a
    asl a
    cmp.b #$20
    bcs .L4
    sta.b scratch_b
    lda.b scratch_f
    and.b #$E3
    ora.b scratch_b
    sta.b scratch_f
    rts
.L4:
    asl a
    asl a
    asl a
    sta.b scratch_b
    lda.b scratch_f
    and.b #$1F
    ora.b scratch_b
    sta.b scratch_f
    rts
.L5:
    lda.b scratch_a
    asl a
    rol a
    rol a
    asl a
    asl a
    sta.b scratch_b
    inc.b work_a
    bne .L6
    inc.b work_b
    bne .L6
    inc.b work_c
.L6:
    lda.b [work_a],y
    asl a
    rol a
    sta.b scratch_a
    rol a
    and.b #$03
    ldx.b #$03
    ora.b scratch_b
    bra .L3
