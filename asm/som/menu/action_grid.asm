; The action grid: how an ally fights, a place on a grid of 4 by 4, and the charge level to go for.

; @routine C7:6BE3 MenuSetupActionGrid
; WHAT IT DOES: Sets up the action grid for the character chosen.
; HOW: The cursor starts on the character's stored square. Draws the charge gauge with as many steps as the
; weapon's skill level allows, and lowers a stored charge that is over that level. The weapon's level is
; read once more from where the gauge's routine left it.
; WAITS: in the sending of the tiles.
; Entry: nothing. Exit: Y as the figure's drawing leaves it.
    %at($C76BE3, $C76C72)
MenuSetupActionGrid:
    lda.b #$04
    sta.w help_text
    lda.b #$00
    xba
    lda.l bank0(menu_character)
    sta.w menu_member
    tax
    lda.w member_grid_square,x
    sta.w number_digits
    jsl MenuDrawScreenFar
    jsr.w MenuDrawChargeLevels
    jsl MenuSendTileMapFar
    jsl MenuSpritesHideAllFar
    jsr.w MenuLoadSpriteGraphics
    lda.w menu_sprite_y
    sta.w menu_count_rows
    lda.b #$00
    xba
    lda.w menu_member
    tax
    lda.w hero_charge_wanted,x
    cmp.w menu_count_rows
    bcc .L1
    lda.w menu_count_rows
.L1:
    sta.w menu_choice
    jsl MenuPlaceChargeCursor
    jsl NameEntryPlaceFrame
    jsl MenuShowMember
    jsl MenuSendSpritesFar
    jsl MenuFinishOpenFar
    lda.b #$0A
    sta.w cursor_blink_wait
    lda.b #$20
    trb.w menu_state
    rtl

; @routine C7:6C45 MenuPlaceChargeCursor
; WHAT IT DOES: Works out where the cursor stands on the charge gauge.
; HOW: 16 lines a level from line $30 on, always the same column.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76C45, $C76CD4)
MenuPlaceChargeCursor:
    lda.w menu_choice
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b #$30
    sta.w menu_sprite_y
if !JP == 0
    lda.b #$E3
else
    lda.b #$C8
endif
    sta.w menu_sprite_x
    rtl

; @routine C7:6C58 MenuDrawChargeLevels
; WHAT IT DOES: Draws the numbers of the charge levels, as many as the weapon's skill level allows.
; HOW: Has the level written as text to learn its digit, and takes the count from that, one more than the
; level. Each number is a cell over another, two rows apart from the next.
; WAITS: no.
; Entry: nothing. Exit: nothing; the count is at $7E:A200 and the level at $A15A.
    %at($C76C58, $C76CE7)
MenuDrawChargeLevels:
    jsr.w MenuFindMemberWeapon
    ldx.w #$0000
    jsr.w MenuPutWeaponLevel
    rep #$20
if !JP == 0
    lda.w window_map
else
    lda.w window_map+1
endif
    sec
    sbc.w #ver($00B5,$0080)
    inc a
    and.w #$00FF
    sta.w menu_choice_count
    sta.w menu_count_rows
    ldx.w #ver($01BA,$01B4)
    lda.w #ver($2180,$2100)
.L1:
    sta.w menu_tilemap,x
    inc a
    inc a
    sta.w menu_tilemap+64,x
    pha
    txa
    clc
    adc.w #$0080
    tax
    pla
    inc a
    inc a
    dec.w menu_count_rows
    bne .L1
    rts

; @routine C7:6C92 MenuFindMemberWeapon
; WHAT IT DOES: Fetches which kind of weapon the character holds.
; HOW: A byte of the character's record.
; WAITS: no.
; Entry: nothing. Exit: nothing; the kind is at $7E:A175.
    %at($C76C92, $C76D21)
MenuFindMemberWeapon:
    lda.l bank0(menu_character)
    rep #$20
    xba
    and.w #$FF00
    asl a
    tax
    sep #$20
    lda.w actor_weapon_type,x
    sta.w menu_count_rows
    rts

; @routine C7:6CA7 MenuStoreActionGrid
; WHAT IT DOES: Stores the square and the charge with the character and has the character fight that way.
; HOW: Two tables turn the square into two numbers: one goes into the low bits of the character's byte at
; $7E:CC73, whose top bit is kept, the other to $CC7A. Then the actor's script is started anew.
; WAITS: no.
; Entry: nothing. Exit: Y as the script's start leaves it.
    %at($C76CA7, $C76D36)
MenuStoreActionGrid:
    lda.b #$00
    xba
    lda.w menu_member
    tay
    lda.w number_digits
    sta.w member_grid_square,y
    tax
    phx
    lda.l action_grid_ways,x
    sta.w menu_scratch
    lda.w member_fighting_ways,y
    and.b #$80
    ora.w menu_scratch
    sta.w member_fighting_ways,y
    plx
    lda.l action_grid_numbers,x
    sta.w action_grid_chosen,y
    lda.w menu_choice
    sta.w hero_charge_wanted,y
    rep #$20
    tya
    xba
    asl a
    clc
    adc.w #$E000
    tax
    tya
    sep #$20
    clc
    adc.b #$80
    jsl ActorDoorScriptStart
    rtl

; @routine C7:6CEB MenuMoveFigureToGrid
; WHAT IT DOES: On the action grid, puts the character's figure on the chosen square.
; HOW: The square's column and row times four, plus a margin. The third character stands one unit further
; left and down. On other screens nothing happens.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76CEB, $C76D7A)
MenuMoveFigureToGrid:
    lda.w menu_screen
    cmp.b #$04
    bne .L1
    lda.w number_digits
    pha
    and.b #$03
    asl a
    asl a
    clc
if !JP == 0
    adc.b #$06
else
    adc.b #$05
endif
    sta.w menu_sprite_y
    pla
    and.b #$FC
    clc
    adc.b #$06
    sta.w menu_sprite_x
    lda.w menu_member
    cmp.b #$02
    bne .L1
    dec.w menu_sprite_y
    inc.w menu_sprite_x
.L1:
    rts

; @routine C7:6D17 MenuDrawFigureBlock
; WHAT IT DOES: Makes the four sprites of one block of a figure, two by two.
; HOW: Upper left, upper right, lower left, lower right. The place is left at the last of them.
; WAITS: no.
; Entry: X, the tile list; Y, the place in the sprite list. Exit: both, moved on.
    %at($C76D17, $C76DA6)
MenuDrawFigureBlock:
    jsr.w MenuPutFigureSprite
    inc.w menu_sprite_y
    jsr.w MenuPutFigureSprite
    dec.w menu_sprite_y
    inc.w menu_sprite_x
    jsr.w MenuPutFigureSprite
    inc.w menu_sprite_y
    jsr.w MenuPutFigureSprite
    rts

; @routine C7:6D30 MenuPutFigureSprite
; WHAT IT DOES: Makes one sprite of a figure.
; HOW: Column and row times eight, then tile and attributes from the list in bank C7.
; WAITS: no.
; Entry: X, the tile list; Y, the place in the sprite list. Exit: both, moved on.
    %at($C76D30, $C76DBF)
MenuPutFigureSprite:
    lda.w menu_sprite_y
    asl a
    asl a
    asl a
    sta.w window_map,y
    iny
    lda.w menu_sprite_x
    asl a
    asl a
    asl a
    sta.w window_map,y
    iny
    lda.l window_data_bank,x
    sta.w window_map,y
    iny
    inx
    lda.l window_data_bank,x
    sta.w window_map,y
    iny
    inx
    rts

; @routine C7:6D57 MenuShowGridHelp
; WHAT IT DOES: Shows the line of help for choosing a square on the grid.
; HOW: Names the line's first tile to the shared routine; the Japanese version also its length.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76D57, $C76DE6)
MenuShowGridHelp:
    ldx.w #ver($2090,$000F)
if !JP
    stx.w menu_count_inner
    ldx.w #$2088
endif
    bra MenuShowHelpLine

; @routine C7:6D5C MenuShowChargeHelp
; WHAT IT DOES: Shows the line of help for choosing the charge level.
; HOW: Names the line's first tile to the shared routine; the Japanese version also its length.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C76D5C, $C76DF1)
MenuShowChargeHelp:
    ldx.w #ver($2108,$000E)
if !JP
    stx.w menu_count_inner
    ldx.w #$20C8
endif

; @routine C7:6D5F MenuShowHelpLine
; WHAT IT DOES: Lays one line of help text into the tile map and asks for the map to be sent.
; HOW: Two cells a letter, one over the other; the American line always has 29. An empty cell after the
; last one hides the end of a longer line.
; WAITS: no.
; Entry: the line's first tile. Exit: nothing.
    %at($C76D5F, $C76DFA)
MenuShowHelpLine:
    rep #$20
if !JP == 0
    lda.w #$001D
    sta.w menu_count_inner
endif
    phx
    ldx.w #ver($0042,$005A)
    pla
.L1:
    sta.w menu_tilemap,x
    inc a
    inc a
    sta.w menu_tilemap+64,x
    inx
    inx
    inc a
    inc a
    dec.w menu_count_inner
    bne .L1
    stz.w menu_tilemap,x
    stz.w menu_tilemap+64,x
    sep #$20
    lda.b #$02
    tsb.w menu_flags
    rtl
