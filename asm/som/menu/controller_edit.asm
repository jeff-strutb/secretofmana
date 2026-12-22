; The controller screen: what the four round buttons and the shoulder buttons do.

; @routine C7:6DAB MenuSetupController
; WHAT IT DOES: Sets up the controller screen.
; HOW: Puts the setups aside, draws the screen, the four orders by the player's setup and, if the shoulder
; buttons are exchanged, their picture so. The pads' last looks and the button held are cleared.
; WAITS: no.
; Entry: nothing. Exit: Y as the last drawing leaves it.
    %at($C76DAB, $C76E40)
MenuSetupController:
    lda.b #$07
    sta.w help_text
    jsl MenuTakeSetups
    jsl MenuDrawScreenFar
    jsl MenuSpritesHideAllFar
    jsl MenuSendSpritesFar
    jsl MenuSetLitColors
    jsl MenuShowButtonOrders
    jsl MenuKeepOrders
    ldx.w menu_player
    lda.w letters_or_pad_setups,x
    and.b #$03
    beq .L1
    jsl MenuCrossShoulders
.L1:
    jsl MenuSendTileMapFar
    stz.w menu_choice
    stz.w text_line
    jsl MenuFinishOpenFar
    ldx.w #$0006
.L2:
    stz.w menu_screen,x
    dex
    bne .L2
    lda.b #$04
    sta.w choice_columns+1
    lda.b #$80
    trb.w menu_state
    rtl

; @routine C7:6DFC MenuShowButtonOrders
; WHAT IT DOES: Works out what each of the four buttons does by the player's setup and draws it.
; HOW: Starts from the plain order 0 to 3 at $7E:9C00 and makes the exchanges the upper six bits ask for.
; WAITS: no.
; Entry: nothing. Exit: Y, 0 from the drawing.
    %at($C76DFC, $C76E91)
MenuShowButtonOrders:
    lda.b #$03
    ldx.w #$0004
.L1:
    sta.w window_map_from_one,x
    dec a
    dex
    bne .L1
    ldx.w menu_player
    lda.w letters_or_pad_setups,x
    lsr a
    lsr a
    jsr.w MenuExchangeOrders
    jsr.w MenuDrawButtonOrders
    rtl

; @routine C7:6E17 MenuDrawShoulders
; WHAT IT DOES: Draws the shoulder buttons' part of the picture anew.
; HOW: The window piece from its list in bank C7, then the exchange if the setup has it.
; WAITS: no.
; Entry: nothing. Exit: Y as the last drawing leaves it.
    %at($C76E17, $C76EAC)
MenuDrawShoulders:
    stz.w piece_attributes
    phb
    lda.b #$C7
    pha
    plb
    ldy.w #ver($75D2,$750C)
    jsl WindowPieceSevenFar
    plb
    ldx.w menu_player
    lda.w letters_or_pad_setups,x
    and.b #$03
    beq .L1
    jsl MenuCrossShoulders
.L1:
    rtl

; @routine C7:6E36 MenuDrawButtonOrders
; WHAT IT DOES: Draws the four orders into their windows.
; HOW: An order's first tile comes from a table, the window's place from the list at $7E:A1E0. The colors
; of the cell that is there are kept. Two rows of 7 cells, 9 in the Japanese version.
; WAITS: no.
; Entry: nothing. Exit: Y, the count of the last loop: 0.
    %at($C76E36, $C76ECB)
MenuDrawButtonOrders:
    rep #$20
    lda.w #$0000
    sta.w menu_count_inner
.L1:
    lda.w menu_count_inner
    asl a
    asl a
    tax
    lda.w choice_windows,x
    clc
    adc.w #$0042
    pha
    lda.w menu_count_inner
    tax
    lda.w window_map,x
    and.w #$00FF
    asl a
    tax
    lda.l button_order_tiles,x
    ldy.w #ver($0007,$0009)
    plx
    pha
    lda.w menu_tilemap,x
    and.w #$1C00
    sta.w menu_scratch
    pla
    ora.w menu_scratch
.L2:
    sta.w menu_tilemap,x
    inc a
    inc a
    sta.w menu_tilemap+64,x
    inc a
    inc a
    inx
    inx
    dey
    bne .L2
    inc.w menu_count_inner
    lda.w #$0004
    cmp.w menu_count_inner
    bne .L1
    sep #$20
    rts

; @routine C7:6E8B MenuTurnOrderOn
; WHAT IT DOES: Gives the chosen button the next order.
; HOW: One step up, through the shared routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76E8B, $C76F20)
MenuTurnOrderOn:
    lda.b #$01
    bra MenuTurnOrder

; @routine C7:6E8F MenuTurnOrderBack
; WHAT IT DOES: Gives the chosen button the order before.
; HOW: One step down, through the shared routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76E8F, $C76F24)
MenuTurnOrderBack:
    lda.b #$FF

; @routine C7:6E91 MenuTurnOrder
; WHAT IT DOES: Changes the chosen button's order; the button that had the new one gets its old one.
; HOW: Starts each time from the orders as they were when the button was taken ($7E:9C08) and works on the
; copy at $9C04. The order drawn is the one at $9C00, which goes round through 0 to 3.
; WAITS: no.
; Entry: 1 or -1. Exit: nothing.
    %at($C76E91, $C76F26)
MenuTurnOrder:
    sta.w menu_count_rows
    ldx.w #$0004
.L1:
    lda.w window_map+7,x
    sta.w window_map+3,x
    dex
    bne .L1
    lda.b #$00
    xba
    lda.w menu_choice
    tax
    lda.w window_map,x
    clc
    adc.w menu_count_rows
    and.b #$03
    sta.w window_map,x
    pha
    txy
    ldx.w #$FFFF
.L2:
    inx
    cmp.w window_map+4,x
    bne .L2
    lda.w window_map+4,y
    sta.w window_map+4,x
    pla
    sta.w window_map+4,y
    jsr.w MenuDrawButtonOrders
    lda.b #$02
    tsb.w menu_flags
    lda.b #$80
    tsb.w menu_state
    rtl

; @routine C7:6ED6 MenuFindSetup
; WHAT IT DOES: Finds the setup that gives the orders chosen and stores it for the player.
; HOW: There are 24 ways to give four buttons four orders. It tries the table's settings one by one, draws
; each, and stops when the orders come out as those at $7E:9C04; these are then the ones to start from.
; The two bits for the shoulder buttons stay as they are.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76ED6, $C76F6B)
MenuFindSetup:
    ldx.w #$0000
    stx.w menu_third_work_word
    lda.b #$18
    sta.w piece_attributes
.L1:
    lda.w piece_attributes
    beq .L2
    ldx.w menu_third_work_word
    lda.l button_settings,x
    sta.w pad_setup_bits
    inx
    stx.w menu_third_work_word
    ldx.w menu_player
    lda.w letters_or_pad_setups,x
    and.b #$03
    ora.w pad_setup_bits
    sta.w letters_or_pad_setups,x
    jsl MenuShowButtonOrders
    jsr.w MenuCompareOrders
    php
    dec.w piece_attributes
    plp
    bne .L1
    jsl MenuKeepOrders
.L2:
    rtl

; @routine C7:6F15 MenuCompareOrders
; WHAT IT DOES: Tells whether the setup's orders are the ones chosen.
; HOW: Four bytes at $7E:9C00 against those at $9C04.
; WAITS: no.
; Entry: nothing. Exit: true if they are the same.
    %at($C76F15, $C76FAA)
MenuCompareOrders:
    lda.b #$04
    ldx.w #$0000
.L1:
    xba
    lda.w window_map,x
    cmp.w window_map+4,x
    bne .L2
    inx
    xba
    dec a
    bne .L1
.L2:
    rts

; @routine C7:6F29 MenuKeepOrders
; WHAT IT DOES: Makes the orders shown the ones a new choice starts from.
; HOW: Four bytes from $7E:9C00 to $9C04, the choice, and to $9C08, the start.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76F29, $C76FBE)
MenuKeepOrders:
    ldx.w #$0004
.L1:
    lda.w window_map_from_one,x
    sta.w window_map+3,x
    sta.w window_map+7,x
    dex
    bne .L1
    rtl

; @routine C7:6F39 MenuExchangeOrders
; WHAT IT DOES: Makes the exchanges of a setup on the four orders at $7E:9C00.
; HOW: Each bit, from the lowest, exchanges the pair of buttons a table names. The table has six pairs; the
; seventh round never finds a bit, since the setup's byte came moved down by two.
; WAITS: no.
; Entry: the setup's upper six bits, moved down. Exit: nothing.
    %at($C76F39, $C76FCE)
MenuExchangeOrders:
    xba
    ldy.w #$0000
    lda.b #$00
    xba
.L1:
    lsr a
    bcc .L2
    pha
    phy
    tya
    asl a
    tax
    lda.l button_exchanges,x
    tay
    lda.l button_exchanges+1,x
    tax
    lda.w window_map,x
    pha
    lda.w window_map,y
    sta.w window_map,x
    pla
    sta.w window_map,y
    ply
    pla
.L2:
    iny
    cpy.w #$0007
    bne .L1
    rts

; @routine C7:6F69 MenuExchangeShoulders
; WHAT IT DOES: Exchanges what the player's two shoulder buttons do and shows it.
; HOW: Turns both low bits of the setup over and runs on into the drawing.
; WAITS: no.
; Entry: nothing. Exit: Y as the drawing leaves it.
    %at($C76F69, $C76FFE)
MenuExchangeShoulders:
    ldx.w menu_player
    lda.b #$03
    eor.w letters_or_pad_setups,x
    sta.w letters_or_pad_setups,x

; @routine C7:6F74 MenuCrossShoulders
; WHAT IT DOES: Exchanges the two shoulder buttons' cells on the screen.
; HOW: Three cells from the upper left on against three from the lower right back, each turned over both
; ways. Asks for the map to be sent.
; WAITS: no.
; Entry: nothing. Exit: Y, one cell before the last one on the lower side.
    %at($C76F74, $C77009)
MenuCrossShoulders:
    ldx.w #$006C
    ldy.w #$00B0
    rep #$20
    lda.w #$0003
    sta.w menu_count_inner
.L1:
    lda.w menu_tilemap,x
    pha
    lda.w menu_tilemap,y
    eor.w #$C000
    sta.w menu_tilemap,x
    pla
    eor.w #$C000
    sta.w menu_tilemap,y
    inx
    inx
    dey
    dey
    dec.w menu_count_inner
    bne .L1
    sep #$20
    lda.b #$02
    tsb.w menu_flags
    rtl

; @routine C7:6FA7 MenuKeepSetups
; WHAT IT DOES: Puts the three players' controller setups to use.
; HOW: Copies them to where the pads' reading looks and to the game's data that is saved.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76FA7, $C7703C)
MenuKeepSetups:
    ldx.w #$0003
.L1:
    lda.w menu_blink_colour+1,x
    sta.b pad_layouts_from_one,x
    sta.l party_money+2,x
    dex
    bne .L1
    rtl

; @routine C7:6FB7 MenuRestoreSetups
; WHAT IT DOES: Takes back the three controller setups as they were when the screen opened.
; HOW: Copies them to where the pads' reading looks, then runs on into the routine that takes them up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76FB7, $C7704C)
MenuRestoreSetups:
    ldx.w #$0003
.L1:
    lda.w letters_or_pad_setups+7,x
    sta.b pad_layouts_from_one,x
    dex
    bne .L1

; @routine C7:6FC2 MenuTakeSetups
; WHAT IT DOES: Takes the three controller setups up for a menu.
; HOW: Two copies, one to work on and one to go back to. The pads are read with the plain buttons as long
; as the menu is open: only the two bits for the shoulder buttons stay in use.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76FC2, $C77057)
MenuTakeSetups:
    ldx.w #$0003
.L1:
    lda.b pad_layouts_from_one,x
    sta.w menu_blink_colour+1,x
    sta.w letters_or_pad_setups+7,x
    and.b #$03
    sta.b pad_layouts_from_one,x
    dex
    bne .L1
    rtl
