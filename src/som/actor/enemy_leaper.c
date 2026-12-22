/* A boss that leaps between fixed places of its room: its start, its choice of moves, and the leap. */
#include "som.h"

/* $7E of the record says where the boss is: 0 at home, $10 and up on one of the outer places, $20 and up on
   one of the two places in front. The low four bits are the place's number. */
enum { HERO_RECORDS = 0xE000 };
enum { IN_FRONT = 0x0020, PLACE_NUMBER = 0x000F, FLOATS_AT = 0x0080 };

/* Where a character's record of $200 bytes stands. */
static u16 hero_record(u16 hero)
{
    u16 swapped = (u16)(hero << 8 | hero >> 8);

    return (u16)((u16)(swapped << 1) + HERO_RECORDS);
}

/* One of a few scripts by chance: `last` is the highest number that may come up. */
static u16 random_script(u32 scripts, u8 last)
{
    u16 pick = ActorRandom(last).a;

    return rd16(scripts + (u16)(pick << 1));
}

/* The script for the direction the character is in. */
static u16 direction_script(void)
{
    u16 self = rd16(actor_now);

    return rd16(leaper_moves + (u16)(rd16(actor_hero_direction + self) << 1));
}

/* The entry of a list of places, two words each, for the place the boss is to go to. */
static u32 place_entry(u16 place, u32 outer, u32 front)
{
    u16 offset = (u16)((place & PLACE_NUMBER) << 2);

    return (place & IN_FRONT ? front : outer) + offset;
}

/* Notes the place for the leap. */
static void aim_at(u32 home, u32 outer, u32 front)
{
    u16 place = rd16(actor_mode + rd16(actor_now));
    u32 entry = place == 0 ? home : place_entry(place, outer, front);

    wr16(actor_scratch_5, rd16(entry));
    wr16(actor_scratch_7, rd16(entry + 2));
}

/* Puts the boss on the place itself. */
static void stand_at(u32 home, u32 outer, u32 front)
{
    u16 self = rd16(actor_now);
    u16 place = rd16(actor_mode + self);
    u32 entry;

    if (place == 0) {
        wr16(actor_map_x + self, rd16(home));
        wr16(actor_map_y + self, rd16(home + 2));
        return;
    }
    entry = place_entry(place, outer, front);
    wr16(actor_scratch_1, rd16(entry));
    wr16(actor_scratch_2, rd16(entry + 2));
    self = rd16(actor_now);
    wr16(actor_map_x + self, rd16(actor_scratch_1));
    wr16(actor_map_y + self, rd16(actor_scratch_2));
}

#if !JP
/*
 * @routine C2:66A0 EnemyLeaperStartMarked
 * WHAT IT DOES: Start of the leaping boss in the American version.
 * HOW: Sets $A2 of the record to $C7 first, then goes on into the common start.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyLeaperStartMarked(u16 self)
{
    ActorSetPictureC7(self);
    EnemyLeaperStart(self);
}
#endif

/*
 * @routine C2:66A3 EnemyLeaperStart
 * WHAT IT DOES: Start of the leaping boss: sets its height and makes the two parts at its sides.
 * HOW: Height 128, at the home place. Each part is an actor of its own with the boss's record in $B0 and its
 * side, 0 or 1, in $B2. At last $0362 becomes $FFFF, a value with which the requests
 * $8A00 and $8B00 made at a boss's end are left out.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyLeaperStart(u16 self)
{
    wr16(actor_altitude + self, FLOATS_AT);
    wr16(actor_mode + self, 0);
    wr16(actor_scratch_1, self);
    for (u16 side = 0; side < 2; side++) {
        u16 part = ActorMake(at_EnemyLeaperSideUpdate, 0x3821).x;

        wr16(actor_owner + part, rd16(actor_scratch_1));
        wr16(actor_script_place + part, side);
    }
    wr16(actor_messages_off, rd16(word_ones));
}

/*
 * @routine C2:66D9 EnemyLeaperChooseMove
 * WHAT IT DOES: Picks the boss's next move.
 * HOW: The kind of place it is on, the upper four bits of $7E, picks one of three routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the address of the move's script.
 */
u16 EnemyLeaperChooseMove(u16 self)
{
    return EnemyLeaperMoveTable((u16)(rd16(actor_mode + self) >> 4 << 1));
}

/*
 * @routine C2:66EB EnemyLeaperMoveFromHome
 * WHAT IT DOES: The next move from the home place.
 * HOW: Half the time the script for the direction the nearest character is in, else one of six by chance.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyLeaperMoveFromHome(void)
{
    (void)ActorLookAtNearestEight();
    if (ActorRandom(1).a == 0) {
        return direction_script();
    }
    return random_script(leaper_home_moves, 5);
}

/*
 * @routine C2:6713 EnemyLeaperMoveFromOuter
 * WHAT IT DOES: The next move from one of the outer places.
 * HOW: Half the time the script for the direction the nearest character is in, else the one that belongs to
 * the place.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyLeaperMoveFromOuter(void)
{
    u16 place;

    (void)ActorLookAtNearestEight();
    if (ActorRandom(1).a == 0) {
        return direction_script();
    }
    place = rd16(actor_mode + rd16(actor_now)) & PLACE_NUMBER;
    return rd16(leaper_outer_moves + (u16)(place << 1));
}

/*
 * @routine C2:673D EnemyLeaperMoveFromFront
 * WHAT IT DOES: The next move from one of the two places in front.
 * HOW: Half the time the script for the direction the nearest character is in, else always the same one.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyLeaperMoveFromFront(void)
{
    (void)ActorLookAtNearestEight();
    if (ActorRandom(1).a == 0) {
        return direction_script();
    }
    return VER(0xE347, 0xE36B);
}

/*
 * @routine C2:675A EnemyLeaperChooseAttack
 * WHAT IT DOES: Picks the boss's next attack.
 * HOW: Finds the nearest character; the variant in the record ($42) picks one of two routines.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, and false.
 */
struct r_a16_c EnemyLeaperChooseAttack(void)
{
    struct r_x16_y16 look = ActorLookAtNearestEight();

    return EnemyLeaperAttackTable((u16)(rd16(actor_variant + look.x) << 1));
}

/*
 * @routine C2:6769 EnemyLeaperAttackFirst
 * WHAT IT DOES: The first variant's attack.
 * HOW: One time in three, if the character has no condition at all, one of two scripts; otherwise one of
 * four.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, and false.
 */
struct r_a16_c EnemyLeaperAttackFirst(void)
{
    if (ActorRandom(2).a == 0) {
        u16 self = rd16(actor_now);
        u16 hero = hero_record(rd16(actor_nearest_hero + self));

        if (rd16(actor_conditions + hero) == 0) {
            return (struct r_a16_c){ random_script(leaper_attacks_well, 1), false };
        }
    }
    return (struct r_a16_c){ random_script(leaper_attacks, 3), false };
}

/*
 * @routine C2:679E EnemyLeaperAttackSecond
 * WHAT IT DOES: The second variant's attack.
 * HOW: One of seven scripts by chance.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, and false.
 */
struct r_a16_c EnemyLeaperAttackSecond(void)
{
    return (struct r_a16_c){ random_script(leaper_attacks_second, 6), false };
}

/*
 * @routine C2:67AD EnemyLeaperNothing
 * WHAT IT DOES: Nothing: the boss has no routine of its own for this field of its record.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyLeaperNothing(void)
{
}

/*
 * @routine C2:67AE EnemyLeaperTurnColours
 * WHAT IT DOES: Sends five colours of the palette round by one place.
 * HOW: Each of the words at $07CE to $07D6 takes the one after it, the last the first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyLeaperTurnColours(void)
{
    wr16(actor_scratch_1, rd16(leaper_turning_colours));
    wr16(leaper_turning_colours, rd16(leaper_turning_colours + 2));
    wr16(leaper_turning_colours + 2, rd16(leaper_turning_colours + 4));
    wr16(leaper_turning_colours + 4, rd16(leaper_turning_colours + 6));
    wr16(leaper_turning_colours + 6, rd16(leaper_turning_colours + 8));
    wr16(leaper_turning_colours + 8, rd16(actor_scratch_1));
}

/*
 * @routine C2:67D1 EnemyLeaperLeap
 * WHAT IT DOES: Starts a leap to the place the boss is to go to.
 * HOW: From here to there the common routine finds the direction and the distance; the speeds are then made
 * so that the leap takes 60 frames.
 * WAITS: no.
 * Entry: self, the actor's record, with the place in $7E. Exit: nothing.
 */
void EnemyLeaperLeap(u16 self)
{
    wr16(actor_scratch_1, rd16(actor_map_x + self));
    wr16(actor_scratch_3, rd16(actor_map_y + self));
    EnemyLeaperAim(self);
    ActorAimVector();
    EnemyLeaperSetSpeeds();
}

/*
 * @routine C2:67E5 EnemyLeaperAim
 * WHAT IT DOES: Notes where the leap goes.
 * HOW: The variant in the record ($42) picks one of two routines, since each has its own room.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing; the place at $029D and $02A1.
 */
void EnemyLeaperAim(u16 self)
{
    EnemyLeaperAimTable((u16)(rd16(actor_variant + self) << 1));
}

/*
 * @routine C2:67F1 EnemyLeaperAimFirst
 * WHAT IT DOES: Notes where the first variant's leap goes.
 * HOW: $7E of the record picks the home place, an outer one or one in front; each list holds two words a
 * place, across and down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the place at $029D and $02A1.
 */
void EnemyLeaperAimFirst(void)
{
    aim_at(leaper_home_first, leaper_outer_first, leaper_front_first);
}

/*
 * @routine C2:6834 EnemyLeaperAimSecond
 * WHAT IT DOES: Notes where the second variant's leap goes.
 * HOW: As for the first variant, with the lists for the other room.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the place at $029D and $02A1.
 */
void EnemyLeaperAimSecond(void)
{
    aim_at(leaper_home_second, leaper_outer_second, leaper_front_second);
}

/*
 * @routine C2:6877 EnemyLeaperSetSpeeds
 * WHAT IT DOES: Works out the speeds of a leap that takes 60 frames.
 * HOW: The distance over 60 is the speed; times the two parts of the direction it gives the speeds across and
 * down, each a fraction and a whole word. The speed upwards is the size of the pull at $0FC0 times 30, so
 * that the boss is back at its height after 60 frames.
 * WAITS: no.
 * Entry: nothing; the direction at $02A5 to $02AB, the distance at $02AD. Exit: nothing.
 */
void EnemyLeaperSetSpeeds(void)
{
    enum { LEAP_FRAMES = 60 };
    u16 self, part, whole;

    wr16(multiply_a, 0);
    wr16(multiply_a_high, rd16(aim_length));
    wr16(multiply_b, LEAP_FRAMES);
    wr16(multiply_b_high, 0);
    (void)ActorDivideLongs();
    part = rd16(product_low);
    wr16(setup_progress, part);
    wr16(multiply_a, part);
    whole = rd16(product_word_1);
    wr16(setup_progress_low, whole);
    wr16(multiply_a_high, whole);

    wr16(multiply_b, rd16(aim_step_x_part));
    wr16(multiply_b_high, rd16(aim_step_x));
    ActorMultiplySignedLongs();
    self = rd16(actor_now);
    wr16(actor_speed_x_part + self, rd16(product_word_1));
    wr16(actor_speed_x + self, rd16(product_word_2));

    wr16(multiply_a, rd16(setup_progress));
    wr16(multiply_a_high, rd16(setup_progress_low));
    wr16(multiply_b, rd16(aim_step_y_part));
    wr16(multiply_b_high, rd16(aim_step_y));
    ActorMultiplySignedLongs();
    self = rd16(actor_now);
    wr16(actor_speed_y_part + self, rd16(product_word_1));
    wr16(actor_speed_y + self, rd16(product_word_2));

    wr16(multiply_a, rd16(leap_pull_part));
    wr16(multiply_a_high, rd16(leap_pull));
    if (rd16(multiply_a_high) & 0x8000) {
        bool carry = true;
        u16 zero = rd16(word_zero);

        wr16(multiply_a, sub16(zero, rd16(multiply_a), &carry));
        zero = rd16(word_zero);
        wr16(multiply_a_high, sub16(zero, rd16(multiply_a_high), &carry));
    }
    wr16(multiply_b, LEAP_FRAMES / 2);
    wr16(multiply_b_high, 0);
    ActorMultiplyLongs();
    self = rd16(actor_now);
    wr16(actor_rise_part + self, rd16(product_low));
    wr16(actor_rise + self, rd16(product_word_1));
}

/*
 * @routine C2:68FB EnemyLeaperStand
 * WHAT IT DOES: Puts the boss exactly on the place it is to be on.
 * HOW: The variant in the record ($42) picks one of two routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyLeaperStand(u16 self)
{
    EnemyLeaperStandTable((u16)(rd16(actor_variant + self) << 1));
}

/*
 * @routine C2:6907 EnemyLeaperStandFirst
 * WHAT IT DOES: Puts the first variant on its place.
 * HOW: The same lists as for the leap. All but the home place go by way of $0295 and $0297.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyLeaperStandFirst(void)
{
    stand_at(leaper_home_first, leaper_outer_first, leaper_front_first);
}

/*
 * @routine C2:6960 EnemyLeaperStandSecond
 * WHAT IT DOES: Puts the second variant on its place.
 * HOW: As for the first variant, with the lists for the other room.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyLeaperStandSecond(void)
{
    stand_at(leaper_home_second, leaper_outer_second, leaper_front_second);
}

/*
 * @routine C2:69B9 EnemyLeaperFly
 * WHAT IT DOES: One frame of the leap: the height, the pull downwards and the way over the ground.
 * HOW: The speed upwards ($C4, $C6) is added to the height; below 128 the height is put back to 128 and the
 * speed taken away. Then the pull at $0FC0 is added to the speed, also in the frame of the landing, and the
 * common movement does the rest.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyLeaperFly(u16 self)
{
    bool carry = false;
    u16 sum = rd16(actor_rise_part + self);

    wr16(actor_altitude_part + self, add16(sum, rd16(actor_altitude_part + self), &carry));
    sum = rd16(actor_rise + self);
    sum = add16(sum, rd16(actor_altitude + self), &carry);
    wr16(actor_altitude + self, sum);
    if (sum < FLOATS_AT) {
        wr16(actor_altitude_part + self, 0);
        wr16(actor_altitude + self, FLOATS_AT);
        wr16(actor_rise_part + self, 0);
        wr16(actor_rise + self, 0);
    }

    carry = false;
    sum = rd16(actor_rise_part + self);
    wr16(actor_rise_part + self, add16(sum, rd16(leap_pull_part), &carry));
    sum = rd16(actor_rise + self);
    wr16(actor_rise + self, add16(sum, rd16(leap_pull), &carry));
    ActorMoveFine(self);
}

/*
 * @routine C2:69F7 EnemyLeaperLanded
 * WHAT IT DOES: Ends the leap once the boss is down at its height again.
 * HOW: At 128 or below, or below the ground, the movement routine is taken away and the height set to 128.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the leap is over.
 */
bool EnemyLeaperLanded(u16 self)
{
    u16 height = rd16(actor_altitude + self);

    if (!(height & 0x8000) && height > FLOATS_AT) {
        return false;
    }
    wr16(actor_move_routine + self, 0);
    wr16(actor_altitude_part + self, 0);
    wr16(actor_altitude + self, FLOATS_AT);
    return true;
}
