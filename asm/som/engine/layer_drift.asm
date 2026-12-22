; Entering a map: how its two layers follow each other and drift by themselves.

; @routine C2:A6C5 MapDriftSetUpFar
; WHAT IT DOES: Sets up how the layers of a map move, for callers in another bank.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the number of the movement in $80. Exit: nothing.
    %at($C2A6C5, $C2A6C5)
MapDriftSetUpFar:
    jsr.w MapDriftSetUp
    rtl

; @routine C2:A6C9 MapDriftSetUp
; WHAT IT DOES: Sets up how the layers of a map follow each other and drift.
; HOW: Four bytes for each number of a movement. The first has two bits for each layer
; and direction, how it follows the other layer. The second and third are the movements
; of the first and the second layer by themselves, a digit across and one down. If the
; layer's digit of the fourth is not 0, the layer sways instead. A layer the map does not
; have gets nothing.
; WAITS: no.
; Entry: the number in $80, the widths of the layers in $9C and $A0. Exit: nothing; $80
; then holds the first byte.
    %at($C2A6C9, $C2A6C9)
MapDriftSetUp:
    sep #$30
    lda.b #$00
    tax
.L1:
    sta.w layer_follow_way,x
    inx
    cpx.b #$40
    bcc .L1
    lda.b layer_movement
    asl a
    asl a
    tax
    lda.l layer_movements,x
    ldy.b layer_1_tiles_x
    bne .L2
    and.b #$F0
.L2:
    ldy.b layer_2_tiles_x
    bne .L3
    and.b #$0F
.L3:
    sta.b layer_movement
    and.b #$03
    sta.w layer_follow_way
    lda.b layer_movement
    lsr a
    lsr a
    and.b #$03
    sta.w layer_1_follow_way_y
    lda.b layer_movement
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$03
    sta.w layer_2_follow_way_x
    lda.b layer_movement
    asl a
    rol a
    rol a
    and.b #$03
    sta.w layer_2_follow_way_y
    ldy.b #$00
    lda.b layer_1_tiles_x
    beq .L5
    lda.l layer_movements+3,x
    and.b #$0F
    beq .L4
    jsr.w MapDriftByWave
    bra .L5
.L4:
    lda.l layer_movements+1,x
    and.b #$0F
    jsr.w MapDriftByNumber
    ldy.b #$10
    lda.l layer_movements+1,x
    lsr a
    lsr a
    lsr a
    lsr a
    jsr.w MapDriftByNumber
.L5:
    ldy.b #$20
    lda.b layer_2_tiles_x
    beq .L7
    lda.l layer_movements+3,x
    lsr a
    lsr a
    lsr a
    lsr a
    beq .L6
    jsr.w MapDriftByWave
    bra .L7
.L6:
    lda.l layer_movements+2,x
    and.b #$0F
    jsr.w MapDriftByNumber
    ldy.b #$30
    lda.l layer_movements+2,x
    lsr a
    lsr a
    lsr a
    lsr a
    jsr.w MapDriftByNumber
.L7:
    rts

; @routine C2:A765 MapDriftByNumber
; WHAT IT DOES: Gives one direction of a layer its movement by a number from 0 to 15.
; HOW: 0 is none. 8 is a slow wave, taken from the frame counter so that it is another one
; each time. The rest is steady, from 9 on backwards: 1 a third of a dot a frame, 2 half
; a dot, 3 to 6 one to four dots, 7 eight. For 2 the original also stores $80 as the
; whole dots.
; WAITS: no.
; Entry: the number, the record's offset. Exit: nothing.
    %at($C2A765, $C2A765)
MapDriftByNumber:
    and.b #$0F
    beq .L5
    cmp.b #$08
    beq .L6
    bcc .L1
    pha
    lda.b #$80
    sta.w layer_drift_back,y
    pla
.L1:
    pha
    lda.b #$02
    sta.w layer_own_motion,y
    pla
    and.b #$07
    dec a
    bne .L2
    lda.b #$55
    sta.w layer_drift_speed,y
    rts
.L2:
    dec a
    bne .L3
    lda.b #$80
    sta.w layer_drift_speed,y
.L3:
    cmp.b #$05
    bne .L4
    lda.b #$08
.L4:
    sta.w layer_drift_speed+1,y
.L5:
    rts
.L6:
    lda.b #$01
    sta.w layer_own_motion,y
    sep #$10
    rep #$20
    lda.b frame_counter
    inc.b frame_counter
    and.w #$13FF
    jmp.w MapDriftSetWave

; @routine C2:A7AD MapDriftByWave
; WHAT IT DOES: Lets a layer sway across and down.
; HOW: Two words tell the waves. An original bug: they are read by the number of the
; whole movement, not by that of the wave, so they are its own four bytes. And the two
; marks go one record too far, to the second direction and the one after it.
; WAITS: no.
; Entry: the offset of the movement's four bytes, the record's offset. Exit: nothing.
    %at($C2A7AD, $C2A7AD)
MapDriftByWave:
    and.b #$0F
    asl a
    phx
    rep #$20
    lda.l layer_movements_mirror,x
    jsr.w MapDriftSetWave
    rep #$20
    tya
    clc
    adc.w #$0010
    tay
    lda.l layer_movements_mirror+2,x
    jsr.w MapDriftSetWave
    sep #$20
    lda.b #$03
    sta.w layer_own_motion,y
    sta.w next_layer_own_motion,y
    plx
    rts

; @routine C2:A7D5 MapDriftSetWave
; WHAT IT DOES: Sets one direction of a layer to a wave.
; HOW: Bits 0 to 4 are where the wave starts, in steps of 32 of its 1024; bits 5 to 7 how
; far it goes, 1 to 8; the high byte how fast it runs, 1 to 256.
; WAITS: no.
; Entry: the wave, the record's offset. Exit: nothing.
    %at($C2A7D5, $C2A7D5)
MapDriftSetWave:
    rep #$20
    pha
    and.w #$001F
    xba
    lsr a
    lsr a
    lsr a
    sta.w layer_wave_place,y
    pla
    sep #$20
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    sta.w layer_wave_size,y
    xba
    rep #$20
    and.w #$00FF
    inc a
    sta.w layer_wave_speed,y
    lda.w #$0000
    sta.w layer_drift_speed,y
    sep #$20
    rts
