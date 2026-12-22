; Object pictures: tiles of 3 planes in ROM made into the 4 planes the screen wants.

; @routine C1:C583 ObjectTilesUnpackBySet
; WHAT IT DOES: Unpacks tiles into work RAM with one of three sets of colours.
; HOW: Chooses the routine by the high byte: 0 colours 0 to 5, 1 colours 6 to
; 11, else colours 10 to 15. The packed tiles are read through the data bank,
; which the one caller has set to D4.
; WAITS: no.
; Entry: how many tiles in the low byte and the set in the high one, the place
; behind $7E:2000 they go to, the packed tiles in bank D4. Exit: nothing.
    %at($C1C583, $C1C583)
ObjectTilesUnpackBySet:
    sep #$20
    sta.b scratch_i
    xba
    bne .L1
    jsr.w ObjectTilesColoursFirst
    rtl
.L1:
    dec a
    bne .L2
    jsr.w ObjectTilesColoursSecond
    rtl
.L2:
    jsr.w ObjectTilesColoursThird
    rtl

; @routine C1:C599 ObjectTilesUnpack
; WHAT IT DOES: Unpacks the tiles of an object into the room its record has in work RAM.
; HOW: The record's number (its offset over 512) times 4096 is added to the
; place in $00. The number, less 3 when it is 3 or more, also chooses the
; colours: the first of three objects gets 0 to 5, the second 6 to 11, the
; third 10 to 15.
; WAITS: no.
; Entry: the bank of the packed tiles, the record's offset, the packed tiles' address; $00 the place in the
; object's room, a multiple of 256; $08 how many tiles. Exit: the flags of the
; last sum.
    %at($C1C599, $C1C599)
ObjectTilesUnpack:
    sep #$20
    phb
    pha
    plb
    rep #$10
    stx.b scratch_c
    lda.b scratch_d
    lsr a
    sta.b scratch_e
    asl a
    asl a
    asl a
    asl a
    ora.b scratch_b
    sta.b scratch_b
    stz.b scratch_a
    ldx.b scratch_a
    lda.b scratch_e
    cmp.b #$03
    bcc .L1
    sbc.b #$03
.L1:
    cmp.b #$00
    beq .L3
    dec a
    beq .L2
    jsr.w ObjectTilesColoursThird
    plb
    rtl
.L2:
    jsr.w ObjectTilesColoursSecond
    plb
    rtl
.L3:
    jsr.w ObjectTilesColoursFirst
    plb
    rtl

; @routine C1:C5D1 ObjectTilesColoursFirst
; WHAT IT DOES: Unpacks tiles so that their colours are 0 to 5.
; HOW: Colours 0 to 5 stay as they are, 6 and 7 become 0; plane 3 is empty.
; The original has the eight rows written out.
; WAITS: no.
; Entry: the place behind $7E:2000, the packed tiles in bank db, $08 how
; many (0 counts as 256). Exit: the flags of the last sum.
    %at($C1C5D1, $C1C5D1)
ObjectTilesColoursFirst:
    lda.w scratch_b,y
    and.w scratch_c,y
    eor.b #$FF
    sta.b scratch_a
    and.w scratch_a,y
    sta.l object_tile_rooms,x
    lda.w scratch_b,y
    and.b scratch_a
    sta.l object_tile_rooms+1,x
    lda.w scratch_c,y
    and.b scratch_a
    sta.l object_tile_rooms+16,x
    lda.b #$00
    sta.l object_tile_rooms+17,x
    lda.w scratch_e,y
    and.w scratch_f,y
    eor.b #$FF
    sta.b scratch_a
    and.w scratch_d,y
    sta.l object_tile_rooms+2,x
    lda.w scratch_e,y
    and.b scratch_a
    sta.l object_tile_rooms+3,x
    lda.w scratch_f,y
    and.b scratch_a
    sta.l object_tile_rooms+18,x
    lda.b #$00
    sta.l object_tile_rooms+19,x
    lda.w scratch_h,y
    and.w scratch_i,y
    eor.b #$FF
    sta.b scratch_a
    and.w scratch_g,y
    sta.l object_tile_rooms+4,x
    lda.w scratch_h,y
    and.b scratch_a
    sta.l object_tile_rooms+5,x
    lda.w scratch_i,y
    and.b scratch_a
    sta.l object_tile_rooms+20,x
    lda.b #$00
    sta.l object_tile_rooms+21,x
    lda.w scratch_k,y
    and.w scratch_k+1,y
    eor.b #$FF
    sta.b scratch_a
    and.w scratch_i+1,y
    sta.l object_tile_rooms+6,x
    lda.w scratch_k,y
    and.b scratch_a
    sta.l object_tile_rooms+7,x
    lda.w scratch_k+1,y
    and.b scratch_a
    sta.l object_tile_rooms+22,x
    lda.b #$00
    sta.l object_tile_rooms+23,x
    lda.w scratch_n,y
    and.w scratch_o,y
    eor.b #$FF
    sta.b scratch_a
    and.w scratch_m,y
    sta.l object_tile_rooms+8,x
    lda.w scratch_n,y
    and.b scratch_a
    sta.l object_tile_rooms+9,x
    lda.w scratch_o,y
    and.b scratch_a
    sta.l object_tile_rooms+24,x
    lda.b #$00
    sta.l object_tile_rooms+25,x
    lda.w work_a,y
    and.w work_b,y
    eor.b #$FF
    sta.b scratch_a
    and.w scratch_p,y
    sta.l object_tile_rooms+10,x
    lda.w work_a,y
    and.b scratch_a
    sta.l object_tile_rooms+11,x
    lda.w work_b,y
    and.b scratch_a
    sta.l object_tile_rooms+26,x
    lda.b #$00
    sta.l object_tile_rooms+27,x
    lda.w work_d,y
    and.w object_now,y
    eor.b #$FF
    sta.b scratch_a
    and.w work_c,y
    sta.l object_tile_rooms+12,x
    lda.w work_d,y
    and.b scratch_a
    sta.l object_tile_rooms+13,x
    lda.w object_now,y
    and.b scratch_a
    sta.l object_tile_rooms+28,x
    lda.b #$00
    sta.l object_tile_rooms+29,x
    lda.w work_g,y
    and.w work_h,y
    eor.b #$FF
    sta.b scratch_a
    and.w work_f,y
    sta.l object_tile_rooms+14,x
    lda.w work_g,y
    and.b scratch_a
    sta.l object_tile_rooms+15,x
    lda.w work_h,y
    and.b scratch_a
    sta.l object_tile_rooms+30,x
    lda.b #$00
    sta.l object_tile_rooms+31,x
    rep #$20
    txa
    clc
    adc.w #$0020
    tax
    tya
    clc
    adc.w #$0018
    tay
    sep #$20
    dec.b scratch_i
    beq .L1
    brl ObjectTilesColoursFirst
.L1:
    rts

; @routine C1:C731 ObjectTilesColoursSecond
; WHAT IT DOES: Unpacks tiles so that their colours are 6 to 11.
; HOW: Colours 1 to 6 become 6 to 11, 7 becomes 0 and 0 becomes 1. The original
; has the eight rows written out.
; WAITS: no.
; Entry: the place behind $7E:2000, the packed tiles in bank db, $08 how
; many (0 counts as 256). Exit: the flags of the last sum.
    %at($C1C731, $C1C731)
ObjectTilesColoursSecond:
    lda.w scratch_a,y
    eor.b #$FF
    sta.l object_tile_rooms,x
    eor.b #$FF
    eor.w scratch_b,y
    sta.l object_tile_rooms+1,x
    lda.w scratch_c,y
    eor.b #$FF
    and.l object_tile_rooms+1,x
    sta.l object_tile_rooms+16,x
    lda.w scratch_a,y
    and.w scratch_b,y
    eor.w scratch_c,y
    sta.l object_tile_rooms+17,x
    lda.w scratch_d,y
    eor.b #$FF
    sta.l object_tile_rooms+2,x
    eor.b #$FF
    eor.w scratch_e,y
    sta.l object_tile_rooms+3,x
    lda.w scratch_f,y
    eor.b #$FF
    and.l object_tile_rooms+3,x
    sta.l object_tile_rooms+18,x
    lda.w scratch_d,y
    and.w scratch_e,y
    eor.w scratch_f,y
    sta.l object_tile_rooms+19,x
    lda.w scratch_g,y
    eor.b #$FF
    sta.l object_tile_rooms+4,x
    eor.b #$FF
    eor.w scratch_h,y
    sta.l object_tile_rooms+5,x
    lda.w scratch_i,y
    eor.b #$FF
    and.l object_tile_rooms+5,x
    sta.l object_tile_rooms+20,x
    lda.w scratch_g,y
    and.w scratch_h,y
    eor.w scratch_i,y
    sta.l object_tile_rooms+21,x
    lda.w scratch_i+1,y
    eor.b #$FF
    sta.l object_tile_rooms+6,x
    eor.b #$FF
    eor.w scratch_k,y
    sta.l object_tile_rooms+7,x
    lda.w scratch_k+1,y
    eor.b #$FF
    and.l object_tile_rooms+7,x
    sta.l object_tile_rooms+22,x
    lda.w scratch_i+1,y
    and.w scratch_k,y
    eor.w scratch_k+1,y
    sta.l object_tile_rooms+23,x
    lda.w scratch_m,y
    eor.b #$FF
    sta.l object_tile_rooms+8,x
    eor.b #$FF
    eor.w scratch_n,y
    sta.l object_tile_rooms+9,x
    lda.w scratch_o,y
    eor.b #$FF
    and.l object_tile_rooms+9,x
    sta.l object_tile_rooms+24,x
    lda.w scratch_m,y
    and.w scratch_n,y
    eor.w scratch_o,y
    sta.l object_tile_rooms+25,x
    lda.w scratch_p,y
    eor.b #$FF
    sta.l object_tile_rooms+10,x
    eor.b #$FF
    eor.w work_a,y
    sta.l object_tile_rooms+11,x
    lda.w work_b,y
    eor.b #$FF
    and.l object_tile_rooms+11,x
    sta.l object_tile_rooms+26,x
    lda.w scratch_p,y
    and.w work_a,y
    eor.w work_b,y
    sta.l object_tile_rooms+27,x
    lda.w work_c,y
    eor.b #$FF
    sta.l object_tile_rooms+12,x
    eor.b #$FF
    eor.w work_d,y
    sta.l object_tile_rooms+13,x
    lda.w object_now,y
    eor.b #$FF
    and.l object_tile_rooms+13,x
    sta.l object_tile_rooms+28,x
    lda.w work_c,y
    and.w work_d,y
    eor.w object_now,y
    sta.l object_tile_rooms+29,x
    lda.w work_f,y
    eor.b #$FF
    sta.l object_tile_rooms+14,x
    eor.b #$FF
    eor.w work_g,y
    sta.l object_tile_rooms+15,x
    lda.w work_h,y
    eor.b #$FF
    and.l object_tile_rooms+15,x
    sta.l object_tile_rooms+30,x
    lda.w work_f,y
    and.w work_g,y
    eor.w work_h,y
    sta.l object_tile_rooms+31,x
    rep #$20
    txa
    clc
    adc.w #$0020
    tax
    tya
    clc
    adc.w #$0018
    tay
    sep #$20
    dec.b scratch_i
    beq .L1
    brl ObjectTilesColoursSecond
.L1:
    rts

; @routine C1:C8A9 ObjectTilesColoursThird
; WHAT IT DOES: Unpacks tiles so that their colours are 10 to 15.
; HOW: Colours 0 to 5 become 10 to 15, 6 and 7 become 0. The original has the
; eight rows written out.
; WAITS: no.
; Entry: the place behind $7E:2000, the packed tiles in bank db, $08 how
; many (0 counts as 256). Exit: the flags of the last sum.
    %at($C1C8A9, $C1C8A9)
ObjectTilesColoursThird:
    lda.w scratch_b,y
    and.w scratch_c,y
    eor.b #$FF
    sta.l object_tile_rooms+17,x
    and.w scratch_a,y
    sta.l object_tile_rooms,x
    lda.w scratch_b,y
    eor.b #$FF
    sta.l object_tile_rooms+1,x
    lda.w scratch_b,y
    eor.w scratch_c,y
    sta.l object_tile_rooms+16,x
    lda.w scratch_e,y
    and.w scratch_f,y
    eor.b #$FF
    sta.l object_tile_rooms+19,x
    and.w scratch_d,y
    sta.l object_tile_rooms+2,x
    lda.w scratch_e,y
    eor.b #$FF
    sta.l object_tile_rooms+3,x
    lda.w scratch_e,y
    eor.w scratch_f,y
    sta.l object_tile_rooms+18,x
    lda.w scratch_h,y
    and.w scratch_i,y
    eor.b #$FF
    sta.l object_tile_rooms+21,x
    and.w scratch_g,y
    sta.l object_tile_rooms+4,x
    lda.w scratch_h,y
    eor.b #$FF
    sta.l object_tile_rooms+5,x
    lda.w scratch_h,y
    eor.w scratch_i,y
    sta.l object_tile_rooms+20,x
    lda.w scratch_k,y
    and.w scratch_k+1,y
    eor.b #$FF
    sta.l object_tile_rooms+23,x
    and.w scratch_i+1,y
    sta.l object_tile_rooms+6,x
    lda.w scratch_k,y
    eor.b #$FF
    sta.l object_tile_rooms+7,x
    lda.w scratch_k,y
    eor.w scratch_k+1,y
    sta.l object_tile_rooms+22,x
    lda.w scratch_n,y
    and.w scratch_o,y
    eor.b #$FF
    sta.l object_tile_rooms+25,x
    and.w scratch_m,y
    sta.l object_tile_rooms+8,x
    lda.w scratch_n,y
    eor.b #$FF
    sta.l object_tile_rooms+9,x
    lda.w scratch_n,y
    eor.w scratch_o,y
    sta.l object_tile_rooms+24,x
    lda.w work_a,y
    and.w work_b,y
    eor.b #$FF
    sta.l object_tile_rooms+27,x
    and.w scratch_p,y
    sta.l object_tile_rooms+10,x
    lda.w work_a,y
    eor.b #$FF
    sta.l object_tile_rooms+11,x
    lda.w work_a,y
    eor.w work_b,y
    sta.l object_tile_rooms+26,x
    lda.w work_d,y
    and.w object_now,y
    eor.b #$FF
    sta.l object_tile_rooms+29,x
    and.w work_c,y
    sta.l object_tile_rooms+12,x
    lda.w work_d,y
    eor.b #$FF
    sta.l object_tile_rooms+13,x
    lda.w work_d,y
    eor.w object_now,y
    sta.l object_tile_rooms+28,x
    lda.w work_g,y
    and.w work_h,y
    eor.b #$FF
    sta.l object_tile_rooms+31,x
    and.w work_f,y
    sta.l object_tile_rooms+14,x
    lda.w work_g,y
    eor.b #$FF
    sta.l object_tile_rooms+15,x
    lda.w work_g,y
    eor.w work_h,y
    sta.l object_tile_rooms+30,x
    rep #$20
    txa
    clc
    adc.w #$0020
    tax
    tya
    clc
    adc.w #$0018
    tay
    sep #$20
    dec.b scratch_i
    beq .L1
    brl ObjectTilesColoursThird
.L1:
    rts
