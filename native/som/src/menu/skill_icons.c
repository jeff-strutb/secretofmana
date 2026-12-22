/* skill_icons.c: the icons on the weapon and magic skill screens. */
#include "menu/skill_screens.h"

#include "menu/menu_transfer.h"
#include "menu/ring_list.h"
#include "menu/ring_look.h"
#include "system/state.h"

enum { FIRST_TILE = 48, ICONS_MOST = 12, ICON_PLACES = 8, LEFT_EMPTY = -1 };

/*
 * @routine C7:70D9 MenuPutIconSprite
 * @routine C7:70BA MenuNextIconPlace
 * WHAT IT DOES: Makes the sprite for an icon: `number` is its place in the row of pictures, `place` that on the screen, in
 * two columns.
 */
static void put_icon(Sprite *sprite, int number, int place)
{
    enum { LEFT_COLUMN = 8, RIGHT_COLUMN = 0x88, FIRST_LINE = 32, LINES_APART = 32 };
    enum { IN_FRONT = 0x3000, FIRST_PALETTE = 4, ICONS_PER_PALETTE = 3 };
    int palette = FIRST_PALETTE + number / ICONS_PER_PALETTE;

    sprite->x = place % 2 == 0 ? LEFT_COLUMN : RIGHT_COLUMN;
    sprite->y = (s16)(FIRST_LINE + place / 2 * LINES_APART);
    sprite->look = (u16)(IN_FRONT | palette << 9 | (FIRST_TILE + number * 2));
}

/*
 * @routine C7:7040 MenuStartIcons
 * @routine C7:702F MenuSendIcons
 * WHAT IT DOES: Loads the pictures for the eight places, some of them LEFT_EMPTY, and shows them; the first `large` sprites
 * become large.
 */
static void show_icons(const int icons[ICON_PLACES], int large)
{
    u8 list[ICONS_MOST];
    int shown = 0;

    for (int i = 0; i < large; i++)
        g.menu_sprites[i].large = true;
    for (int place = 0; place < ICON_PLACES; place++) {
        if (icons[place] == LEFT_EMPTY)
            continue;
        put_icon(&g.menu_sprites[shown], shown, place);
        list[shown] = (u8)icons[place];
        shown++;
    }
    while (shown < ICONS_MOST)
        list[shown++] = NO_RING_ICON;
    RingLoadTwelveIcons(list, FIRST_TILE);
    MenuSendSprites();
}

/*
 * @routine C7:7001 MenuLoadMagicIcons
 * @routine C7:7092 MenuPickMagicIcons
 * WHAT IT DOES: Shows the icons of the elements the character has a spell of. An eighth one would stay small.
 */
void MenuLoadMagicIcons(void)
{
    enum { LARGE_ONES = 7 };
    int icons[ICON_PLACES];

    for (int element = 0; element < ICON_PLACES; element++)
        icons[element] = MenuGetSpellsKnown(element) != 0 ? element : LEFT_EMPTY;
    show_icons(icons, LARGE_ONES);
}

/*
 * @routine C7:7019 MenuLoadWeaponIcons
 * @routine C7:7067 MenuPickWeaponIcons
 * WHAT IT DOES: Shows the icons of the weapons the party has, as they are now; they stand behind those of the elements.
 */
void MenuLoadWeaponIcons(void)
{
    int icons[ICON_PLACES];

    for (int kind = 0; kind < ICON_PLACES; kind++)
        icons[kind] = MenuWeaponIsOwned(kind) ? SPIRITS + RingWeaponNumber(kind) : LEFT_EMPTY;
    show_icons(icons, ICON_PLACES);
}
