; Tables, line by line, that fade the prologue's text and the makers' names in and out and scroll them.

; @routine E0:886E TitlePrologueColorTable
; WHAT IT DOES: Starts the transfer, line by line, of one of the colors of the prologue's text.
; HOW: Copies the table's 52 bytes from bank 7E to memory taken for it, so that the fading can change it, and
; keeps the addresses of table and transfer.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: where the two addresses are kept in bank 7F, the table's address in bank 7E. Exit: nothing.
    %title_at($E0886E, $E0886E)
TitlePrologueColorTable:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    sep #$20
    stx.b fp+1
    ldx.w #$0034
    phx
    lda.b #$7E
    pha
    phy
    jsr.w TitleMemoryTake
    stx.b fp+3
    lda.b #$7F
    pha
    phx
    jsr.w TitleMemoryCopyFar
    rep #$20
    tsc
    clc
    adc.w #$0008
    tcs
    sep #$20
    lda.b #$05
    jsr.w TitleTransferTake
    rep #$20
    lda.b fp+3
    sta.w title_record_head+2,x
    ldy.b fp+1
    sta.w title_record_head,y
    txa
    sta.w title_record_head+2,y
    sep #$20
    lda.b #$7F
    sta.w title_record_head+4,x
    lda.b #$22
    sta.w title_record_head+1,x
    lda.b #$02
    sta.w title_record_head,x
    jsr.w TitleTransferAsk
    rep #$20
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine E0:88CF TitleTextColorTableGive
; WHAT IT DOES: Ends the transfer of one of the text's colors and gives its table back.
; HOW: The two addresses were kept side by side.
; WAITS: no.
; Entry: where the two addresses are kept in bank 7F. Exit: nothing.
    %title_at($E088CF, $E088CF)
TitleTextColorTableGive:
    phd
    php
    rep #$30
    sep #$20
    phx
    ldy.w title_record_head+2,x
    tyx
    jsr.w TitleTransferGive
    ply
    ldx.w title_record_head,y
    jsr.w TitleMemoryGive
    plp
    pld
    rts

; @routine E0:88E7 TitlePrologueTablesStart
; WHAT IT DOES: Sets the screen up for the prologue: its text scrolls and fades by itself in the lower part,
; and a strip of eight lines near the top fades on its own.
; HOW: Seven transfers line by line: layer 2's scroll, from a table in fixed places whose third group of
; lines is the text's; the number of the first color to be set, 4; the text's three colors from there on,
; from tables that get darker toward the text's edges; the layers on the sub screen; and the window's right
; edge. The last two are copied so that the strip can be changed. Then the window and the color math that go
; with them. The colors come first with interrupts off. Memory for the last two tables is never given back.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: nothing. Exit: nothing.
    %title_at($E088E7, $E088E7)
TitlePrologueTablesStart:
    phd
    php
    rep #$30
    sep #$20
    lda.b #$78
    sta.w title_scroll_lines_1
    lda.b #$1F
    sta.w title_scroll_lines_2
    lda.b #$38
    sta.w title_scroll_lines_3
    lda.b #$01
    sta.w title_scroll_lines_4
    stz.w title_scroll_end
    rep #$20
    stz.w title_scroll_1
    stz.w title_scroll_2
    stz.w title_scroll_3
    stz.w title_scroll_4
    lda.w #$0005
    jsr.w TitleTransferTake
    stx.w title_text_scroll_transfer
    lda.w #$0056
    sta.w title_record_head+2,x
    sep #$20
    lda.b #$7F
    sta.w title_record_head+4,x
    lda.b #$10
    sta.w title_record_head+1,x
    lda.b #$02
    sta.w title_record_head,x
    jsr.w TitleTransferAsk
    php
    sei
    ldy.w #ver($5CFB,$5D0C)
    ldx.w #$004A
    jsr.w TitlePrologueColorTable
    ldy.w #ver($5CC7,$5CD8)
    ldx.w #$0046
    jsr.w TitlePrologueColorTable
    ldy.w #ver($5C93,$5CA4)
    ldx.w #$0042
    jsr.w TitlePrologueColorTable
    lda.b #$05
    jsr.w TitleTransferTake
    stx.w title_text_numbers_transfer
    rep #$20
    lda.w #ver($5C75,$5C86)
    sta.w title_record_head+2,x
    sep #$20
    lda.b #$7E
    sta.w title_record_head+4,x
    lda.b #$21
    sta.w title_record_head+1,x
    lda.b #$00
    sta.w title_record_head,x
    jsr.w TitleTransferAsk
    plp
    ldx.w #$0011
    phx
    lda.b #$7E
    pha
    ldy.w #ver($5C64,$5C75)
    phy
    jsr.w TitleMemoryTake
    stx.w title_text_layers
    lda.b #$7F
    pha
    phx
    jsr.w TitleMemoryCopyFar
    rep #$20
    tsc
    clc
    adc.w #$0008
    tcs
    sep #$20
    lda.b #$05
    jsr.w TitleTransferTake
    stx.w title_text_layers_transfer
    rep #$20
    lda.w title_text_layers
    sta.w title_record_head+2,x
    sep #$20
    lda.b #$7F
    sta.w title_record_head+4,x
    lda.b #$2D
    sta.w title_record_head+1,x
    lda.b #$00
    sta.w title_record_head,x
    jsr.w TitleTransferAsk
    ldx.w #$0011
    phx
    lda.b #$7E
    pha
    ldy.w #ver($5C53,$5C64)
    phy
    jsr.w TitleMemoryTake
    stx.w title_text_edges
    lda.b #$7F
    pha
    phx
    jsr.w TitleMemoryCopyFar
    rep #$20
    tsc
    clc
    adc.w #$0008
    tcs
    sep #$20
    lda.b #$05
    jsr.w TitleTransferTake
    stx.w title_text_edge_transfer
    rep #$20
    lda.w title_text_edges
    sta.w title_record_head+2,x
    sep #$20
    lda.b #$7F
    sta.w title_record_head+4,x
    lda.b #$27
    sta.w title_record_head+1,x
    lda.b #$00
    sta.w title_record_head,x
    jsr.w TitleTransferAsk
    lda.b #$26
    jsr.w TitleRegisterTake
    lda.b #$00
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b #$27
    jsr.w TitleRegisterTake
    lda.b #$FF
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b #$30
    jsr.w TitleRegisterTake
    lda.b #$02
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b #$31
    jsr.w TitleRegisterTake
    lda.b #$31
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b #$2E
    jsr.w TitleRegisterTake
    lda.b #$02
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b #$23
    jsr.w TitleRegisterTake
    lda.b #$30
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    plp
    pld
    rts

; @routine E0:8A54 TitleMakersColorTable
; WHAT IT DOES: Starts the transfer, line by line, of one of the colors of the makers' names.
; HOW: As TitlePrologueColorTable, with a table of 13 bytes. An oddity of the original: 119 bytes are copied,
; not 13. TitleMemoryCopyFar loses an odd count below 17 and goes by the first byte it copied instead,
; which is the table's first number of lines, 120: that byte and 59 words. The 106 bytes too many are
; whatever lies behind the table; they stay within the 128 bytes that memory is given out in, and do no harm.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: where the two addresses are kept in bank 7F, the table's address in bank 7E. Exit: nothing.
    %title_at($E08A54, $E08A54)
TitleMakersColorTable:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    sep #$20
    stx.b fp+1
    ldx.w #$000D
    phx
    lda.b #$7E
    pha
    phy
    jsr.w TitleMemoryTake
    stx.b fp+3
    lda.b #$7F
    pha
    phx
    jsr.w TitleMemoryCopyFar
    rep #$20
    tsc
    clc
    adc.w #$0008
    tcs
    sep #$20
    lda.b #$05
    jsr.w TitleTransferTake
    rep #$20
    lda.b fp+3
    sta.w title_record_head+2,x
    ldy.b fp+1
    sta.w title_record_head,y
    txa
    sta.w title_record_head+2,y
    sep #$20
    lda.b #$7F
    sta.w title_record_head+4,x
    lda.b #$22
    sta.w title_record_head+1,x
    lda.b #$02
    sta.w title_record_head,x
    jsr.w TitleTransferAsk
    rep #$20
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine E0:8AB5 TitleMakersTablesStart
; WHAT IT DOES: Sets up the colors for the makers' names: eight lines of the screen fade by themselves.
; HOW: Four transfers line by line: the three colors, and the number of the color to be set, whose table is
; sent as it lies in bank 7E. Interrupts are off meanwhile.
; WAITS: only if all 32 transfer records are in use, for one of them.
; Entry: nothing. Exit: nothing.
    %title_at($E08AB5, $E08AB5)
TitleMakersTablesStart:
    phd
    php
    rep #$30
    sep #$20
    php
    sei
    ldy.w #ver($5D86,$5D97)
    ldx.w #$004A
    jsr.w TitleMakersColorTable
    ldy.w #ver($5D79,$5D8A)
    ldx.w #$0046
    jsr.w TitleMakersColorTable
    ldy.w #ver($5D6C,$5D7D)
    ldx.w #$0042
    jsr.w TitleMakersColorTable
    lda.b #$05
    jsr.w TitleTransferTake
    stx.w title_text_numbers_transfer
    rep #$20
    lda.w #ver($5D63,$5D74)
    sta.w title_record_head+2,x
    sep #$20
    lda.b #$7E
    sta.w title_record_head+4,x
    lda.b #$21
    sta.w title_record_head+1,x
    lda.b #$00
    sta.w title_record_head,x
    jsr.w TitleTransferAsk
    plp
    plp
    pld
    rts

; @routine E0:8B15 TitlePrologueStripColors
; WHAT IT DOES: Gives the strip near the top of the prologue's screen one step of its fading.
; HOW: Tables have 32 steps from black to full for each of four colors. The step goes into the second group
; of lines. Nothing in the program makes a table for the fourth color.
; WAITS: no.
; Entry: the step times 2. Exit: the same.
    %title_at($E08B15, $E08B15)
TitlePrologueStripColors:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    stx.b fp+1
    lda.l title_text_fade_1,x
    ldx.w title_text_colors_1
    beq .L1
    sta.w title_record_head+4,x
.L1:
    ldx.b fp+1
    lda.l title_text_fade_2,x
    ldx.w title_text_colors_2
    beq .L2
    sta.w title_record_head+4,x
.L2:
    ldx.b fp+1
    lda.l title_text_fade_3,x
    ldx.w title_text_colors_3
    beq .L3
    sta.w title_record_head+4,x
.L3:
    ldx.b fp+1
    lda.l title_text_fade_4,x
    ldx.w title_text_colors_4
    beq .L4
    sta.w title_record_head+4,x
.L4:
    ldx.b fp+1
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:8B5D TitleMakersLineColors
; WHAT IT DOES: Gives the line with a maker's name one step of its fading.
; HOW: As TitlePrologueStripColors, for the third group of lines.
; WAITS: no.
; Entry: the step times 2. Exit: nothing.
    %title_at($E08B5D, $E08B5D)
TitleMakersLineColors:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    stx.b fp+1
    lda.l title_text_fade_1,x
    ldx.w title_text_colors_1
    beq .L1
    sta.w title_record_head+7,x
.L1:
    ldx.b fp+1
    lda.l title_text_fade_2,x
    ldx.w title_text_colors_2
    beq .L2
    sta.w title_record_head+7,x
.L2:
    ldx.b fp+1
    lda.l title_text_fade_3,x
    ldx.w title_text_colors_3
    beq .L3
    sta.w title_record_head+7,x
.L3:
    ldx.b fp+1
    lda.l title_text_fade_4,x
    ldx.w title_text_colors_4
    beq .L4
    sta.w title_record_head+7,x
.L4:
    ldx.b fp+1
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine E0:8CA6 TitlePrologueTablesStop
; WHAT IT DOES: Undoes what TitlePrologueTablesStart set up.
; HOW: Ends the seven transfers, gives the tables of colors back, and switches window and color math off. The
; tables of the layers and of the window's edge are not given back.
; WAITS: no.
; Entry: nothing. Exit: the address of the program's copy of the last register.
    %title_at($E08CA6, $E08CA6)
TitlePrologueTablesStop:
    phd
    php
    rep #$30
    sep #$20
    ldx.w title_text_scroll_transfer
    jsr.w TitleTransferGive
    ldx.w #$004A
    jsr.w TitleTextColorTableGive
    ldx.w #$0046
    jsr.w TitleTextColorTableGive
    ldx.w #$0042
    jsr.w TitleTextColorTableGive
    ldx.w title_text_numbers_transfer
    jsr.w TitleTransferGive
    ldx.w title_text_layers_transfer
    jsr.w TitleTransferGive
    ldx.w title_text_edge_transfer
    jsr.w TitleTransferGive
    lda.b #$26
    jsr.w TitleRegisterTake
    lda.b #$00
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b #$30
    jsr.w TitleRegisterTake
    lda.b #$30
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b #$31
    jsr.w TitleRegisterTake
    lda.b #$00
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b #$2E
    jsr.w TitleRegisterTake
    lda.b #$00
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b #$23
    jsr.w TitleRegisterTake
    lda.b #$00
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    plp
    pld
    rts

; @routine E0:8DAC TitleMakersTablesStop
; WHAT IT DOES: Undoes what TitleMakersTablesStart set up.
; HOW: Ends the four transfers and gives the three tables of colors back.
; WAITS: no.
; Entry: nothing. Exit: the address of the last transfer's record.
    %title_at($E08DAC, $E08DAC)
TitleMakersTablesStop:
    phd
    php
    rep #$30
    sep #$20
    ldx.w #$004A
    jsr.w TitleTextColorTableGive
    ldx.w #$0046
    jsr.w TitleTextColorTableGive
    ldx.w #$0042
    jsr.w TitleTextColorTableGive
    ldx.w title_text_numbers_transfer
    jsr.w TitleTransferGive
    plp
    pld
    rts
