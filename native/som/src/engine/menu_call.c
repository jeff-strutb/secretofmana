/* menu_call.c: from the field into the ring menu and back: palettes and sprite colours kept meanwhile. */
#include "engine/menu_call.h"

#include "engine/screen_colours.h"
#include "menu/ring_menu.h"

/*
 * @routine C1:CB38 MenuOpenRing
 * WHAT IT DOES: Opens the ring menu from the field and carries out what was chosen there. A movement of all colours stands
 * still meanwhile, and the menu shows the plain ones.
 */
Progress MenuOpenRing(Actor *opener, Actor *owner)
{
    enum { BEGIN, OPEN, RING, LEAVE };
    static KEEP Step step;
    static KEEP Actor *for_opener, *for_owner;
    KEPT_LINK(for_opener);
    KEPT_LINK(for_owner);
    static KEEP ColourShift shift;      /* only its marks count: the colours reached stay in g.colour_shift */

    switch (step_at(&step)) {
    case BEGIN:
        for_opener = opener;
        for_owner = owner;
        ScreenKeepColours();
        g.blank_wanted = WANT_FRAME;
        step_to(&step, OPEN);
        return WAITING;

    case OPEN:
        shift = g.colour_shift;
        ScreenColoursExchange();
        g.colour_shift.on = false;
        g.colour_shift.sprites_too = false;
        g.colour_shift.goes_back = false;
        g.colour_shift.takes_away = false;
        step_to(&step, RING);
        /* fall through */
    case RING:
        if (RingOpenMember(!g.object_palettes_swapped, for_owner, for_opener) == WAITING)
            return WAITING;
        g.blank_wanted = 0;
        g.colour_shift.on = shift.on;
        g.colour_shift.sprites_too = shift.sprites_too;
        g.colour_shift.goes_back = shift.goes_back;
        g.colour_shift.takes_away = shift.takes_away;
        ScreenColoursExchange();
        ScreenSpriteColoursBack();
        MenuActionStart();
        g.blank_wanted = WANT_BLANK | WANT_COLOURS;
        step_to(&step, LEAVE);
        return WAITING;

    case LEAVE:
        break;
    }
    return step_end(&step);
}

/*
 * @routine C1:CB88 ScreenKeepColours
 * @routine C1:CB82 ScreenKeepColoursFar
 * WHAT IT DOES: Keeps the sprite palettes and gives the field's sprites on the screen the first palette of the half that the
 * menu leaves alone.
 */
void ScreenKeepColours(void)
{
    enum { FIRST = 64, PALETTE = 0x0E00, PALETTE_4 = 0x0800 };

    ScreenSpriteColoursKeep();
    for (int i = FIRST; i < SPRITES; i++) {
        Sprite *sprite = &g.sprites[i];
        bool upper = (sprite->look & PALETTE) >= PALETTE_4;

        if (g.object_palettes_swapped && !upper)
            sprite->look = (sprite->look & ~PALETTE) | PALETTE_4;
        else if (!g.object_palettes_swapped && upper)
            sprite->look &= ~PALETTE;
    }
}
