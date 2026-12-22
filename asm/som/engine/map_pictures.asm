; The turning pictures of a map: groups of four tiles that change between four drawn frames.

; @routine C1:B033 MapPicturesTurn
; WHAT IT DOES: Gives one of the map's turning pictures its next frame.
; HOW: The picture is chosen by the low three bits of the frame counter, so each
; comes round every eighth frame. $90 then tells the vertical blank to
; send. Nothing is done when the map has no such pictures.
; WAITS: no.
; Entry: a is not used, y is handed on. Exit: y, or the counter of the picture.
    %at($C1B033, $C1B033)
MapPicturesTurn:
    sep #$30
    bit.b map_pictures_state_or_scale
    bvs .L1
    rtl
.L1:
    lda.b frame_counter
    and.b #$07
    asl a
    asl a
    asl a
    tax
    phb
    lda.b #$7F
    pha
    plb
    jsr.w MapPictureNextFrame
    sep #$20
    plb
    lda.b #$C0
    sta.b map_pictures_state_or_scale
    rtl

; @routine C1:B052 MapPictureNextFrame
; WHAT IT DOES: Chooses the next frame of one turning picture and notes where it is and
; where it goes.
; HOW: The top two bits of the record say how the frames follow each other: round,
; there and back, two on and one back, or once round after a random rest of up to
; 128 turns. $92 gets the frame's address, or 0 when the record is not in use,
; $96 its place in video memory.
; WAITS: no.
; Entry: the record's offset, y to hand on. Exit: y, or the counter where the order of
; the frames goes by one.
    %at($C1B052, $C1B052)
MapPictureNextFrame:
    lda.w map_picture_frames+1,x
    bmi .L1
    stz.b picture_part_from
    stz.b picture_part_from+1
    rts
.L1:
    lda.w map_picture_order,x
    bmi .L9
    asl a
    bmi .L5
.L2:
    rep #$20
    lda.w map_picture_at,x
    clc
    adc.w #$0080
.L3:
    and.w #$01FF
    sta.w map_picture_at,x
.L4:
    clc
    adc.w map_picture_frames,x
    sta.b picture_part_from
    lda.w map_picture_vram,x
    ora.w #$0000
    sta.b picture_part_to_or_heading
    sep #$20
    rts
.L5:
    lda.w map_picture_step,x
    tay
    inc a
    cmp.b #$06
    bcc .L6
    lda.b #$00
.L6:
    sta.w map_picture_step,x
    tya
    cmp.b #$04
    bcc .L8
    bne .L7
    lda.b #$02
    bra .L8
.L7:
    lda.b #$01
.L8:
    rep #$20
    and.w #$0003
    xba
    lsr a
    bra .L4
.L9:
    asl a
    bmi .L11
    lda.w map_picture_step,x
    tay
    inc a
    cmp.b #$03
    bcc .L10
    lda.b #$00
.L10:
    sta.w map_picture_step,x
    cpy.b #$02
    bne .L2
    rep #$20
    lda.w map_picture_at,x
    sec
    sbc.w #$0080
    bra .L3
.L11:
    rep #$20
    lda.w map_picture_at,x
    bne .L2
    sep #$20
    lda.w map_picture_step,x
    bpl .L12
    lda.b frame_counter
    adc.b frame_counter+1
    and.b #$7F
    sta.w map_picture_step,x
    bra .L2
.L12:
    dec a
    sta.w map_picture_step,x
    rep #$20
    lda.w #$0000
    bra .L4

; @routine C1:B0EC MapPicturesSetUp
; WHAT IT DOES: Sets up the turning pictures of a map that is being loaded.
; HOW: $1C is the map's setting: bit 7 says that there are such pictures, the low
; six bits which set. The table at $C8:0400 gives the first pair of each set, and the
; set ends where the next one begins; the pictures themselves are bytes at $C8:0441. An
; empty set counts as one pair. Records 2 to 7 are first marked as not in use; the
; first two are always filled.
; WAITS: no.
; Entry: the setting in $1C; a, of which the high byte is handed on. Exit: a, or 0 when
; pictures were set up.
    %at($C1B0EC, $C1B0EC)
MapPicturesSetUp:
    sep #$30
    ldx.b work_m
    txa
    bmi .L1
    stz.b map_pictures_state_or_scale
    rtl
.L1:
    lda.b #$40
    sta.b map_pictures_state_or_scale
    txa
    and.b #$3F
    tax
    lda.l map_picture_sets+1,x
    sec
    sbc.l map_picture_sets,x
    asl a
    bne .L2
    lda.b #$02
.L2:
    sta.b scratch_b
    stz.b scratch_a
    lda.l map_picture_sets,x
    rep #$30
    and.w #$00FF
    asl a
    tax
    ldy.w #$0000
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    stz.w map_pictures_after_first+11
    stz.w map_pictures_after_first+19
    stz.w map_pictures_after_first+27
    stz.w map_pictures_after_first+35
    stz.w map_pictures_after_first+43
    stz.w map_pictures_after_first+51
.L3:
    lda.l map_picture_list,x
    jsr.w MapPictureMakeRecord
    inx
    inc.b scratch_a
    dec.b scratch_b
    bne .L3
    plb
    rtl

; @routine C1:B147 MapPictureMakeRecord
; WHAT IT DOES: Fills the record of one turning picture.
; HOW: The low six bits of the byte are the picture's number: its four frames of 128
; bytes are at $8000 plus 512 times the number. Its place in video memory is $3600 plus
; 64 words for each picture before it.
; WAITS: no.
; Entry: the picture's byte, the record's offset; the count of pictures in $00. Exit: 0,
; the offset of the next record.
    %at($C1B147, $C1B147)
MapPictureMakeRecord:
    sta.w map_picture_order,y
    iny
    pha
    lda.b #$00
    sta.w map_picture_order,y
    pla
    iny
    and.b #$3F
    asl a
    ora.b #$80
    xba
    lda.b #$00
    rep #$20
    sta.w map_picture_order,y
    iny
    iny
    lda.b scratch_a
    and.w #$0007
    xba
    lsr a
    lsr a
    clc
    adc.w #$3600
    sta.w map_picture_order,y
    iny
    iny
    lda.w #$0000
    sta.w map_picture_order,y
    iny
    iny
    sep #$20
    rts
