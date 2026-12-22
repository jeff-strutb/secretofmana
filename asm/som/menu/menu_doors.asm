; The menu's doors: the set-up routines of the eleven screens, and what the menu code in bank C7 calls here.

; @routine C0:2A90 MenuOpenMagicSkill
; WHAT IT DOES: Sets up screen 8, the magic skill levels.
; HOW: A far call; the table can only hold routines of its own bank.
; WAITS: as the set-up does.
; Entry: nothing. Exit: Y as the set-up leaves it.
    %at($C02A90, $C02E2C)
MenuOpenMagicSkill:
    jsl MenuSetupMagicSkills
    rts

; @routine C0:2A95 MenuOpenWeaponSkill
; WHAT IT DOES: Sets up screen 9, the weapon skill levels.
; HOW: A far call.
; WAITS: as the set-up does.
; Entry: nothing. Exit: Y as the set-up leaves it.
    %at($C02A95, $C02E31)
MenuOpenWeaponSkill:
    jsl MenuSetupWeaponSkills
    rts

; @routine C0:2A9A MenuOpenStatus
; WHAT IT DOES: Sets up screen 7, a character's status.
; HOW: A far call.
; WAITS: as the set-up does.
; Entry: nothing. Exit: Y as the set-up leaves it.
    %at($C02A9A, $C02E36)
MenuOpenStatus:
    jsl MenuSetupStatus
    rts

; @routine C0:2A9F MenuOpenActionGrid
; WHAT IT DOES: Sets up screen 4, the grid that says how an ally fights.
; HOW: A far call.
; WAITS: as the set-up does.
; Entry: nothing. Exit: Y as the set-up leaves it.
    %at($C02A9F, $C02E3B)
MenuOpenActionGrid:
    jsl MenuSetupActionGrid
    rts

; @routine C0:2AA4 MenuOpenNameEntry
; WHAT IT DOES: Sets up screen 3, where a name is spelled.
; HOW: A far call.
; WAITS: as the set-up does.
; Entry: nothing. Exit: Y as the set-up leaves it.
    %at($C02AA4, $C02E40)
MenuOpenNameEntry:
    jsl NameEntryOpen
    rts

; @routine C0:2AA9 MenuOpenGameSelect
; WHAT IT DOES: Sets up screen 0, the choice between a new game and a saved one.
; HOW: A far call.
; WAITS: as the set-up does.
; Entry: nothing. Exit: Y as the set-up leaves it.
    %at($C02AA9, $C02E45)
MenuOpenGameSelect:
    jsl SaveOpenStartList
    rts

; @routine C0:2AAE MenuOpenLoadFile
; WHAT IT DOES: Sets up screen 2, the choice of a file to go on with.
; HOW: A far call.
; WAITS: as the set-up does.
; Entry: nothing. Exit: Y as the set-up leaves it.
    %at($C02AAE, $C02E4A)
MenuOpenLoadFile:
    jsl SaveOpenListAtStart
    rts

; @routine C0:2AB3 MenuOpenSaveFile
; WHAT IT DOES: Sets up screen 1, the choice of a file to save in.
; HOW: A far call.
; WAITS: as the set-up does.
; Entry: nothing. Exit: Y as the set-up leaves it.
    %at($C02AB3, $C02E4F)
MenuOpenSaveFile:
    jsl SaveOpenListInGame
    rts

; @routine C0:2AB8 MenuOpenSaveConfirm
; WHAT IT DOES: Sets up screen 10, which shows the chosen file before it is saved over.
; HOW: A far call.
; WAITS: as the set-up does.
; Entry: nothing. Exit: Y as the set-up leaves it.
    %at($C02AB8, $C02E54)
MenuOpenSaveConfirm:
    jsl SaveOpenSlot
    rts

; @routine C0:2ABD MenuOpenWindowEdit
; WHAT IT DOES: Sets up screen 5, where the windows' pattern and colors are chosen.
; HOW: A far call.
; WAITS: as the set-up does.
; Entry: nothing. Exit: Y as the set-up leaves it.
    %at($C02ABD, $C02E59)
MenuOpenWindowEdit:
    jsl MenuSetupWindowEdit
    rts

; @routine C0:2AC2 MenuOpenControllerEdit
; WHAT IT DOES: Sets up screen 6, where the buttons are assigned.
; HOW: A far call.
; WAITS: as the set-up does.
; Entry: nothing. Exit: Y as the set-up leaves it.
    %at($C02AC2, $C02E5E)
MenuOpenControllerEdit:
    jsl MenuSetupController
    rts

; @routine C0:2AC7 MenuFinishOpenFar
; WHAT IT DOES: Far door to MenuFinishOpen.
; HOW: A call.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02AC7, $C02E63)
MenuFinishOpenFar:
    jsr.w MenuFinishOpen
    rtl

; @routine C0:2ACB MenuDrawScreenFar
; WHAT IT DOES: Far door to MenuDrawScreen.
; HOW: A call.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02ACB, $C02E67)
MenuDrawScreenFar:
    jsr.w MenuDrawScreen
    rtl

; @routine C0:2ACF MenuSpritesHideAllFar
; WHAT IT DOES: Far door to MenuSpritesHideAll.
; HOW: A call.
; WAITS: no.
; Entry: nothing. Exit: Y, always 0.
    %at($C02ACF, $C02E6B)
MenuSpritesHideAllFar:
    jsr.w MenuSpritesHideAll
    rtl

; @routine C0:2AD3 MenuSendSpritesFar
; WHAT IT DOES: Far door to MenuSendSprites.
; HOW: A call.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02AD3, $C02E6F)
MenuSendSpritesFar:
    jsr.w MenuSendSprites
    rtl

; @routine C0:2AD7 MenuSendTileMapFar
; WHAT IT DOES: Far door to MenuSendTileMap.
; HOW: A call.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02AD7, $C02E73)
MenuSendTileMapFar:
    jsr.w MenuSendTileMap
    rtl

; @routine C0:2ADB TextMakeMenuLineFar
; WHAT IT DOES: Far door to the routine that turns the next line of text into tiles.
; HOW: The two versions draw their letters in ways of their own.
; WAITS: no.
; Entry: A's high byte, which the American text reader passes on. Exit: nothing.
    %at($C02ADB, $C02E77)
TextMakeMenuLineFar:
if !JP == 0
    jsr.w TextMakeMenuLineUs
else
    jsr.w TextMakeMenuLine
endif
    rtl

; @routine C0:2ADF TextSendMenuLineFar
; WHAT IT DOES: Far door to TextSendMenuLine.
; HOW: A call.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02ADF, $C02E7B)
TextSendMenuLineFar:
    jsr.w TextSendMenuLine
    rtl

; @routine C0:2AE3 MenuDrawWindowsAnew
; WHAT IT DOES: Draws the screen's windows and labels again from an empty tile map.
; HOW: Forgets the choices counted so far, since the windows register themselves again.
; WAITS: no.
; Entry: nothing. Exit: Y as the window list leaves it.
    %at($C02AE3, $C02E7F)
MenuDrawWindowsAnew:
    stz.w menu_choice_count
    jsr.w MenuDrawMap
    rtl

; @routine C0:2AEA MenuWaitBlankFar
; WHAT IT DOES: Far door to MenuWaitBlank.
; HOW: A call.
; WAITS: for the start of the next vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C02AEA, $C02E86)
MenuWaitBlankFar:
    jsr.w MenuWaitBlank
    rtl

; @routine C0:2AEE MenuSendVramFromBankFar
; WHAT IT DOES: Far door to MenuSendVramFromBank.
; HOW: A call.
; WAITS: no.
; Entry: the source's bank. Exit: nothing.
    %at($C02AEE, $C02E8A)
MenuSendVramFromBankFar:
    jsr.w MenuSendVramFromBank
    rtl

; @routine C0:2AF2 MenuSoundMoveFar
; WHAT IT DOES: Far door to the sound of the cursor moving.
; HOW: A call.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: Y as the sound routine leaves it.
    %at($C02AF2, $C02E8E)
MenuSoundMoveFar:
    jsr.w MenuSoundCursor
    rtl

; @routine C0:2AF6 WindowPieceSevenFar
; WHAT IT DOES: Far door to window picture 7, the small one of three by two tiles.
; HOW: A call.
; WAITS: no.
; Entry: where in bank C7 the piece's position is. Exit: the place after it.
    %at($C02AF6, $C02E92)
WindowPieceSevenFar:
    jsr.w WindowPieceSeven
    rtl

; @routine C0:2AFA MenuSendGaugeTilesFar
; WHAT IT DOES: Far door to MenuSendGaugeTiles.
; HOW: A call.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02AFA, $C02E96)
MenuSendGaugeTilesFar:
    jsr.w MenuSendGaugeTiles
    rtl

; @routine C0:2AFE TextWidenFrameTilesFar
; WHAT IT DOES: Far door to TextWidenFrameTiles.
; HOW: A call.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02AFE, $C02E9A)
TextWidenFrameTilesFar:
    jsr.w TextWidenFrameTiles
    rtl

; @routine C0:2B02 MenuSoundFar
; WHAT IT DOES: Far door to MenuSound.
; HOW: A call.
; WAITS: as the sound program's door does.
; Entry: the sound's number. Exit: nothing.
    %at($C02B02, $C02E9E)
MenuSoundFar:
    jsr.w MenuSound
    rtl
