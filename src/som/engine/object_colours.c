/* The moving colours of an object: starting and stopping them. */
#include "som.h"

enum { HERO_SECOND = 0x200, FIRST_ENEMY = 0x600 };

/* The byte that says how the colours of a chosen hero move: the low two bits
   the rows after the first, bit 2 the way they go. */
enum { MOVES_AS = 0xCD, CYCLE_RUNS = 0x88, CYCLE_SPECIAL = 0x08 };

/*
 * @routine C1:C9F1 ObjectColoursStopSpecial
 * WHAT IT DOES: Ends the special movement of an object's colours, if one runs.
 * HOW: With bit 3 of the flags set, only that bit is left and row $8D of the
 * colour table is put into the object's palette.
 * WAITS: no.
 * Entry: the record's offset. Exit: nothing.
 */
void ObjectColoursStopSpecial(u16 object)
{
    if (rd8(palette_cycle_flags + object) & CYCLE_SPECIAL) {
        wr8(scratch_m, 0x8D);
        wr8(palette_cycle_flags + object, CYCLE_SPECIAL);
        (void)ObjectColoursPutRow(object);
    }
}

/*
 * @routine C1:CA04 ObjectColoursMarkHero
 * WHAT IT DOES: Starts the moving colours that mark a hero, or puts the plain ones back.
 * HOW: Without carry each of the three heroes gets three rows of the colour
 * table, from $57, $5A or $5D, and the first of them at once. With carry a
 * hero's movement is stopped if it is the special one; records past the heroes
 * are left alone.
 * WAITS: no.
 * Entry: the record's offset; carry to stop; A, Y and overflow go through.
 * Exit: A, Y and overflow as the palette routines leave them.
 */
struct r_a16_y16_v ObjectColoursMarkHero(u16 a, u16 object, u16 y, bool stop, bool v)
{
    if (stop) {
        if (object >= FIRST_ENEMY) {
            return (struct r_a16_y16_v){ a, y, v };
        }
        u8 flags = rd8(palette_cycle_flags + object);
        if (!(flags & CYCLE_SPECIAL)) {
            return (struct r_a16_y16_v){ W(HI(a), flags), y, v };
        }
        struct r_a16_y16 plain = ObjectRestoreColours(object);
        return (struct r_a16_y16_v){ plain.a, plain.y, v };
    }

    u8 first = object == 0 ? 0x57 : object == HERO_SECOND ? 0x5A : 0x5D;
    wr8(scratch_m, first);
    wr8(palette_cycle_last + object, (u8)((MOVES_AS & 3) + 1 + rd8(scratch_m)));
    first = rd8(scratch_m);
    wr8(palette_cycle_first + object, first);
    wr8(palette_cycle_now + object, (u8)(first + 1));
    wr8(palette_cycle_flags + object, (MOVES_AS & 4) >> 2 | CYCLE_RUNS);
    return ObjectColoursPutRow(object);
}

/*
 * @routine C1:CA49 ObjectColoursPutRow
 * WHAT IT DOES: Puts one row of the colour table into an object's palette.
 * HOW: Calls the copying and makes the accumulator narrow again.
 * WAITS: no.
 * Entry: the record's offset, $0C the row. Exit: A, Y and overflow as the copying leaves them.
 */
struct r_a16_y16_v ObjectColoursPutRow(u16 object)
{
    struct r_a16_y16_c_v put = ObjectShowColourSet(object);
    return (struct r_a16_y16_v){ put.a, put.y, put.v };
}

/*
 * @routine C1:CB12 ObjectColoursOrder
 * WHAT IT DOES: Carries out an order for an object's colours, for callers in other banks.
 * HOW: Sets the direct page and the data bank to those of the engine, keeps the
 * order's number at $0C and calls one of two routines, below $B0 or from there on.
 * WAITS: no.
 * Entry: the number in the low byte, the order in the high one; the record's
 * offset. Exit: A as the order leaves it.
 */
u16 ObjectColoursOrder(u16 order_and_number, u16 object)
{
    enum { ORDERS_SECOND = 0xB0 };
    u8 order = HI(order_and_number);
    struct r_a16_y16_c_v done;

    wr8(scratch_m, LO(order_and_number));
    if (order < ORDERS_SECOND) {
        done = ObjectDoShortOrder(order, object, 0, false);
    } else {
        done = ObjectDoPairOrder(order, object, 0, false);
    }
    return done.a;
}
