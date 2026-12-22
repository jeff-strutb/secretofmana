; The game's logo, which slides in over the picture and out again.

; @routine C0:A462 ScreenLogoStep
; WHAT IT DOES: Moves the logo on by one frame.
; HOW: The third layer is scrolled 8 dots a frame by $3E, and a column of the logo
; is written or emptied at each step. The first way round the scroll counts up:
; when the logo is in full, the scene that follows it is called; when it is
; out, the colours are put back, the layer's map is set to its usual place and
; the scrolling is cleared. The second way round it counts down, and when the
; logo is in full the screen begins to fade out.
; WAITS: for the vertical blank once, when the logo has gone.
; Entry: nothing. Exit: nothing.
    %at($C0A462, $C0A462)
ScreenLogoStep:
    sep #$30
    lda.b logo_stage
    bne .L2
.L1:
    rts
.L2:
    bmi .L1
    cmp.b #$03
    bcs .L8
    lda.b text_or_ground_scroll_x
    clc
    adc.b #$08
    sta.b text_or_ground_scroll_x
    beq .L3
    cmp.b #$C0
    bne ScreenLogoColumn
    lda.b logo_stage
    cmp.b #$02
    bcs .L4
    jsr.w ScreenLogoColumn
    jmp.w MapScrollAtOpening
.L3:
    inc.b logo_stage
    bra ScreenLogoColumn
.L4:
    stz.b logo_stage
    ldx.b #$1D
    lda.b #$00
.L5:
    sta.w screen_palettes+2,x
    sta.l map_colours+2,x
    dex
    bpl .L5
    ldx.b #$03
.L6:
    lda.l recharge_colours,x
    sta.w screen_palettes+4,x
    sta.l map_colours+4,x
    dex
    bpl .L6
    stz.b text_or_ground_scroll_x
    stz.b text_or_ground_scroll_y
    lda.b #$02
    sta.b blank_wanted
.L7:
    bit.b blank_wanted
    bne .L7
    lda.b #$58
    sta.w BG3SC
    stz.w BG3HOFS
    stz.w BG3HOFS
    stz.w BG3VOFS
    stz.w BG3VOFS
    rts
.L8:
    lda.b text_or_ground_scroll_x
    sec
    sbc.b #$08
    sta.b text_or_ground_scroll_x
    bne ScreenLogoColumn
    lda.b logo_stage
    inc a
    sta.b logo_stage
    cmp.b #$05
    bcc .L9
    lda.b #$00
    sta.b logo_stage
    rts
.L9:
    lda.b #$80
    sta.b leave_state
    lda.b #$00
    sta.b leave_way_and_facing
    jsr.w ScreenFadeOut
    sep #$30

; @routine C0:A4EE ScreenLogoColumn
; WHAT IT DOES: Makes the column of the logo ready that comes to the edge of the screen.
; HOW: The scroll by eights gives the column. While the logo comes the layer also
; moves up and down a little, by the number at $40, which falls to 0 in the first
; half of the way and grows again in the second. A column is 12 tiles from a table at
; C6:7400, $FF for an empty one, and their looks from a table of half bytes at
; C6:7520: two bits of colours and two that turn the tile over. The logo coming
; back takes the opposite turn. A column outside the logo, and every one while
; it goes, is filled with 0. It is left at $7F:FF00 for the vertical blank, and
; its place at $74. The loop over the tiles makes 18 of them, six more than the
; logo has, which nobody sends.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0A4EE, $C0A4EE)
ScreenLogoColumn:
    lda.b logo_stage
    lsr a
    bcc .L2
    lda.b text_or_ground_scroll_x
    bpl .L1
    eor.b #$FF
.L1:
    eor.b #$7F
    lsr a
    lsr a
    lsr a
    sta.b text_or_ground_scroll_y
.L2:
    lda.b logo_stage
    cmp.b #$03
    bcs .L3
    lda.b text_or_ground_scroll_x
    lsr a
    lsr a
    lsr a
    tax
    clc
    adc.b #$1F
    and.b #$1F
    tay
    lda.b logo_stage
    cmp.b #$02
    beq .L4
    cpx.b #$18
    bcs .L4
    bcc .L7
.L3:
    lda.b text_or_ground_scroll_x
    lsr a
    lsr a
    lsr a
    tay
    eor.b #$1F
    tax
    lda.b logo_stage
    cmp.b #$04
    beq .L4
    cpx.b #$18
    bcc .L6
.L4:
    rep #$20
    lda.w #$0000
    tax
.L5:
    sta.l map_work_area,x
    inx
    inx
    cpx.b #$24
    bcc .L5
    rep #$20
    tya
    clc
    adc.w #$5D00
    sta.b row_from_or_logo_column_to
    sep #$20
    rts
.L6:
    lda.b #$04
    bra .L8
.L7:
    lda.b #$00
.L8:
    sta.b scratch_e
    rep #$20
    tya
    clc
    adc.w #$5D00
    sta.b row_from_or_logo_column_to
    stx.b scratch_c
    rep #$10
    ldy.w #$0000
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
.L9:
    lda.l logo_tiles,x
    bpl .L10
    lda.b #$20
    bra .L11
.L10:
    clc
    adc.b #$20
.L11:
    sta.w map_work_area,y
    iny
    iny
    rep #$20
    txa
    clc
    adc.w #$0018
    tax
    sep #$20
    cpy.w #$0024
    bcc .L9
    sep #$10
    stz.b scratch_a
    lda.b scratch_c
    lsr a
    ror.b scratch_a
    tax
    ldy.b #$01
.L12:
    lda.l logo_looks,x
    bit.b scratch_a
    bpl .L13
    lsr a
    lsr a
    lsr a
    lsr a
.L13:
    and.b #$0F
    eor.b scratch_e
    sta.b scratch_c
    and.b #$03
    sta.b scratch_d
    lda.b scratch_c
    and.b #$0C
    ora.b #$02
    asl a
    asl a
    ora.b scratch_d
    asl a
    sec
    rol a
    sta.w map_work_area,y
    txa
    clc
    adc.b #$0C
    tax
    iny
    iny
    cpy.b #$18
    bcc .L12
    plb
    rts
