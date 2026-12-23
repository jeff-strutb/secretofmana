/* Scrolling the map so that there is room: for the ring menu, and at the game's opening. */
#include "engine/ring_scroll.h"

#include "engine/frame_sprites.h"
#include "engine/map_screen.h"
#include "engine/map_scroll.h"
#include "engine/menu_call.h"
#include "engine/object_draw.h"
#include "engine/views.h"

/* Dots the map stands lower while the ring is open. */
static KEEP u8 dots_down;

/* The frame is ready to be shown. */
static Progress show_frame(void)
{
    g.blank_wanted = WANT_FRAME;
    return WAITING;
}

/*
 * @routine C0:C037 MapScrollDownAndShow
 * WHAT IT DOES: Scrolls the map up or down by one step and draws what is on it; the frame is then ready.
 */
static void scroll_and_draw(int across, int down)
{
    g.scroll_step_x = (s16)across;
    g.scroll_step_y = (s16)down;
    MapScrollFirstLeads();
    MapScrollFindEdges();
    SpriteBeginFrame();
    ObjectDrawAll();
    SpriteHideLeftOver();
}

/* How far the map has to be scrolled down: the highest line of the hero concerned and of those in play whom nobody leads should be 100 or
   more. */
static u8 room_wanted(const Actor *asker)
{
    enum { LINE_WANTED = 100, MOST = 28, OUT_OF_PLAY = 0x80 };
    u8 highest = (u8)asker->screen_y;

    for (int i = 0; i < HEROES; i++) {
        const Actor *hero = &g.actors[i];
        if (hero->state == 0 || hero->state & OUT_OF_PLAY || hero->player != 0 || !ViewsTogether(hero, asker))
            continue;
        if ((u8)hero->screen_y < highest)
            highest = (u8)hero->screen_y;
    }
    if (highest >= LINE_WANTED)
        return 0;
    return LINE_WANTED - highest < MOST ? (u8)(LINE_WANTED - highest) : MOST;
}

/*
 * @routine C0:BFA2 MapScrollForRing
 * WHAT IT DOES: Scrolls the map down until the heroes have room for the ring menu, or back again.
 * HOW: In one step below 15 dots and in two from there on, each a frame.
 */
static Progress scroll_for_ring(bool back)
{
    enum { ONE_STEP = 15, FIRST_STEP = 14 };
    enum { BEGIN, SECOND, OVER };
    static KEEP Step step;
    int way = back ? 1 : -1;

    switch (step_at(&step)) {
    case BEGIN:
        if (dots_down == 0)
            return step_end(&step);
        if (dots_down < ONE_STEP) {
            scroll_and_draw(0, way * dots_down);
            step_to(&step, OVER);
        } else {
            scroll_and_draw(0, way * FIRST_STEP);
            step_to(&step, SECOND);
        }
        break;
    case SECOND:
        scroll_and_draw(0, way * (dots_down - FIRST_STEP));
        step_to(&step, OVER);
        break;
    case OVER:
        return step_end(&step);
    }
    SpriteBeginFrame();
    return show_frame();
}

/*
 * @routine C0:BEFC MenuOpenRingOverMap
 * WHAT IT DOES: Opens the ring menu of a hero and goes back to the map after it.
 * HOW: A hero who is busy has none. The map is scrolled down as far as the heroes need room above them, the sprites are drawn and ordered
 * once more, and after the menu they are emptied and the map is scrolled back, unless the map is being left for a scene meanwhile.
 */
Progress MenuOpenRingOverMap(Actor *asker, Actor *owner)
{
    enum { BEGIN, FRAME_ENDS, MAKES_ROOM, RING, GOES_BACK };
    static KEEP Step step;
    static KEEP Actor *for_whom, *whose;
    KEPT_LINK(for_whom);
    KEPT_LINK(whose);

    switch (step_at(&step)) {
    case BEGIN:
        if (asker->deed != 0 || asker->effect != 0)
            return step_end(&step);
        ViewsLead(asker);
        for_whom = asker;
        whose = owner;
        g.led_hero = asker;
        g.blank_wanted |= WANT_FRAME;
        step_to(&step, FRAME_ENDS);
        return WAITING;
    case FRAME_ENDS:
        dots_down = room_wanted(for_whom);
        step_to(&step, MAKES_ROOM);
        /* fall through */
    case MAKES_ROOM:
        if (scroll_for_ring(false) == WAITING)
            return WAITING;
        ObjectDrawForMenu();
        step_to(&step, RING);
        /* fall through */
    case RING:
        if (MenuOpenRing(for_whom, whose) == WAITING)
            return WAITING;
        SpriteTableClear();
        if (g.map_arrival_kind & ARRIVAL_ENDS_MAP)
            return step_end(&step);
        step_to(&step, GOES_BACK);
        /* fall through */
    default:
        if (scroll_for_ring(true) == WAITING)
            return WAITING;
        return step_end(&step);
    }
}

/*
 * @routine C0:C059 MapScrollAtOpening
 * WHAT IT DOES: Behind the game's logo, moves the picture 1024 dots to the left, on to the next part of the opening scene.
 * HOW: The heroes are put 1024 dots further left and the map follows in 128 steps of 8 dots, with the heroes kept hidden.
 */
Progress MapScrollAtOpening(void)
{
    enum { OPENING_DOOR = 0x80FF, STEPS = 128, DOTS = 8, HIDDEN = 8 };
    enum { BEGIN, MOVES };
    static KEEP Step step;
    static KEEP int left;

    if (step_at(&step) == BEGIN) {
        if (g.door_number != OPENING_DOOR)
            return step_end(&step);
        PartyShiftLeft();
        left = STEPS;
        step_to(&step, MOVES);
    }
    if (left == 0)
        return step_end(&step);
    left--;
    scroll_and_draw(-DOTS, 0);
    for (int i = 0; i < HEROES; i++)
        g.actors[i].hidden = HIDDEN;
    return show_frame();
}
