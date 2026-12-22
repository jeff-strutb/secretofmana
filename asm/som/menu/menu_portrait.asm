; The characters and helpers shown as sprites on the menu screens, and their graphics.

; @routine C7:5217 MenuShowMember
; WHAT IT DOES: Shows the character the screen is about.
; HOW: Goes through a table of three routines by the character's number.
; WAITS: no.
; Entry: nothing. Exit: the routine's Y.
    %at($C75217, $C752CB)
MenuShowMember:
    lda.b #$00
    xba
    lda.w menu_member
    asl a
    tax
    jsr.w (MenuShowNamingTable,x)
    rtl

; @routine C7:5DF9 MenuLoadSpriteGraphics
; WHAT IT DOES: Sends the menus' sprite graphics and colors.
; HOW: Three pieces of $100 bytes from banks D5 and D6 go to video memory from $4300 on. Screen
; kind 7 adds $200 bytes of its own and 64 colors from $C0 on. Then three sets of 16 colors go
; to $90 and up: the first color of each set is filled with whatever the original has in A, $C8
; and then the count of sets left, and is never seen, as color 0 is clear.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C75DF9, $C75EA2)
MenuLoadSpriteGraphics:
    rep #$20
    lda.w #$4300
    sta.l VMADDL
    sep #$20
    ldx.w #$0000
    stx.w menu_dma_source
    ldx.w #$0100
    stx.w menu_dma_bytes
    lda.b #$D5
    jsl MenuSendVramFromBankFar
    ldx.w #$8000
    stx.w menu_dma_source
    lda.b #$D5
    jsl MenuSendVramFromBankFar
    ldx.w #$0000
    stx.w menu_dma_source
    lda.b #$D6
    jsl MenuSendVramFromBankFar
    lda.w menu_screen
    cmp.b #$07
    bne .L2
    ldx.w #$0200
    stx.w menu_dma_bytes
    ldx.w #ver($FE00,$4E00)
    stx.w menu_dma_source
if !JP == 0
    lda.b #$CC
else
    lda.b #$C1
endif
    jsl MenuSendVramFromBankFar
    lda.b #$C0
    sta.l CGADD
    ldy.w #$0080
    ldx.w #$0000
.L1:
    lda.l status_sprite_colours,x
    sta.l CGDATA
    inx
    dey
    bne .L1
.L2:
    lda.b #$03
    sta.w menu_count_rows
    lda.b #$90
    sta.l CGADD
    ldx.w #$0F00
    phb
    lda.b #$C8
    pha
    plb
.L3:
    ldy.w #$001E
    sta.l CGDATA
    sta.l CGDATA
.L4:
    lda.w object_colour_sets,x
    sta.l CGDATA
    inx
    dey
    bne .L4
    lda.l menu_count_rows
    dec a
    sta.l menu_count_rows
    bne .L3
    plb
    rts

; @routine C7:5E95 SaveShowParty
; WHAT IT DOES: Shows the characters who are in the party of the save slot on the screen.
; HOW: Nothing for a slot whose two copies are both bad. A character is there when the first
; byte of its record in the slot is 1.
; WAITS: no.
; Entry: Y, kept for the caller. Exit: Y of the last character shown, or as it came.
    %at($C75E95, $C75F3E)
SaveShowParty:
    lda.w save_bad_copies_shifted
    and.b #$03
    eor.b #$03
    beq .L3
    rep #$20
    jsr.w SaveFindShownSlot
    sep #$20
    lda.l save_memory+643,x
    phx
    dec a
    bne .L1
    jsr.w SaveShowFirst
.L1:
    plx
    lda.l save_memory+649,x
    phx
    dec a
    bne .L2
    jsr.w SaveShowSecond
.L2:
    plx
    lda.l save_memory+655,x
    dec a
    bne .L3
    jsr.w SaveShowThird
.L3:
    rts

; @routine C7:5EC8 MenuShowNamingFirst
; WHAT IT DOES: Shows the first character on the screens for one character.
; HOW: Figure 0.
; WAITS: no.
; Entry: nothing. Exit: the drawing routine's Y.
    %at($C75EC8, $C75F71)
MenuShowNamingFirst:
    lda.b #$00
    bra MenuDrawFigure

; @routine C7:5ECC MenuShowNamingSecond
; WHAT IT DOES: Shows the second character on the screens for one character.
; HOW: Figure 1.
; WAITS: no.
; Entry: nothing. Exit: the drawing routine's Y.
    %at($C75ECC, $C75F75)
MenuShowNamingSecond:
    lda.b #$01
    bra MenuDrawFigure

; @routine C7:5ED0 MenuShowGridFirst
; WHAT IT DOES: Shows the first character in the third set of places.
; HOW: Figure 8.
; WAITS: no.
; Entry: nothing. Exit: the drawing routine's Y.
    %at($C75ED0, $C75F79)
MenuShowGridFirst:
    lda.b #$08
    bra MenuDrawFigure

; @routine C7:5ED4 MenuShowGridSecond
; WHAT IT DOES: Shows the second character in the third set of places.
; HOW: Figure 9.
; WAITS: no.
; Entry: nothing. Exit: the drawing routine's Y.
    %at($C75ED4, $C75F7D)
MenuShowGridSecond:
    lda.b #$09
    bra MenuDrawFigure

; @routine C7:5ED8 SaveShowFirst
; WHAT IT DOES: Shows the first character on the screen about a save slot.
; HOW: Figure 4.
; WAITS: no.
; Entry: nothing. Exit: the drawing routine's Y.
    %at($C75ED8, $C75F81)
SaveShowFirst:
    lda.b #$04
    bra MenuDrawFigure

; @routine C7:5EDC SaveShowSecond
; WHAT IT DOES: Shows the second character on the screen about a save slot.
; HOW: Figure 5.
; WAITS: no.
; Entry: nothing. Exit: the drawing routine's Y.
    %at($C75EDC, $C75F85)
SaveShowSecond:
    lda.b #$05

; @routine C7:5EDE MenuDrawFigure
; WHAT IT DOES: Draws the first or the second character as a figure made of sprites.
; HOW: Looks the figure up and draws its two blocks.
; WAITS: no.
; Entry: the figure's number. Exit: Y, the place after the last sprite.
    %at($C75EDE, $C75F87)
MenuDrawFigure:
    jsr.w MenuFindFigure
    bra MenuDrawFigureBlocks

; @routine C7:5EE3 MenuShowGridThird
; WHAT IT DOES: Shows the third character in the third set of places.
; HOW: Figure 10.
; WAITS: no.
; Entry: nothing. Exit: the drawing routine's Y.
    %at($C75EE3, $C75F8C)
MenuShowGridThird:
    lda.b #$0A
    bra MenuDrawFigureThird

; @routine C7:5EE7 MenuShowNamingThird
; WHAT IT DOES: Shows the third character on the screens for one character.
; HOW: Figure 2.
; WAITS: no.
; Entry: nothing. Exit: the drawing routine's Y.
    %at($C75EE7, $C75F90)
MenuShowNamingThird:
    lda.b #$02
    bra MenuDrawFigureThird

; @routine C7:5EEB SaveShowThird
; WHAT IT DOES: Shows the third character on the screen about a save slot.
; HOW: Figure 6.
; WAITS: no.
; Entry: nothing. Exit: the drawing routine's Y.
    %at($C75EEB, $C75F94)
SaveShowThird:
    lda.b #$06

; @routine C7:5EED MenuDrawFigureThird
; WHAT IT DOES: Draws the third character, who has twice as many sprites as the others.
; HOW: Two figures one below the other, from a tile list of its own; the first starts at the
; column the second goes back to. Four of the sprites are then moved off the screen, to line $F8.
; WAITS: no.
; Entry: the figure's number. Exit: Y, the place after the last sprite.
    %at($C75EED, $C75F96)
MenuDrawFigureThird:
    jsr.w MenuFindFigure
    lda.w menu_sprite_x
    pha
    ldx.w #ver($5FC7,$6070)
    jsr.w MenuDrawFigureBlocks
    pla
    sta.w menu_sprite_x
    inc.w menu_sprite_y
    jsr.w MenuDrawFigureBlocks
    lda.b #$F8
    sta.w window_map+105
    sta.w window_map+109
    sta.w window_map+137
    sta.w window_map+141
    rts

; @routine C7:5F13 MenuDrawFigureBlocks
; WHAT IT DOES: Draws two blocks of four sprites side by side.
; HOW: Each block leaves the place one column right and one line down of its start; the second
; one starts a column further and a line back up.
; WAITS: no.
; Entry: X, the tile list; Y, the place in the sprite list. Exit: both, moved on.
    %at($C75F13, $C75FBC)
MenuDrawFigureBlocks:
    jsr.w MenuDrawFigureBlock
    inc.w menu_sprite_x
    dec.w menu_sprite_y
    jsr.w MenuDrawFigureBlock
    rts

; @routine C7:5F20 MenuFindFigure
; WHAT IT DOES: Finds where a figure stands and which tiles and sprites it takes.
; HOW: Column and line come from a table by the figure's number; then the low two bits, the
; character, give the tile list (16 bytes each) and the sprites (32 bytes each, from $10 on). A
; last routine moves the figure on the screen that shows a grid.
; WAITS: no.
; Entry: the figure's number. Exit: X, the tile list; Y, the place in the sprite list.
    %at($C75F20, $C75FC9)
MenuFindFigure:
    rep #$20
    and.w #$00FF
    pha
    asl a
    tax
    lda.l menu_figure_place,x
    sta.w menu_sprite_x
    pla
    and.w #$0003
    asl a
    pha
    asl a
    asl a
    asl a
    clc
    adc.w #ver($5FA7,$6050)
    tax
    pla
    inc a
    asl a
    asl a
    asl a
    asl a
    tay
    sep #$20
    jsr.w MenuMoveFigureToGrid
    rts

; The jump table of MenuShowMember.
    %at($C75223, $C752D7)
MenuShowNamingTable:
    dw lo16(MenuShowNamingFirst)
    dw lo16(MenuShowNamingSecond)
    dw lo16(MenuShowNamingThird)
