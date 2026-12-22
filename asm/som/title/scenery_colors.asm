; The scenery's 232 colors: unpacking them, sending them, and finding the one nearest to a dot's color.

; @routine E0:833E TitleSceneryColorsInit
; WHAT IT DOES: Gets the memory for the scenery's colors.
; HOW: 52 bytes for the search and 1 KB for the palette, both filled with 0.
; WAITS: no.
; Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
    %title_at($E0833E, $E0833E)
TitleSceneryColorsInit:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$00
    ldx.w #$0034
    jsr.w TitleMemoryTakeFilled
    stx.w title_color_scratch
    lda.b #$00
    ldx.w #$0400
    jsr.w TitleMemoryTakeFilled
    stx.w title_scenery_colors
    plb
    plp
    pld
    rts

; @routine E0:8363 TitleSceneryColorsFree
; WHAT IT DOES: Gives back what TitleSceneryColorsInit took.
; HOW: The two blocks one after the other.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E08363, $E08363)
TitleSceneryColorsFree:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_color_scratch
    jsr.w TitleMemoryGive
    ldx.w title_scenery_colors
    jsr.w TitleMemoryGive
    plb
    plp
    pld
    rts

; @routine E0:837E TitleSceneryReadPart
; WHAT IT DOES: Unpacks one part, red, green or blue, of the scenery's colors.
; HOW: The packed numbers are differences from one color to the next, starting from 0. They go to every
; fourth byte.
; WAITS: no.
; Entry: how many colors in the low byte, the reader of the packed bits, where the first part goes. Exit: A,
; of which only the high byte means anything: that of the address after the last color. Its low byte is the
; last part.
    %title_at($E0837E, $E0837E)
TitleSceneryReadPart:
    phd
    php
    rep #$30
    pha
    tsc
    tcd
    pla
    phx
    sep #$20
    sta.b fp+1
    stz.b fp+2
.L1:
    phy
    jsr.w TitleBitsReadNumber
    ply
    clc
    adc.b fp+2
    sta.w title_record_head,y
    sta.b fp+2
    clc
    rep #$20
    tya
    adc.w #$0004
    tay
    sep #$20
    dec.b fp+1
    bne .L1
    pla
    pla
    plp
    pld
    rts

; @routine E0:83AD TitleSceneryReadColors
; WHAT IT DOES: Unpacks the scenery's 232 colors.
; HOW: First all reds, then all greens, then all blues.
; WAITS: no.
; Entry: the reader of the packed bits. Exit: nothing.
    %title_at($E083AD, $E083AD)
TitleSceneryReadColors:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    stx.b fp+1
    ldy.w title_scenery_colors
    lda.b #$E8
    jsr.w TitleSceneryReadPart
    ldy.w title_scenery_colors
    iny
    ldx.b fp+1
    lda.b #$E8
    jsr.w TitleSceneryReadPart
    ldy.w title_scenery_colors
    iny
    iny
    ldx.b fp+1
    lda.b #$E8
    jsr.w TitleSceneryReadPart
    plb
    pla
    pla
    plp
    pld
    rts

; @routine E0:83E2 TitleColorCubePlace
; WHAT IT DOES: Tells where in the color cube a color belongs.
; HOW: The upper four bits of each part: red lowest, then green, then blue. The marking of the cube
; comes with a color in bank 7F, TitleColorNumber with one in low memory.
; WAITS: no.
; Entry: the color's address and bank. Exit: its place in the cube.
    %title_at($E083E2, $E083E2)
TitleColorCubePlace:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    lda.w title_pointed_bytes,x
    and.w #$001E
    lsr a
    sta.b fp+1
    lda.w title_pointed_bytes+1,x
    and.w #$001E
    asl a
    asl a
    asl a
    ora.b fp+1
    sta.b fp+1
    lda.w title_pointed_bytes+2,x
    and.w #$001E
    xba
    lsr a
    ora.b fp+1
    tax
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:8411 TitleColorPack
; WHAT IT DOES: Makes a color in three bytes into the word the hardware wants.
; HOW: Five bits each: red lowest, then green, then blue.
; WAITS: no.
; Entry: the color's address in bank 7F. Exit: the word.
    %title_at($E08411, $E08411)
TitleColorPack:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    lda.w title_record_head,x
    and.w #$001F
    sta.b fp+1
    lda.w title_record_head+1,x
    and.w #$001F
    asl a
    asl a
    asl a
    asl a
    asl a
    ora.b fp+1
    sta.b fp+1
    lda.w title_record_head+2,x
    and.w #$001F
    xba
    asl a
    asl a
    ora.b fp+1
    tax
    sep #$20
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine E0:8444 TitleColorCubeMark
; WHAT IT DOES: Writes the number of every color of the palette into the cube at one distance from the color
; itself.
; HOW: Adds the distance to each color. If a part comes out below 0 or above 31 the color is passed over; if
; the place in the cube has a number already, that one was nearer and stays.
; WAITS: no.
; Entry: the distance's address in bank 7F: red, green, blue, with signs. Exit: how many places were filled.
    %title_at($E08444, $E08444)
TitleColorCubeMark:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0009
    tcd
    tcs
    stx.b fp+6
    lda.w title_color_scratch
    sta.b fp+4
    lda.w title_scenery_colors
    sta.b fp+8
    stz.b fp+2
    sep #$20
    lda.b #$E8
    sta.b fp+1
.L1:
    ldy.w #$0000
    ldx.w #$0003
.L2:
    lda.b (fp+8),y
    clc
    adc.b (fp+6),y
    bit.b #$E0
    bne .L3
    sta.b (fp+4),y
    iny
    dex
    bne .L2
    ldx.b fp+4
    jsr.w TitleColorCubePlace
    lda.l title_color_cube,x
    bne .L3
    lda.b #$F7
    sec
    sbc.b fp+1
    sta.l title_color_cube,x
    inc.b fp+2
.L3:
    rep #$20
    lda.b fp+8
    clc
    adc.w #$0004
    sta.b fp+8
    sep #$20
    dec.b fp+1
    bne .L1
    rep #$20
    lda.b fp+2
    sta.b 8,s
    tsc
    clc
    adc.w #$0007
    tcs
    pla
    plp
    pld
    rts

; @routine E0:84AE TitleColorIsNew
; WHAT IT DOES: Looks whether a distance is not yet in the list that ends with it.
; HOW: Compares the three parts with those of every entry before it.
; WAITS: no.
; Entry: the distance's address in bank 7F, the list's. Exit: 1 if it is new, 0 if it is there already.
    %title_at($E084AE, $E084AE)
TitleColorIsNew:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    stx.b fp+1
.L1:
    cpy.b fp+1
    bcs .L3
    lda.w title_record_head,y
    cmp.w title_record_head,x
    bne .L2
    lda.w title_record_head+1,y
    cmp.w title_record_head+1,x
    bne .L2
    lda.w title_record_head+2,y
    sec
    sbc.w title_record_head+2,x
    beq .L4
.L2:
    clc
    rep #$20
    tya
    adc.w #$0004
    tay
    sep #$20
    bra .L1
.L3:
    lda.b #$01
.L4:
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine E0:84EB TitleColorCubeMarkSigns
; WHAT IT DOES: Marks the cube at one distance in all directions.
; HOW: Turns the signs of the three parts in the eight ways there are. A way that gives a distance already
; done, since a part is 0, is left out.
; WAITS: no.
; Entry: the distance's address in bank 7F. Exit: how many places in the cube were filled.
    %title_at($E084EB, $E084EB)
TitleColorCubeMarkSigns:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0009
    tcd
    tcs
    stx.b fp+6
    lda.w title_color_scratch
    clc
    adc.w #$0004
    tax
    sta.b fp+4
    sta.b fp+8
    stz.b fp+2
    sep #$20
    lda.b #$00
.L1:
    sta.b fp+1
    ldy.b fp+6
    xba
    lda.w title_record_head,y
    xba
    bit.b #$01
    beq .L2
    xba
    eor.b #$FF
    inc a
    xba
.L2:
    xba
    sta.w title_record_head,x
    lda.w title_record_head+1,y
    xba
    bit.b #$02
    beq .L3
    xba
    eor.b #$FF
    inc a
    xba
.L3:
    xba
    sta.w title_record_head+1,x
    lda.w title_record_head+2,y
    xba
    bit.b #$04
    beq .L4
    xba
    eor.b #$FF
    inc a
    xba
.L4:
    xba
    sta.w title_record_head+2,x
    ldy.b fp+8
    jsr.w TitleColorIsNew
    cmp.b #$00
    beq .L5
    jsr.w TitleColorCubeMark
    rep #$20
    clc
    adc.b fp+2
    sta.b fp+2
    lda.b fp+4
    clc
    adc.w #$0004
    sta.b fp+4
    tax
    sep #$20
.L5:
    lda.b fp+1
    inc a
    cmp.b #$08
    bcc .L1
    rep #$20
    lda.b fp+2
    sta.b 8,s
    tsc
    clc
    adc.w #$0007
    tcs
    pla
    plp
    pld
    rts

; @routine E0:8577 TitleColorCubeMarkOrders
; WHAT IT DOES: Marks the cube at one distance with its three parts in turn as red, green and blue.
; HOW: The distance as it is, then turned round by one part, then by two. If the first turn gives the same
; again, all parts are alike and that is all.
; WAITS: no.
; Entry: the distance's address in bank 7F. Exit: how many places in the cube were filled.
    %title_at($E08577, $E08577)
TitleColorCubeMarkOrders:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0009
    tcd
    tcs
    stx.b fp+6
    txy
    lda.w title_color_scratch
    clc
    adc.w #$0024
    tax
    sta.b fp+4
    sta.b fp+8
    sep #$20
    lda.w title_record_head,y
    sta.w title_record_head,x
    rep #$20
    lda.w title_record_head+1,y
    sta.w title_record_head+1,x
    jsr.w TitleColorCubeMarkSigns
    sta.b fp+2
    lda.b fp+4
    clc
    adc.w #$0004
    sta.b fp+4
    tax
    ldy.b fp+6
    lda.w title_record_head,y
    sta.w title_record_head+1,x
    sep #$20
    lda.w title_record_head+2,y
    sta.w title_record_head,x
    ldy.b fp+8
    jsr.w TitleColorIsNew
    cmp.b #$00
    beq .L1
    jsr.w TitleColorCubeMarkSigns
    rep #$20
    clc
    adc.b fp+2
    sta.b fp+2
    lda.b fp+4
    clc
    adc.w #$0004
    sta.b fp+4
    tax
    ldy.b fp+6
    lda.w title_record_head+1,y
    sta.w title_record_head,x
    sep #$20
    lda.w title_record_head,y
    sta.w title_record_head+2,x
    rep #$20
    jsr.w TitleColorCubeMarkSigns
    clc
    adc.b fp+2
    sta.b fp+2
    sep #$20
.L1:
    rep #$20
    lda.b fp+2
    sta.b 8,s
    tsc
    clc
    adc.w #$0007
    tcs
    pla
    plp
    pld
    rts

; @routine E0:8607 TitleColorCubeClear
; WHAT IT DOES: Empties the color cube.
; HOW: Fills the whole upper half of bank 7F with 0, though the cube has only 4 KB.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E08607, $E08607)
TitleColorCubeClear:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$00
    ldx.w #$8000
    ldy.w #$8000
    jsr.w TitleMemoryFill
    plb
    plp
    pld
    rts

; @routine E0:8621 TitleColorCubeFill
; WHAT IT DOES: Fills the color cube around the palette's colors, so that most dots of the scenery find their
; color by one look.
; HOW: A table has eight distances, the nearest first, three bytes each; each is copied with the byte after
; it. It would stop before the last one if 32768 places had been filled, which the cube does not have.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E08621, $E08621)
TitleColorCubeFill:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0008
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    jsr.w TitleColorCubeClear
    lda.w title_color_scratch
    clc
    adc.w #$0030
    sta.b fp+7
    lda.w #$0008
    sta.b fp+1
    ldx.w #$0000
    stz.b fp+3
.L1:
    stx.b fp+5
    ldy.b fp+7
    lda.l title_color_distances,x
    sta.w title_record_head,y
    lda.l title_color_distances+2,x
    sta.w title_record_head+2,y
    tyx
    jsr.w TitleColorCubeMarkOrders
    clc
    adc.b fp+3
    sta.b fp+3
    cmp.w #$8000
    bcs .L2
    lda.b fp+5
    clc
    adc.w #$0003
    tax
    dec.b fp+1
    bne .L1
    lda.w #$0000
.L2:
    plb
    sta.b 7,s
    tsc
    clc
    adc.w #$0006
    tcs
    pla
    plp
    pld
    rts

; @routine E0:8686 TitleScenerySendColors
; WHAT IT DOES: Has the scenery's colors sent to the hardware's palette.
; HOW: Makes them into words, in memory that is given back once they are sent. They go to colors 15 to 246.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: nothing. Exit: X as the asking for the transfer leaves it.
    %title_at($E08686, $E08686)
TitleScenerySendColors:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.w #$0000
    ldx.w #$0200
    jsr.w TitleMemoryTakeFilled
    stx.w title_scenery_color_words
    txy
    lda.w #$00E8
    sta.b fp+1
    ldx.w title_scenery_colors
.L1:
    phx
    phy
    jsr.w TitleColorPack
    ply
    sta.w title_record_head,y
    iny
    iny
    pla
    clc
    adc.w #$0004
    tax
    dec.b fp+1
    bne .L1
    lda.w #$000A
    jsr.w TitleTransferTake
    lda.w title_scenery_color_words
    sta.w title_record_head+2,x
    lda.w #$01D0
    sta.w title_record_head+5,x
    sep #$20
    lda.b #$0F
    sta.w title_record_head+10,x
    lda.b #$7F
    sta.w title_record_head+4,x
    jsr.w TitleTransferAsk
    plb
    rep #$20
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine E0:86F1 TitleColorNearest
; WHAT IT DOES: Finds the palette's color nearest to a given one and writes its number into the color cube.
; HOW: Adds up the squares of the three parts' distances, by the multiplier with interrupts off, for all 232
; colors; the first of equals counts. The nearest distance so far starts at $FF, and a color that no other
; comes nearer to than that gets number 0. An original bug: only the low byte of that start is set. The high
; byte is what the stack happens to hold there, so that the limit can also be some 256 times higher; the C
; takes 0.
; WAITS: no.
; Entry: the place in the cube, the color's address in bank 0. Exit: the color's number.
    %title_at($E086F1, $E086F1)
TitleColorNearest:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$000B
    tcd
    tcs
    sep #$20
    lda.w title_pointed_bytes,y
    sta.b fp+7
    lda.w title_pointed_bytes+1,y
    sta.b fp+8
    lda.w title_pointed_bytes+2,y
    sta.b fp+9
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$F7
    sta.b fp+4
    lda.b #$FF
    sta.b fp+2
    lda.b #$E8
    sta.b fp+1
    ldy.w title_scenery_colors
.L1:
    lda.w title_record_head,y
    sec
    sbc.b fp+7
    bcs .L2
    eor.b #$FF
    inc a
.L2:
    sta.b fp+6
    rep #$20
    php
    sei
    sep #$20
    xba
    lda.b fp+6
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    plp
    sta.b fp+10
    sep #$20
    lda.w title_record_head+1,y
    sec
    sbc.b fp+8
    bcs .L3
    eor.b #$FF
    inc a
.L3:
    sta.b fp+6
    rep #$20
    php
    sei
    sep #$20
    xba
    lda.b fp+6
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    plp
    clc
    adc.b fp+10
    sta.b fp+10
    sep #$20
    lda.w title_record_head+2,y
    sec
    sbc.b fp+9
    bcs .L4
    eor.b #$FF
    inc a
.L4:
    sta.b fp+6
    rep #$20
    php
    sei
    sep #$20
    xba
    lda.b fp+6
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    plp
    clc
    adc.b fp+10
    cmp.b fp+2
    bcs .L5
    sta.b fp+2
    lda.b fp+1
    sta.b fp+4
.L5:
    clc
    tya
    adc.w #$0004
    tay
    sep #$20
    dec.b fp+1
    beq .L6
    jmp.w .L1
.L6:
    lda.b #$F7
    sec
    sbc.b fp+4
    sta.l title_color_cube,x
    plb
    rep #$20
    sta.b 10,s
    tsc
    clc
    adc.w #$0009
    tcs
    pla
    plp
    pld
    rts

; @routine E0:87C9 TitleColorNumber
; WHAT IT DOES: Gives the number of the palette's color to be used for a dot.
; HOW: Looks into the color cube, at the place TitleColorCubePlace works out. Only a place that has no
; number yet is searched for, and then has one.
; WAITS: no.
; Entry: the color's address in bank 0. Exit: the color's number.
    %title_at($E087C9, $E087C9)
TitleColorNumber:
    phd
    php
    rep #$30
    sep #$20
    txy
    jsr.w TitleColorCubePlace
    lda.l title_color_cube,x
    bne .L1
    jsr.w TitleColorNearest
.L1:
    plp
    pld
    rts
