/* menu_sprites.c: the menus' sprites: hiding them all, and the action grid's blinking cursors. */
#include "menu/menu_sprites.h"

#include "data/data.h"
#include "menu/menu_screens.h"
#include "system/state.h"
#include "video/video.h"

enum { PRIORITY = 0x3000 };             /* of a sprite's look: before the windows, or behind them */
enum { BLINK_FRAMES = 10 };

static u8 blink_wait;                   /* frames until the cursor changes */

typedef struct SpriteRange { int first, count; } SpriteRange;

/*
 * @routine C0:1F18 MenuCursorSprites
 * WHAT IT DOES: Says which sprites are the cursor that blinks now.
 * HOW: A table of pairs, a byte's offset in the list, four bytes a sprite, and a number: one pair for each character's
 * figure on the grid, the fourth for the frame round the charge.
 */
static SpriteRange cursor_range(void)
{
    enum { CHARGE_FRAME = 3 };
    int which = g.menu_charge_chosen ? CHARGE_FRAME : g.menu_character;
    const u8 *pair = &data.cursor_sprites[which * 2];

    return (SpriteRange){ pair[0] / 4, pair[1] };
}

/*
 * @routine C0:1ED1 MenuCursorBlink
 * WHAT IT DOES: Makes the cursor of the action grid screen blink, a change every ten frames.
 * HOW: Its sprites go behind the windows and come back in front.
 */
void MenuCursorBlink(void)
{
    if (g.menu_screen != MENU_SCREEN_ACTION_GRID)
        return;
    blink_wait--;
    if (blink_wait != 0)
        return;

    SpriteRange cursor = cursor_range();
    for (int i = 0; i < cursor.count; i++)
        g.menu_sprites[cursor.first + i].look ^= PRIORITY;
    blink_wait = BLINK_FRAMES;
    g.menu_sprites_changed = true;
}

/*
 * @routine C0:1EFD MenuCursorShow
 * WHAT IT DOES: Leaves the blinking cursor in front, before another one takes over.
 */
void MenuCursorShow(void)
{
    SpriteRange cursor = cursor_range();

    for (int i = 0; i < cursor.count; i++)
        g.menu_sprites[cursor.first + i].look |= PRIORITY;
    g.menu_sprites_changed = true;
}

/* The end of MenuSetupActionGrid: the first ten frames begin. */
void MenuCursorRestart(void)
{
    blink_wait = BLINK_FRAMES;
}

/*
 * @routine C0:1F36 MenuSpritesHideAll
 * @routine C0:2ACF MenuSpritesHideAllFar
 * WHAT IT DOES: Empties the menu's list of sprites: all of them out of the picture.
 */
void MenuSpritesHideAll(void)
{
    enum { OUT_OF_SIGHT = 0xF8 };

    for (int i = 0; i < SPRITES; i++)
        g.menu_sprites[i] = (Sprite){ .x = OUT_OF_SIGHT, .y = OUT_OF_SIGHT };
}
