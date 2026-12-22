/* Event orders that choose which way the event goes, and the ones that do nothing. */
#include "som.h"

/*
 * @routine C1:EFFA EventOrderIfHeroLeads
 * WHAT IT DOES: Event order $38: does the next order only if a certain hero is led.
 * HOW: The byte behind the order is the hero, from 0. Otherwise two bytes more are passed.
 * WAITS: no.
 * Entry: a is noted at $0000. Exit: nothing.
 */
void EventOrderIfHeroLeads(u8 a)
{
    wr8(scratch_a, a);
    u16 next = (u16)(rd16(event_pointer) + 2);
    u8 hero = rd8(led_hero + 1) >> 1;
    if (hero != rd8(scratch_f)) {
        next = (u16)(next + 2);
    }
    wr16(event_pointer, next);
    EventRun(LO(next));
}

/*
 * @routine C1:F06F EventOrderIfPlayer
 * WHAT IT DOES: Event order $3B: does the next order only if a certain player has a certain hero.
 * HOW: The byte behind the order has the player, 1 to 3, in the high digit and the hero, 1 to 3, in the
 * low one, made into his bit. With player 0 the first whose byte has bit 7 is meant, but there the
 * original jumps back too far: it takes that byte for the hero's bit and looks again, until something
 * else clears bit 7; only the third player comes through. With hero 0 the test is whether the player has
 * none. If it fails two bytes more are passed.
 * WAITS: with player 0, for bit 7 of the first two players' bytes to go away.
 * Entry: y handed through. Exit: nothing.
 */
void EventOrderIfPlayer(u8 y)
{
    u8 wanted = rd8(scratch_f) & 0x0F;
    if (wanted == 3) {
        wanted = 4;
    }
    u8 has;
    for (;;) {
        wr8(scratch_c, wanted);
        u8 player = rd8(scratch_f) >> 4;
        if (player == 0) {
            wanted = rd8(player_hero_bits);
            if (!(wanted & 0x80)) {
                wanted = rd8(player_hero_bits + 1);
            }
            if (wanted & 0x80) {
                continue;
            }
            has = rd8(player_hero_bits + 2);
        } else {
            has = rd8(player == 1 ? player_hero_bits : player == 2 ? (player_hero_bits + 1) : (player_hero_bits + 2));
        }
        break;
    }
    wr8(scratch_d, has);

    bool passed;
    wanted = rd8(scratch_c);
    has = rd8(scratch_d);
    if (wanted != 0) {
        passed = (wanted & has) != 0;
    } else {
        passed = has == 0;
    }
    wr16(event_pointer, (u16)(rd16(event_pointer) + (passed ? 2 : 4)));
    EventRun(y);
}

/*
 * @routine C1:F0C6 EventOrderIfPlayers
 * WHAT IT DOES: Event order $3C: does the next order only if a certain number of players have heroes.
 * HOW: Counts the players from the first one on, up to one without a hero. If the number is not the byte
 * behind the order two bytes more are passed.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderIfPlayers(void)
{
    u8 players = 0;
    while (players < 3 && rd8(player_hero_bits + players) != 0) {
        players++;
    }
    u16 next = (u16)(rd16(event_pointer) + 2);
    if (players != rd8(scratch_f)) {
        next = (u16)(next + 2);
    }
    wr16(event_pointer, next);
    EventRun(LO(next));
}

/*
 * @routine C1:F1F1 EventOrderIfValue
 * WHAT IT DOES: Event orders $49 to $4E: do the next order only if a value in somebody's record fits.
 * HOW: Behind the order stand who (0 the led hero, from $80 on the event's actor, or a number from 1),
 * the place in the second half of the record, and a number. $49: at least the number; $4A: at most;
 * $4B: a bit in common; $4C: either is not 0; $4D: not the same; $4E: the same. If it does not fit two
 * bytes more are passed, and the pointer is stored twice.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderIfValue(void)
{
    enum { AT_LEAST = 1, AT_MOST, COMMON_BIT, NOT_ZERO, DIFFERENT };

    wr16(scratch_c, rd16(rd24(event_pointer) + 2));
    u16 record = rd16(led_hero);
    u16 number = rd16(scratch_f) & 0x00FF;
    if (number != 0) {
        record = rd16(event_object);
        if (number < 0x80) {
            record = (u16)((number - 1) << 9);
        }
    }
    u16 place = W(HI(record | 0x0100), rd8(scratch_c));
    wr8(scratch_c, rd8(object_state + place));

    u8 test = rd8(scratch_e) & 7;
    u8 value = rd8(scratch_c);
    u8 with = rd8(scratch_d);
    bool fits;
    switch (test) {
    case AT_LEAST:
        fits = value >= with;
        break;
    case AT_MOST:
        fits = value <= with;
        break;
    case COMMON_BIT:
        fits = (value & with) != 0;
        break;
    case NOT_ZERO:
        fits = (value | with) != 0;
        break;
    case DIFFERENT:
        fits = value != with;
        break;
    default:
        fits = value == with;
        break;
    }
    u16 next = rd16(event_pointer);
    if (!fits) {
        next = (u16)(next + 6);
        wr16(event_pointer, next);
    } else {
        next = (u16)(next + 4);
    }
    wr16(event_pointer, next);
    EventRun(2);
}

/*
 * @routine C1:F0E9 EventOrderNothing3D
 * WHAT IT DOES: Event order $3D: nothing.
 * HOW: The order is not passed either, so an event that has it stands still there.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderNothing3D(void)
{
}

/*
 * @routine C1:F0EA EventOrderNothing3E
 * WHAT IT DOES: Event order $3E: nothing.
 * HOW: As the order $3D.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderNothing3E(void)
{
}

/*
 * @routine C1:F0EB EventOrderNothing3F
 * WHAT IT DOES: Event order $3F: nothing.
 * HOW: As the order $3D.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderNothing3F(void)
{
}

/*
 * @routine C1:F1CB EventOrderNothing44
 * WHAT IT DOES: Event order $44: nothing.
 * HOW: As the order $3D.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderNothing44(void)
{
}

/*
 * @routine C1:F1CC EventOrderNothing45
 * WHAT IT DOES: Event order $45: nothing.
 * HOW: As the order $3D.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderNothing45(void)
{
}

/*
 * @routine C1:F1CD EventOrderNothing46
 * WHAT IT DOES: Event order $46: nothing.
 * HOW: As the order $3D.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderNothing46(void)
{
}

/*
 * @routine C1:F1CE EventOrderNothing47
 * WHAT IT DOES: Event order $47: nothing.
 * HOW: As the order $3D.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderNothing47(void)
{
}

/*
 * @routine C1:F279 EventOrderNothing4F
 * WHAT IT DOES: Event order $4F: nothing.
 * HOW: As the order $3D.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderNothing4F(void)
{
}
