/* A boss with a loose part that rides on it: its start, its choice of moves and attacks. */
#include "som.h"

enum { FAR = 4 };

/* The script a table has for the direction the character is in. */
static struct r_a16_c script_by_direction(u32 table, u16 self)
{
    u16 direction = rd16(actor_hero_direction + self);

    return (struct r_a16_c){ rd16(table + (u16)(direction << 1)), false };
}

/* The attack: rarely the far one from afar, near by one of three by chance. */
static struct r_a16_c attack_from(u16 far_script, u32 first, u32 second, u16 third)
{
    u16 self = ActorLookAtNearestFour();
    struct r_a16_x16 away = ActorDistanceSteps((u8)rd16(actor_nearest_hero + self));
    u16 pick;

    if (away.a >= FAR) {
        pick = ActorRandom(0).a;
        return (struct r_a16_c){ pick != 0 ? pick : far_script, pick != 0 };
    }
    pick = ActorRandom(2).a;
    self = rd16(actor_now);
    if (pick == 0) {
        return script_by_direction(first, self);
    }
    if (pick == 1) {
        return script_by_direction(second, self);
    }
    return (struct r_a16_c){ third, false };
}

/*
 * @routine C2:4143 EnemyRiderPartFollow
 * WHAT IT DOES: Keeps the loose part on its boss, a little higher on the screen.
 * HOW: The place of the record in $B0 is taken over, the place on the screen less 8.
 * WAITS: no.
 * Entry: part, the part's record. Exit: nothing.
 */
void EnemyRiderPartFollow(u16 part)
{
    u16 boss = rd16(actor_owner + part);

    wr16(actor_map_x + part, rd16(actor_map_x + boss));
    wr16(actor_map_y + part, rd16(actor_map_y + boss));
    wr16(actor_screen_y + part, (u16)(rd16(actor_screen_y + boss) - 8));
}

#if !JP
/*
 * @routine C2:41F8 EnemyRiderStartMarked
 * WHAT IT DOES: Start of the boss with the loose part in the US version.
 * HOW: The record's $A2 is set to $C7, then it runs on into the start proper. In the Japanese version the
 * boss starts with that at once.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyRiderStartMarked(u16 self)
{
    ActorSetPictureC7(self);
    EnemyRiderStart(self);
}
#endif

/*
 * @routine C2:41FB EnemyRiderStart
 * WHAT IT DOES: Start of the boss: height 16, first mode, and its loose part is made.
 * HOW: The part is an actor of its own that keeps this boss's record in $B0. If no actor is free the maker
 * hands back 9 in place of a record, and the word goes to $7E:00B9.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyRiderStart(u16 self)
{
    u16 part;

    wr16(actor_altitude + self, 0x0010);
    wr16(actor_mode + self, 0);
    part = ActorMake(at_EnemySecondPartUpdate, 0x3801).x;
    wr16(actor_owner + part, rd16(actor_now));
}

/*
 * @routine C2:4213 EnemyRiderChooseMove
 * WHAT IT DOES: Picks the boss's next move by the direction of the nearest character.
 * HOW: In the first mode it looks whether half the hit points are gone, which changes to the second mode ($7E
 * is 0 or 8). A table has a row of four scripts for each mode.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyRiderChooseMove(void)
{
    struct r_a16_x16_y16 nearest = ActorFindNearestHero();
    struct r_a16_x16 side;
    u16 entry;

    wr16(actor_nearest_hero + nearest.x, nearest.a);
    side = ActorHeroDirection4((u8)nearest.a);
    wr16(actor_hero_direction + side.x, side.a);
    if (rd16(actor_mode + side.x) == 0) {
        (void)EnemyTwoPartGetAngry(side.x);
    }
    entry = (u16)(rd16(actor_hero_direction + side.x) << 1);
    entry = (u16)(entry + rd16(actor_mode + side.x));
    return rd16(rider_moves + entry);
}

/*
 * @routine C2:4235 EnemyRiderChooseAttack
 * WHAT IT DOES: Picks the boss's next attack.
 * HOW: Each mode has its own scripts. From four blocks of 16 on it attacks one time in 256. Nearer there are
 * three chances alike: two tables by direction and one script for all directions.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: false and the script's address, or true for no attack.
 */
struct r_a16_c EnemyRiderChooseAttack(u16 self)
{
    if (rd16(actor_mode + self) == 0 && !EnemyTwoPartGetAngry(self)) {
        return attack_from(VER(0xD4B3, 0xD45B), rider_attacks_a, rider_attacks_b, VER(0xD4B5, 0xD45D));
    }
    return attack_from(VER(0xD4CB, 0xD473), rider_attacks_c, rider_attacks_d, VER(0xD4CD, 0xD475));
}

/*
 * @routine C2:42D3 EnemyRiderHitScript
 * WHAT IT DOES: Names the script that runs when the boss was hit.
 * HOW: The script is at $D46D in the first mode and at $D46F in the second (Japan: $D415 and $D417).
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the script's address.
 */
u16 EnemyRiderHitScript(u16 self)
{
    return rd16(actor_mode + self) == 0 ? VER(0xD46D, 0xD415) : VER(0xD46F, 0xD417);
}

/*
 * @routine C2:42E0 EnemyRiderNothing
 * WHAT IT DOES: Nothing: the boss has no doings of its own at its end.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyRiderNothing(void)
{
}
