; Putting a map together: the pieces it is made of, the flags they hang on, and their unpacking.

; @routine C0:CAFF MapPiecesRefreshFar
; WHAT IT DOES: Door for the events to changing the map that is shown.
; HOW: The 16 bytes from $20 on are kept at $05F0 and put back afterwards.
; WAITS: as the drawing does.
; Entry: carry set for the whole map, clear for one piece, whose number is in $00
; and place in $12. Exit: nothing.
    %at($C0CAFF, $C0CAFF)
MapPiecesRefreshFar:
    sep #$20
    lda.b #$00
    pha
    plb
    rep #$30
    php
    ldx.w #$000E
.L1:
    lda.b map_mosaic,x
    sta.w map_kept_places,x
    dex
    dex
    bpl .L1
    plp
    jsr.w MapPiecesRefresh
    rep #$30
    ldx.w #$000E
.L2:
    lda.w map_kept_places,x
    sta.b map_mosaic,x
    dex
    dex
    bpl .L2
    rtl

; @routine C0:CB27 MapPiecesRefresh
; WHAT IT DOES: Puts the whole map together again, or one piece into it, and draws
; the picture anew.
; HOW: For one piece the list of small parts is cleared first.
; WAITS: as the drawing does.
; Entry: carry set for the whole map, clear for one piece, whose number is in $00
; and place in $12. Exit: nothing.
    %at($C0CB27, $C0CB27)
MapPiecesRefresh:
    sep #$20
    bcc .L1
    jsr.w MapPiecesLay
    jsr.w MapTilesOwn
    bra MapPictureRedraw
.L1:
    phb
    lda.b #$7F
    pha
    plb
    jsr.w MapPartsClear
    rep #$20
    stz.b work_g
    jsr.w MapPieceLay
    plb

; @routine C0:CB90 MapPiecesLay
; WHAT IT DOES: Puts a map together from its pieces.
; HOW: The table at C8:5000 has where the list of each map begins, and with it
; where the one before ends. An entry has five bytes; one that begins a layer has
; a byte more in front, which the routine for the entry steps over.
; WAITS: no.
; Entry: the map's number in $DC. Exit: nothing.
    %at($C0CB90, $C0CB90)
MapPiecesLay:
    rep #$30
    lda.b map_number
    asl a
    tax
    lda.l map_piece_lists,x
    sta.b map_mosaic
    lda.l map_piece_lists+2,x
    sta.b map_pieces_end
    sep #$30
    lda.b #$C8
    sta.b map_sub_screens
    phb
    lda.b #$7F
    pha
    plb
.L1:
    jsr.w MapPieceTake
    rep #$30
    lda.b map_mosaic
    clc
    adc.w #$0005
    sta.b map_mosaic
    cmp.b map_pieces_end
    bcc .L1
    sep #$30
    plb
    rts

; @routine C0:CBC2 MapPartsClear
; WHAT IT DOES: Clears the lists of the small parts of a piece.
; HOW: 256 bytes at $7F:FF00.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0CBC2, $C0CBC2)
MapPartsClear:
    rep #$20
    sep #$10
    ldx.b #$00
    txa
.L1:
    sta.w map_work_area,x
    inx
    inx
    bne .L1
    rts

; @routine C0:CBD1 MapPieceTake
; WHAT IT DOES: Takes an entry of a map's list, and puts its piece into the map when
; a flag has the right value.
; HOW: A byte $FE or $FF in front begins the first or the second layer, and the
; entry's place becomes the place of that layer's map ($FF also notes in $B9 that
; there is a second layer). The entry has a flag's number, the lowest value it may
; have in the high digit and the highest in the low digit, then the piece's number
; in the first byte and the low bits of the two others, which are column and row
; above that. A piece of the second layer goes to the map at $4000.
; WAITS: no.
; Entry: $20 the entry's address. Exit: nothing.
    %at($C0CBD1, $C0CBD1)
MapPieceTake:
    jsr.w MapPartsClear
    sep #$30
    stz.b work_g
    stz.b work_h
    ldy.b #$00
    lda.b [map_mosaic],y
    cmp.b #$FE
    bcc .L4
    inc.b map_mosaic
    bne .L1
    inc.b map_main_screens
.L1:
    cmp.b #$FF
    beq .L2
    ldy.b #$03
    lda.b [map_mosaic],y
    lsr a
    sta.b layer_1_corner_x
    iny
    lda.b [map_mosaic],y
    lsr a
    sta.b layer_1_corner_y
    xba
    lda.b layer_1_corner_x
    asl a
    rep #$20
    lsr a
    sta.b layer_1_fields
    sep #$20
    stz.b work_d
    bra .L3
.L2:
    lda.b #$40
    sta.b work_d
    ldy.b #$03
    lda.b [map_mosaic],y
    lsr a
    sta.b film_from_or_corner_x
    iny
    lda.b [map_mosaic],y
    lsr a
    sta.b layer_2_corner_y
    ora.b #$80
    xba
    lda.b film_from_or_corner_x
    asl a
    rep #$20
    lsr a
    sta.b layer_2_fields
    sep #$20
    inc.b layer_2_scrolls
.L3:
    ldy.b #$00
    lda.b [map_mosaic],y
.L4:
    tax
    lda.l event_flags,x
    sta.b scratch_a
    iny
    lda.b [map_mosaic],y
    pha
    and.b #$0F
    sta.b scratch_b
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_c
    lda.b scratch_a
    cmp.b scratch_c
    bcs .L6
.L5:
    rts
.L6:
    cmp.b scratch_b
    beq .L7
    bcs .L5
.L7:
    iny
    lda.b work_d
    and.b #$40
    sta.b work_d
    lda.b [map_mosaic],y
    sta.b scratch_a
    iny
    lda.b [map_mosaic],y
    lsr a
    ror.b scratch_b
    asl a
    sta.b work_c
    iny
    lda.b [map_mosaic],y
    lsr a
    rol.b scratch_b
    rol.b scratch_b
    lsr a
    ora.b work_d
    sta.b work_d
    ror.b work_c

; @routine C0:CC72 MapPieceLay
; WHAT IT DOES: Puts one piece into the map, with the small parts that lie in it.
; HOW: The pieces are packed in four banks: the three words at the start of bank CD
; are the first numbers of banks CE, CF and CC, and the table from the third word
; on has their places. Two bytes in front are the size less 1, times 2. The first
; piece of a layer gives the map its size. When one of the two low bits is set, a
; list of up to eight small parts follows, each with a byte of its size and its
; packed data, ended by a byte from $F8 on, the last one by $FF; their places are
; noted in a list. Unpacking the piece notes where in it they belong, and they are
; unpacked over it one after the other, which may note some more. A part's
; address is made with the low byte of its offset alone, so that parts can only
; be in the first 256 bytes.
; WAITS: no.
; Entry: the piece's number in $00, its place in the map in $12. Exit: nothing.
    %at($C0CC72, $C0CC72)
MapPieceLay:
    rep #$20
    lda.b scratch_a
    and.w #$03FF
    ldx.b #$CD
    cmp.l map_piece_bank_starts
    bcc .L1
    inx
    cmp.l map_piece_bank_starts+2
    bcc .L1
    inx
    cmp.l map_piece_places
    bcc .L1
    ldx.b #$CC
.L1:
    stx.b work_p
    rep #$10
    asl a
    tax
    lda.l map_piece_places,x
    sta.b work_n
    sep #$30
    ldy.b #$00
    lda.b [work_n],y
    lsr a
    ror.b scratch_a
    inc a
    sta.b object_now
    iny
    lda.b [work_n],y
    iny
    lsr a
    rol.b scratch_a
    rol.b scratch_a
    inc a
    sta.b work_f
    lda.b layer_2_scrolls
    bne .L2
    lda.b layer_1_tiles_x
    bne .L3
    lda.b object_now
    sta.b layer_1_tiles_x
    lda.b work_f
    sta.b layer_1_tiles_y
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b map_wrap_height
    lda.b layer_1_tiles_x
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b map_wrap_width
    sep #$20
    bra .L3
.L2:
    lda.b layer_2_tiles_x
    bne .L3
    lda.b object_now
    sta.b layer_2_tiles_x
    lda.b work_f
    sta.b layer_2_tiles_y
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b second_wrap_or_hover_drift
    lda.b layer_2_tiles_x
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b map_second_wrap_width
    sep #$20
.L3:
    rep #$10
    lda.b scratch_a
    and.b #$03
    beq .L6
    ldx.w #$0000
.L4:
    lda.b [work_n],y
    sta.w map_work_area,x
    iny
    inx
    tya
    clc
    adc.b work_n
    sta.w map_work_area,x
    inx
    lda.b work_o
    adc.b #$00
    sta.w map_work_area,x
    inx
    lda.b work_p
    adc.b #$00
    sta.w map_work_area,x
    inx
.L5:
    lda.b [work_n],y
    iny
    cmp.b #$F8
    bcc .L5
    cmp.b #$FF
    bne .L4
.L6:
    rep #$20
    tya
    clc
    adc.b work_n
    sta.b work_n
    sep #$30
    bcc .L7
    inc.b work_p
.L7:
    jsr.w MapPieceUnpack
    sep #$30
    stz.b map_piece_note
.L8:
    ldx.b map_piece_note
    lda.w map_piece_part_places,x
    bne .L9
    rts
.L9:
    pha
    lda.w map_piece_part_places+2,x
    sta.b work_c
    lda.w map_piece_part_places+3,x
    sta.b work_d
    pla
    asl a
    asl a
    tax
    lda.w map_work_area,x
    pha
    and.b #$0F
    inc a
    sta.b object_now
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    sta.b work_f
    lda.w map_work_area+1,x
    sta.b work_n
    lda.w map_work_area+2,x
    sta.b work_o
    lda.w map_work_area+3,x
    sta.b work_p
    jsr.w MapPieceUnpack
    sep #$30
    lda.b map_piece_note
    clc
    adc.b #$04
    sta.b map_piece_note
    bra .L8

; @routine C0:CD93 MapPieceUnpack
; WHAT IT DOES: Unpacks a piece of a map, or a small part of one, into the map.
; HOW: The fields are filled in row by row until the piece is full. A byte below
; $C0 is a field. The others stand for more: $C0 to $DF repeats the field up to
; four back, up to eight times; $E0 copies from one or two rows above, as many as
; a second byte says, $E1 to $E7 up to eight from the row above; $E8 to $EF copies
; from up to 16 fields back, as many as a second byte says; $F0 with a second
; byte goes on counting up or down from the field before, $F1 to $F7 only up; $F8
; to $FF leaves the field and notes that a small part begins there.
; WAITS: no.
; Entry: the packed data's address in $1D, the size in $14 and $15, the place in
; the map in $12, the number of parts noted in $16. Exit: nothing.
    %at($C0CD93, $C0CD93)
MapPieceUnpack:
    sep #$30
    lda.b #$00
    sta.b scratch_e
.L1:
    ldy.b scratch_e
.L2:
    lda.b [work_n]
    inc.b work_n
    bne .L3
    inc.b work_o
    bne .L3
    inc.b work_p
.L3:
    ldy.b scratch_e
    cmp.b #$C0
    bcs .L5
    sta.b (work_c),y
.L4:
    iny
    sty.b scratch_e
    cpy.b object_now
    bcc .L2
    tya
    sbc.b object_now
    sta.b scratch_e
    rep #$20
    lda.b work_c
    clc
    adc.w #$0080
    sta.b work_c
    sep #$20
    dec.b work_f
    bne .L1
    rts
.L5:
    cmp.b #$E0
    bcs .L6
    pha
    and.b #$07
    tax
    pla
    lsr a
    lsr a
    lsr a
    and.b #$03
    inc a
    sta.b scratch_c
    jmp.w .L31
.L6:
    bne .L8
    lda.b [work_n]
    inc.b work_n
    bne .L7
    inc.b work_o
    bne .L7
    inc.b work_p
.L7:
    ldy.b scratch_e
    pha
    and.b #$80
    sta.b scratch_a
    stz.b scratch_b
    pla
    and.b #$7F
    tax
    rep #$20
    lda.b work_c
    sec
    sbc.b scratch_a
    sbc.w #$0080
    sta.b scratch_a
    sep #$20
    jmp.w .L21
.L8:
    cmp.b #$E8
    bcs .L9
    and.b #$07
    tax
    rep #$20
    lda.b work_c
    sec
    sbc.w #$0080
    sta.b scratch_a
    sep #$20
    jmp.w .L21
.L9:
    cmp.b #$F0
    bcs .L11
    and.b #$07
    sta.b scratch_c
    lda.b [work_n]
    inc.b work_n
    bne .L10
    inc.b work_o
    bne .L10
    inc.b work_p
.L10:
    ldy.b scratch_e
    cmp.b #$80
    rol.b scratch_c
    inc.b scratch_c
    and.b #$7F
    tax
    lda.b work_c
    sta.b scratch_a
    lda.b work_d
    sta.b scratch_b
    jmp.w .L27
.L11:
    bne .L13
    lda.b [work_n]
    inc.b work_n
    bne .L12
    inc.b work_o
    bne .L12
    inc.b work_p
.L12:
    ldy.b scratch_e
    cmp.b #$80
    php
    and.b #$7F
    bra .L15
.L13:
    cmp.b #$F8
    bcs .L14
    and.b #$07
    clc
    php
    bra .L15
.L14:
    and.b #$07
    pha
    asl a
    asl a
    tax
    lda.w map_work_area,x
    lda.b work_g
    inc.b work_g
    asl a
    asl a
    tax
    lda.b work_c
    clc
    adc.b scratch_e
    sta.w map_piece_part_places+2,x
    lda.b work_d
    sta.w map_piece_part_places+3,x
    pla
    ora.b #$80
    sta.w map_piece_part_places,x
    jmp.w .L4
.L15:
    tax
    dey
    lda.b (work_c),y
    cpy.b #$80
    bcc .L16
    tya
    clc
    adc.b object_now
    tay
    rep #$20
    lda.b work_c
    sec
    sbc.w #$0080
    sta.b scratch_a
    sep #$20
    lda.b (scratch_a),y
.L16:
    ldy.b scratch_e
    plp
    bcs .L19
.L17:
    inc a
    sta.b (work_c),y
    iny
    cpy.b object_now
    bcc .L18
    pha
    tya
    sbc.b object_now
    tay
    sta.b scratch_e
    rep #$20
    lda.b work_c
    clc
    adc.w #$0080
    sta.b work_c
    sep #$20
    pla
    dec.b work_f
    bne .L18
    rts
.L18:
    dex
    bpl .L17
    sty.b scratch_e
    jmp.w .L2
.L19:
    dec a
    sta.b (work_c),y
    iny
    cpy.b object_now
    bcc .L20
    pha
    tya
    sbc.b object_now
    tay
    sta.b scratch_e
    rep #$20
    lda.b work_c
    clc
    adc.w #$0080
    sta.b work_c
    sep #$20
    pla
    dec.b work_f
    bne .L20
    rts
.L20:
    dex
    bpl .L19
    sty.b scratch_e
    jmp.w .L2
.L21:
    txa
    stx.b scratch_c
    sec
    adc.b scratch_e
    cmp.b object_now
    bcs .L22
    sta.b scratch_e
    rep #$30
    tya
    clc
    adc.b scratch_a
    tax
    tya
    clc
    adc.b work_c
    tay
    lda.b scratch_c
    and.w #$007F
    mvn $7F,$7F
    sep #$30
    ldy.b scratch_e
    jmp.w .L2
.L22:
    sbc.b object_now
    sta.b scratch_e
    eor.b #$FF
    inc a
    clc
    adc.b scratch_c
    sta.b scratch_c
    rep #$30
    tya
    clc
    adc.b scratch_a
    tax
    tya
    clc
    adc.b work_c
    tay
    lda.b scratch_c
    and.w #$007F
.L23:
    mvn $7F,$7F
    lda.b scratch_a
    clc
    adc.w #$0080
    sta.b scratch_a
    lda.b work_c
    clc
    adc.w #$0080
    sta.b work_c
    sep #$30
    dec.b work_f
    bne .L24
    rts
.L24:
    ldy.b scratch_e
    beq .L26
    tya
    cmp.b object_now
    bcc .L25
    sbc.b object_now
    sta.b scratch_e
    rep #$30
    ldx.b scratch_a
    ldy.b work_c
    lda.b object_now
    and.w #$007F
    dec a
    bra .L23
.L25:
    rep #$30
    ldx.b scratch_a
    ldy.b work_c
    lda.b scratch_e
    and.w #$007F
    dec a
    mvn $7F,$7F
    sep #$30
    ldy.b scratch_e
.L26:
    jmp.w .L2
.L27:
    lda.b scratch_e
    sec
    sbc.b scratch_c
    sta.b scratch_c
    bcs .L28
    adc.b object_now
    sta.b scratch_c
    rep #$20
    lda.b scratch_a
    sec
    sbc.w #$0080
    sta.b scratch_a
    sep #$20
.L28:
    ldy.b scratch_c
    lda.b (scratch_a),y
    ldy.b scratch_e
    sta.b (work_c),y
    inc.b scratch_c
    lda.b scratch_c
    cmp.b object_now
    bcc .L29
    sbc.b object_now
    sta.b scratch_c
    rep #$20
    lda.b scratch_a
    clc
    adc.w #$0080
    sta.b scratch_a
    sep #$20
.L29:
    iny
    sty.b scratch_e
    cpy.b object_now
    bcc .L30
    tya
    sbc.b object_now
    tay
    sta.b scratch_e
    rep #$20
    lda.b work_c
    clc
    adc.w #$0080
    sta.b work_c
    sep #$20
    dec.b work_f
    bne .L30
    rts
.L30:
    dex
    bpl .L28
    jmp.w .L2
.L31:
    lda.b scratch_e
    sec
    sbc.b scratch_c
    tay
    lda.b (work_c),y
    bcs .L32
    tya
    adc.b object_now
    tay
    rep #$20
    lda.b work_c
    sec
    sbc.w #$0080
    sta.b scratch_a
    sep #$20
    lda.b (scratch_a),y
.L32:
    sta.b scratch_c
    ldy.b scratch_e
.L33:
    sta.b (work_c),y
    iny
    cpy.b object_now
    bcc .L35
    tya
    sbc.b object_now
    tay
    rep #$20
    lda.b work_c
    clc
    adc.w #$0080
    sta.b work_c
    sep #$20
    dec.b work_f
    bne .L34
    rts
.L34:
    lda.b scratch_c
.L35:
    dex
    bpl .L33
    sty.b scratch_e
    jmp.w .L2

; @routine C0:D037 MapTilesOwn
; WHAT IT DOES: Gives each field that can change by itself a tile of its own.
; HOW: Those are the fields whose tile has the top bit set in the first word of its
; ground at $7F:B800, and for the second layer, when there is one, at $7F:BC00.
; WAITS: no.
; Entry: the maps of the layers put together. Exit: nothing.
    %at($C0D037, $C0D037)
MapTilesOwn:
    sep #$30
    phb
    lda.b #$7F
    pha
    plb
    lda.b layer_1_tiles_x
    sta.b work_c
    lda.b layer_1_tiles_y
    sta.b object_now
    stz.b work_d
    stz.b work_f
    rep #$30
    lda.b layer_1_fields
    sta.b work_a
    ldx.w #$0000
    stx.b work_i
    txy
.L1:
    lda.b (work_a),y
    and.w #$00FF
    asl a
    asl a
    tax
    lda.w map_tile_grounds,x
    bpl .L2
    jsl low(MapTileCopyFirst)
.L2:
    iny
    cpy.b work_c
    bcc .L1
    lda.b work_a
    clc
    adc.w #$0080
    sta.b work_a
    ldy.w #$0000
    dec.b object_now
    bne .L1
    sep #$30
    lda.b layer_2_tiles_x
    beq .L5
    lda.b layer_2_tiles_x
    sta.b work_c
    lda.b layer_2_tiles_y
    sta.b object_now
    stz.b work_d
    stz.b work_f
    rep #$30
    lda.b layer_2_fields
    sta.b work_a
    ldx.w #$0000
    stx.b work_i
    txy
.L3:
    lda.b (work_a),y
    and.w #$00FF
    asl a
    asl a
    tax
    lda.w map_second_tile_grounds,x
    bpl .L4
    jsl low(MapTileCopySecond)
.L4:
    iny
    cpy.b work_c
    bcc .L3
    lda.b work_a
    clc
    adc.w #$0080
    sta.b work_a
    ldy.w #$0000
    dec.b object_now
    bne .L3
.L5:
    sep #$30
    plb
    rts
