/* How an enemy finds the characters: the nearest, the farthest, their direction, and speed towards them. */
#include "som.h"

enum { HERO_RECORDS = 0xE000, HERO_COUNT = 3 };

/* Where a character's record of $200 bytes stands. */
static u16 hero_record(u16 hero)
{
    u16 swapped = (u16)(hero << 8 | hero >> 8);

    return (u16)((u16)(swapped << 1) + HERO_RECORDS);
}

/* The top bit of $190 is set in a character that has fallen. */
static bool hero_in_play(u16 record)
{
    if ((rd16(actor_in_use + record) & 0x00FF) != 1) {
        return false;
    }
    return (rd16(actor_conditions + record) & 0x8000) == 0;
}

/* A number without its sign. */
static u16 size_of(u16 number)
{
    return (number & 0x8000) ? (u16)((number ^ 0xFFFF) + 1) : number;
}

/* Adds a step to a speed and keeps it between the limit in $021A and its opposite in $021C. */
static void speed_up(u32 speed, u32 step)
{
    u16 now = rd16(step);

    now = (u16)(now + rd16(speed));
    wr16(speed, now);
    if (now & 0x8000) {
        if (now < rd16(setup_progress_low)) {
            wr16(speed, rd16(setup_progress_low));
        }
    } else if (now >= rd16(setup_progress)) {
        wr16(speed, rd16(setup_progress));
    }
}

/* One part of the direction (fraction and whole) times the speed in $023C: the product's whole number. */
static u16 speed_part(u32 fraction, u32 whole)
{
    wr16(multiply_a, rd16(fraction));
    wr16(multiply_a_high, rd16(whole));
    wr16(multiply_b_high, rd16(wall_middle_x));
    wr16(multiply_b, 0);
    ActorMultiplySignedLongs();
    return rd16(product_word_2);
}

/*
 * @routine C2:3224 ActorFindNearestHero
 * WHAT IT DOES: Finds the character nearest to the actor now running.
 * HOW: Goes through the three characters, leaves out those not in play or fallen, and keeps the smallest
 * distance (across plus down). With nobody in play the answer is character 0.
 * WAITS: no.
 * Entry: nothing. Exit: the character's number; the last record looked at, which is the actor's own if the
 * third character was in play and that character's if not; and 3 for y.
 */
struct r_a16_x16_y16 ActorFindNearestHero(void)
{
    u16 record = 0;
    u16 hero;

    wr16(setup_progress, 0x7FFF);
    wr16(setup_progress_low, 0);
    for (hero = 0; hero != HERO_COUNT; hero++) {
        record = hero_record(hero);
        if (hero_in_play(record)) {
            struct r_a16_x16 far = ActorDistanceToRecord(record);

            record = far.x;
            if (far.a < rd16(setup_progress)) {
                wr16(setup_progress, far.a);
                wr16(setup_progress_low, hero);
            }
        }
    }
    return (struct r_a16_x16_y16){ rd16(setup_progress_low), record, hero };
}

/*
 * @routine C2:325A ActorFindFarthestHero
 * WHAT IT DOES: Finds the character farthest from the actor now running.
 * HOW: As the search for the nearest, but the greatest distance stays; of two equal ones the later wins.
 * WAITS: no.
 * Entry: nothing. Exit: the character's number, and 3 for y.
 */
struct r_a16_y8 ActorFindFarthestHero(void)
{
    u16 hero;

    wr16(setup_progress, 0);
    wr16(setup_progress_low, 0);
    for (hero = 0; hero != HERO_COUNT; hero++) {
        u16 record = hero_record(hero);

        if (hero_in_play(record)) {
            u16 far = ActorDistanceToRecord(record).a;

            if (far >= rd16(setup_progress)) {
                wr16(setup_progress, far);
                wr16(setup_progress_low, hero);
            }
        }
    }
    return (struct r_a16_y8){ rd16(setup_progress_low), (u8)hero };
}

/*
 * @routine C2:328D ActorFindAilingHero
 * WHAT IT DOES: Looks for a character in play who has one of the conditions $0012 in the word at $190.
 * HOW: Goes through the three and stops at the first. The original leaves the number, or $FFFF for nobody, in
 * the accumulator, but nothing is known to call it, so nobody takes the answer and nothing is changed.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorFindAilingHero(void)
{
    u16 hero;

    for (hero = 0; hero != HERO_COUNT; hero++) {
        u16 record = hero_record(hero);

        if (hero_in_play(record) && (rd16(actor_conditions + record) & 0x0012)) {
            return;
        }
    }
}

/*
 * @routine C2:32BC ActorSpeedUpTowards
 * WHAT IT DOES: Pulls an actor's speed towards the direction it has noted, up to a limit.
 * HOW: The direction in $AB picks two words, across and down, from the table the pointer in $020C gives. Each
 * is added to the speed, which is then held between the limit and its opposite.
 * WAITS: no.
 * Entry: self, the actor's record; the limit in $021A, the table's address in $020C. Exit: nothing.
 */
void ActorSpeedUpTowards(u16 self)
{
    u16 at;

    wr16(setup_progress_low, (u16)((rd16(setup_progress) ^ 0xFFFF) + 1));
    at = (u16)(rd16(actor_hero_direction + self) << 2);
    wr16(actor_scratch_1, rd16(rd24(actor_scratch_pointer) + at));
    at = (u16)(at + 2);
    wr16(actor_scratch_2, rd16(rd24(actor_scratch_pointer) + at));
    speed_up(actor_speed_x + self, actor_scratch_1);
    speed_up(actor_speed_y + self, actor_scratch_2);
}

/*
 * @routine C2:3313 ActorSpeedStraightAtHero
 * WHAT IT DOES: Sets an actor's speed so that it goes straight at its character.
 * HOW: The direction from the actor to the character is worked out as two numbers with fractions, across and
 * down. Each is multiplied by the speed wanted and the whole part of the product is the speed that way.
 * WAITS: no.
 * Entry: speed, in dots a frame; self, the actor's record. Exit: nothing.
 */
void ActorSpeedStraightAtHero(u16 speed, u16 self)
{
    u16 hero;

    wr16(wall_middle_x, speed);
    hero = hero_record((u16)(rd16(actor_nearest_hero + self) & 0x00FF));
    wr16(actor_scratch_5, rd16(hero_x + hero));
    wr16(actor_scratch_7, rd16(hero_y + hero));
    self = rd16(actor_now);
    wr16(actor_scratch_1, rd16(actor_map_x + self));
    wr16(actor_scratch_3, rd16(actor_map_y + self));
    ActorAimVector();
    wr16(actor_scratch_1, speed_part(aim_step_x_part, aim_step_x));
    wr16(actor_scratch_2, speed_part(aim_step_y_part, aim_step_y));
    self = rd16(actor_now);
    wr16(actor_speed_x + self, rd16(actor_scratch_1));
    wr16(actor_speed_y + self, rd16(actor_scratch_2));
}

/*
 * @routine C2:3372 ActorSetAttackWait
 * WHAT IT DOES: Sets how many frames an enemy waits between two attacks.
 * HOW: Half of 100 less the byte at $189, so a higher value there makes it attack sooner.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: nothing.
 */
void ActorSetAttackWait(u16 self)
{
    wr16(actor_scratch_1, (u16)(rd16(actor_quickness + self) & 0x00FF));
    wr16(actor_pause + self, (u16)((u16)(100 - rd16(actor_scratch_1)) >> 1));
}

/*
 * @routine C2:3A41 ActorLookAtNearestEight
 * WHAT IT DOES: Finds the nearest character and its direction, out of eight.
 * HOW: The number goes to $A9 of the record, the direction, 0 to 7, to $AB.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record, and 3 for y.
 */
struct r_x16_y16 ActorLookAtNearestEight(void)
{
    struct r_a16_x16_y16 nearest = ActorFindNearestHero();
    u16 self = rd16(actor_now);
    struct r_a16_x16 direction;

    wr16(actor_nearest_hero + self, nearest.a);
    direction = ActorHeroDirection8((u8)nearest.a);
    wr16(actor_hero_direction + direction.x, direction.a);
    return (struct r_x16_y16){ direction.x, nearest.y };
}

/*
 * @routine C2:3A52 ActorLookAtNearestFour
 * WHAT IT DOES: Finds the nearest character and its direction, out of four.
 * HOW: The number goes to $A9 of the record, the direction, 0 to 3, to $AB.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record.
 */
u16 ActorLookAtNearestFour(void)
{
    struct r_a16_x16_y16 nearest = ActorFindNearestHero();
    u16 self = rd16(actor_now);
    struct r_a16_x16 direction;

    wr16(actor_nearest_hero + self, nearest.a);
    direction = ActorHeroDirection4((u8)nearest.a);
    wr16(actor_hero_direction + direction.x, direction.a);
    return direction.x;
}

/*
 * @routine C2:3A63 ActorIsOffHeroLines
 * WHAT IT DOES: Tells whether the actor stands neither above or below a character nor beside it.
 * HOW: True when it is 16 or more dots away across and 8 or more down.
 * WAITS: no.
 * Entry: hero, the character's number. Exit: the actor's record, and true if it is off both lines.
 */
struct r_x16_c ActorIsOffHeroLines(u8 hero)
{
    u16 record = hero_record(hero);
    u16 self;
    u16 apart;

    wr16(actor_scratch_1, rd16(hero_x + record));
    wr16(actor_scratch_2, rd16(hero_y + record));
    self = rd16(actor_now);
    apart = rd16(actor_map_x + self);
    apart = size_of((u16)(apart - rd16(actor_scratch_1)));
    if (apart < 16) {
        return (struct r_x16_c){ self, false };
    }
    apart = rd16(actor_map_y + self);
    apart = size_of((u16)(apart - rd16(actor_scratch_2)));
    return (struct r_x16_c){ self, apart >= 8 };
}
