/* The menu's sprites: hiding them all, and the action grid's blinking cursors. */
#include "som.h"

enum {
    SEND_SPRITES = 0x04,        /* menu flag: the sprite list has changed */
    CHARGE_CHOICE = 0x20,       /* menu state: the charge gauge is being set, not the grid */
    ACTION_GRID = 4,            /* the screen's number */
    PRIORITY = 0x30             /* of a sprite's attributes */
};

/*
 * @routine C0:1ED1 MenuCursorBlink
 * WHAT IT DOES: Makes the cursor of the action grid screen blink, a change every ten frames.
 * HOW: Turns both priority bits of its sprites over, so that they go behind the
 * windows and come back in front.
 * WAITS: no.
 * Entry: Y of the main loop. Exit: the same, or 0 when the cursor changed.
 */
u16 MenuCursorBlink(u16 kept)
{
    if (rd8(menu_screen) != ACTION_GRID || dec8(cursor_blink_wait) != 0) {
        return kept;
    }
    struct r_x16_y16 range = MenuCursorSprites(0);
    u16 sprite = range.x, count = range.y;
    do {
        u8 attributes = rd8(window_map + 3 + sprite);
        wr8(window_map + 3 + sprite, attributes ^ PRIORITY);
        sprite = (u16)(sprite + 4);
        count--;
    } while (count != 0);
    wr8(cursor_blink_wait, 10);
    set8(menu_flags, SEND_SPRITES);
    return 0;
}

/*
 * @routine C0:1EFD MenuCursorShow
 * WHAT IT DOES: Leaves the blinking cursor in front, before another one takes over.
 * HOW: Sets both priority bits of its sprites.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MenuCursorShow(void)
{
    struct r_x16_y16 range = MenuCursorSprites(0);
    u16 sprite = range.x, count = range.y;
    do {
        set8(window_map + 3 + sprite, PRIORITY);
        sprite = (u16)(sprite + 4);
        count--;
    } while (count != 0);
    set8(menu_flags, SEND_SPRITES);
    return 0;
}

/*
 * @routine C0:1F18 MenuCursorSprites
 * WHAT IT DOES: Says which sprites are the cursor that blinks now.
 * HOW: A table of pairs, first byte and number: one pair for each character's
 * grid cursor, the fourth for the charge gauge.
 * WAITS: no.
 * Entry: a high byte for both results; the callers give 0.
 * Exit: X the offset of the first in the sprite list, Y how many.
 */
struct r_x16_y16 MenuCursorSprites(u16 high)
{
    u8 which = (rd8(menu_state) & CHARGE_CHOICE) ? 3 : rd8(menu_character);
    u16 pair = W(HI(high), (u8)(which << 1));
    u8 first = rd8(cursor_sprites + pair);
    u8 count = rd8(cursor_sprites + 1 + pair);
    return (struct r_x16_y16){ W(HI(high), first), W(HI(high), count) };
}

/*
 * @routine C0:1F36 MenuSpritesHideAll
 * WHAT IT DOES: Empties the menu's sprite list.
 * HOW: Puts all 128 below the screen at $F8,$F8 with tile and attributes 0, and
 * clears the 32 bytes of their high bits.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MenuSpritesHideAll(void)
{
    u16 at = 0;
    for (u16 n = 128; n != 0; n--) {
        wr16(window_map + at, 0xF8F8);
        at += 2;
        wr16(window_map + at, 0);
        at += 2;
    }
    for (u16 n = 32; n != 0; n--) {
        wr8(window_map + at, 0);
        at++;
    }
    return 0;
}
