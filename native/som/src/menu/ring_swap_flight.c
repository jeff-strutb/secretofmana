/* ring_swap_flight.c: when two heroes exchange weapons, the two icons hop from one to the other. */
#include "menu/ring_exchange.h"

#include "audio/orders.h"
#include "menu/ring_wait.h"

typedef struct Hop {
    Sprite *sprite;
    u16 column, line;                   /* on the ground, in 256ths of a dot; past an edge it comes in at the other */
    int step_across, step_down;         /* a frame, in the same */
    int height;
    int speed;                          /* upwards, in eighths of a dot */
} Hop;

static KEEP Hop hops[2];
KEPT_LINKS(hops, sprite);

/*
 * @routine D0:DD8F RingSwapFrom
 * @routine D0:DD38 RingSwapSprite
 * WHAT IT DOES: Puts a hop at its start, above a hero, with the sprite of the entry that was picked.
 */
static Hop hop_from(const Actor *hero, int entry)
{
    return (Hop){
        .sprite = &g.sprites[RING_ENTRY_SPRITES + entry],
        .column = (u16)((hero->screen_x - 8) << 8),
        .line = (u16)((hero->screen_y - 24) << 8),
        .speed = 80
    };
}

/*
 * @routine D0:DD44 RingSwapStep
 * WHAT IT DOES: Works out the step a frame between two columns, or two lines: the way divided by the 51 frames of a hop,
 * rounded towards 0.
 */
static int step_between(u16 from, u16 to)
{
    enum { HOP_FRAMES = 51 };

    return ((to >> 8) - (from >> 8)) * 256 / HOP_FRAMES;
}

/*
 * @routine D0:DCF0 RingSwapStart
 * WHAT IT DOES: Sets up the two hops of an exchange. The second goes the first one's way back.
 */
static void start_hops(void)
{
    hops[0] = hop_from(ring.swap_first, ring.first_pick);
    hops[1] = hop_from(ring.swap_second, ring.entry);
    hops[0].step_across = step_between(hops[0].column, hops[1].column);
    hops[0].step_down = step_between(hops[0].line, hops[1].line);
    hops[1].step_across = -hops[0].step_across;
    hops[1].step_down = -hops[0].step_down;
}

/*
 * @routine D0:DDBD RingSwapMove
 * WHAT IT DOES: Moves one flying icon on by a frame. Once it is below the ground it is off the screen; the result tells
 * whether it has landed.
 */
static bool move_hop(Hop *hop)
{
    int shown;

    hop->speed -= 3;
    hop->height += hop->speed >> 3;                         /* rounded down */
    if (hop->height < 0) {
        hop->sprite->y = RING_LINE_HIDDEN;
        return true;
    }
    hop->line = (u16)(hop->line + hop->step_down);
    hop->column = (u16)(hop->column + hop->step_across);
    shown = (u8)((hop->line >> 8) - hop->height);           /* above the top it goes on from below, as there */
    hop->sprite->x = (s16)(hop->column >> 8);
    hop->sprite->y = (s16)(shown >= 0xF0 ? RING_LINE_HIDDEN : shown);
    if (view.y != 0)                                        /* there it can be seen */
        hop->sprite->y = (s16)((hop->line >> 8) - hop->height);
    return false;
}

/*
 * @routine D0:DDB0 RingSwapMoveBoth
 * WHAT IT DOES: Moves both icons on by a frame, and tells whether one has landed.
 */
static bool move_both(void)
{
    bool first = move_hop(&hops[0]);
    bool second = move_hop(&hops[1]);

    return first || second;
}

/*
 * @routine D0:DCBE RingSwapFly
 * WHAT IT DOES: Shows the two icons of an exchange of weapons hopping across, if there was one, with a sound at the start and
 * one at the end.
 */
Progress RingSwapFly(void)
{
    enum { BEGIN, HOP, LANDED };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        if (g.menu_action != ACTION_WEAPONS || !ring.swaps)
            return DONE;
        start_hops();
        RingSoundEndIn();
        step_to(&step, HOP);
        return RingWait();
    }
    if (step_at(&step) == HOP) {
        RingFrame();
        if (flow_leaving())
            return WAITING;
        if (move_both())
            step_to(&step, LANDED);
        return RingWait();
    }
    RingCaptionFrame();
    RingSoundEndOut();
    return step_end(&step);
}
