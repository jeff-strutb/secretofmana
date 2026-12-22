/* actor_colours.c: orders that change an actor's own colours: loading, recolouring, turning and flashing. */
#include "actor/actor_colours.h"

#include "actor/color_sets.h"
#include "data/data.h"
#include "sprite/script_run.h"

enum {
    ORDER_LOAD = 0x80,                  /* its colours again as they were loaded */
    ORDER_RECOLOUR = 0xB0,              /* other colours in the first half of its sets */
    ORDER_TURN = 0xB4,                  /* a run of colours turns round, frame after frame */
    ORDER_FLASH = 0xC0,                 /* one frame in the colours of a flash */
    ORDER_FLASH_END = 0xC1              /* the frame after it */
};
enum { FLASH_COLOURS = 1 };

/* The set an actor uses in place `i` of its list, 0 when the list ends before. */
static int set_at(const Actor *a, int i)
{
    return i < COUNT(a->boss.palettes) ? a->boss.palettes[i] : 0;
}

/*
 * @routine C2:1135 ActorRecolourPalette
 * WHAT IT DOES: Puts seven other colours into a set, from its second colour on.
 * HOW: For number 0 the original began one byte early in the table: each colour then has the high byte of the one before it
 * as its low byte, and its own low byte as its high one. The byte before the table is 0xFF.
 */
static void recolour(int set, u8 number)
{
    enum { RECOLOURED = 7, TABLE_ROW = 15 };
    const u16le *from = data.object_colour_sets + number * TABLE_ROW;
    u16 *to = EffectColourSet(set) + 1;
    u8 before = 0xFF;

    for (int i = 0; i < RECOLOURED; i++) {
        to[i] = number != 0 ? from[i] : (u16)(before | from[i] << 8);
        before = (u8)(from[i] >> 8);
    }
}

/*
 * @routine C2:1171 ActorTurnColours
 * @routine C2:1187 ActorTurnPalette
 * WHAT IT DOES: Turns a run of colours by one place in each of the actor's sets: the first one's number in the high digit of
 * `run`, the last one's in the low digit. The order stays, so it goes on in every frame.
 * HOW: Only the burst of a beaten enemy gives the order, with the last two colours.
 */
static void turn(const Actor *a, u8 run)
{
    for (int i = 0; set_at(a, i) != 0; i++) {
        EffectColoursTurn(set_at(a, i), run >> 4, run & 15);
        walk_on_mark_low((u32)set_at(a, i) << 5);               /* a walking script can test what this leaves */
    }
}

/*
 * @routine C2:10D2 ActorColourOrder
 * @routine C2:11C7 ActorColourFlashStart
 * @routine C2:11EC ActorColourFlashEnd
 * WHAT IT DOES: Carries out one order for an actor's colours. Any other order does nothing and stays.
 */
void ActorColourOrder(Actor *a, u8 *order, u8 number)
{
    switch (*order) {
    case ORDER_LOAD:
        for (int i = 0; set_at(a, i) != 0; i++)
            EffectColorsSet(g.colour_row_palettes[set_at(a, i)], set_at(a, i));
        *order = 0;
        break;
    case ORDER_RECOLOUR:
        for (int i = 0; set_at(a, i) != 0; i++)
            recolour(set_at(a, i), number);
        *order = 0;
        break;
    case ORDER_TURN:
        turn(a, number);
        break;
    case ORDER_FLASH:
        for (int i = 0; set_at(a, i) != 0; i++)
            EffectColorsCopy(FLASH_COLOURS, set_at(a, i));
        *order = ORDER_FLASH_END;
        break;
    case ORDER_FLASH_END:
        /* Always in the first order: a flash that was the second one leaves its own order as it is. */
        a->colour_orders.order = ORDER_LOAD;
        break;
    }
}
