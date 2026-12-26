/* event_tests.c: event orders that choose which way the event goes, and the ones that do nothing. */
#include "engine/event_orders.h"

/* A test that does not hold makes the event pass the order behind it. In the original that is always two bytes: an end or a return is
   followed there by one that nothing reads, which the converter leaves out (tools/convert/object_life.c). */
EventGoes EventChoose(const u8 *order, int bytes, bool holds)
{
    enum { END = 0x00, RETURN = 0x02 };
    const u8 behind = order[bytes];
    const int passed = behind == END || behind == RETURN ? 1 : 2;

    EventPass(holds ? bytes : bytes + passed);
    return EVENT_GOES_ON;
}

/*
 * @routine C1:EFFA EventOrderIfHeroLeads
 * WHAT IT DOES: Event order $38: does the next order only if a certain hero, by his number from 0, is led.
 */
EventGoes EventOrderIfHeroLeads(const u8 *order)
{
    return EventChoose(order, 2, actor_number(g.led_hero) == order[1]);
}

/*
 * @routine C1:F06F EventOrderIfPlayer
 * WHAT IT DOES: Event order $3B: does the next order only if a certain player has a certain hero.
 * HOW: The byte has the player, 1 to 3, in the high digit and the hero, 1 to 3, in the low one. With hero 0 the test is whether the player
 * has none. With player 0 the first whose buttons do not count was meant, but there the original jumps back too far and stands
 * still for ever; only when that is neither the first nor the second does it come through, with the third. No event has this
 * order, and here player 0 is the third in any case.
 */
EventGoes EventOrderIfPlayer(const u8 *order)
{
    enum { THIRD = 2 };
    int player = order[1] >> 4;
    int hero = order[1] & 0x0F;
    u8 wanted = (u8)(hero == 3 ? 4 : hero);
    u8 has = g.player_hero_bits[player == 1 ? 0 : player == 2 ? 1 : THIRD];

    return EventChoose(order, 2, wanted != 0 ? (wanted & has) != 0 : has == 0);
}

/*
 * @routine C1:F0C6 EventOrderIfPlayers
 * WHAT IT DOES: Event order $3C: does the next order only if a certain number of players have heroes, counted from the first one on up to
 * one without.
 */
EventGoes EventOrderIfPlayers(const u8 *order)
{
    int players = 0;

    while (players < COUNT(g.player_hero_bits) && g.player_hero_bits[players] != 0) {
        players++;
    }
    return EventChoose(order, 2, players == order[1]);
}

/* Event order $3F, which the original does not have: does the next order only if the party has no weapon of a kind. The third byte says
   nothing. */
EventGoes EventOrderIfWeaponMissing(const u8 *order)
{
    return EventChoose(order, 3, g.pack[PACK_WEAPONS + order[1]].thing == PACK_FREE);
}

/*
 * @routine C1:F1F1 EventOrderIfValue
 * WHAT IT DOES: Event orders $49 to $4E: do the next order only if a value of somebody fits.
 * HOW: Behind the order stand who, which of his values, and a number. $49: at least the number; $4A: at most; $4B: a bit in common; $4C:
 * either is not 0; $4D: not the same; $4E: the same.
 */
EventGoes EventOrderIfValue(const u8 *order)
{
    enum { AT_LEAST = 0x49, AT_MOST, COMMON_BIT, NOT_ZERO, DIFFERENT };
    u8 value = EventValueOf(EventWhom(order[1]), order[2]);
    u8 number = order[3];

    switch (order[0]) {
    case AT_LEAST:
        return EventChoose(order, 4, value >= number);
    case AT_MOST:
        return EventChoose(order, 4, value <= number);
    case COMMON_BIT:
        return EventChoose(order, 4, (value & number) != 0);
    case NOT_ZERO:
        return EventChoose(order, 4, (value | number) != 0);
    case DIFFERENT:
        return EventChoose(order, 4, value != number);
    default:                                    /* $4E */
        return EventChoose(order, 4, value == number);
    }
}

/*
 * @routine C1:F1CB EventOrderNothing44
 * @routine C1:F1CC EventOrderNothing45
 * @routine C1:F1CD EventOrderNothing46
 * @routine C1:F1CE EventOrderNothing47
 * @routine C1:F279 EventOrderNothing4F
 * WHAT IT DOES: Event orders $3E and $3F, $44 to $47 and $4F: nothing. The order is not passed either, so an event that has one stands
 * still there; none has.
 */
EventGoes EventOrderNothing(const u8 *order)
{
    (void)order;
    return EVENT_RESTS;
}
