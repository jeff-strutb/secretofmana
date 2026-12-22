; Tiles of the map that need a copy of their own: the copies get the tile numbers from $C0 on.

; @routine C2:B517 MapTileCopyFirst
; WHAT IT DOES: Gives a field of the first layer a tile of its own, a copy of the one it has.
; HOW: A tile has four bytes of ground at $7F:B800 and four words of picture at $7F:C000. Both are
; copied to the next free tile of the last 64, whose number then goes into the map.
; WAITS: no.
; Entry: four times the tile's number, the field in the row whose address is in $10, four times the number
; of copies so far in $18. Exit: nothing; $18 is 4 more.
    %at($C2B517, $C2B517)
MapTileCopyFirst:
    phy
    ldy.b work_i
    lda.w map_tile_grounds,x
    sta.w map_tile_grounds+768,y
    lda.w map_tile_grounds+2,x
    sta.w map_tile_grounds+770,y
    txa
    asl a
    tax
    tya
    asl a
    tay
    lda.w map_tile_pictures,x
    sta.w map_tile_pictures+1536,y
    lda.w map_tile_pictures+2,x
    sta.w map_tile_pictures+1538,y
    lda.w map_tile_pictures+4,x
    sta.w map_tile_pictures+1540,y
    lda.w map_tile_pictures+6,x
    sta.w map_tile_pictures+1542,y
    ply
    sep #$20
    lda.b work_i
    lsr a
    lsr a
    ora.b #$C0
    sta.b (work_a),y
    rep #$20
    lda.b work_i
    clc
    adc.w #$0004
    sta.b work_i
    rtl

; @routine C2:B55A MapTileCopySecond
; WHAT IT DOES: The same for the second layer.
; HOW: The ground is at $7F:BC00 there and the pictures at $7F:C800.
; WAITS: no.
; Entry: four times the tile's number, the field in the row whose address is in $10, four times the number
; of copies so far in $18. Exit: nothing; $18 is 4 more.
    %at($C2B55A, $C2B55A)
MapTileCopySecond:
    phy
    ldy.b work_i
    lda.w map_second_tile_grounds,x
    sta.w map_second_tile_grounds+768,y
    lda.w map_second_tile_grounds+2,x
    sta.w map_second_tile_grounds+770,y
    txa
    asl a
    tax
    tya
    asl a
    tay
    lda.w map_second_tile_pictures,x
    sta.w map_second_tile_pictures+1536,y
    lda.w map_second_tile_pictures+2,x
    sta.w map_second_tile_pictures+1538,y
    lda.w map_second_tile_pictures+4,x
    sta.w map_second_tile_pictures+1540,y
    lda.w map_second_tile_pictures+6,x
    sta.w map_second_tile_pictures+1542,y
    ply
    sep #$20
    lda.b work_i
    lsr a
    lsr a
    ora.b #$C0
    sta.b (work_a),y
    rep #$20
    lda.b work_i
    clc
    adc.w #$0004
    sta.b work_i
    rtl
