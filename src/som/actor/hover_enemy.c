/* A boss that hovers: its start, its choice of moves and attacks, its bobbing flight. */
#include "som.h"

enum { HERO_RECORDS = 0xE000 };

/* Where a character's record of $200 bytes stands. */
static u16 hero_record(u16 hero)
{
    u16 swapped = (u16)(hero << 8 | hero >> 8);

    return (u16)((u16)(swapped << 1) + HERO_RECORDS);
}

/* How far two places are apart along one axis. */
static u16 distance(u32 mine, u32 theirs)
{
    u16 here = rd16(mine);
    u16 apart = (u16)(here - rd16(theirs));

    if (apart & 0x8000) {
        apart = (u16)((apart ^ rd16(word_ones)) + 1);
    }
    return apart;
}

/* The move for a boss that stands well: turn round, or the move for the direction the character is in. */
static u16 move_when_near(u16 self)
{
    struct r_a16_c turn = HoverTurnToHero(self);

    if (turn.c) {
        return turn.a;
    }
    return rd16(hover_near_moves + (u16)(rd16(actor_hero_direction + self) << 1));
}

/* One of a few scripts by chance: `last` is the highest number that may come up. */
static struct r_a16_c random_script(u32 table, u8 last)
{
    u16 pick = ActorRandom(last).a;

    return (struct r_a16_c){ rd16(table + (u16)(pick << 1)), false };
}

/* The attack of the second and third variant, which differ in the list used beside the front. */
static struct r_a16_c attack_from_low_flight(u32 side_scripts)
{
    struct r_x16_y16 look = ActorLookAtNearestEight();
    struct r_a16_x16 far = ActorDistanceSteps((u8)rd16(actor_nearest_hero + look.x));
    u16 self = far.x;

    if (far.a >= 4) {
        return (struct r_a16_c){ far.a, true };
    }
    u16 direction = rd16(actor_hero_direction + self);
    if (direction < 1 || direction >= 4) {
        return random_script(side_scripts, 2);
    }
    if (rd16(actor_altitude + self) >= 0x0080) {
        return (struct r_a16_c){ VER(0xF052, 0xF076), false };
    }
    return random_script(hover_front_attacks, 1);
}

/*
 * @routine C2:8AFC HoverStart
 * WHAT IT DOES: Start of the hovering boss: sets its height and makes its two loose parts.
 * HOW: Height $60 in the record and as the middle of the bobbing, the bobbing at rest, field $A5 at 32. The
 * two parts are actors of their own that keep this boss's record in $B0. If no actor is free the maker
 * hands back 9 in place of a record, and the word goes to $7E:00B9.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void HoverStart(u16 self)
{
    wr16(actor_altitude + self, 0x0060);
    wr16(hover_middle, 0x0060);
    wr16(boss_own_word_1, 0);
    wr16(boss_own_word_2, 0);
    wr16(actor_mode + self, 0);
    wr16(actor_feet + self, 0x0020);

    struct r_x16_c part = ActorMake(at_HoverBodyUpdate, 0x3901);
    wr16(actor_owner + part.x, rd16(actor_now));
    part = ActorMake(at_HoverShadowUpdate, 0x2909);
    wr16(actor_owner + part.x, rd16(actor_now));
}

/*
 * @routine C2:8B31 HoverChooseMove
 * WHAT IT DOES: Picks the boss's next move.
 * HOW: The variant in the record ($42) picks one of three routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the address of the move's script.
 */
u16 HoverChooseMove(u16 self)
{
    return HoverMoveTable((u16)(rd16(actor_variant + self) << 1));
}

/*
 * @routine C2:8B3F HoverMoveFromSide
 * WHAT IT DOES: The first variant's move: line up with the nearest character from the side.
 * HOW: 80 or more apart up and down gives one script, 32 or more apart left and right another. Nearer than
 * that it turns round if it must, or takes the script for the character's direction from a table.
 * The record used is the one the search for the character hands back.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 HoverMoveFromSide(void)
{
    struct r_a16_x16_y16 nearest = ActorFindNearestHero();
    u16 self = nearest.x;
    u16 hero;

    wr16(actor_nearest_hero + self, nearest.a);
    hero = hero_record(nearest.a);
    if (distance(actor_map_y + self, hero_y + hero) >= 0x0050) {
        return VER(0xF032, 0xF056);
    }
    if (distance(actor_map_x + self, hero_x + hero) >= 0x0020) {
        return VER(0xF034, 0xF058);
    }
    return move_when_near(self);
}

/*
 * @routine C2:8B85 HoverMoveFromAbove
 * WHAT IT DOES: The second variant's move: line up with the nearest character from above or below.
 * HOW: As the first variant with the axes changed over: 80 apart left and right, then 32 up and down.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 HoverMoveFromAbove(void)
{
    struct r_a16_x16_y16 nearest = ActorFindNearestHero();
    u16 self = nearest.x;
    u16 hero;

    wr16(actor_nearest_hero + self, nearest.a);
    hero = hero_record(nearest.a);
    if (distance(actor_map_x + self, hero_x + hero) >= 0x0050) {
        return VER(0xF032, 0xF056);
    }
    if (distance(actor_map_y + self, hero_y + hero) >= 0x0020) {
        return VER(0xF036, 0xF05A);
    }
    return move_when_near(rd16(actor_now));
}

/*
 * @routine C2:8BCD HoverMoveStraight
 * WHAT IT DOES: The third variant's move: goes straight at the nearest character.
 * HOW: By the distance in blocks of 16: five or more, two or more, or near.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 HoverMoveStraight(void)
{
    struct r_a16_x16_y16 nearest = ActorFindNearestHero();

    wr16(actor_nearest_hero + nearest.x, nearest.a);
    struct r_a16_x16 far = ActorDistanceSteps((u8)nearest.a);
    if (far.a >= 5) {
        return VER(0xF032, 0xF056);
    }
    if (far.a >= 2) {
        return VER(0xF038, 0xF05C);
    }
    return move_when_near(far.x);
}

/*
 * @routine C2:8BF7 HoverTurnToHero
 * WHAT IT DOES: Finds which side of its character the boss is on, and asks for the turning script if the side
 * changed.
 * HOW: The side is 1 when the boss is at the character's place or right of it, 0 when left; $7E of the record
 * holds the last one.
 * WAITS: no.
 * Entry: self, the actor's record, with the character's number in $A9. Exit: true and the script's address
 * when the boss must turn, else false and the side.
 */
struct r_a16_c HoverTurnToHero(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));
    u16 here = rd16(actor_map_x + self);
    u16 side;

    if ((u16)(here - rd16(hero_x + hero)) & 0x8000) {
        side = rd16(word_zero);
    } else {
        side = 1;
    }
    if (side == rd16(actor_mode + self)) {
        return (struct r_a16_c){ side, false };
    }
    wr16(actor_mode + self, side);
    return (struct r_a16_c){ VER(0xF030, 0xF054), true };
}

/*
 * @routine C2:8C20 HoverChooseAttack
 * WHAT IT DOES: Picks the boss's next attack, if a character is near enough.
 * HOW: The variant in the record ($42) picks one of three routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: false and the script's address, or true for no attack.
 */
struct r_a16_c HoverChooseAttack(u16 self)
{
    return HoverAttackTable((u16)(rd16(actor_variant + self) << 1));
}

/*
 * @routine C2:8C2E HoverAttackFirst
 * WHAT IT DOES: The first variant's attack.
 * HOW: Only within six blocks of the character. In directions 1 to 3 one of two scripts comes up by chance,
 * in the others one of three.
 * WAITS: no.
 * Entry: nothing. Exit: false and the script's address, or true and the distance.
 */
struct r_a16_c HoverAttackFirst(void)
{
    u16 direction;
    struct r_x16_y16 look = ActorLookAtNearestEight();
    struct r_a16_x16 far = ActorDistanceSteps((u8)rd16(actor_nearest_hero + look.x));

    if (far.a >= 6) {
        return (struct r_a16_c){ far.a, true };
    }
    direction = rd16(actor_hero_direction + far.x);
    if (direction >= 1 && direction < 4) {
        return random_script(hover_front_attacks, 1);
    }
    return random_script(hover_attacks_first, 2);
}

/*
 * @routine C2:8C69 HoverAttackSecond
 * WHAT IT DOES: The second variant's attack.
 * HOW: Only within four blocks. In directions 1 to 3 it is a fixed script from height 128 up and one of two
 * by chance below that; in the others one of three by chance.
 * WAITS: no.
 * Entry: nothing. Exit: false and the script's address, or true and the distance.
 */
struct r_a16_c HoverAttackSecond(void)
{
    return attack_from_low_flight(hover_attacks_second);
}

/*
 * @routine C2:8CB1 HoverAttackThird
 * WHAT IT DOES: The third variant's attack.
 * HOW: As the second variant's, with another list of three for the other directions.
 * WAITS: no.
 * Entry: nothing. Exit: false and the script's address, or true and the distance.
 */
struct r_a16_c HoverAttackThird(void)
{
    return attack_from_low_flight(hover_attacks_third);
}

/*
 * @routine C2:8CFA HoverNothing
 * WHAT IT DOES: Nothing: the boss has no routine of its own for this field of its record.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void HoverNothing(void)
{
}

/*
 * @routine C2:8CFB HoverBob
 * WHAT IT DOES: Makes the boss bob up and down in the air.
 * HOW: The angle goes on by 8 of 1024 a frame; its sine times 16 is added to the middle height, with a
 * fraction word, and becomes the height.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record.
 */
u16 HoverBob(void)
{
    u16 angle = (u16)(rd16(boss_own_word_2) + 8);
    u16 self, part;
    bool carry = false;

    wr16(boss_own_word_2, angle);
    wr16(multiply_a, ActorSine(angle).a);
    wr16(multiply_b, 0x0010);
    ActorMultiplySignedWords();

    self = rd16(actor_now);
    part = rd16(guard_half_height + 1) & 0xFF00;
    wr16(actor_altitude_part + self, add16(part, rd16(boss_own_word_1), &carry));
    part = rd16(product_low + 1);
    wr16(actor_altitude + self, add16(part, rd16(hover_middle), &carry));
    return self;
}

/*
 * @routine C2:8D29 HoverChase
 * WHAT IT DOES: Movement each frame: speeds up toward the character while bobbing.
 * HOW: Two is the top speed, and the change of speed for each direction comes from the table at DC:E5DB.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void HoverChase(u16 self)
{
    wr16(setup_progress, 0x0002);
    wr16(actor_scratch_pointer + 1, 0xDC00);
    wr16(actor_scratch_pointer, 0xE5DB);
    ActorSpeedUpTowards(self);
    self = HoverBob();
    ActorMoveFree(self);
}

/*
 * @routine C2:8D42 HoverAimAcross
 * WHAT IT DOES: Script command: sets the speed left or right toward the character.
 * HOW: Two a frame to the right if the boss is left of the character, else two to the left.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void HoverAimAcross(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));
    u16 here = rd16(actor_map_x + self);

    wr16(actor_speed_x + self, here >= rd16(hero_x + hero) ? 0xFFFE : 0x0002);
}

/*
 * @routine C2:8D62 HoverAimDown
 * WHAT IT DOES: Script command: sets the speed up or down toward the character.
 * HOW: Two a frame downward if the boss is above the character, else two upward.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void HoverAimDown(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));
    u16 here = rd16(actor_map_y + self);

    wr16(actor_speed_y + self, here >= rd16(hero_y + hero) ? 0xFFFE : 0x0002);
}

/*
 * @routine C2:8D82 HoverDrift
 * WHAT IT DOES: Movement each frame: goes on at its speed, stopped by walls, while bobbing.
 * HOW: Bobs, then calls the common movement with its test of the ground.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void HoverDrift(void)
{
    ActorMoveFine(HoverBob());
}

/*
 * @routine C2:8D89 HoverFarAcross
 * WHAT IT DOES: Tells whether the boss is still 48 or more from its character left and right.
 * HOW: Compares the distance of the two places.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is that far.
 */
bool HoverFarAcross(void)
{
    u16 self = rd16(actor_now);
    u16 hero = hero_record(rd16(actor_nearest_hero + self));

    return distance(actor_map_x + self, hero_x + hero) >= 0x0030;
}

/*
 * @routine C2:8DA5 HoverFarDown
 * WHAT IT DOES: Tells whether the boss is still 48 or more from its character up and down.
 * HOW: Compares the distance of the two places.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is that far.
 */
bool HoverFarDown(void)
{
    u16 self = rd16(actor_now);
    u16 hero = hero_record(rd16(actor_nearest_hero + self));

    return distance(actor_map_y + self, hero_y + hero) >= 0x0030;
}

/*
 * @routine C2:8DC1 HoverFarEither
 * WHAT IT DOES: Tells whether the boss is still 48 or more from its character on either axis.
 * HOW: Left and right first; up and down only if that is near.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is that far.
 */
bool HoverFarEither(void)
{
    if (HoverFarAcross()) {
        return true;
    }
    return HoverFarDown();
}
