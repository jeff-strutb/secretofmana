/* The icons on the weapon and magic skill screens. */
#include "som.h"

enum { SKILLS = 8, NOT_OWNED = 0xFF, SPELL_BITS = 0x3F, WEAPON_ICONS = 8 };
enum { LEFT_COLUMN = 1, RIGHT_COLUMN = 0x11, FIRST_LINE = 4, LINES_APART = 4 };

/* One more icon number onto the list the loader reads. The list lies in the first 8 KB of work RAM and is
   written through bank 0. */
static void add_icon(u8 icon)
{
    u16 end = rd16(menu_work_word);
    wr8(AT(0, end), icon);
    wr16(menu_work_word, (u16)(end + 1));
}

/*
 * @routine C7:7001 MenuLoadMagicIcons
 * WHAT IT DOES: Shows the icons of the elements the character can use.
 * HOW: The high bits of the sprite list make seven of the first eight sprites large. Then the icons are
 * chosen, loaded and the sprites sent.
 * WAITS: as the loading does.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadMagicIcons(void)
{
    MenuStartIcons();
    wr8(window_map + 512, 0xAA);
    wr8(window_map + 513, 0x2A);
    MenuPickMagicIcons();
    MenuSendIcons();
    MenuSendSpritesFar();
}

/*
 * @routine C7:7019 MenuLoadWeaponIcons
 * WHAT IT DOES: Shows the icons of the weapons the party has.
 * HOW: The high bits of the sprite list make the first eight sprites large. Then the icons are chosen,
 * loaded and the sprites sent.
 * WAITS: as the loading does.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadWeaponIcons(void)
{
    MenuStartIcons();
    wr8(window_map + 512, 0xAA);
    wr8(window_map + 513, 0xAA);
    MenuPickWeaponIcons();
    MenuSendIcons();
    MenuSendSpritesFar();
}

/*
 * @routine C7:702F MenuSendIcons
 * WHAT IT DOES: Loads the icons on the list into video memory.
 * HOW: Ends the list with $FF and hands over to the ring menu's loader, with $4300 as the place.
 * WAITS: as the loader does.
 * Entry: the end of the list, a place in bank 0, at $7E:A178. Exit: nothing.
 */
void MenuSendIcons(void)
{
    wr8(AT(0, rd16(menu_work_word)), 0xFF);
    RingLoadIconsDoor(0x4300);
}

/*
 * @routine C7:7040 MenuStartIcons
 * WHAT IT DOES: Makes ready for a new set of icons.
 * HOW: First place, no icon and no sprite yet, first tile and attributes $3030, and the start of the
 * loader's list, whose address is a word at C0:640C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStartIcons(void)
{
    wr8(menu_sprite_x, FIRST_LINE);
    wr8(menu_sprite_y, LEFT_COLUMN);
    wr8(skill_icon_sprite, 0);
    wr8(skill_icon_place, 0);
    wr8(skill_icons_shown, 0);
    wr16(menu_work_word, rd16(icon_list_address));
    wr16(menu_next_tile, 0x3030);
}

/*
 * @routine C7:7067 MenuPickWeaponIcons
 * WHAT IT DOES: Puts the icon of every weapon the party has on the list, with its sprite.
 * HOW: The icon goes by the number of the weapon as it is now, after the eight elements' icons. A kind
 * that is missing leaves its place empty.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPickWeaponIcons(void)
{
    for (u16 kind = 0; kind < SKILLS; kind++) {
        if (rd8(weapon_kinds_owned + kind) != NOT_OWNED) {
            add_icon((u8)(RingWeaponNumberDoor((u8)kind) + WEAPON_ICONS));
            MenuPutIconSprite();
        }
        MenuNextIconPlace();
    }
}

/*
 * @routine C7:7092 MenuPickMagicIcons
 * WHAT IT DOES: Puts the icon of every element the character has a spell of on the list, with its sprite.
 * HOW: The icons 0 to 7 are the elements'. One without a spell leaves its place empty.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPickMagicIcons(void)
{
    wr8(menu_count_rows, 0);
    for (int n = 0; n < SKILLS; n++) {
        if (MenuGetSpellsKnown() & SPELL_BITS) {
            add_icon(rd8(menu_count_rows));
            MenuPutIconSprite();
        }
        MenuNextIconPlace();
        inc8(menu_count_rows);
    }
}

/*
 * @routine C7:70BA MenuNextIconPlace
 * WHAT IT DOES: Moves on to the place of the next icon.
 * HOW: Two columns, left and right in turns; after the right one it goes four rows down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuNextIconPlace(void)
{
    wr8(menu_sprite_y, RIGHT_COLUMN);
    if (rd8(skill_icon_place) & 1) {
        wr8(menu_sprite_y, LEFT_COLUMN);
        wr8(menu_sprite_x, (u8)(rd8(menu_sprite_x) + LINES_APART));
    }
    inc8(skill_icon_place);
}

/*
 * @routine C7:70D9 MenuPutIconSprite
 * WHAT IT DOES: Makes the sprite for an icon at the present place.
 * HOW: Column and row times 8. Three icons share a palette, so the hardware divides the icon's number by
 * three; palette, tile and attributes make one word. The next icon's tile is two on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPutIconSprite(void)
{
    enum { ICONS_PER_PALETTE = 3, FIRST_PALETTE = 0x0800 };

    wr8(WRDIVL, rd8(skill_icons_shown));
    wr8(WRDIVH, 0);
    wr8(WRDIVB, ICONS_PER_PALETTE);
    u16 sprite = (u8)(rd8(skill_icon_sprite) << 2);
    wr8(window_map + sprite, (u8)(rd8(menu_sprite_y) << 3));
    sprite++;
    wr8(window_map + sprite, (u8)(rd8(menu_sprite_x) << 3));
    sprite++;
    u16 palette = rd16(RDDIVL);                 /* 85 at the most: nothing is lost below */
    u16 attributes = (u16)((palette << 9) + FIRST_PALETTE);
    wr16(window_map + sprite, attributes | rd16(menu_next_tile));
    inc16(menu_next_tile);
    inc16(menu_next_tile);
    inc8(skill_icons_shown);
    inc8(skill_icon_sprite);
}
