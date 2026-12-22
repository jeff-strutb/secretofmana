/* A boss that leaps up and comes down on a character: its start, its moves and attacks, its leap. */
#include "som.h"

enum {
    HERO_RECORDS = 0xE000,
    BOSS_RECORDS = 0xE600,
    TOLD = 0x8000
};

/* Two bytes changed over. */
static u16 swap(u16 v)
{
    return (u16)(v << 8 | v >> 8);
}

/* Where a character's record of $200 bytes stands. */
static u16 hero_record(u16 hero)
{
    return (u16)((u16)(swap(hero) << 1) + HERO_RECORDS);
}

/* Makes one of the two loose parts; $0295 holds the boss's record. */
static void make_part(u16 number)
{
    struct r_x16_c part = ActorMake(at_EnemySidePartUpdate, 0x3801);

    wr16(actor_owner + part.x, rd16(actor_scratch_1));
    wr16(actor_script_place + part.x, number);
}

/* The low byte of $7E picks one of two entries in a table of addresses. */
static u16 mode_entry(u16 self)
{
    return (u16)((rd16(actor_mode + self) & 0x00FF) << 1);
}

#if !JP
/*
 * @routine C2:5150 EnemyPouncerStartMarked
 * WHAT IT DOES: The US version's start of the boss.
 * HOW: The record's $A2 is set to $C7 first, then the start proper.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyPouncerStartMarked(u16 self)
{
    ActorSetPictureC7(self);
    EnemyPouncerStart(self);
}
#endif

/*
 * @routine C2:5153 EnemyPouncerStart
 * WHAT IT DOES: Start of the boss: gets its colours and makes its two loose parts.
 * HOW: Colours of kind $5F from the status program. The parts are actors of their own that keep the boss's
 * record in $B0 and their number, 0 or 1, in $B2. If no actor is free the maker hands back 9 in place of a
 * record, and the words go near the start of work RAM.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyPouncerStart(u16 self)
{
    wr16(actor_feet + self, 0x002A);
    wr16(actor_body_size + self, 0x0011);
    StatusDoorActorSetKind(0x5F, self);
    wr16(actor_scratch_1, rd16(actor_now));
    make_part(0);
    make_part(1);
}

/*
 * @routine C2:5193 EnemyPouncerChooseMove
 * WHAT IT DOES: Picks the boss's next move.
 * HOW: The low byte of $7E, 0 or 1, picks one of two routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the address of the move's script.
 */
u16 EnemyPouncerChooseMove(u16 self)
{
    return EnemyPouncerMoveTable(mode_entry(self));
}

/*
 * @routine C2:51A2 EnemyPouncerMoveFirst
 * WHAT IT DOES: The move in the first mode.
 * HOW: One script always when bit 15 of $7E is set, and one time in three else; otherwise a script for the
 * direction of the nearest character from a table.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyPouncerMoveFirst(void)
{
    u16 self = ActorLookAtNearestFour();

    if (rd16(actor_mode + self) & TOLD) {
        return VER(0xD902, 0xD926);
    }
    if (ActorRandom(2).a == 0) {
        return VER(0xD902, 0xD926);
    }
    self = rd16(actor_now);
    return rd16(pouncer_moves + (u16)(rd16(actor_hero_direction + self) << 1));
}

/*
 * @routine C2:51C9 EnemyPouncerMoveSecond
 * WHAT IT DOES: The move in the second mode.
 * HOW: Always the same script.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyPouncerMoveSecond(void)
{
    return VER(0xD900, 0xD924);
}

/*
 * @routine C2:51CD EnemyPouncerChooseAttack
 * WHAT IT DOES: Picks the boss's next attack.
 * HOW: The low byte of $7E, 0 or 1, picks one of two routines. The carry they get is 0, from the doubling.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the script's address, and false as there always is one.
 */
struct r_a16_c EnemyPouncerChooseAttack(u16 self)
{
    return EnemyPouncerAttackTable(mode_entry(self), false);
}

/*
 * @routine C2:51DC EnemyPouncerAttackFirst
 * WHAT IT DOES: The attack in the first mode.
 * HOW: With bit 15 of $7E set and the nearest character in direction 1 less than two steps of 16 away, a
 * script of its own. In directions 4 to 7 of eight another. If bit 6 of $01B1 is clear a third. Else one of
 * two by chance for a character without a condition, and one fixed script for one who has any.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, and false.
 */
struct r_a16_c EnemyPouncerAttackFirst(void)
{
    u16 self = ActorLookAtNearestFour();
    u16 pick;

    if ((rd16(actor_mode + self) & TOLD) && rd16(actor_hero_direction + self) == 1) {
        struct r_a16_x16 away = ActorDistanceSteps((u8)rd16(actor_nearest_hero + self));

        if (away.a < 2) {
            return (struct r_a16_c){ VER(0xD916, 0xD93A), false };
        }
        self = away.x;
    }
    if (ActorHeroDirection8((u8)rd16(actor_nearest_hero + self)).a >= 4) {
        return (struct r_a16_c){ VER(0xD908, 0xD92C), false };
    }
    self = rd16(actor_now);
    if ((rd16(actor_shield_marks + self) & 0x0040) == 0) {
        return (struct r_a16_c){ VER(0xD906, 0xD92A), false };
    }
    if (rd16(actor_conditions + hero_record(rd16(actor_nearest_hero + self))) != 0) {
        (void)ActorRandom(1);
        return (struct r_a16_c){ VER(0xD902, 0xD926), false };
    }
    pick = ActorRandom(1).a;
    return (struct r_a16_c){ rd16(pouncer_attacks + (u16)(pick << 1)), false };
}

/*
 * @routine C2:5248 EnemyPouncerAttackSecond
 * WHAT IT DOES: The attack in the second mode.
 * HOW: The first time one of four scripts by chance, and bit 15 of $7E is set; from then on always the same.
 * WAITS: no.
 * Entry: carry, handed back when bit 15 was set; its caller gives false. Exit: the script's address and
 * false.
 */
struct r_a16_c EnemyPouncerAttackSecond(bool carry)
{
    u16 self = rd16(actor_now);
    u16 mode = rd16(actor_mode + self);
    u16 pick;

    if (mode & TOLD) {
        return (struct r_a16_c){ VER(0xD911, 0xD935), carry };
    }
    wr16(actor_mode + self, mode | TOLD);
    pick = ActorRandom(3).a;
    return (struct r_a16_c){ rd16(pouncer_first_attacks + (u16)(pick << 1)), false };
}

/*
 * @routine C2:526A EnemyPouncerHitScript
 * WHAT IT DOES: Names the script that runs when the boss was hit.
 * HOW: A table has one for each mode.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the script's address.
 */
u16 EnemyPouncerHitScript(u16 self)
{
    return rd16(pouncer_hit_scripts + mode_entry(self));
}

/*
 * @routine C2:5277 EnemyPouncerNothing
 * WHAT IT DOES: Nothing: the boss has no doings of its own at its end.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyPouncerNothing(void)
{
}

/*
 * @routine C2:5278 EnemyPouncerLeap
 * WHAT IT DOES: Movement each frame during a leap: up and down, and across the ground.
 * HOW: Height and upward speed are a whole part and a fraction. Below the ground all four become 0. Then the
 * pull in $0FC0 and $0FC2 is added to the upward speed, and the common movement does the rest.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyPouncerLeap(u16 self)
{
    bool carry = false;
    u16 sum = rd16(actor_rise_part + self);

    wr16(actor_altitude_part + self, add16(sum, rd16(actor_altitude_part + self), &carry));
    sum = rd16(actor_rise + self);
    sum = add16(sum, rd16(actor_altitude + self), &carry);
    wr16(actor_altitude + self, sum);
    if (sum & 0x8000) {
        wr16(actor_altitude_part + self, 0);
        wr16(actor_altitude + self, 0);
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
 * @routine C2:52B0 EnemyPouncerOutOfSight
 * WHAT IT DOES: Tells the script whether the boss is high enough to be out of sight.
 * HOW: Height 512 or more.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true to go on.
 */
bool EnemyPouncerOutOfSight(u16 self)
{
    return rd16(actor_altitude + self) >= 0x0200;
}

/*
 * @routine C2:52B7 EnemyPouncerPin
 * WHAT IT DOES: Puts the character the boss is after under it and holds him.
 * HOW: First the common hold of a character who is in animation $A4. Then his place becomes
 * the boss's. If he has no condition and fields $60 and $0E of his record are 0, animation $24 goes to $01E5,
 * bit 0 is set in $0190, and $01B4 becomes $20.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyPouncerPin(u16 self)
{
    u16 hero = EnemyCatcherHideHeld(self);

    wr16(hero_x + hero, rd16(actor_map_x + self));
    wr16(hero_y + hero, rd16(actor_map_y + self));
    if (rd16(actor_conditions + hero) != 0) {
        return;
    }
    if (rd8(actor_effect + hero) != 0 || rd8(actor_look_marks + hero) != 0) {
        return;
    }
    wr8(actor_act_wanted + hero, 0x24);
    set8(actor_conditions + hero, 0x01);
    wr8(actor_held_time + hero, 0x20);
}

/*
 * @routine C2:52F0 EnemyPouncerMarkBothHit
 * WHAT IT DOES: Notes that the boss and the character it is after have hit each other already.
 * HOW: $59 of the boss gets the character's bit, $5A of the character the boss's, by the number of its
 * record.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyPouncerMarkBothHit(u16 self)
{
    u16 number = rd16(actor_nearest_hero + self);
    u16 hero;

    set8(actor_hit_by + self, rd8(bit_of_number + number));
    self = rd16(actor_now);
    hero = hero_record(rd16(actor_nearest_hero + self));
    number = (u16)(rd16(actor_now) - BOSS_RECORDS);
    number = swap(number >> 1);
    set8(actor_has_hit + hero, rd8(bit_of_number + number));
}
