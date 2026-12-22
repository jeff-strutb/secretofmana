/* The waits of a running event, and the led hero made to stand still for it. */
#include "som.h"

/* What $D0 holds while an event reads its orders. */
enum { EVENT_READS = 1 };

static void read_on(u8 y)
{
    wr8(event_state, EVENT_READS);
    EventRun(y);
}

/*
 * @routine C1:F310 EventWaitFrames
 * WHAT IT DOES: State $82 of an event: waits a number of frames.
 * HOW: Counts $4F down once a frame and reads on when it comes to 0.
 * WAITS: no; it looks once a frame.
 * Entry: y handed through. Exit: nothing.
 */
void EventWaitFrames(u8 y)
{
    if (dec8(event_wait_frames) != 0) {
        return;
    }
    read_on(y);
}

/*
 * @routine C1:F31C EventWaitButton
 * WHAT IT DOES: State $83 of an event: waits until the player who leads the party presses a button.
 * HOW: The led hero's record tells which player it is, 1 to 3; no player counts as the first and a
 * fourth as the third. Any of the top six bits of that player's new presses will do, and the presses
 * are taken.
 * WAITS: no; it looks once a frame.
 * Entry: y handed through. Exit: nothing.
 */
void EventWaitButton(u8 y)
{
    enum { BUTTONS = 0xFC };

    u16 led = rd16(led_hero);
    u8 player = rd8(object_player + led);
    if (player != 0) {
        player--;
        if (player == 3) {
            player = 2;
        }
    }
    if (!(rd8(DP(pads_pressed, player)) & BUTTONS)) {
        return;
    }
    wr8(DP(pads_pressed, player), 0);
    read_on(y);
}

/*
 * @routine C1:F341 EventWaitNothing
 * WHAT IT DOES: State $84 of an event: no wait at all, the event goes on.
 * HOW: Sets the state back to reading and runs on.
 * WAITS: no.
 * Entry: y handed through. Exit: nothing.
 */
void EventWaitNothing(u8 y)
{
    read_on(y);
}

/*
 * @routine C1:F348 EventWaitActors
 * WHAT IT DOES: State $85 of an event: waits until no actor is busy with an order.
 * HOW: Goes through the records from the last one back to the first: all twelve, on a map with fights only
 * six, and with a boss in play only the three heroes. One that is there (its first byte neither 0 nor
 * above $7F) and has something in $E042 keeps the event waiting.
 * WAITS: no; it looks once a frame.
 * Entry: a not used, y handed through. Exit: nothing.
 */
void EventWaitActors(u8 a, u8 y)
{
    enum { RECORD = 0x0200, LAST_OF_ALL = 0x1600, LAST_OF_SIX = 0x0A00, LAST_HERO = 0x0400 };

    (void)a;
    u16 actor = LAST_OF_ALL;
    if (rd8(map_has_fights) & 0x80) {
        actor = LAST_OF_SIX;
        if (rd8(boss_flags) & 0x80) {
            actor = LAST_HERO;
        }
    }
    do {
        u8 present = rd8(object_state + actor);
        if (present != 0 && !(present & 0x80) && rd8(object_event_waits + actor) != 0) {
            return;
        }
        actor -= RECORD;
    } while (!(actor & 0x8000));
    read_on(y);
}

/*
 * @routine C1:F37B EventWaitScroll
 * WHAT IT DOES: State $86 of an event: waits until the screen has scrolled to the led hero.
 * HOW: Reads on once bit 3 of $E2 is clear.
 * WAITS: no; it looks once a frame.
 * Entry: y handed through. Exit: nothing.
 */
void EventWaitScroll(u8 y)
{
    enum { SCROLL_TO_HERO = 0x08 };

    if (rd8(screen_effects) & SCROLL_TO_HERO) {
        return;
    }
    read_on(y);
}

/*
 * @routine C1:F389 EventWaitSpare
 * WHAT IT DOES: States $87 to $8F of an event: no wait, the event goes on.
 * HOW: Sets the state back to reading and runs on.
 * WAITS: no.
 * Entry: y handed through. Exit: nothing.
 */
void EventWaitSpare(u8 y)
{
    read_on(y);
}

/*
 * @routine C1:F390 EventHaltHero
 * WHAT IT DOES: Makes the hero who leads stand still when an event starts, with an empty recharge figure.
 * HOW: Clears the first tiles of the hero's figure at $0A50 (16 bytes a hero) and gives the last word an
 * empty tile. In the record the held and forced states are cleared, and $FF as the running animation
 * makes the picture be chosen anew.
 * WAITS: no.
 * Entry: x the hero's record. Exit: a $28FF, y the place of the hero's figure, both left over.
 */
struct r_a16_y16 EventHaltHero(u16 x)
{
    enum { EMPTY = 0x2817 };

    u16 figure = (u16)(W(LO(x), HI(x)) << 3);
    wr16(recharge_tiles + figure, 0);
    wr16(recharge_tiles + 2 + figure, 0);
    wr16(recharge_tiles + 3 + figure, 0);
    wr16(hero_charge_step + x, 0);
    wr16(recharge_tiles + 6 + figure, EMPTY);
    wr8(object_forced_time + x, 0);
    wr8(object_deed + x, 0);
    wr8(hero_buttons + x, 0);
    wr8(object_animation + x, 0);
    wr8(object_slant + x, 0);
    wr8(object_animated + x, 0xFF);
    wr8(hero_run_and_figure + x, 0);
    return (struct r_a16_y16){ W(HI(EMPTY), 0xFF), figure };
}
