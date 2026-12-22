; The records of the objects behind the heroes, emptied and given their room for pictures.

; @routine C0:E1A2 ObjectSetPalettePlacesFar
; WHAT IT DOES: Door for other banks to the routine that gives the three objects
; of a map with few objects their places in the palettes.
; HOW: A call and a far return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0E1A2, $C0E1A2)
ObjectSetPalettePlacesFar:
    rep #$20
    jsr.w ObjectSetPalettePlaces
    rtl

; @routine C0:E1A8 ObjectRecordsClear
; WHAT IT DOES: Empties all object records but the heroes' and the table of the
; map's objects, and gives each record its own room for pictures.
; HOW: The records from $E600 to $F7FF are cleared from the end, every word
; twice, for no reason that shows; then $C800 to $CB3F. Each record then gets
; where its lists of tiles to send lie ($6E, $6C) and its first tiles in the
; sprites' pictures ($8A, $86), the latter turned over with the bits in $98.
; There are three records with much room when bit 7 of $ED is set, else nine with
; little.
; WAITS: no.
; Entry: nothing. Exit: the address of the map's object list in $0D.
    %at($C0E1A8, $C0E1A8)
ObjectRecordsClear:
    rep #$30
    lda.w map_object_list
    sta.b scratch_n
    lda.w #$0000
    ldx.w #$11FE
.L1:
    sta.w first_enemy_state,x
    sta.w first_enemy_state,x
    dex
    dex
    bpl .L1
    ldx.w #$00FE
.L2:
    sta.w place_table,x
    sta.w place_table+256,x
    sta.w place_table+512,x
    dex
    dex
    bpl .L2
    ldx.w #$003E
.L3:
    sta.w empty_tiles,x
    dex
    dex
    bpl .L3
    sep #$20
    bit.b map_has_fights
    rep #$20
    bpl .L4
    lda.w #$0E60
    sta.w first_enemy_body_tiles
    lda.w #$0EC0
    sta.w object_count_or_ground+110
    lda.w #$0F20
    sta.w object_count_or_ground+622
    lda.w #$0D60
    sta.w first_enemy_held_tiles
    lda.w #$0DB0
    sta.w object_count_or_ground+108
    lda.w #$0E00
    sta.w object_count_or_ground+620
    lda.w #$0A40
    eor.b object_tiles_flip
    sta.w first_enemy_body_tile
    lda.w #$08C8
    eor.b object_tiles_flip
    sta.w first_enemy_held_tile
    lda.w #$0C68
    eor.b object_tiles_flip
    sta.w object_count_or_ground+138
    lda.w #$08EC
    eor.b object_tiles_flip
    sta.w object_count_or_ground+134
    lda.w #$0EA0
    eor.b object_tiles_flip
    sta.w object_count_or_ground+650
    lda.w #$0920
    eor.b object_tiles_flip
    sta.w object_count_or_ground+646
    jmp.w ObjectSetPalettePlaces
.L4:
    lda.w #$0E60
    sta.w first_enemy_body_tiles
    lda.w #$0E80
    sta.w object_count_or_ground+110
    lda.w #$0EA0
    sta.w object_count_or_ground+622
    lda.w #$0EC0
    sta.w flight_ground_shown+110
    lda.w #$0EE0
    sta.w flight_ground_shown+622
    lda.w #$0F00
    sta.w light_ring_edges+78
    lda.w #$0F20
    sta.w light_ring_next_edges+78
    lda.w #$0F40
    sta.w flight_moving_pictures+1134
    lda.w #$0F60
    sta.w flight_moving_pictures+1646
    lda.w #$0840
    eor.b object_tiles_flip
    sta.w first_enemy_body_tile
    clc
    adc.w #$0008
    sta.w object_count_or_ground+138
    adc.w #$0018
    sta.w object_count_or_ground+650
    adc.w #$0008
    sta.w flight_ground_shown+138
    adc.w #$0018
    sta.w flight_ground_shown+650
    adc.w #$0008
    sta.w light_ring_edges+106
    adc.w #$0018
    sta.w light_ring_next_edges+106
    adc.w #$0008
    sta.w flight_moving_pictures+1162
    adc.w #$0018
    sta.w flight_moving_pictures+1674
    rts

; @routine C0:E2A8 ObjectSetPalettePlaces
; WHAT IT DOES: Gives the first three objects behind the heroes the places of
; their colours in the sprites' palettes.
; HOW: $F8 of the record gets colour 1 of palettes 5, 6 and 7, $FA room for five
; colours each in palette 4. With a value in $98 the other half of the palettes
; is used.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0E2A8, $C0E2A8)
ObjectSetPalettePlaces:
    rep #$30
    lda.w #$00A2
    ldy.b object_tiles_flip
    beq .L1
    eor.w #$0080
.L1:
    sta.w first_enemy_colours_at
    clc
    adc.w #$0020
    sta.w object_count_or_ground+248
    clc
    adc.w #$0020
    sta.w object_count_or_ground+760
    lda.w #$0082
    ldy.b object_tiles_flip
    beq .L2
    eor.w #$0080
.L2:
    sta.w first_enemy_few_colours_at
    clc
    adc.w #$000A
    sta.w object_count_or_ground+250
    clc
    adc.w #$000A
    sta.w object_count_or_ground+762
    rts
