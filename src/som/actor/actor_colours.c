/* Orders that change an actor's palettes: loading, recolouring, turning and flashing. */
#include "som.h"

enum {
    PALETTE_LIST = 4,           /* palettes an actor's record has room for; 0 ends the list early */
    ORDER_LOAD = 0x80,          /* load palettes again */
    ORDER_RECOLOUR = 0xB0,      /* put other colours in the first half */
    ORDER_TURN = 0xB4,          /* turn a run of colours, frame after frame */
    ORDER_FLASH = 0xC0,         /* one frame in palette 1 */
    ORDER_FLASH_END = 0xC1      /* the frame after it */
};

/*
 * The next palette of the list at `place`, 0 at its end. The list starts at a multiple of 8, so its last
 * place is known by the address.
 */
static u8 palette_at(u16 place)
{
    return rd8(actor_palettes + place);
}

static bool past_list(u16 place)
{
    return (place & PALETTE_LIST) != 0;
}

/*
 * @routine C2:10D2 ActorColourOrder
 * WHAT IT DOES: Carries out one order for an actor's palettes.
 * HOW: $80 loads each of the actor's palettes again with the set noted for it at $033F; $B0 puts other
 * colours in the first half of each. Both then clear the order. $B4, $C0 and $C1 have routines of their own.
 * Any other order does nothing.
 * WAITS: no.
 * Entry: order, the order in the low byte and its number in the high byte; self, the actor's record;
 * order_at, the record plus the offset of the order (0 or 2). Exit: the actor's record.
 */
u16 ActorColourOrder(u16 order, u16 self, u16 order_at)
{
    u8 number = HI(order);

    switch (LO(order)) {
    case ORDER_LOAD:
        do {
            u8 palette = palette_at(self);

            if (palette == 0) {
                break;
            }
            (void)EffectColorsSet(rd16(colour_row_palettes + palette) & 0x00FF, palette);
            self++;
        } while (!past_list(self));
        break;
    case ORDER_RECOLOUR:
        wr8(multiply_a, number);
        do {
            u8 palette = palette_at(self);

            if (palette == 0) {
                break;
            }
            ActorRecolourPalette(palette);
            self++;
        } while (!past_list(self));
        break;
    case ORDER_TURN:
        return ActorTurnColours(order, self);
    case ORDER_FLASH:
        return ActorColourFlashStart(self, order_at);
    case ORDER_FLASH_END:
        return ActorColourFlashEnd();
    default:
        return self;
    }
    wr8(actor_colour_order + order_at, 0);
    return rd16(actor_now);
}

/*
 * @routine C2:1135 ActorRecolourPalette
 * WHAT IT DOES: Puts seven other colours into one sprite palette, from its second colour on.
 * HOW: The colours lie in bank C8 from $1000, 30 bytes a set. The set number is multiplied as 32 times less
 * 2 times; that subtraction starts with a borrow, which the addition after it gives back through the carry.
 * For set 0 nothing is given back, and the colours are read from $0FFF, one byte early.
 * WAITS: no.
 * Entry: palette, its number; multiply_a the set. Exit: nothing.
 */
void ActorRecolourPalette(u8 palette)
{
    enum { COLOUR_BYTES = 14 };
    bool carry = false;
    u16 to, set, from;

    wr8(multiply_b, palette);
    wr8(actor_script + 2, 0xC8);
    to = (u16)((rd16(multiply_b) & 0x00FF) << 5);
    set = rd16(multiply_a) & 0x00FF;
    wr16(multiply_b, (u16)(set * 2));
    from = sub16((u16)(set * 32), rd16(multiply_b), &carry);
    from = add16(from, 0x1000, &carry);
    wr16(actor_script, from);
    for (u16 i = 0; i != COLOUR_BYTES; i += 2) {
        u16 colour = rd16(rd24(actor_script) + i);

        wr16(screen_palettes + 2 + (u16)(to + i), colour);
    }
}

/*
 * @routine C2:1171 ActorTurnColours
 * WHAT IT DOES: Turns a run of colours by one place in each of the actor's palettes.
 * HOW: Goes through the list of palettes; the order stays, so it goes on every frame.
 * WAITS: no.
 * Entry: order, whose high byte is the run: first colour in the high digit, last in the low one; self, the
 * actor's record. Exit: the actor's record.
 */
u16 ActorTurnColours(u16 order, u16 self)
{
    wr8(multiply_a, HI(order));
    do {
        u8 palette = palette_at(self);

        if (palette == 0) {
            break;
        }
        ActorTurnPalette(palette);
        self++;
    } while (!past_list(self));
    return rd16(actor_now);
}

/*
 * @routine C2:1187 ActorTurnPalette
 * WHAT IT DOES: Turns a run of colours in one palette: each moves up a place, the last becomes the first.
 * HOW: Keeps the last colour aside and copies downwards from the end until the first place is reached. The
 * first must be below the last, or the loop runs on through memory until it meets it.
 * WAITS: no.
 * Entry: palette, its number; multiply_a the run, first colour in the high digit and last in the low one.
 * Exit: nothing.
 */
void ActorTurnPalette(u8 palette)
{
    u16 run, to, from;

    wr16(product_low, (u16)(palette << 5));
    run = rd16(multiply_a) & 0x00F0;
    wr16(remainder, (u16)((run >> 3) + rd16(product_low)));
    run = rd16(multiply_a) & 0x000F;
    to = (u16)(run * 2 + rd16(product_low));
    from = (u16)(to - 2);
    wr16(actor_scratch_1, rd16(screen_palettes + to));
    do {
        wr16(screen_palettes + to, rd16(screen_palettes + from));
        to = from;
        from -= 2;
    } while (to != rd16(remainder));
    wr16(screen_palettes + to, rd16(actor_scratch_1));
}

/*
 * @routine C2:11C7 ActorColourFlashStart
 * WHAT IT DOES: Shows an actor in the colours of palette set 1 for a frame, as when it is hit.
 * HOW: Loads set 1 into each of its palettes without noting it as theirs, and leaves the order $C1, which
 * brings the old colours back.
 * WAITS: no.
 * Entry: self, the actor's record; order_at, the record plus the offset of the order. Exit: the actor's
 * record.
 */
u16 ActorColourFlashStart(u16 self, u16 order_at)
{
    do {
        u8 palette = palette_at(self);

        if (palette == 0) {
            break;
        }
        (void)EffectColorsCopy(1, palette);
        self++;
    } while (!past_list(self));
    wr8(actor_colour_order + order_at, ORDER_FLASH_END);
    return rd16(actor_now);
}

/*
 * @routine C2:11EC ActorColourFlashEnd
 * WHAT IT DOES: Ends a flash: the actor's own palettes are to be loaded again at the next turn.
 * HOW: Writes the order $80 in the record's first order, also when the flash came from its second.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record.
 */
u16 ActorColourFlashEnd(void)
{
    u16 self = rd16(actor_now);

    wr8(actor_colour_order + self, ORDER_LOAD);
    return self;
}
