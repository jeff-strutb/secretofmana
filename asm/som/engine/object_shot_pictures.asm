; The pictures of the three shots a spell sends out, made from one held picture.

; @routine C0:F9F1 MagicShotPieces
; WHAT IT DOES: Makes the pieces of a held picture for a spell's shots, and for shots
; with sprites of their own puts the three pictures together.
; HOW: A piece is two bytes, down and across, the top bit of each a mirror flag; it is
; shifted, turned with the object and written as a finished sprite at $C000. Tiles go two
; on for each piece and past every second row. Then the kind of shot at $E110 counts:
; 1 and from 5 on that is all, 0, 2 and 3 get their turned pictures in another routine.
; For kind 4 only one shot's pieces are made at a time: its list of tiles is kept at
; $C060, by its place $E11C times two, the kept lists of the other two are put behind the
; new one so that all are sent, $E084 counts the pieces of all three, and the tiles in
; the other two's sprites are numbered on from the last one of the new picture.
; WAITS: no.
; Entry: x half the record's offset, for kind 4 with the shot's place in it, y the number
; of pieces; the record in $14, the data at the pointer $10, flips in $02, flags in $05,
; the shift in $0A and $0B, tile and attributes in $0C and $0D. Exit: a (its high byte is
; wanted), x and y as the last step leaves them.
    %at($C0F9F1, $C0F9F1)
MagicShotPieces:
    rep #$20
    lda.b [work_a]
    inc.b work_a
    inc.b work_a
    sep #$20
    xba
    asl a
    ror.b scratch_b
    xba
    asl a
    ror.b scratch_b
    cmp.b #$80
    bcc .L2
    bit.b scratch_f
    bvs .L1
    ror a
.L1:
    clc
    adc.b scratch_k+1
    bit.b scratch_c
    bmi .L4
    bpl .L5
.L2:
    bit.b scratch_f
    bvs .L3
    lsr a
.L3:
    clc
    adc.b scratch_k+1
    bit.b scratch_c
    bpl .L5
.L4:
    clc
    adc.b #$0F
    eor.b #$FF
.L5:
    xba
    bpl .L7
    bit.b scratch_f
    bvs .L6
    sec
    ror a
.L6:
    clc
    adc.b scratch_k
    bit.b scratch_c
    bvs .L9
    bvc .L10
.L7:
    bit.b scratch_f
    bvs .L8
    lsr a
.L8:
    clc
    adc.b scratch_k
    bit.b scratch_c
    bvc .L10
.L9:
    clc
    adc.b #$0F
    eor.b #$FF
.L10:
    rep #$20
    sta.w object_held_sprites,x
    sep #$20
    lda.b scratch_b
    eor.b scratch_c
    and.b #$C0
    ora.b scratch_n
    sta.w object_held_sprites+3,x
    lda.b scratch_m
    sta.w held_glide_sums,x
    clc
    adc.b #$02
    bit.b #$10
    beq .L11
    adc.b #$10
    bcc .L11
    inc.b scratch_n
.L11:
    sta.b scratch_m
    inx
    inx
    inx
    inx
    dey
    beq .L12
    brl MagicShotPieces
.L12:
    ldx.b object_now
    sep #$20
    lda.w shot_kind,x
    cmp.b #$04
    beq .L13
    brl .L22
.L13:
    lda.w object_held_pieces,x
    asl a
    asl a
    sta.w shot_speed,x
    rep #$20
    and.w #$007F
    sta.b scratch_a
    phx
    txa
    lsr a
    sta.b scratch_c
    ldy.w object_held_tiles,x
    lda.w object_free_speed_x,x
    asl a
    ora.b scratch_c
    tax
.L14:
    lda.w scratch_a,y
    sta.w object_shot_lists,x
    inx
    inx
    iny
    iny
    dec.b scratch_a
    bne .L14
    plx
    phx
    lda.w second_shot_speed,x
    and.w #$007F
    sta.b scratch_a
    lda.w second_shot_sprites,x
    asl a
    ora.b scratch_c
    tax
.L15:
    lda.w object_shot_lists,x
    sta.w scratch_a,y
    iny
    iny
    inx
    inx
    dec.b scratch_a
    bne .L15
    plx
    phx
    lda.w third_shot_speed,x
    and.w #$007F
    sta.b scratch_a
    lda.w third_shot_sprites,x
    asl a
    ora.b scratch_c
    tax
.L16:
    lda.w object_shot_lists,x
    sta.w scratch_a,y
    iny
    iny
    inx
    inx
    dec.b scratch_a
    bne .L16
    plx
    sep #$20
    lda.w shot_speed,x
    clc
    adc.w second_shot_speed,x
    adc.w third_shot_speed,x
    lsr a
    lsr a
    sta.w object_held_pieces,x
    rep #$20
    lda.w shot_speed,x
    and.w #$007F
    dec a
    dec a
    clc
    adc.w object_free_speed_x,x
    ora.b scratch_c
    tay
    lda.w object_held_sprites,y
    and.w #$01FF
    sta.b scratch_e
    lda.w second_shot_speed,x
    and.w #$007F
    lsr a
    lsr a
    sta.b scratch_a
    lda.w second_shot_sprites,x
    ora.b scratch_c
    tay
.L17:
    lda.b scratch_e
    clc
    adc.w #$0002
    bit.w #$0010
    beq .L18
    adc.w #$0010
.L18:
    sta.b scratch_e
    lda.w held_glide_sums,y
    and.w #$FE00
    ora.b scratch_e
    sta.w held_glide_sums,y
    iny
    iny
    iny
    iny
    dec.b scratch_a
    bne .L17
    lda.w third_shot_speed,x
    and.w #$007F
    lsr a
    lsr a
    sta.b scratch_a
    lda.w third_shot_sprites,x
    ora.b scratch_c
    tay
.L19:
    lda.b scratch_e
    clc
    adc.w #$0002
    bit.w #$0010
    beq .L20
    adc.w #$0010
.L20:
    sta.b scratch_e
    lda.w held_glide_sums,y
    and.w #$FE00
    ora.b scratch_e
    sta.w held_glide_sums,y
    iny
    iny
    iny
    iny
    dec.b scratch_a
    bne .L19
.L21:
    rts
.L22:
    bcs .L23
    cmp.b #$01
    beq .L21
    jsl low(MagicShotTurnPictures)
    rts
.L23:
    rts
