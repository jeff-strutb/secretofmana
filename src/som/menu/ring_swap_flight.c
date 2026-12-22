/* When two characters exchange what they wear or hold, the two icons hop from one to the other.
   Each flight has 16 bytes, at $1832 and at $1842: 0 column, 1 line, 2 height, 3 speed upwards in eighths
   of a dot, 4 step across, 6 fraction of the column, 8 step down, 10 fraction of the line, 12 the sprite. */
#include "som.h"

enum { FLIGHT_FIRST = 0x1832, FLIGHT_SECOND = 0x1842 };
enum { ACTION_GEAR = 2 };                   /* $19F0 */
enum { GEAR_SWAPPED = 0x20 };               /* bit of $1804 */
enum { ICON_SPRITES = 0x0848 };
enum { OFF_SCREEN = 0xE8 };

/*
 * @routine D0:DCBE RingSwapFly
 * WHAT IT DOES: Shows the two icons of an exchange hopping across, if there was one.
 * HOW: Only when the menu's result is 2 and bit 5 of $1804 is set. A sound at the start and one at the
 * end; the flights are moved once a frame until one of them has landed.
 * WAITS: for the vertical blank, until the flight is over.
 * Entry: a word of which the high byte is handed on, a value handed on. Exit: what the last frame leaves.
 */
struct r_a16_y8 RingSwapFly(u16 rest, u8 y)
{
    u8 action = rd8(menu_action);
    if (action != ACTION_GEAR) {
        return (struct r_a16_y8){ W(HI(rest), action), y };
    }
    if (!(rd8(ring_end_flags) & GEAR_SWAPPED)) {
        return (struct r_a16_y8){ W(HI(rest), GEAR_SWAPPED), y };
    }

    RingSwapStart();
    RingSoundEndIn();
    struct r_a16_y8 moved = { rest, y };
    u8 landed;
    do {
        (void)RingFrameFar(moved.y);
        moved = RingSwapMoveBoth();
        landed = rd8(ring_stays_open);
    } while (landed == 0);
    moved.a = RingWaitFrameFar(W(HI(moved.a), landed));
    RingSoundEndOut();
    return moved;
}

/*
 * @routine D0:DCF0 RingSwapStart
 * WHAT IT DOES: Sets up the two flights of an exchange.
 * HOW: Each starts at its wearer; the way across and the way down between the two are cut into steps, the
 * same for both flights but for the sign. The sprites are those of the two entries picked.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingSwapStart(void)
{
    wr16(ring_stays_open, 0);
    RingSwapFrom(rd16(swap_first_record), FLIGHT_FIRST);
    RingSwapFrom(rd16(swap_second_record), FLIGHT_SECOND);

    wr8(ring_scratch_word + 1, rd8(target_kind));
    RingSwapStep(rd8(ring_sprite_next), FLIGHT_FIRST);
    wr8(ring_scratch_word + 1, rd8(spell_cost));
    RingSwapStep(rd8(ring_sprite_next + 1), FLIGHT_FIRST + 4);

    RingSwapSprite(LO(rd16(first_pick)), FLIGHT_FIRST);
    RingSwapSprite(LO(rd16(ring_entry)), FLIGHT_SECOND);
}

/*
 * @routine D0:DD38 RingSwapSprite
 * WHAT IT DOES: Notes which sprite a flight moves.
 * HOW: The icons' sprites begin at $0848, four bytes for each entry of the ring.
 * WAITS: no.
 * Entry: the entry of the ring, the flight. Exit: nothing.
 */
void RingSwapSprite(u8 entry, u16 flight)
{
    wr16(DP(at_pointer + 12, flight), (u16)((entry << 2) + ICON_SPRITES));
}

/*
 * @routine D0:DD44 RingSwapStep
 * WHAT IT DOES: Works out the step a frame between two columns, or two lines, for both flights.
 * HOW: The distance in 256ths divided by $33, the 51 frames of a hop; the first flight gets it towards the
 * other place, the second one the other way. The fractions start at 0. For the lines the caller gives the
 * flight plus 4.
 * WAITS: no.
 * Entry: where the first one starts, the first flight; $1821 has where the second one starts. Exit:
 * nothing.
 */
void RingSwapStep(u8 from, u16 flight)
{
    enum { HOP_FRAMES = 0x33 };

    wr8(ring_scratch_word, from);
    u8 other = rd8(ring_scratch_word + 1);
    bool back = from >= other;
    u8 distance;
    if (back) {
        distance = (u8)(from - other);
    } else {
        distance = rd8(ring_scratch_word + 1);
        distance = (u8)(distance - rd8(ring_scratch_word));
    }
    (void)RingDivide(HOP_FRAMES, W(distance, 0));
    u16 step = rd16(RDDIVL);
    if (back) {
        step = (u16)-step;
    }
    wr16(DP(at_pointer + 4, flight), step);
    wr16(DP(at_pointer + 20, flight), (u16)-step);
    wr16(DP(at_pointer + 6, flight), 0);
    wr16(DP(at_pointer + 22, flight), 0);
}

/*
 * @routine D0:DD8F RingSwapFrom
 * WHAT IT DOES: Puts a flight at its start, above a character.
 * HOW: The place on the screen from the character's record, on the ground, with speed $50 upwards.
 * WAITS: no.
 * Entry: the place of the record, the flight. Exit: nothing.
 */
void RingSwapFrom(u16 record, u16 flight)
{
    wr8(PTR(at_pointer) + flight, (u8)(rd8(object_screen_x + record) - 0x08));
    wr8(PTR(at_pointer + 1) + flight, (u8)(rd8(object_screen_y + record) - 0x18));
    wr8(PTR(at_pointer + 2) + flight, 0);
    wr8(PTR(at_pointer + 3) + flight, 0x50);
}

/*
 * @routine D0:DDB0 RingSwapMoveBoth
 * WHAT IT DOES: Moves both flights on by a frame.
 * HOW: The first, then the second.
 * WAITS: no.
 * Entry: nothing. Exit: what the second one leaves.
 */
struct r_a16_y8 RingSwapMoveBoth(void)
{
    (void)RingSwapMove(FLIGHT_FIRST);
    return RingSwapMove(FLIGHT_SECOND);
}

/*
 * @routine D0:DDBD RingSwapMove
 * WHAT IT DOES: Moves one flying icon on by a frame.
 * HOW: The speed upwards falls by 3 a frame and changes the height by an eighth of it. Once the height is
 * below the ground the flight counts as landed at $1826 and its sprite goes off the screen. Else line and
 * column go on by their steps, and the sprite is shown at the line less the height, or off the screen
 * where that is above its top.
 * WAITS: no.
 * Entry: the flight. Exit: a word of which only the high byte means anything, the low byte of the
 * sprite's address.
 */
struct r_a16_y8 RingSwapMove(u16 flight)
{
    u16 sprite = rd16(DP(at_pointer + 12, flight));

    u8 speed = (u8)(rd8(DP(at_pointer + 3, flight)) - 3);
    wr8(DP(at_pointer + 3, flight), speed);
    u8 rise = speed >> 3;
    if (rise & 0x10) {
        rise |= 0xE0;
    }
    u8 height = (u8)(rise + rd8(DP(at_pointer + 2, flight)));
    wr8(DP(at_pointer + 2, flight), height);
    if (height >= OFF_SCREEN) {
        (void)inc8(ring_stays_open);
        wr8(PTR(at_pointer + 1) + sprite, OFF_SCREEN);
        return (struct r_a16_y8){ W(HI(sprite), OFF_SCREEN), LO(sprite) };
    }

    u16 moved = rd16(DP(at_pointer + 10, flight));
    moved = (u16)(moved + rd16(DP(at_pointer + 8, flight)));
    wr8(DP(at_pointer + 10, flight), LO(moved));
    u8 line = (u8)(HI(moved) + rd8(DP(at_pointer + 1, flight)));
    wr8(DP(at_pointer + 1, flight), line);
    line = (u8)(line - height);
    if (line >= 0xF0) {
        line = OFF_SCREEN;
    }

    moved = rd16(DP(at_pointer + 6, flight));
    moved = (u16)(moved + rd16(DP(at_pointer + 4, flight)));
    wr8(DP(at_pointer + 6, flight), LO(moved));
    u8 column = (u8)(HI(moved) + rd8(DP(at_pointer, flight)));
    wr8(DP(at_pointer, flight), column);

    wr16(PTR(at_pointer) + sprite, W(line, column));
    return (struct r_a16_y8){ W(line, 0), LO(sprite) };
}
