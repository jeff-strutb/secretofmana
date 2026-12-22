/* A great enemy with a second part that is an actor of its own: its moves, its anger, the part's picture. */
#include "som.h"

enum { ANGRY = 8, FACING = 0x00C0 };

/*
 * An attack for the nearest character: too far away, one script at one chance in 256 or none; else one of
 * three lists by chance, and in it the script for the character's direction.
 */
static struct r_a16_c choose_attack(u16 far_script, u32 first, u32 second, u32 third)
{
    u16 self = ActorLookAtNearestFour();
    struct r_a16_x16_y16_z pick;
    u32 list;

    if (ActorDistanceSteps((u8)rd16(actor_nearest_hero + self)).a >= 4) {
        pick = ActorRandom(0);
        return pick.z ? (struct r_a16_c){ far_script, false } : (struct r_a16_c){ pick.a, true };
    }
    pick = ActorRandom(2);
    self = rd16(actor_now);
    list = pick.a == 0 ? first : pick.a == 1 ? second : third;
    return (struct r_a16_c){ rd16(list + (u16)(rd16(actor_hero_direction + self) << 1)), false };
}

#if !JP
/*
 * @routine C2:3F78 EnemyTwoPartStartFirstLook
 * WHAT IT DOES: Start of this enemy in the US version.
 * HOW: Sets the byte $C7 in the record ($A2), which the Japanese version does not do, then starts as there.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: nothing.
 */
void EnemyTwoPartStartFirstLook(u16 self)
{
    ActorSetPictureC7(self);
    EnemyTwoPartStart(self);
}
#endif

/*
 * @routine C2:3F7B EnemyTwoPartStart
 * WHAT IT DOES: Start of this enemy: a height of 16, not angry, and the second part.
 * HOW: The part keeps this enemy's record in $B0. That there may be no free actor is not looked at.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: nothing.
 */
void EnemyTwoPartStart(u16 self)
{
    u16 part;

    wr16(actor_altitude + self, 0x0010);
    wr16(actor_mode + self, 0);
    part = ActorMake(at_EnemySecondPartUpdate, 0x3801).x;
    wr16(actor_owner + part, rd16(actor_now));
}

/*
 * @routine C2:3F93 EnemyTwoPartChooseMove
 * WHAT IT DOES: Picks the enemy's next move.
 * HOW: Looks whether it gets angry first. The move is by the direction of the nearest character, out of four;
 * the angry enemy has four of its own. The character's number goes into the record the search hands back,
 * which is that of the third character if that one is not in play.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyTwoPartChooseMove(void)
{
    struct r_a16_x16_y16 nearest = ActorFindNearestHero();
    struct r_a16_x16 direction;
    u16 self;
    u16 at;

    wr16(actor_nearest_hero + nearest.x, nearest.a);
    direction = ActorHeroDirection4((u8)nearest.a);
    self = direction.x;
    wr16(actor_hero_direction + self, direction.a);
    if (rd16(actor_mode + self) == 0) {
        (void)EnemyTwoPartGetAngry(self);
    }
    at = (u16)(rd16(actor_hero_direction + self) << 1);
    at = (u16)(at + rd16(actor_mode + self));
    return rd16(two_part_moves + at);
}

/*
 * @routine C2:3FB5 EnemyTwoPartGetAngry
 * WHAT IT DOES: Makes the enemy angry once it has lost half its hit points.
 * HOW: Compares half of the word at $184 with the one at $182. Angry, it has 8 in $7E and stands at height
 * 32; the second form ($42 not 0) stands at 40 in the Japanese version.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: true if it is angry now.
 */
bool EnemyTwoPartGetAngry(u16 self)
{
    u16 half = (u16)(rd16(actor_hit_points_full + self) >> 1);

    if (half < rd16(actor_hit_points + self)) {
        return false;
    }
    wr16(actor_mode + self, ANGRY);
    if (rd16(actor_variant + self) == 0) {
        wr16(actor_altitude + self, 0x0020);
    } else {
        wr16(actor_altitude + self, VER(0x0020, 0x0028));
    }
    return true;
}

/*
 * @routine C2:3FD9 EnemyTwoPartChooseAttack
 * WHAT IT DOES: Picks the enemy's attack.
 * HOW: Looks whether it is or gets angry; either way the choice goes alike, with scripts of its own for each.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: the script's address, and true if there is no attack now.
 */
struct r_a16_c EnemyTwoPartChooseAttack(u16 self)
{
    if (rd16(actor_mode + self) == 0 && !EnemyTwoPartGetAngry(self)) {
        return choose_attack(0xD25C, two_part_attacks_first, two_part_attacks_second, two_part_attacks_third);
    }
    return choose_attack(0xD270, two_part_angry_first, two_part_angry_second, two_part_angry_third);
}

/*
 * @routine C2:4083 EnemyTwoPartLookUpStruck
 * WHAT IT DOES: Looks up the script for the enemy when it is struck.
 * HOW: D226 in bank C2, or D228 when it is angry.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: the script's address.
 */
u16 EnemyTwoPartLookUpStruck(u16 self)
{
    return rd16(actor_mode + self) == 0 ? 0xD226 : 0xD228;
}

/*
 * @routine C2:4090 EnemyTwoPartNothing
 * WHAT IT DOES: Nothing.
 * HOW: A plain return, for the place in the description at $78.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyTwoPartNothing(void)
{
}

/*
 * @routine C2:4091 EnemySecondPartUpdate
 * WHAT IT DOES: The state routine of the second part.
 * HOW: The state in $94 picks one of two routines.
 * WAITS: no.
 * Entry: self, the part's record. Exit: true when it is over.
 */
bool EnemySecondPartUpdate(u16 self)
{
    return EnemySecondPartStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:409D EnemySecondPartStart
 * WHAT IT DOES: First frame of the second part.
 * HOW: Animation $34 on the ground, and the routine that moves it with its enemy. The US version also sets
 * the byte $C7 in the record ($A2).
 * WAITS: no.
 * Entry: nothing. Exit: true when it is over.
 */
bool EnemySecondPartStart(void)
{
    u16 self = rd16(actor_now);

#if !JP
    ActorSetPictureC7(self);
#endif
    wr16(actor_altitude + self, 0);
    wr16(actor_move_choice + self, 0x0034);
    ActorSetAnimation(0x0034, self);
    wr16(actor_in_use + self, 1);
    (void)inc16(actor_state + self);
    wr16(actor_script_place + self, 0);
    wr16(actor_hero_direction + self, 0);
    wr16(actor_move_routine + self, at_EnemyRiderPartFollow);
    return EnemySecondPartWatch();
}

/*
 * @routine C2:40C3 EnemySecondPartWatch
 * WHAT IT DOES: Gives the second part the picture that goes with what its enemy is doing.
 * HOW: Only when the enemy's step ($7A) or the direction it looks in ($AB) has changed. The step picks an
 * animation from the list for the enemy's form: 0 leaves the picture as it is, $FF hides the part. A third
 * list says how it is mirrored. The part is over when the enemy is two states into its end.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is over.
 */
bool EnemySecondPartWatch(void)
{
    u16 self = rd16(actor_now);
    u16 owner = rd16(actor_owner + self);
    u16 step;
    u16 animation;
    u16 flags;

    if (rd16(actor_state + owner) >= 6) {
        return true;
    }
    wr16(actor_scratch_5, rd16(actor_step + owner));
    wr16(actor_scratch_6, rd16(actor_hero_direction + owner));
    step = rd16(actor_scratch_5);
    if (step == rd16(actor_script_place + self)) {
        u16 direction = rd16(actor_scratch_6);

        if (direction == rd16(actor_hero_direction + self)) {
            return false;
        }
    }
    wr16(actor_script_place + self, rd16(actor_scratch_5));
    wr16(actor_hero_direction + self, rd16(actor_scratch_6));
    if (rd16(actor_variant + owner) == 0) {
        animation = rd16(second_part_animations + rd16(actor_script_place + self));
    } else {
        animation = rd16(second_part_animations_other + rd16(actor_script_place + self));
    }
    animation &= 0x00FF;
    if (animation == 0) {
        return false;
    }
    self = rd16(actor_now);
    if (animation == 0x00FF) {
        wr16(actor_in_use + self, 0);
        return false;
    }
    ActorSetAnimation(animation, self);
    wr16(actor_scratch_1, (u16)(rd16(second_part_mirrors + rd16(actor_script_place + self)) & FACING));
    self = rd16(actor_now);
    flags = (u16)(rd16(actor_look + self) & ~FACING);
    flags |= rd16(actor_scratch_1);
    wr16(actor_look + self, flags);
    wr16(actor_in_use + self, 1);
    return false;
}
