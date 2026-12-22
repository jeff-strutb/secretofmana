; Moving colours of a map: rows of the palette that turn, swing or run through sets. Each motion has a record
; of 16 bytes at $7E:D200: $0 kind, $1 direction, $2 frames left, $3 frames a step, $4 first colour of the
; row as an offset, $6 step, $8 address of the sets, $A first and last colour of a turning part,
; $C its length.

; @routine C2:BAD6 MapColourMotionStep
; WHAT IT DOES: Moves the colours of the map on, every other frame.
; HOW: Each motion has a count of frames; when it runs out it is set again and the motion takes a step.
; WAITS: no.
; Entry: the y register. Exit: the same, as the last step left it.
    %at($C2BAD6, $C2BAD6)
MapColourMotionStep:
    sep #$30
    lda.b frame_counter
    lsr a
    bcs .L1
    lda.b colour_motion_count
    bne .L2
.L1:
    rtl
.L2:
    sta.b scratch_a
    stz.b scratch_b
    phb
    lda.b #$7E
    pha
    plb
.L3:
    sep #$30
    ldx.b scratch_b
    dec.w colour_motion_wait,x
    bpl .L4
    lda.w colour_motion_pace,x
    sta.w colour_motion_wait,x
    lda.w colour_motion_kind,x
    jsr.w MapColourMotionMove
    sep #$30
.L4:
    lda.b scratch_b
    clc
    adc.b #$10
    sta.b scratch_b
    dec.b scratch_a
    bne .L3
    plb
    rtl

; @routine C2:BB0F MapColourMotionMove
; WHAT IT DOES: Takes one step of one motion.
; HOW: Kinds 0 to 2 move the colours of a part of the row round, kind 2 changing its direction after as many
; steps as the part has colours. Kinds 3 and 4 swing over 16 sets that were mixed in work RAM. Kind 5
; gives the last colour of the row 15 values from ROM and then its own. Kind 7 and all others run through
; sets in ROM and end with the map's own row, kept at $7E:DE00.
; WAITS: no.
; Entry: the kind, the motion's record, the y register. Exit: the low byte of the place after the last colour
; written, or what the way there left in y.
    %at($C2BB0F, $C2BB0F)
MapColourMotionMove:
    cmp.b #$04
    bcs .L4
    cmp.b #$03
    bne .L1
    lda.b #$04
    bra .L4
.L1:
    cmp.b #$02
    bne .L3
    lda.w colour_motion_back,x
    tay
    lda.w colour_motion_step,x
    inc a
    cmp.w colour_motion_length,x
    bcc .L2
    lda.w colour_motion_back,x
    eor.b #$01
    sta.w colour_motion_back,x
    lda.b #$00
.L2:
    sta.w colour_motion_step,x
    tya
.L3:
    jmp.w .L16
.L4:
    cmp.b #$05
    bne .L6
    inc.w colour_motion_step,x
    rep #$30
    lda.w colour_motion_row,x
    ora.w #$001E
    tay
    lda.w colour_motion_step,x
    asl a
    and.w #$001E
    cmp.w #$001E
    bne .L5
    lda.w map_colours,y
    sta.w screen_palettes,y
    rts
.L5:
    clc
    adc.w colour_motion_sets,x
    phx
    tax
    lda.l layer_movements,x
    sta.w screen_palettes,y
    plx
    rts
.L6:
    cmp.b #$04
    bne .L9
    lda.w colour_motion_back,x
    bne .L7
    lda.w colour_motion_step,x
    tay
    inc a
    cmp.b #$0F
    bcc .L8
    lda.w colour_motion_back,x
    eor.b #$01
    sta.w colour_motion_back,x
    lda.b #$0F
    bra .L8
.L7:
    lda.w colour_motion_step,x
    tay
    dec a
    bpl .L8
    lda.w colour_motion_back,x
    eor.b #$01
    sta.w colour_motion_back,x
    lda.b #$00
.L8:
    sta.w colour_motion_step,x
    tya
    sta.l WRMPYA
    lda.b #$1E
    sta.l WRMPYB
    rep #$30
    lda.w colour_motion_row,x
    inc a
    inc a
    ora.w #$0600
    tay
    lda.w colour_motion_sets,x
    clc
    adc.l RDMPYL
    phx
    tax
    lda.w #$001D
    mvn $7E,$7E
    plx
    sep #$30
    rts
.L9:
    cmp.b #$07
    bne .L12
    lda.w colour_motion_step,x
    inc a
    cmp.b #$10
    bcc .L10
    lda.b #$00
.L10:
    sta.w colour_motion_step,x
    cmp.b #$0F
    beq .L14
.L11:
    sta.l WRMPYA
    lda.b #$1E
    sta.l WRMPYB
    rep #$30
    lda.w colour_motion_row,x
    inc a
    inc a
    ora.w #$0600
    tay
    lda.w colour_motion_sets,x
    clc
    adc.l RDMPYL
    phx
    tax
    lda.w #$001D
    mvn $7E,$C8
    plx
    rts
.L12:
    lda.w colour_motion_step,x
    inc a
    cmp.b #$08
    bcc .L13
    lda.b #$00
.L13:
    sta.w colour_motion_step,x
    cmp.b #$07
    bne .L11
.L14:
    lda.w colour_motion_row,x
    tay
    phx
    ldx.b #$0F
    rep #$20
.L15:
    lda.w map_colours+2,y
    sta.w screen_palettes+2,y
    iny
    iny
    dex
    bne .L15
    sep #$20
    plx
    rts
.L16:
    cmp.b #$01
    lda.w colour_motion_length,x
    bne .L17
    rts
.L17:
    pha
    rep #$20
    lda.w colour_motion_ends,x
    sta.b scratch_c
    lda.w colour_motion_row,x
    plx
    rep #$10
    bcs .L19
    sep #$20
    ora.b scratch_d
    rep #$20
    tay
    lda.w screen_palettes,y
    pha
.L18:
    lda.w map_kept_places+14,y
    sta.w screen_palettes,y
    dey
    dey
    dex
    bne .L18
    pla
    sta.w screen_palettes,y
    rts
.L19:
    sep #$20
    ora.b scratch_c
    rep #$20
    tay
    lda.w screen_palettes,y
    pha
.L20:
    lda.w screen_palettes+2,y
    sta.w screen_palettes,y
    iny
    iny
    dex
    bne .L20
    pla
    sta.w screen_palettes,y
    rts

; @routine C2:BC7E MapColourMotionBegin
; WHAT IT DOES: Sets up the moving colours of a map.
; HOW: Bit 7 of $1C says that there are any, the rest is the number of the list. The map's own colours are
; kept at $7E:DE00. The table at $C8:0802 has the start of each list, and the start of the next is its
; end; the lists at $C8:087B have a byte a motion, two for some kinds. $9B counts the motions.
; WAITS: no.
; Entry: a register to keep the high byte of. Exit: that high byte, or the place behind the last record.
    %at($C2BC7E, $C2BC7E)
MapColourMotionBegin:
    sep #$30
    stz.b colour_motion_count
    lda.b work_m
    bmi .L1
    rtl
.L1:
    phb
    lda.b #$7E
    pha
    plb
    lda.b work_m
    and.b #$7F
    tax
    rep #$20
    ldy.b #$00
.L2:
    lda.w screen_palettes,y
    sta.w map_colours,y
    lda.w sprite_palettes,y
    sta.w sprite_palettes_plain,y
    iny
    iny
    bne .L2
    sep #$20
    lda.l colour_motion_lists+1,x
    sta.b work_a
    stz.b work_b
    lda.l colour_motion_lists,x
    tax
    rep #$20
    lda.w #$D300
    sta.b work_c
    sep #$20
    rep #$10
.L3:
    lda.l colour_motion_orders,x
    jsr.w MapColourMotionAdd
    rep #$20
    tya
    clc
    adc.w #$0010
    tay
    sep #$20
    inc.b colour_motion_count
    inx
    cpx.b work_a
    bcc .L3
    plb
    rtl

; @routine C2:BCD9 MapColourMotionAdd
; WHAT IT DOES: Makes the record of one motion.
; HOW: The order has the row in its low three bits, the speed in the next two and the kind in the top three.
; With bit 7 a second byte follows, the number of the first set. The kinds that swing get 16 sets
; mixed in work RAM, 480 bytes, between the row and another set. For kind 4 that is one from ROM. For kind
; 3 it should be the 32 zero bytes at $C2:BEFD, black, but the bank is given as 1, and there are pieces of
; program at that address.
; WAITS: no.
; Entry: the order, its place in the list, the record, whether the order has bit 7; the next free place for
; mixed sets in $12. Exit: the place in the list, on the last byte used.
    %at($C2BCD9, $C2BCD9)
MapColourMotionAdd:
    pha
    bpl .L1
    inx
    lda.l colour_motion_orders,x
    sta.l WRMPYA
    lda.b #$1E
    sta.l WRMPYB
.L1:
    pla
    pha
    and.b #$07
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.w colour_motion_row,y
    lda.b #$00
    sta.w colour_motion_row+1,y
    pla
    lsr a
    lsr a
    lsr a
    pha
    and.b #$03
    sta.w colour_motion_wait,y
    sta.w colour_motion_pace,y
    rep #$20
    lda.w #$0000
    sta.w colour_motion_step,y
    lda.l RDMPYL
    clc
    adc.l colour_motion_first_set
    sta.w colour_motion_sets,y
    sep #$20
    lda.b #$00
    sta.w colour_motion_back,y
    pla
    lsr a
    lsr a
    sta.w colour_motion_kind,y
    cmp.b #$04
    beq .L4
    cmp.b #$03
    beq .L3
    bcs .L2
    jmp.w MapColourMotionFindPart
.L2:
    rts
.L3:
    phx
    phy
    rep #$20
    lda.w #$BEFD
    sta.b object_now
    lda.w #$0001
    sta.b work_g
    bra .L5
.L4:
    phx
    phy
    rep #$20
    lda.w colour_motion_sets,y
    sta.b object_now
    lda.w #$00C8
    sta.b work_g
.L5:
    ldx.w colour_motion_row,y
    inx
    inx
    ldy.w #$0000
.L6:
    lda.b [object_now],y
    sta.b scratch_a
    lda.w screen_palettes,x
    sta.b scratch_c
    phy
    phx
    tya
    clc
    adc.b work_c
    sta.b work_i
    jsr.w MapColourMotionMix
    rep #$30
    plx
    ply
    inx
    inx
    iny
    iny
    cpy.w #$001E
    bcc .L6
    ply
    plx
    lda.b work_c
    sta.w colour_motion_sets,y
    clc
    adc.w #$01E0
    sta.b work_c
    rts

; @routine C2:BD8D MapColourMotionMix
; WHAT IT DOES: Mixes 16 steps from one colour to another, one for each of the 16 sets.
; HOW: Red, green and blue are taken apart into $4 to $6 for the other colour and $7 to $9 for the row's own.
; The share at $0 goes up by $11 each step. If the row's own colour has bit 15 set it is copied to all
; sets as it is; then the place is shifted by the offset in y as well, which is 0 in the other case,
; so that it lands further on than it should.
; WAITS: no.
; Entry: the offset of the colour in its set; the other colour in $0, the row's own in $2, the place in the
; first set in $18. Exit: nothing.
    %at($C2BD8D, $C2BD8D)
MapColourMotionMix:
    lda.b scratch_a
    asl a
    asl a
    asl a
    xba
    sep #$30
    and.b #$1F
    sta.b scratch_f
    lda.b scratch_a
    and.b #$1F
    sta.b scratch_e
    lda.b scratch_b
    lsr a
    lsr a
    and.b #$1F
    sta.b scratch_g
    rep #$20
    lda.b scratch_c
    asl a
    asl a
    asl a
    xba
    sep #$20
    and.b #$1F
    sta.b scratch_i
    lda.b scratch_c
    and.b #$1F
    sta.b scratch_h
    lda.b scratch_d
    lsr a
    lsr a
    and.b #$1F
    sta.b scratch_i+1
    lda.b #$00
    sta.b scratch_a
.L1:
    lda.b scratch_d
    bpl .L2
    jmp.w .L9
.L2:
    ldx.b scratch_e
    lda.b scratch_a
    bne .L3
    ldx.b scratch_h
    bra .L4
.L3:
    inc a
    beq .L4
    xba
    txa
    sta.l WRMPYA
    xba
    sta.l WRMPYB
    eor.b #$FF
    inc a
    tax
    ldy.b scratch_h
    rep #$20
    lda.l RDMPYL
    pha
    sep #$20
    txa
    xba
    tya
    rep #$20
    sta.l WRMPYA
    pla
    nop
    clc
    adc.l RDMPYL
    xba
    sep #$20
    tax
.L4:
    stx.b scratch_c
    ldx.b scratch_g
    lda.b scratch_a
    bne .L5
    ldx.b scratch_i+1
    bra .L6
.L5:
    inc a
    beq .L6
    xba
    txa
    sta.l WRMPYA
    xba
    sta.l WRMPYB
    eor.b #$FF
    inc a
    tax
    ldy.b scratch_i+1
    rep #$20
    lda.l RDMPYL
    pha
    sep #$20
    txa
    xba
    tya
    rep #$20
    sta.l WRMPYA
    pla
    nop
    nop
    clc
    adc.l RDMPYL
    xba
    sep #$20
    tax
.L6:
    stx.b scratch_d
    ldx.b scratch_f
    lda.b scratch_a
    bne .L7
    ldx.b scratch_i
    bra .L8
.L7:
    inc a
    beq .L8
    xba
    txa
    sta.l WRMPYA
    xba
    sta.l WRMPYB
    eor.b #$FF
    inc a
    tax
    ldy.b scratch_i
    rep #$20
    lda.l RDMPYL
    pha
    sep #$20
    txa
    xba
    tya
    rep #$20
    sta.l WRMPYA
    pla
    nop
    clc
    adc.l RDMPYL
    xba
    sep #$20
    tax
.L8:
    txa
    asl a
    asl a
    asl a
    asl a
    rol.b scratch_d
    asl a
    rol.b scratch_d
    ora.b scratch_c
    sta.b scratch_c
    ldy.b #$00
.L9:
    rep #$20
    lda.b scratch_c
    sta.b (work_i),y
    lda.b work_i
    clc
    adc.w #$001E
    sta.b work_i
    sep #$20
    lda.b scratch_a
    clc
    adc.b #$11
    sta.b scratch_a
    bcs .L10
    jmp.w .L1
.L10:
    rts

; @routine C2:BEB1 MapColourMotionFindPart
; WHAT IT DOES: Finds the part of a row whose colours go round.
; HOW: Bit 15 of a colour marks those that stay. The part begins at the first colour without it and ends
; before the next one with it. In a row where all stay it becomes 1 to 15 (the original loads a 3 for the end
; that is lost at once). If only the last colour is free, the first of the next row is looked at too, and
; taken in if it is free.
; WAITS: no.
; Entry: the motion's record. Exit: nothing; the number of the first and the last colour, doubled, and the
; difference are in the record.
    %at($C2BEB1, $C2BEB1)
MapColourMotionFindPart:
    phx
    phy
    lda.b #$00
    xba
    lda.w colour_motion_row,y
    inc a
    inc a
    tax
    ldy.w #$0001
.L1:
    lda.w screen_palettes+1,x
    bpl .L2
    inx
    inx
    iny
    cpy.w #$0010
    bcc .L1
    lda.b #$01
    xba
    lda.b #$03
    bra .L4
.L2:
    tya
    xba
    inx
    inx
    iny
.L3:
    lda.w screen_palettes+1,x
    bmi .L4
    inx
    inx
    iny
    cpy.w #$0010
    bcc .L3
.L4:
    tya
    dec a
    xba
    ply
    plx
    rep #$20
    sta.b scratch_c
    asl a
    sta.w colour_motion_ends,y
    sep #$20
    lda.b scratch_d
    sec
    sbc.b scratch_c
    sta.w colour_motion_length,y
    rts
