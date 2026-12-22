/* Which hero a player goes over to when he changes. */
#include "som.h"

enum { HERO_1 = 0x000, HERO_2 = 0x200, HERO_3 = 0x400 };

/*
 * @routine C2:A943 ObjectFindOtherHero
 * WHAT IT DOES: Finds the hero a player can take instead of his own.
 * HOW: Asks for both others whether they are free. If both are, they take turns by a bit
 * that is turned over each time.
 * WAITS: no.
 * Entry: the player, 0 to 2. Exit: the record of the other hero, that of his own, false;
 * or, if none is free, the record asked last, his own, and true.
 */
struct r_x16_y16_c ObjectFindOtherHero(u8 x)
{
    enum { FIRST_FREE = 1, SECOND_FREE = 2 };
    u16 own = (u16)((rd8(DP(player_hero_bits, x)) & 6) << 8);
    u16 first = own == HERO_1 ? HERO_2 : HERO_1;
    u16 second = own == HERO_1 || own == HERO_2 ? HERO_3 : HERO_2;

    wr8(scratch_a, 0);
    if (!ObjectHeroIsTaken(first)) {
        inc8(scratch_a);
    }
    if (!ObjectHeroIsTaken(second)) {
        inc8(scratch_a);
        inc8(scratch_a);
    }

    u8 free = rd8(scratch_a);
    if (free == 0) {
        return (struct r_x16_y16_c){ second, own, true };
    }
    bool take_first = free == FIRST_FREE;
    if (free != FIRST_FREE && free != SECOND_FREE) {
        u8 turn = rd8(hero_change_turn) ^ 1;
        wr8(hero_change_turn, turn);
        take_first = turn & 1;
    }
    return (struct r_x16_y16_c){ take_first ? first : second, own, false };
}

/*
 * @routine C2:A9F4 ObjectHeroIsTaken
 * WHAT IT DOES: Tells if a player cannot take a hero.
 * HOW: He has to be in play, led by nobody, with $E08C at 0, and without the ailments
 * $C160.
 * WAITS: no.
 * Entry: the hero's record. Exit: true if he cannot be taken.
 */
bool ObjectHeroIsTaken(u16 x)
{
    u8 state = rd8(object_state + x);
    if (state == 0 || (state & 0x80)) {
        return true;
    }
    u8 busy = rd8(object_player + x);
    busy |= rd8(object_player_waits + x);
    if (busy != 0) {
        return true;
    }
    return (rd16(actor_condition_now + x) & 0xC160) != 0;
}
