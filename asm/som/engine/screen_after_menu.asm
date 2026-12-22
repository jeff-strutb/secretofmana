; The screen made ready for a menu, and the map's screen put back after one.

; @routine C1:F3EA ScreenAfterRing
; WHAT IT DOES: Puts the sprites and their colours back in order after a ring menu that an event opened.
; HOW: Empties the sprite table, then gives the sprite palettes back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F3EA, $C1F3EA)
ScreenAfterRing:
    jsl low(SpriteTableClearFar)
    jsl low(ScreenSpriteColoursBack)
    rts

; @routine C1:F3F3 ScreenBeforeRing
; WHAT IT DOES: Makes the screen ready for a ring menu that an event opens.
; HOW: The objects are drawn once more with the first 64 sprites left free, then the sprite palettes are
; kept and the ones the menu needs are cleared of sprites.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F3F3, $C1F3F3)
ScreenBeforeRing:
    phy
    phx
    jsl low(ObjectDrawForMenuFar)
    rep #$30
    jsr.w ScreenKeepColours
    rep #$30
    plx
    ply
    rts

; @routine C1:FF3A ScreenAfterMenu
; WHAT IT DOES: Brings the map's picture back after a menu that had the whole screen, and fades it in.
; HOW: Interrupts and screen go off while the registers and the pictures are loaded. $1F is kept over
; that. The fade goes from 0 to 15, one step a frame.
; WAITS: as the loading does.
; Entry: nothing. Exit: nothing.
    %at($C1FF3A, $C1FF3A)
ScreenAfterMenu:
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    stz.w NMITIMEN
    lda.b #$8F
    sta.w INIDISP
    lda.b work_p
    pha
    jsr.w ScreenRestoreMap
    rep #$20
    lda.w #$0F00
    sta.b screen_brightness
    lda.w #$0101
    sta.b fade_count
    sep #$20
    lda.b #$01
    tsb.b screen_effects
    lda.b #$B1
    sta.w NMITIMEN
    pla
    sta.b work_p
    plb
    rts

; @routine C1:FF6B ScreenRestoreMap
; WHAT IT DOES: Sets every screen register for the map again and loads its tiles, colours and status line.
; HOW: Windows and line effects are switched off; mosaic, layers, colour sums and sprite sizes come from
; their copies in work RAM. The line interrupt is asked for at dot 184 of line 196. The logo's state at
; $E8 is cleared, so the third layer is the status line. With a boss in play bank C2 loads its
; pictures too. Last the back colour is taken from its copy at $27.
; WAITS: as the loading of a boss does.
; Entry: the copies of the registers. Exit: nothing.
    %at($C1FF6B, $C1FF6B)
ScreenRestoreMap:
    stz.w HDMAEN
    stz.b line_effect_channels
    lda.b map_mosaic
    sta.w MOSAIC
    stz.w W34SEL
    stz.w WOBJSEL
    stz.w WBGLOG
    stz.w WOBJLOG
    lda.b map_main_screens
    sta.w TM
    lda.b map_sub_screens
    sta.w TS
    stz.w TMW
    stz.w TSW
    lda.b #$02
    sta.w CGWSEL
    lda.b map_colour_sums
    sta.w CGADSUB
    stz.w COLDATA
    lda.b #$00
    sta.w WH0
    sta.w WH2
    lda.b #$FF
    sta.w WH1
    sta.w WH3
    lda.b map_sprite_setup
    sta.w OBSEL
    lda.b #$0F
    trb.b flight_kind
    lda.b layer_1_shown_x
    sta.w BG1HOFS
    stz.w BG1HOFS
    lda.b layer_1_shown_y
    sta.w BG1VOFS
    stz.w BG1VOFS
    lda.b #$B8
    sta.w HTIMEL
    stz.w HTIMEH
    lda.b #$C4
    sta.w VTIMEL
    stz.w VTIMEH
    stz.b map_arrival_kind
    jsr.w MapSetScreenMode
    jsl low(MapLoadPictures)
    jsl low(MapPictureDrawFar)
    jsl low(ScreenHealthRebuildFar)
    sep #$20
    bit.b boss_flags
    bpl .L1
    rep #$20
    jsl ActorDoorBigReload
.L1:
    rep #$20
    lda.b map_back_colour
    sta.w screen_palettes
    sta.l map_colours
    rts
