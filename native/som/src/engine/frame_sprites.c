/* The sprites of a frame: beginning them and hiding what is left over. */
#include "engine/frame_sprites.h"

#include "sprite/effect_wanderers.h"
#include "system/state.h"

enum { ASIDE = 255, WHOLE_WIDTH = 256 };

static void hide(int number)
{
    g.sprites[number].x = ASIDE;
    g.sprites[number].y = SPRITE_OFF;
}

/* With all 128 sprites in use the original hid one more behind them, and hit what it kept of the first eight beside their
   places: the first four become large and go a screen's width to the left, so do the eighth, the fifth and the sixth
   become small and stand on the screen, the seventh large. A player sees it as a flicker in a very full picture. */
static void spoil_first_eight(void)
{
    static const struct { bool aside, large; } marks[8] = {
        { true, true }, { true, true }, { true, true }, { true, true }, { false, false }, { false, false }, { false, true }, { true, true }
    };

    if (view.x != 0)
        return;                         /* a screen's width to the left can be in sight */
    for (int i = 0; i < COUNT(marks); i++) {
        g.sprites[i].x = (s16)((u8)g.sprites[i].x - (marks[i].aside ? WHOLE_WIDTH : 0));
        g.sprites[i].large = marks[i].large;
    }
}

/*
 * @routine C0:BCAB SpriteHideLeftOver
 * WHAT IT DOES: Hides the sprites that the frame before used and this one does not, and one more behind them.
 */
void SpriteHideLeftOver(void)
{
    enum { LAST = SPRITES - 1 };
    int at = g.sprite_next;

    do {
        if (at >= g.sprites_before)
            break;
        hide(at++);
    } while (at < LAST);
    if (at < SPRITES)
        hide(at);
    else
        spoil_first_eight();
    g.sprites_before = g.sprite_next;
}

/*
 * @routine C0:BCCC SpriteBeginFrame
 * WHAT IT DOES: Begins the sprites of a new frame.
 * HOW: All become small, and what stood partly beyond the left edge stands on the screen, until each is set again. While event
 * flag $F7 is not 0 the wanderers come first.
 */
void SpriteBeginFrame(void)
{
    enum { FLAG_WANDERERS = 0xF7 };

    g.sprite_next = 0;
    for (int i = 0; i < SPRITES; i++) {
        if (view.x == 0)
            g.sprites[i].x = (u8)g.sprites[i].x;
        g.sprites[i].large = false;
        if (g.sprites[i].from != SPRITE_EFFECT)
            g.sprites[i].from = SPRITE_COMMON;
    }
    if (g.event_flags[FLAG_WANDERERS] != 0)
        EffectWanderersUpdate();
}
