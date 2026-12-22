; The icons on the weapon and magic skill screens.

; @routine C7:7001 MenuLoadMagicIcons
; WHAT IT DOES: Shows the icons of the elements the character can use.
; HOW: The high bits of the sprite list make seven of the first eight sprites large. Then the icons are
; chosen, loaded and the sprites sent.
; WAITS: as the loading does.
; Entry: nothing. Exit: nothing.
    %at($C77001, $C77096)
MenuLoadMagicIcons:
    jsr.w MenuStartIcons
    lda.b #$AA
    sta.w window_map+512
    lda.b #$2A
    sta.w window_map+513
    jsr.w MenuPickMagicIcons
    jsr.w MenuSendIcons
    jsl MenuSendSpritesFar
    rts

; @routine C7:7019 MenuLoadWeaponIcons
; WHAT IT DOES: Shows the icons of the weapons the party has.
; HOW: The high bits of the sprite list make the first eight sprites large. Then the icons are chosen,
; loaded and the sprites sent.
; WAITS: as the loading does.
; Entry: nothing. Exit: nothing.
    %at($C77019, $C770AE)
MenuLoadWeaponIcons:
    jsr.w MenuStartIcons
    lda.b #$AA
    sta.w window_map+512
    sta.w window_map+513
    jsr.w MenuPickWeaponIcons
    jsr.w MenuSendIcons
    jsl MenuSendSpritesFar
    rts

; @routine C7:702F MenuSendIcons
; WHAT IT DOES: Loads the icons on the list into video memory.
; HOW: Ends the list with $FF and hands over to the ring menu's loader, with $4300 as the place.
; WAITS: as the loader does.
; Entry: the end of the list, a place in bank 0, at $7E:A178. Exit: nothing.
    %at($C7702F, $C770C4)
MenuSendIcons:
    lda.b #$FF
    ldx.w menu_work_word
    sta.l bank0(at_pointer),x
    ldx.w #$4300
    jsl RingLoadIconsDoor
    rts

; @routine C7:7040 MenuStartIcons
; WHAT IT DOES: Makes ready for a new set of icons.
; HOW: First place, no icon and no sprite yet, first tile and attributes $3030, and the start of the
; loader's list, whose address is a word at C0:640C.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C77040, $C770D5)
MenuStartIcons:
    lda.b #$04
    sta.w menu_sprite_x
    lda.b #$01
    sta.w menu_sprite_y
    lda.b #$00
    sta.w skill_icon_sprite
    stz.w skill_icon_place
    stz.w skill_icons_shown
    rep #$20
    lda.l icon_list_address
    sta.w menu_work_word
    sep #$20
    ldx.w #$3030
    stx.w menu_next_tile
    rts

; @routine C7:7067 MenuPickWeaponIcons
; WHAT IT DOES: Puts the icon of every weapon the party has on the list, with its sprite.
; HOW: The icon goes by the number of the weapon as it is now, after the eight elements' icons. A kind
; that is missing leaves its place empty.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C77067, $C770FC)
MenuPickWeaponIcons:
    ldx.w #$0008
    ldy.w #$0000
.L1:
    lda.w weapon_kinds_owned,y
    inc a
    beq .L2
    jsl RingWeaponNumberDoor
    clc
    adc.b #$08
    phx
    ldx.w menu_work_word
    sta.l bank0(at_pointer),x
    inx
    stx.w menu_work_word
    jsr.w MenuPutIconSprite
    plx
.L2:
    jsr.w MenuNextIconPlace
    iny
    dex
    bne .L1
    rts

; @routine C7:7092 MenuPickMagicIcons
; WHAT IT DOES: Puts the icon of every element the character has a spell of on the list, with its sprite.
; HOW: The icons 0 to 7 are the elements'. One without a spell leaves its place empty.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C77092, $C77127)
MenuPickMagicIcons:
    stz.w menu_count_rows
    ldy.w #$0008
.L1:
    jsr.w MenuGetSpellsKnown
    and.b #$3F
    beq .L2
    lda.w menu_count_rows
    ldx.w menu_work_word
    sta.l bank0(at_pointer),x
    inx
    stx.w menu_work_word
    jsr.w MenuPutIconSprite
.L2:
    jsr.w MenuNextIconPlace
    inc.w menu_count_rows
    dey
    bne .L1
    rts

; @routine C7:70BA MenuNextIconPlace
; WHAT IT DOES: Moves on to the place of the next icon.
; HOW: Two columns, left and right in turns; after the right one it goes four rows down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C770BA, $C7714F)
MenuNextIconPlace:
    lda.b #$11
    sta.w menu_sprite_y
    lda.w skill_icon_place
    bit.b #$01
    beq .L1
    lda.b #$01
    sta.w menu_sprite_y
    lda.w menu_sprite_x
    inc a
    inc a
    inc a
    inc a
    sta.w menu_sprite_x
.L1:
    inc.w skill_icon_place
    rts

; @routine C7:70D9 MenuPutIconSprite
; WHAT IT DOES: Makes the sprite for an icon at the present place.
; HOW: Column and row times 8. Three icons share a palette, so the hardware divides the icon's number by
; three; palette, tile and attributes make one word. The next icon's tile is two on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C770D9, $C7716E)
MenuPutIconSprite:
    lda.w skill_icons_shown
    sta.l WRDIVL
    lda.b #$00
    sta.l WRDIVH
    xba
    lda.b #$03
    sta.l WRDIVB
    lda.w skill_icon_sprite
    asl a
    asl a
    tax
    lda.w menu_sprite_y
    asl a
    asl a
    asl a
    sta.w window_map,x
    inx
    lda.w menu_sprite_x
    asl a
    asl a
    asl a
    sta.w window_map,x
    inx
    rep #$20
    lda.l RDDIVL
    xba
    asl a
    adc.w #$0800
    ora.w menu_next_tile
    sta.w window_map,x
    inc.w menu_next_tile
    inc.w menu_next_tile
    inx
    inx
    sep #$20
    inc.w skill_icons_shown
    inc.w skill_icon_sprite
    rts
