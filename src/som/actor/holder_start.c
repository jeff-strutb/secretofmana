/* The boss that catches a character: its start with the row of parts behind it, and its choice of steps. */
#include "som.h"

enum { PLAIN = 0x1801, PLAIN_BEHIND = 0x3801 };

/* One more part: it belongs to the actor noted at `owner_at`, with the first angle and width of its swing. */
static u16 add_part(u16 routine, u16 kind, u32 owner_at, u16 angle, u16 width)
{
    u16 part = ActorMake(routine, kind).x;

    wr16(actor_owner + part, rd16(owner_at));
    wr16(actor_script_place + part, angle);
    wr16(actor_start_routine + part, width);
    return part;
}

#if !JP
/*
 * @routine C2:74F9 EnemyHolderStartMarked
 * WHAT IT DOES: Start of the catching boss in the American version.
 * HOW: Sets $A2 of the record to $C7 first, then goes on into the common start.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyHolderStartMarked(u16 self)
{
    ActorSetPictureC7(self);
    EnemyHolderStart(self);
}
#endif

/*
 * @routine C2:74FC EnemyHolderStart
 * WHAT IT DOES: Start of the catching boss: notes the middle of its flight, puts it on the ground and makes
 * the row of parts that trail behind it.
 * HOW: Each part is an actor whose $B0 names the one before it, the first one's the boss. Their swing starts
 * 204 of 1024 apart ($B2) and grows wider from part to part ($B4: 1, 2, 4, then 8). There are seven parts, or
 * eight for the first variant; the last two are of the second kind, with their form 0 or 1 in $42. If no
 * actor is free the maker hands back 9 in place of a record, and the words go there all the same.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyHolderStart(u16 self)
{
    u16 part;

    wr16(boss_own_word_1, rd16(actor_map_x + self));
    wr16(boss_own_word_2, rd16(actor_map_y + self));
    wr16(actor_body_size + self, 2);
    wr16(actor_plane + self, 2);
    wr16(actor_altitude + self, 0);

    wr16(actor_scratch_1, add_part(at_EnemyTrailUpdate, PLAIN, actor_now, 0x0000, 1));
    wr16(actor_scratch_1, add_part(at_EnemyTrailUpdate, PLAIN, actor_scratch_1, 0x00CC, 2));
    wr16(actor_scratch_1, add_part(at_EnemyTrailUpdate, PLAIN_BEHIND, actor_scratch_1, 0x0198, 4));
    wr16(actor_scratch_1, add_part(at_EnemyTrailUpdate, PLAIN_BEHIND, actor_scratch_1, 0x0264, 8));
    wr16(actor_scratch_1, add_part(at_EnemyTrailUpdate, PLAIN_BEHIND, actor_scratch_1, 0x0330, 8));
    if (rd16(actor_variant + rd16(actor_now)) == 0) {
        wr16(actor_scratch_1, add_part(at_EnemyTrailUpdate, PLAIN_BEHIND, actor_scratch_1, 0x03FC, 8));
    }

    part = add_part(at_EnemyTrailTurningUpdate, PLAIN_BEHIND, actor_scratch_1, 0x04C8, 8);
    wr16(actor_variant + part, 0);
    wr16(actor_scratch_1, part);
    part = add_part(at_EnemyTrailTurningUpdate, PLAIN_BEHIND, actor_scratch_1, 0x0594, 8);
    wr16(actor_variant + part, 1);
    wr16(actor_scratch_1, part);
}

/*
 * @routine C2:7605 EnemyHolderChooseStep
 * WHAT IT DOES: Picks the direction of the boss's next step, turning by a quarter at most.
 * HOW: One time in four the script for the direction it has already ($AB). Else the direction of the nearest
 * character, one of four, is taken; if that is just opposite, the one before or after it by chance.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the step's script.
 */
u16 EnemyHolderChooseStep(void)
{
    enum { OPPOSITE = 2 };
    u16 self, hero, wanted, turn;

    if (ActorRandom(3).a == 0) {
        self = rd16(actor_now);
        return rd16(holder_steps_same + (u16)(rd16(actor_hero_direction + self) << 1));
    }

    hero = ActorFindNearestHero().a;
    self = rd16(actor_now);
    wr16(actor_nearest_hero + self, hero);
    (void)ActorHeroDirection4((u8)hero);
    wanted = rd16(picture_scratch_2);
    wr16(actor_scratch_1, wanted);
    self = rd16(actor_now);
    turn = (u16)(wanted - rd16(actor_hero_direction + self));
    if (turn & 0x8000) {
        turn = (u16)((turn ^ rd16(word_ones)) + 1);
    }
    if (turn == OPPOSITE) {
        if (ActorRandom(1).a == 0) {
            wr16(actor_scratch_1, (rd16(actor_scratch_1) + 1) & 3);
        } else {
            wr16(actor_scratch_1, (rd16(actor_scratch_1) - 1) & 3);
        }
    }
    wanted = rd16(actor_scratch_1);
    self = rd16(actor_now);
    wr16(actor_hero_direction + self, wanted);
    return rd16(holder_steps_turned + (u16)(wanted << 1));
}
