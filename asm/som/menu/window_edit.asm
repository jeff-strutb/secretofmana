; The window edit screen: a sample window, its frame, background and main color.

; @routine C7:5FFD MenuSetupWindowEdit
; WHAT IT DOES: Sets up the window edit screen.
; HOW: Puts the pads' setups aside, draws the sample window's map, the screen and the sample's tiles, then
; the three knobs that show red, green and blue, and keeps the old settings for Select.
; WAITS: no.
; Entry: nothing. Exit: Y, 0 from the last copying.
    %at($C75FFD, $C760A6)
MenuSetupWindowEdit:
    lda.b #$02
    sta.w help_text
    jsl MenuTakeSetups
    jsl MenuDrawWindowSample
    jsl MenuDrawScreenFar
    jsr.w MenuMakeWindowSample
    jsl MenuSendGaugeTilesFar
    jsl MenuSpritesHideAllFar
    jsr.w MenuShowColorParts
    jsr.w MenuPlaceColorKnobs
    jsl MenuSendSpritesFar
    jsl MenuFinishOpenFar
    jsr.w MenuKeepWindowSettings
    rtl

; @routine C7:602B MenuKeepWindowSettings
; WHAT IT DOES: Keeps the window settings as they were when the screen opened.
; HOW: The pattern chosen goes to $A222, the main colors to $A136 and the eight backgrounds to $A223.
; WAITS: no.
; Entry: nothing. Exit: Y, the count of the last loop: 0.
    %at($C7602B, $C760D4)
MenuKeepWindowSettings:
    lda.w window_skin
    sta.w window_skin_kept
    jsr.w MenuKeepWindowColors
    ldx.w #$0000
    ldy.w #$0008
.L1:
    lda.w skin_backgrounds,x
    sta.w skin_backgrounds_kept,x
    inx
    dey
    bne .L1
    rts

; @routine C7:6045 MenuKeepWindowColors
; WHAT IT DOES: Keeps the main colors of the eight window patterns.
; HOW: 16 bytes from $7E:A23E to $7E:A136.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76045, $C760EE)
MenuKeepWindowColors:
    ldx.w #$0000
    lda.b #$10
.L1:
    xba
    lda.w skin_main_colour,x
    sta.w number_digits,x
    inx
    xba
    dec a
    bne .L1
    rts

; @routine C7:6057 MenuPlaceColorKnobs
; WHAT IT DOES: Puts the three knobs of the color's parts on their lines.
; HOW: The first three sprites get line, tile $20 and attributes $20; the lines are 16 apart from 32 on.
; The columns are set where the color is taken apart.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76057, $C76100)
MenuPlaceColorKnobs:
    lda.b #$20
    sta.w menu_sprite_x
    ldx.w #$0001
    lda.b #$03
.L1:
    xba
    lda.w menu_sprite_x
    sta.w window_map,x
    inx
    clc
    adc.b #$10
    sta.w menu_sprite_x
    lda.b #$20
    sta.w window_map,x
    inx
    lda.b #$20
    sta.w window_map,x
    inx
    inx
    xba
    dec a
    bne .L1
    rts

; @routine C7:6081 MenuShowColorParts
; WHAT IT DOES: Takes the pattern's main color apart and moves the three knobs to match.
; HOW: Five bits a part, red first; each part gives the column of its sprite.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76081, $C7612A)
MenuShowColorParts:
    rep #$20
    lda.w window_skin
    and.w #$00FF
    asl a
    tax
    lda.w skin_main_colour,x
    sep #$10
    ldx.b #$00
    pha
    jsr.w MenuTakeColorPart
    tay
    sty.w window_map
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    pha
    jsr.w MenuTakeColorPart
    tay
    sty.w window_map+4
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    jsr.w MenuTakeColorPart
    tay
    sty.w window_map+8
    sep #$20
    rep #$10
    rts

; @routine C7:60BA MenuTakeColorPart
; WHAT IT DOES: Stores one part of a color and works out where its knob stands.
; HOW: The low five bits go to $7E:A1D1 plus the part's number, as a word whose high byte the next part
; writes over. The column is $A7 and two dots a step.
; WAITS: no.
; Entry: the color moved down to the part, the part's number. Exit: the column and the next number.
    %at($C760BA, $C76163)
MenuTakeColorPart:
    and.w #$001F
    sta.w text_return_or_colour,x
    inx
    asl a
    clc
    adc.w #$00A7
    rts

; @routine C7:60C7 MenuMakeWindowSample
; WHAT IT DOES: Makes the tiles and the colors of the sample window for the pattern chosen.
; HOW: Fetches the tiles, doubles their width for the 512 dot picture, fetches the palettes, and marks the
; color as changed in the menu's state.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C760C7, $C76170)
MenuMakeWindowSample:
    jsr.w MenuLoadWindowTiles
    jsl TextWidenFrameTilesFar
    jsr.w MenuLoadWindowPalettes
    lda.b #$80
    tsb.w menu_state
    rts

; @routine C7:60D7 MenuLoadWindowPalettes
; WHAT IT DOES: Fetches the palettes of the sample's background and frame and puts the main color in both.
; HOW: The palette numbers come from two tables by the pattern. The second number is an 8-bit load over
; what the first copying left in A, so its high byte is the last byte copied; the original counts on it
; being 0. The palettes go to $7E:A1A6 and $A1AE; the main color lies at $A1B0 and $A22D.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C760D7, $C76180)
MenuLoadWindowPalettes:
    lda.b #$00
    xba
    lda.w window_skin
    tax
    phx
    lda.l skin_background_palette,x
    ldy.w #$0000
    jsr.w MenuLoadWindowPalette
    iny
    iny
    plx
    lda.l skin_frame_palette,x
    phx
    jsr.w MenuLoadWindowPalette
    plx
    rep #$20
    txa
    asl a
    tax
    lda.w skin_main_colour,x
    sta.w sample_frame_palette+2
    sta.w menu_blink_colour
    sep #$20
    rts

; @routine C7:6106 MenuLoadWindowPalette
; WHAT IT DOES: Copies one palette of three colors.
; HOW: Six bytes a palette from D2:DB80 to $7E:A1A6 plus the place given.
; WAITS: no.
; Entry: the palette's number, the place. Exit: the last byte copied, in the high half; the place after it.
    %at($C76106, $C761AF)
MenuLoadWindowPalette:
    rep #$20
    asl a
    sta.w menu_scratch
    asl a
    clc
    adc.w menu_scratch
    tax
    sep #$20
    lda.b #$06
.L1:
    xba
    lda.l window_palettes,x
    sta.w sample_background_palette,y
    iny
    inx
    xba
    dec a
    bne .L1
    rts

; @routine C7:6125 MenuLoadWindowTiles
; WHAT IT DOES: Fetches the tiles of the sample window.
; HOW: The first tile is the background's, by the choice kept for this pattern; the eight of the frame
; follow, by the pattern itself. Both tables have 128 bytes an entry. They go to $7E:9000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76125, $C761CE)
MenuLoadWindowTiles:
    lda.w window_skin
    rep #$20
    and.w #$00FF
    pha
    tax
    lda.w skin_backgrounds,x
    and.w #$00FF
    xba
    lsr a
    tax
    ldy.w #$0000
    sep #$20
    lda.b #$10
.L1:
    xba
    lda.l window_background_tiles,x
    sta.w menu_tilemap,y
    inx
    iny
    xba
    dec a
    bne .L1
    rep #$20
    pla
    xba
    lsr a
    tax
    sep #$20
    lda.b #$08
    sta.w menu_count_outer
.L2:
    lda.b #$10
.L3:
    xba
    lda.l skin_frame_tiles,x
    sta.w menu_tilemap,y
    inx
    iny
    xba
    dec a
    bne .L3
    dec.w menu_count_outer
    bne .L2
    rts

; @routine C7:6170 MenuDrawWindowSample
; WHAT IT DOES: Draws the sample window into the screen's tile map, 15 cells wide and 4 high.
; HOW: The table has the left half of the frame's top edge, 30 bytes a pattern; the right half is the same
; backward and mirrored, the bottom edge the same upside down. The sides come from a second table, 8 bytes
; a pattern, and the inside is 13 by 2 cells of the background tile.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76170, $C76219)
MenuDrawWindowSample:
    ldy.w #$0182
    lda.b #$00
    xba
    lda.w window_skin
    rep #$20
    asl a
    sta.w menu_scratch
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.w menu_scratch
    tax
    sep #$20
    lda.b #$07
    sta.w menu_count_inner
.L1:
    lda.l skin_frame_row,x
    sec
    sbc.b #$10
    asl a
    clc
    adc.b #$40
    sta.w menu_tilemap,y
    sta.w menu_tilemap+192,y
    lda.l skin_frame_row+1,x
    and.b #$E0
    ora.b #$38
    sta.w menu_tilemap+1,y
    eor.b #$80
    sta.w menu_tilemap+193,y
    inx
    inx
    iny
    iny
    dec.w menu_count_inner
    bne .L1
    lda.b #$08
    sta.w menu_count_inner
.L2:
    lda.l skin_frame_row,x
    sec
    sbc.b #$10
    asl a
    clc
    adc.b #$40
    sta.w menu_tilemap,y
    sta.w menu_tilemap+192,y
    lda.l skin_frame_row+1,x
    and.b #$E0
    ora.b #$38
    eor.b #$40
    pha
    sta.w menu_tilemap+1,y
    pla
    eor.b #$80
    sta.w menu_tilemap+193,y
    dex
    dex
    iny
    iny
    dec.w menu_count_inner
    bne .L2
    lda.b #$00
    xba
    lda.w window_skin
    asl a
    asl a
    asl a
    tax
    ldy.w #$01C2
    lda.l skin_frame_side,x
    sec
    sbc.b #$10
    asl a
    clc
    adc.b #$40
    sta.w menu_tilemap,y
    sta.w menu_tilemap+28,y
    sta.w menu_tilemap+64,y
    sta.w menu_tilemap+92,y
    lda.l skin_frame_side+1,x
    and.b #$E0
    ora.b #$38
    sta.w menu_tilemap+1,y
    eor.b #$40
    sta.w menu_tilemap+29,y
    eor.b #$80
    sta.w menu_tilemap+93,y
    eor.b #$40
    sta.w menu_tilemap+65,y
    rep #$20
    ldx.w #$01C4
    lda.w #$0002
    sta.w menu_count_rows
.L3:
    lda.w #$000D
    sta.w menu_count_inner
.L4:
    lda.w #$3C3E
    sta.w menu_tilemap,x
    inx
    inx
    dec.w menu_count_inner
    bne .L4
    txa
    clc
    adc.w #$0026
    tax
    dec.w menu_count_rows
    bne .L3
    sep #$20
    rtl

; @routine C7:6256 MenuRedrawWindowSample
; WHAT IT DOES: Shows the sample anew after another pattern, background or old color was chosen.
; HOW: Map, tiles, palettes and knobs; then asks for the map and the sprites to be sent and plays the
; cursor's sound.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: Y as the sound routine leaves it.
    %at($C76256, $C762FF)
MenuRedrawWindowSample:
    jsl MenuDrawWindowSample
    jsr.w MenuMakeWindowSample
    jsr.w MenuShowColorParts
    lda.b #$06
    tsb.w menu_flags
    jsl MenuSoundMoveFar
    rtl

; @routine C7:626A MenuRestoreWindowSettings
; WHAT IT DOES: Takes back the window settings kept when the screen opened.
; HOW: The three copies of MenuKeepWindowSettings the other way.
; WAITS: no.
; Entry: nothing. Exit: Y, the count of the last loop: 0.
    %at($C7626A, $C76313)
MenuRestoreWindowSettings:
    lda.w window_skin_kept
    sta.w window_skin
    ldx.w #$0000
    lda.b #$10
.L1:
    xba
    lda.w number_digits,x
    sta.w skin_main_colour,x
    inx
    xba
    dec a
    bne .L1
    ldx.w #$0000
    ldy.w #$0008
.L2:
    lda.w skin_backgrounds_kept,x
    sta.w skin_backgrounds,x
    inx
    dey
    bne .L2
    rtl

; @routine C7:6292 MenuColorPartUp
; WHAT IT DOES: Makes one part of the main color stronger by a step.
; HOW: Stops at 31. Otherwise the color is put together again and the cursor's sound played.
; WAITS: as the sound program's door does.
; Entry: Y, the part, 0 to 2. Exit: Y as the sound routine leaves it, or as it came.
    %at($C76292, $C7633B)
MenuColorPartUp:
    lda.w text_return_or_colour,y
    inc a
    cmp.b #$20
    beq .L1
    sta.w text_return_or_colour,y
    jsr.w MenuJoinColorParts
    jsl MenuSoundMoveFar
.L1:
    rtl

; @routine C7:62A5 MenuColorPartDown
; WHAT IT DOES: Makes one part of the main color weaker by a step.
; HOW: Stops at 0. Otherwise the color is put together again and the cursor's sound played.
; WAITS: as the sound program's door does.
; Entry: Y, the part, 0 to 2. Exit: Y as the sound routine leaves it, or as it came.
    %at($C762A5, $C7634E)
MenuColorPartDown:
    lda.w text_return_or_colour,y
    dec a
    cmp.b #$FF
    beq .L1
    sta.w text_return_or_colour,y
    jsr.w MenuJoinColorParts
    jsl MenuSoundMoveFar
.L1:
    rtl

; @routine C7:62B8 MenuJoinColorParts
; WHAT IT DOES: Puts the three parts together as the pattern's main color and moves the knobs.
; HOW: Shifts the parts in from the top bit by bit, 15 bits, right in the color's own place, and one empty
; bit after them. The color also goes to $7E:A22D, and the sprites are to be sent.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C762B8, $C76361)
MenuJoinColorParts:
    lda.b #$00
    xba
    lda.w window_skin
    asl a
    tax
    ldy.w #$0000
    rep #$20
    stz.w skin_main_colour,x
    lda.w #$0003
    sta.w menu_scratch
.L1:
    lda.w #$0005
    sta.w text_line_count
    lda.w text_return_or_colour,y
    and.w #$001F
.L2:
    lsr a
    ror.w skin_main_colour,x
    dec.w text_line_count
    bne .L2
    iny
    dec.w menu_scratch
    bne .L1
    lsr.w skin_main_colour,x
    lda.w skin_main_colour,x
    sta.w menu_blink_colour
    sep #$20
    jsr.w MenuShowColorParts
    lda.b #$04
    tsb.w menu_flags
    rts
