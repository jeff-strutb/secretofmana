/* Doors to the ring menus from other banks, and what goes with them: the start
   of a game, the colors put away and brought back, a weapon's name number. */
#include "som.h"

/*
 * @routine C0:6400 RingStartGameDoor
 * WHAT IT DOES: Door to the routine that sets the ring menus up for a new game.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingStartGameDoor(void)
{
    RingStartGame();
}

/*
 * @routine C0:6403 RingOpenDoor
 * WHAT IT DOES: Door to the ring menu of a character.
 * HOW: A jump.
 * WAITS: as the menu does.
 * Entry: a number noted at $1820, and the records of the character and of the
 * one whose pad opens the menu. Exit: nothing.
 */
void RingOpenDoor(u16 number, u16 owner, u16 opener)
{
    RingOpenMember(number, owner, opener);
}

/*
 * @routine C0:6409 RingLoadIconsDoor
 * WHAT IT DOES: Door to the routine that loads the icons of a ring.
 * HOW: A jump.
 * WAITS: no.
 * Entry: where in video memory the icons go. Exit: nothing.
 */
void RingLoadIconsDoor(u16 video_address)
{
    RingLoadIcons(video_address);
}

/*
 * @routine C0:6411 RingShopBuyDoor
 * WHAT IT DOES: Door to the ring menu of a shop that sells.
 * HOW: A jump.
 * WAITS: as the menu does.
 * Entry: a number noted at $1820, a word kept at $183E and the shop's number.
 * Exit: nothing.
 */
void RingShopBuyDoor(u16 number, u16 word, u16 shop)
{
    RingShopBuy(number, word, shop);
}

/*
 * @routine C0:6414 RingShopSellDoor
 * WHAT IT DOES: Door to the ring menu of a shop that buys.
 * HOW: A jump.
 * WAITS: as the menu does.
 * Entry: a number noted at $1820, a word kept at $183E and the shop's number.
 * Exit: nothing.
 */
void RingShopSellDoor(u16 number, u16 word, u16 shop)
{
    RingShopSell(number, word, shop);
}

/*
 * @routine C0:6417 RingForgeDoor
 * WHAT IT DOES: Door to the ring menu of the smith who tempers weapons.
 * HOW: A jump.
 * WAITS: as the menu does.
 * Entry: a number noted at $1820, a word kept at $183E and the shop's number.
 * Exit: nothing.
 */
void RingForgeDoor(u16 number, u16 word, u16 shop)
{
    RingForge(number, word, shop);
}

/*
 * @routine C0:641A RingScreenPutAwayDoor
 * WHAT IT DOES: Door to the routine that saves the screen's colors.
 * HOW: A jump.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void RingScreenPutAwayDoor(void)
{
    RingScreenPutAway();
}

/*
 * @routine C0:641D RingScreenBringBackDoor
 * WHAT IT DOES: Door to the routine that brings the screen's colors back.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingScreenBringBackDoor(void)
{
    RingScreenBringBack();
}

/*
 * @routine C0:6426 RingWeaponNumberDoor
 * WHAT IT DOES: Door to the routine that works out the number of a weapon.
 * HOW: A jump.
 * WAITS: no.
 * Entry: the kind of weapon. Exit: the number.
 */
u16 RingWeaponNumberDoor(u8 kind)
{
    return RingWeaponNumber(kind);
}

/*
 * @routine C0:6429 RingLoadIcons
 * WHAT IT DOES: Loads the twelve icons listed at $18C0 and their colors.
 * HOW: A far call into bank D0.
 * WAITS: no.
 * Entry: where in video memory the icons go. Exit: nothing.
 */
void RingLoadIcons(u16 video_address)
{
    RingLoadTwelveIcons(video_address);
}

/*
 * @routine C0:642E RingLoadColors
 * WHAT IT DOES: Calls the routine of bank D0 that fetches a set of colors.
 * HOW: A far call. Nothing found calls this door.
 * WAITS: no.
 * Entry: what the routine takes. Exit: nothing.
 */
void RingLoadColors(u16 a, u16 x, u16 y)
{
    RingUnpackTile(a, x, y);
}

/*
 * @routine C0:6433 RingStartGame
 * WHAT IT DOES: Sets the ring menus up for a new game.
 * HOW: Stops the turning, clears the 16 bytes that remember where each menu was
 * left, and gives each of the three characters ring 3 to begin with.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingStartGame(void)
{
    enum { REMEMBERED = 16, FIRST_RING = 3 };

    RingSetBanks();
    wr8(ring_turn, 0);
    wr8(ring_turning, 0);
    for (u16 i = 0; i < REMEMBERED; i++) {
        wr8(ring_remembered + i, 0);
    }
    wr8(ring_remembered, FIRST_RING);
    wr8(ring_remembered + 1, FIRST_RING);
    wr8(ring_remembered + 2, FIRST_RING);
    RingFarReturn();
}

/*
 * @routine C0:645C RingFarReturn
 * WHAT IT DOES: The common way out of the menus' far routines.
 * HOW: The original pulls the direct page, the data bank and the flags saved at
 * the start. Nothing of that is left in the C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingFarReturn(void)
{
}

/*
 * @routine C0:6460 RingScreenPutAway
 * WHAT IT DOES: Saves the screen's colors for a menu and waits a frame.
 * HOW: Sets bit 0 of $1803, then a call into bank D0.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void RingScreenPutAway(void)
{
    RingSetBanks();
    set8(ring_pick_flags, 1);
    (void)RingDarkenScreen();
    RingFarReturn();
}

/*
 * @routine C0:6474 RingScreenBringBack
 * WHAT IT DOES: Brings back the screen's colors that were saved for a menu.
 * HOW: A call into bank D0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingScreenBringBack(void)
{
    RingSetBanks();
    (void)RingLightenScreen();
    RingFarReturn();
}

/*
 * @routine C0:6481 RingWeaponNumber
 * WHAT IT DOES: The number of the weapon the party has of a kind.
 * HOW: Sets the menu to ring 3, for which the routine called turns a weapon's
 * form into nine times the kind and the form.
 * WAITS: no.
 * Entry: the kind of weapon. Exit: the number.
 */
u16 RingWeaponNumber(u8 kind)
{
    enum { WEAPONS = 0x54 };

    RingSetBanks();
    wr8(ring_kind, 3);
    u8 place = (u8)(kind + WEAPONS);
    return RingThingNumber(rd8(names_and_pack + place), place);
}

/*
 * @routine C0:64A4 RingSetBanks
 * WHAT IT DOES: Gets the processor ready for the menus' code.
 * HOW: Sets the direct page and the data bank to 0. The C names its places in
 * full, so nothing is left to do.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingSetBanks(void)
{
}
