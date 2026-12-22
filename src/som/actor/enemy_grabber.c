/* A boss that lifts a character off the ground: its start, its moves and attacks, the lift and its flight. */
#include "som.h"

enum { HERO_RECORDS = 0xE000 };

/* Where a character's record of $200 bytes stands. */
static u16 hero_record(u16 hero)
{
    u16 swapped = (u16)(hero << 8 | hero >> 8);

    return (u16)((u16)(swapped << 1) + HERO_RECORDS);
}

/* One of a few scripts by chance: `last` is the highest number that may come up. */
static struct r_a16_c random_script(u32 scripts, u8 last)
{
    u16 pick = ActorRandom(last).a;

    return (struct r_a16_c){ rd16(scripts + (u16)(pick << 1)), false };
}

/* Adds an amount to a speed, both of them a fraction word and a whole word. */
static void speed_up(u32 speed_part, u32 speed, u32 more_part, u32 more)
{
    bool carry = false;
    u16 now = rd16(speed_part);

    wr16(speed_part, add16(now, rd16(more_part), &carry));
    now = rd16(speed);
    wr16(speed, add16(now, rd16(more), &carry));
}

/*
 * @routine C2:6B1B EnemyGrabberStart
 * WHAT IT DOES: Start of the boss that lifts characters.
 * HOW: Height 64. All variants but the first get 1 in the lowest two bits of the look word at $98.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyGrabberStart(u16 self)
{
    wr16(actor_altitude + self, 0x0040);
    if (rd16(actor_variant + self) != 0) {
        u16 look = (u16)(rd16(actor_look + self) & 0xFFFC);

        wr16(actor_look + self, look | 0x0001);
    }
}

/*
 * @routine C2:6B33 EnemyGrabberChooseMove
 * WHAT IT DOES: Picks the boss's next move.
 * HOW: With $7E of the record at 0 one time in three a fixed script, else one by the direction of the nearest
 * character. With $7E set one of two fixed scripts, the second one time in four.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyGrabberChooseMove(void)
{
    u16 self = ActorLookAtNearestFour();

    if (rd16(actor_mode + self) != 0) {
        return ActorRandom(3).a != 0 ? VER(0xE5DC, 0xE600) : VER(0xE5D9, 0xE5FD);
    }
    if (ActorRandom(2).a == 0) {
        return VER(0xE5D6, 0xE5FA);
    }
    self = rd16(actor_now);
    return rd16(grabber_moves + (u16)(rd16(actor_hero_direction + self) << 1));
}

/*
 * @routine C2:6B63 EnemyGrabberChooseAttack
 * WHAT IT DOES: Picks the boss's next attack.
 * HOW: With $7E of the record at 0: within four steps of 16 of the character and in directions 0 to 2 a
 * script by direction, else a fixed one. With $7E set one of three scripts by chance for the first variant,
 * one of six for the others.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, and false.
 */
struct r_a16_c EnemyGrabberChooseAttack(void)
{
    u16 self = ActorLookAtNearestFour();

    if (rd16(actor_mode + self) != 0) {
        if (rd16(actor_variant + self) != 0) {
            return random_script(grabber_attacks_other, 5);
        }
        return random_script(grabber_attacks_first, 2);
    }

    struct r_a16_x16 far = ActorDistanceSteps((u8)rd16(actor_nearest_hero + self));
    if (far.a < 4) {
        u16 direction = rd16(actor_hero_direction + far.x);

        if (direction != 3) {
            return (struct r_a16_c){ rd16(grabber_attacks_near + (u16)(direction << 1)), false };
        }
    }
    return (struct r_a16_c){ VER(0xE5F0, 0xE614), false };
}

/*
 * @routine C2:6BAD EnemyGrabberNothing
 * WHAT IT DOES: Nothing: the boss has no routine of its own for this field of its record.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyGrabberNothing(void)
{
}

/*
 * @routine C2:6BAE EnemyGrabberShoot
 * WHAT IT DOES: Sends out a shot that follows the character the boss is after.
 * HOW: The shot is an actor of its own. It starts 32 dots above the boss's place with a speed taken from a
 * table by the character's direction, and is told his number ($A9) and the boss's record ($B0). With no actor
 * free there is no shot.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyGrabberShoot(u16 self)
{
    u16 entry;

    wr16(actor_scratch_1, rd16(actor_map_x + self));
    wr16(actor_scratch_2, rd16(actor_map_y + self));
    wr16(actor_scratch_5, rd16(actor_nearest_hero + self));
    wr16(actor_scratch_6, self);
    entry = (u16)(rd16(actor_hero_direction + self) << 2);
    wr16(actor_scratch_3, rd16(grabber_shot_steering + entry));
    wr16(actor_scratch_4, rd16(grabber_shot_steering + 2 + entry));

    struct r_x16_c shot = ActorMake(at_EnemyGrabberShotUpdate, 0xA901);
    if (shot.c) {
        return;
    }
    wr16(actor_map_x + shot.x, rd16(actor_scratch_1));
    wr16(actor_map_y + shot.x, (u16)(rd16(actor_scratch_2) - 0x0020));
    wr16(actor_speed_x + shot.x, rd16(actor_scratch_3));
    wr16(actor_speed_y + shot.x, rd16(actor_scratch_4));
    wr16(actor_nearest_hero + shot.x, rd16(actor_scratch_5));
    wr16(actor_owner + shot.x, rd16(actor_scratch_6));
}

/*
 * @routine C2:6BFF EnemyGrabberMakePuff
 * WHAT IT DOES: Makes a short picture where the boss is, at the boss's height.
 * HOW: An actor of its own, with the lowest two bits of the boss's look word in its kind. If none is free the
 * maker hands back 9 in place of a record, and the words go to that place all the same.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyGrabberMakePuff(u16 self)
{
    u16 kind, puff;

    wr16(actor_scratch_1, rd16(actor_map_x + self));
    wr16(actor_scratch_2, rd16(actor_map_y + self));
    wr16(actor_scratch_3, rd16(actor_altitude + self));
    wr16(actor_scratch_4, self);
    kind = (u16)((rd16(actor_look + self) & 0x0003) | 0xA920);
    puff = ActorMake(at_EnemyGrabberPuffUpdate, kind).x;
    wr16(actor_map_x + puff, rd16(actor_scratch_1));
    wr16(actor_map_y + puff, rd16(actor_scratch_2));
    wr16(actor_altitude + puff, rd16(actor_scratch_3));
    wr16(actor_owner + puff, rd16(actor_scratch_4));
}

/*
 * @routine C2:6C35 EnemyGrabberLift
 * WHAT IT DOES: Takes hold of the character the boss is after and carries him along, 24 dots off the ground.
 * HOW: Only if none of the conditions $C568 is on him and field $60 of his record is 0. Animation $19 goes to
 * $1E5, bit 0 is set in $190, $1B4 becomes $20, his height 24, and his place the boss's, one dot lower.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyGrabberLift(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));

    if ((rd16(actor_conditions + hero) & 0xC568) == 0 && rd8(actor_effect + hero) == 0) {
        wr8(actor_act_wanted + hero, 0x19);
        set8(actor_conditions + hero, 0x01);
        wr8(actor_held_time + hero, 0x20);
        wr8(actor_height + hero, 0x18);
        wr16(hero_x + hero, rd16(actor_map_x + self));
        wr16(hero_y + hero, (u16)(rd16(actor_map_y + self) + 1));
    }
}

/*
 * @routine C2:6C77 EnemyGrabberDrop
 * WHAT IT DOES: Lets the character go again.
 * HOW: Puts him two dots lower, gives him animation $0E if field $60 of his record is 0, and sets $1B4 to 1.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyGrabberDrop(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));

    wr16(hero_y + hero, (u16)(rd16(hero_y + hero) + 2));
    if (rd8(actor_effect + hero) == 0) {
        wr8(actor_act_wanted + hero, 0x0E);
    }
    wr8(actor_held_time + hero, 1);
}

/*
 * @routine C2:6CCB EnemyGrabberRise
 * WHAT IT DOES: Moves the boss for one frame, with a change of height.
 * HOW: The word at $C6 of the record is added to the height, then the common movement runs.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyGrabberRise(u16 self)
{
    u16 rise = rd16(actor_rise + self);

    wr16(actor_altitude + self, (u16)(rise + rd16(actor_altitude + self)));
    ActorMoveWhole(self);
}

/*
 * @routine C2:6CD9 EnemyGrabberIsHigh
 * WHAT IT DOES: Tells whether the boss is 96 dots up or more.
 * HOW: One compare.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true at height 96 and above.
 */
bool EnemyGrabberIsHigh(u16 self)
{
    return rd16(actor_altitude + self) >= 0x0060;
}

/*
 * @routine C2:6CE0 EnemyGrabberChase
 * WHAT IT DOES: One frame of flight in which the boss is pulled towards the character it is after.
 * HOW: His direction, one of four, picks four words from a table, a fraction and a whole word for each axis,
 * which are added to the speeds. Then the common movement runs.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyGrabberChase(u16 self)
{
    u16 direction = ActorHeroDirection4((u8)rd16(actor_nearest_hero + self)).a;
    u16 entry = (u16)(direction << 3);

    self = rd16(actor_now);
    wr16(actor_hero_direction + self, direction);
    wr16(actor_scratch_1, rd16(grabber_pulls + entry));
    wr16(actor_scratch_2, rd16(grabber_pulls + 2 + entry));
    wr16(actor_scratch_3, rd16(grabber_pulls + 4 + entry));
    wr16(actor_scratch_4, rd16(grabber_pulls + 6 + entry));

    self = rd16(actor_now);
    speed_up(actor_speed_x_part + self, actor_speed_x + self, actor_scratch_1, actor_scratch_2);
    speed_up(actor_speed_y_part + self, actor_speed_y + self, actor_scratch_3, actor_scratch_4);
    ActorMoveWhole(self);
}

/*
 * @routine C2:6D2F EnemyGrabberFlyByHero
 * WHAT IT DOES: One frame of flight at two dots a frame, in a direction that goes by where the character is.
 * HOW: The common routine finds the direction, one of eight, between the character's place and the boss's; a
 * table gives the speeds for it. Then the common movement runs.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyGrabberFlyByHero(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));
    u16 entry;

    wr16(multiply_a, rd16(hero_x + hero));
    wr16(multiply_b, rd16(hero_y + hero));
    wr16(product_low, rd16(actor_map_x + self));
    wr16(remainder, rd16(actor_map_y + self));
    entry = (u16)(ActorDirectionOf8() << 2);
    wr16(actor_scratch_1, rd16(grabber_speeds + entry));
    wr16(actor_scratch_2, rd16(grabber_speeds + 2 + entry));
    self = rd16(actor_now);
    wr16(actor_speed_x + self, rd16(actor_scratch_1));
    wr16(actor_speed_y + self, rd16(actor_scratch_2));
    ActorMoveWhole(self);
}
