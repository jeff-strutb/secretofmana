/* The menu's doors: the set-up routines of the eleven screens, and what the menu code in bank C7 calls here. */
#include "som.h"

/* The first eleven are the entries of the jump table for the screen that is being opened. */

/*
 * @routine C0:2A90 MenuOpenMagicSkill
 * WHAT IT DOES: Sets up screen 8, the magic skill levels.
 * HOW: A far call; the table can only hold routines of its own bank.
 * WAITS: as the set-up does.
 * Entry: nothing. Exit: Y as the set-up leaves it.
 */
u16 MenuOpenMagicSkill(void)
{
    return MenuSetupMagicSkills();
}

/*
 * @routine C0:2A95 MenuOpenWeaponSkill
 * WHAT IT DOES: Sets up screen 9, the weapon skill levels.
 * HOW: A far call.
 * WAITS: as the set-up does.
 * Entry: nothing. Exit: Y as the set-up leaves it.
 */
u16 MenuOpenWeaponSkill(void)
{
    return MenuSetupWeaponSkills();
}

/*
 * @routine C0:2A9A MenuOpenStatus
 * WHAT IT DOES: Sets up screen 7, a character's status.
 * HOW: A far call.
 * WAITS: as the set-up does.
 * Entry: nothing. Exit: Y as the set-up leaves it.
 */
u16 MenuOpenStatus(void)
{
    return MenuSetupStatus();
}

/*
 * @routine C0:2A9F MenuOpenActionGrid
 * WHAT IT DOES: Sets up screen 4, the grid that says how an ally fights.
 * HOW: A far call.
 * WAITS: as the set-up does.
 * Entry: nothing. Exit: Y as the set-up leaves it.
 */
u16 MenuOpenActionGrid(void)
{
    return MenuSetupActionGrid();
}

/*
 * @routine C0:2AA4 MenuOpenNameEntry
 * WHAT IT DOES: Sets up screen 3, where a name is spelled.
 * HOW: A far call.
 * WAITS: as the set-up does.
 * Entry: nothing. Exit: Y as the set-up leaves it.
 */
u16 MenuOpenNameEntry(void)
{
    return NameEntryOpen();
}

/*
 * @routine C0:2AA9 MenuOpenGameSelect
 * WHAT IT DOES: Sets up screen 0, the choice between a new game and a saved one.
 * HOW: A far call.
 * WAITS: as the set-up does.
 * Entry: nothing. Exit: Y as the set-up leaves it.
 */
u16 MenuOpenGameSelect(void)
{
    return SaveOpenStartList();
}

/*
 * @routine C0:2AAE MenuOpenLoadFile
 * WHAT IT DOES: Sets up screen 2, the choice of a file to go on with.
 * HOW: A far call.
 * WAITS: as the set-up does.
 * Entry: nothing. Exit: Y as the set-up leaves it.
 */
u16 MenuOpenLoadFile(void)
{
    return SaveOpenListAtStart();
}

/*
 * @routine C0:2AB3 MenuOpenSaveFile
 * WHAT IT DOES: Sets up screen 1, the choice of a file to save in.
 * HOW: A far call.
 * WAITS: as the set-up does.
 * Entry: nothing. Exit: Y as the set-up leaves it.
 */
u16 MenuOpenSaveFile(void)
{
    return SaveOpenListInGame();
}

/*
 * @routine C0:2AB8 MenuOpenSaveConfirm
 * WHAT IT DOES: Sets up screen 10, which shows the chosen file before it is saved over.
 * HOW: A far call.
 * WAITS: as the set-up does.
 * Entry: nothing. Exit: Y as the set-up leaves it.
 */
u16 MenuOpenSaveConfirm(void)
{
    return SaveOpenSlot();
}

/*
 * @routine C0:2ABD MenuOpenWindowEdit
 * WHAT IT DOES: Sets up screen 5, where the windows' pattern and colors are chosen.
 * HOW: A far call.
 * WAITS: as the set-up does.
 * Entry: nothing. Exit: Y as the set-up leaves it.
 */
u16 MenuOpenWindowEdit(void)
{
    return MenuSetupWindowEdit();
}

/*
 * @routine C0:2AC2 MenuOpenControllerEdit
 * WHAT IT DOES: Sets up screen 6, where the buttons are assigned.
 * HOW: A far call.
 * WAITS: as the set-up does.
 * Entry: nothing. Exit: Y as the set-up leaves it.
 */
u16 MenuOpenControllerEdit(void)
{
    return MenuSetupController();
}

/* From here on: far calls into this bank. */

/*
 * @routine C0:2AC7 MenuFinishOpenFar
 * WHAT IT DOES: Far door to MenuFinishOpen.
 * HOW: A call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFinishOpenFar(void)
{
    MenuFinishOpen();
}

/*
 * @routine C0:2ACB MenuDrawScreenFar
 * WHAT IT DOES: Far door to MenuDrawScreen.
 * HOW: A call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDrawScreenFar(void)
{
    MenuDrawScreen();
}

/*
 * @routine C0:2ACF MenuSpritesHideAllFar
 * WHAT IT DOES: Far door to MenuSpritesHideAll.
 * HOW: A call.
 * WAITS: no.
 * Entry: nothing. Exit: Y, always 0.
 */
u16 MenuSpritesHideAllFar(void)
{
    return MenuSpritesHideAll();
}

/*
 * @routine C0:2AD3 MenuSendSpritesFar
 * WHAT IT DOES: Far door to MenuSendSprites.
 * HOW: A call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendSpritesFar(void)
{
    MenuSendSprites();
}

/*
 * @routine C0:2AD7 MenuSendTileMapFar
 * WHAT IT DOES: Far door to MenuSendTileMap.
 * HOW: A call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendTileMapFar(void)
{
    MenuSendTileMap();
}

/*
 * @routine C0:2ADB TextMakeMenuLineFar
 * WHAT IT DOES: Far door to the routine that turns the next line of text into tiles.
 * HOW: The two versions draw their letters in ways of their own.
 * WAITS: no.
 * Entry: A's high byte, which the American text reader passes on. Exit: nothing.
 */
void TextMakeMenuLineFar(u16 a)
{
#if JP
    (void)a;
    TextMakeMenuLine();
#else
    TextMakeMenuLineUs(a);
#endif
}

/*
 * @routine C0:2ADF TextSendMenuLineFar
 * WHAT IT DOES: Far door to TextSendMenuLine.
 * HOW: A call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextSendMenuLineFar(void)
{
    (void)TextSendMenuLine();
}

/*
 * @routine C0:2AE3 MenuDrawWindowsAnew
 * WHAT IT DOES: Draws the screen's windows and labels again from an empty tile map.
 * HOW: Forgets the choices counted so far, since the windows register themselves again.
 * WAITS: no.
 * Entry: nothing. Exit: Y as the window list leaves it.
 */
u16 MenuDrawWindowsAnew(void)
{
    wr8(menu_choice_count, 0);
    return MenuDrawMap();
}

/*
 * @routine C0:2AEA MenuWaitBlankFar
 * WHAT IT DOES: Far door to MenuWaitBlank.
 * HOW: A call.
 * WAITS: for the start of the next vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuWaitBlankFar(void)
{
    MenuWaitBlank();
}

/*
 * @routine C0:2AEE MenuSendVramFromBankFar
 * WHAT IT DOES: Far door to MenuSendVramFromBank.
 * HOW: A call.
 * WAITS: no.
 * Entry: the source's bank. Exit: nothing.
 */
void MenuSendVramFromBankFar(u8 bank)
{
    (void)MenuSendVramFromBank(bank);
}

/*
 * @routine C0:2AF2 MenuSoundMoveFar
 * WHAT IT DOES: Far door to the sound of the cursor moving.
 * HOW: A call.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: Y as the sound routine leaves it.
 */
u16 MenuSoundMoveFar(void)
{
    return MenuSoundCursor();
}

/*
 * @routine C0:2AF6 WindowPieceSevenFar
 * WHAT IT DOES: Far door to window picture 7, the small one of three by two tiles.
 * HOW: A call.
 * WAITS: no.
 * Entry: where in bank C7 the piece's position is. Exit: the place after it.
 */
u16 WindowPieceSevenFar(u16 list)
{
    return WindowPieceSeven(list);
}

/*
 * @routine C0:2AFA MenuSendGaugeTilesFar
 * WHAT IT DOES: Far door to MenuSendGaugeTiles.
 * HOW: A call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendGaugeTilesFar(void)
{
    MenuSendGaugeTiles();
}

/*
 * @routine C0:2AFE TextWidenFrameTilesFar
 * WHAT IT DOES: Far door to TextWidenFrameTiles.
 * HOW: A call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextWidenFrameTilesFar(void)
{
    TextWidenFrameTiles();
}

/*
 * @routine C0:2B02 MenuSoundFar
 * WHAT IT DOES: Far door to MenuSound.
 * HOW: A call.
 * WAITS: as the sound program's door does.
 * Entry: the sound's number. Exit: nothing.
 */
void MenuSoundFar(u8 number)
{
    (void)MenuSound(number);
}
