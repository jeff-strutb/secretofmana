; A follower who is stuck: looking for a way round what stands before him.

; @routine C1:B729 ObjectFindDetour
; WHAT IT DOES: Makes a follower who cannot get on walk round what is in his way.
; HOW: Takes the map and the tile table of the level he is on, works out the cell
; he stands in, and goes on by his direction: straight up or down, straight
; across, or slanting. One who stands still is left alone.
; WAITS: no.
; Entry: the object's record. Exit: values nobody wants.
    %at($C1B729, $C1B729)
ObjectFindDetour:
    tyx
    stx.b work_a
    sep #$20
    lda.w object_plane,x
    cmp.b #$80
    and.b #$03
    sta.b scratch_e
    rep #$20
    bcs .L1
    lda.w #$0000
    sta.b scratch_k
    lda.w #$B800
    sta.b scratch_n
    bra .L2
.L1:
    lda.w #$4000
    sta.b scratch_k
    lda.w #$BC00
    sta.b scratch_n
.L2:
    lda.w object_speed_x,x
    sta.b scratch_g
    beq .L3
    lda.w object_x,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_i
    lda.w object_y,x
    and.w #$0FF0
    asl a
    asl a
    asl a
    ora.b scratch_i
    sta.b scratch_i
    sep #$20
    lda.b #$7F
    sta.b scratch_m
    sta.b scratch_p
    lda.b scratch_g
    beq .L5
    lda.b scratch_h
    beq .L4
    bne .L6
.L3:
    rtl
.L4:
    jsr.w ObjectDetourUpDown
    rtl
.L5:
    jsr.w ObjectDetourAcross
    rtl
.L6:
    jsr.w ObjectDetourTurnBack
    rtl

; @routine C1:B78D ObjectDetourAcross
; WHAT IT DOES: For one who walks straight up or down: looks to one side for a way
; past, and walks there.
; HOW: The side changes each time. The first of four cells that is free, and free
; before it too, decides: he goes 3 dots a frame aside for 6 frames a cell and 2
; more. If none is, nothing happens and the other side has its turn next time.
; WAITS: no.
; Entry: the object's record. Exit: values nobody wants.
    %at($C1B78D, $C1B78D)
ObjectDetourAcross:
    sep #$20
    lda.b scratch_i
    asl a
    sta.b scratch_c
    lda.b scratch_i+1
    rol a
    bit.b scratch_h
    bmi .L1
    inc a
    cmp.b layer_1_tiles_y
    bcc .L2
    sbc.b layer_1_tiles_y
    bra .L2
.L1:
    dec a
    bpl .L2
    clc
    adc.b layer_1_tiles_y
.L2:
    lsr a
    sta.b scratch_d
    ror.b scratch_c
    lda.b #$01
    sta.b scratch_f
    lda.w object_detour_and_hits,x
    eor.b #$01
    sta.w object_detour_and_hits,x
    lsr a
    bcs .L4
    jsr.w ObjectDetourLookRight
    bcc .L3
    inc.b scratch_f
    jsr.w ObjectDetourLookRight
    bcc .L3
    inc.b scratch_f
    jsr.w ObjectDetourLookRight
    bcc .L3
    inc.b scratch_f
    jsr.w ObjectDetourLookRight
    bcc .L3
    rts
.L3:
    sep #$20
    lda.b #$03
    bra .L6
.L4:
    jsr.w ObjectDetourLookLeft
    bcc .L5
    inc.b scratch_f
    jsr.w ObjectDetourLookLeft
    bcc .L5
    inc.b scratch_f
    jsr.w ObjectDetourLookLeft
    bcc .L5
    inc.b scratch_f
    jsr.w ObjectDetourLookLeft
    bcc .L5
    rts
.L5:
    sep #$20
    lda.b #$83
.L6:
    sta.w object_speed_x,x
    lda.b scratch_f
    asl a
    sta.b scratch_f
    asl a
    adc.b scratch_f
    clc
    adc.b #$02
    sta.w object_stun,x
    rts

; @routine C1:B810 ObjectDetourLookLeft
; WHAT IT DOES: Looks at the cell one further to the left, and the one before it.
; HOW: One column down, and round the edge of the map if need be.
; WAITS: no.
; Entry: the cells in $08 and $02. Exit: c set if one is closed; the rest nobody wants.
    %at($C1B810, $C1B810)
ObjectDetourLookLeft:
    sep #$20
    lda.b scratch_i
    and.b #$7F
    dec a
    bpl ObjectDetourLookColumn
    clc
    adc.b layer_1_tiles_x
    bra ObjectDetourLookColumn

; @routine C1:B81E ObjectDetourLookRight
; WHAT IT DOES: Looks at the cell one further to the right, and the one before it.
; HOW: One column up, and round the edge of the map if need be.
; WAITS: no.
; Entry: the cells in $08 and $02. Exit: c set if one is closed; the rest nobody wants.
    %at($C1B81E, $C1B81E)
ObjectDetourLookRight:
    sep #$20
    lda.b scratch_i
    and.b #$7F
    inc a
    cmp.b layer_1_tiles_x
    bcc ObjectDetourLookColumn
    sbc.b layer_1_tiles_x

; @routine C1:B82B ObjectDetourLookColumn
; WHAT IT DOES: Goes to another column with both cells and looks at them.
; HOW: Puts the column under bit 7 of each cell number, which belongs to the row.
; WAITS: no.
; Entry: the column. Exit: c set if a cell is closed; the rest nobody wants.
    %at($C1B82B, $C1B82B)
ObjectDetourLookColumn:
    bit.b scratch_i
    bpl .L1
    ora.b #$80
.L1:
    sta.b scratch_i
    and.b #$7F
    bit.b scratch_c
    bpl .L2
    ora.b #$80
.L2:
    sta.b scratch_c

; @routine C1:B83D ObjectDetourLookBoth
; WHAT IT DOES: Tells if both cells are open to the object.
; HOW: The one before it first; if that is closed the other is not looked at.
; WAITS: no.
; Entry: the cells in $02 and $08. Exit: c set if one is closed; the rest nobody wants.
    %at($C1B83D, $C1B83D)
ObjectDetourLookBoth:
    rep #$20
    ldy.b scratch_c
    jsr.w ObjectDetourLookCell
    bcc .L1
    rts
.L1:
    rep #$20
    ldy.b scratch_i

; @routine C1:B84B ObjectDetourLookCell
; WHAT IT DOES: Tells if a cell of the map is closed to the object.
; HOW: The low three bits of the tile's first byte: 3 is closed to all, 1 and 2 to
; one who is on the other level ($04). Otherwise a tile with a slanting edge, 1
; in the high half of its third byte, counts as closed too.
; WAITS: no.
; Entry: the cell. Exit: c set if it is closed; the rest nobody wants.
    %at($C1B84B, $C1B84B)
ObjectDetourLookCell:
    lda.b [scratch_k],y
    and.w #$00FF
    asl a
    asl a
    tay
    sep #$20
    lda.b [scratch_n],y
    and.b #$07
    beq .L1
    cmp.b #$04
    bcs .L1
    cmp.b #$03
    beq .L2
    eor.b scratch_e
    cmp.b #$03
    beq .L2
.L1:
    iny
    iny
    lda.b [scratch_n],y
    and.b #$F0
    cmp.b #$10
    beq .L2
    clc
    rts
.L2:
    sec
    rts

; @routine C1:B877 ObjectDetourUpDown
; WHAT IT DOES: For one who walks straight across: looks above or below for a way
; past, and walks there.
; HOW: As ObjectDetourAcross, with 6 frames a cell and 8 more.
; WAITS: no.
; Entry: the object's record. Exit: values nobody wants.
    %at($C1B877, $C1B877)
ObjectDetourUpDown:
    sep #$20
    lda.b scratch_i
    and.b #$7F
    bit.b scratch_g
    bmi .L1
    inc a
    cmp.b layer_1_tiles_x
    bcc .L2
    sbc.b layer_1_tiles_x
    bra .L2
.L1:
    dec a
    bpl .L2
    clc
    adc.b layer_1_tiles_x
.L2:
    bit.b scratch_i
    bpl .L3
    ora.b #$80
.L3:
    sta.b scratch_c
    lda.b #$01
    sta.b scratch_f
    lda.w object_detour_and_hits,x
    eor.b #$01
    sta.w object_detour_and_hits,x
    lsr a
    bcs .L5
    jsr.w ObjectDetourLookDown
    bcc .L4
    inc.b scratch_f
    jsr.w ObjectDetourLookDown
    bcc .L4
    inc.b scratch_f
    jsr.w ObjectDetourLookDown
    bcc .L4
    inc.b scratch_f
    jsr.w ObjectDetourLookDown
    bcc .L4
    rts
.L4:
    sep #$20
    lda.b #$03
    bra .L7
.L5:
    jsr.w ObjectDetourLookUp
    bcc .L6
    inc.b scratch_f
    jsr.w ObjectDetourLookUp
    bcc .L6
    inc.b scratch_f
    jsr.w ObjectDetourLookUp
    bcc .L6
    inc.b scratch_f
    jsr.w ObjectDetourLookUp
    bcc .L6
    rts
.L6:
    sep #$20
    lda.b #$83
.L7:
    sta.w object_speed_y,x
    lda.b scratch_f
    asl a
    sta.b scratch_f
    asl a
    adc.b scratch_f
    clc
    adc.b #$08
    sta.w object_stun,x
    rts

; @routine C1:B8F9 ObjectDetourLookUp
; WHAT IT DOES: Looks at the cell one further up, and the one before it.
; HOW: One row less, and round the edge of the map if need be.
; WAITS: no.
; Entry: the cells in $08 and $02. Exit: c set if one is closed; the rest nobody wants.
    %at($C1B8F9, $C1B8F9)
ObjectDetourLookUp:
    sep #$20
    asl.b scratch_c
    asl.b scratch_i
    lda.b scratch_i+1
    rol a
    dec a
    bpl ObjectDetourLookRow
    clc
    adc.b layer_1_tiles_y
    bra ObjectDetourLookRow

; @routine C1:B90A ObjectDetourLookDown
; WHAT IT DOES: Looks at the cell one further down, and the one before it.
; HOW: One row more, and round the edge of the map if need be.
; WAITS: no.
; Entry: the cells in $08 and $02. Exit: c set if one is closed; the rest nobody wants.
    %at($C1B90A, $C1B90A)
ObjectDetourLookDown:
    sep #$20
    asl.b scratch_c
    asl.b scratch_i
    lda.b scratch_i+1
    rol a
    inc a
    cmp.b layer_1_tiles_y
    bcc ObjectDetourLookRow
    sbc.b layer_1_tiles_y

; @routine C1:B91A ObjectDetourLookRow
; WHAT IT DOES: Goes to another row with both cells and looks at them.
; HOW: Shifts the row into both cell numbers, whose low bytes wait shifted up by
; one: its lowest bit becomes bit 7 there, the rest is the high byte.
; WAITS: no.
; Entry: the row. Exit: c set if a cell is closed; the rest nobody wants.
    %at($C1B91A, $C1B91A)
ObjectDetourLookRow:
    lsr a
    sta.b scratch_i+1
    sta.b scratch_d
    ror.b scratch_i
    lda.b scratch_i
    asl a
    ror.b scratch_c
    brl ObjectDetourLookBoth

; @routine C1:B929 ObjectDetourTurnBack
; WHAT IT DOES: For one who walks slanting: sends him the other way up or down.
; HOW: Turns the direction of the speed down round for 32 frames, and starts to
; count anew how often he is stopped.
; WAITS: no.
; Entry: the object's record. Exit: the 32 frames.
    %at($C1B929, $C1B929)
ObjectDetourTurnBack:
    sep #$20
    lda.b #$00
    sta.w object_blocked,x
    lda.w object_speed_y,x
    eor.b #$80
    sta.w object_speed_y,x
    lda.b #$20
    sta.w object_stun,x
    rts
