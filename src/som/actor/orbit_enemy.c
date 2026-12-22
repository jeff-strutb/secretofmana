/* A boss with six parts that circle about it: its choice of moves and attacks, its flight, and the parts. */
#include "som.h"

enum { HERO_RECORDS = 0xE000, ORBIT_WIDEST = 0x0050, ORBIT_STEP = 4 };

/* Word number `n` of a table of scripts, as a choice of attack. */
static struct r_a16_c script_of(u32 table, u16 n)
{
    return (struct r_a16_c){ rd16(table + (u16)(n << 1)), false };
}

/* One of a table's scripts by chance: `last` is the highest number that may come up. */
static struct r_a16_c random_script(u32 table, u8 last)
{
    return script_of(table, ActorRandom(last).a);
}

/*
 * @routine C2:62B8 EnemyOrbitStart
 * WHAT IT DOES: Start of the boss.
 * HOW: Field $7A at 1, $7E, which says that an attack has just been chosen, at 0.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyOrbitStart(u16 self)
{
    wr16(actor_step + self, 1);
    wr16(actor_mode + self, 0);
}

/*
 * @routine C2:62C2 EnemyOrbitChooseMove
 * WHAT IT DOES: Picks the boss's next move.
 * HOW: Right after an attack one time in two, otherwise one time in five, it goes after a character taken
 * by chance. Else it is the nearest one, and one of three scripts goes by the direction he is in: 1 or 3,
 * 0, 2.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the address of the move's script.
 */
u16 EnemyOrbitChooseMove(u16 self)
{
    bool any_hero = false;
    u16 hero;
    struct r_a16_x16 look;

    if (rd16(actor_mode + self) != 0) {
        wr16(actor_mode + self, 0);
        any_hero = ActorRandom(1).a == 0;
    }
    if (any_hero || ActorRandom(4).a == 0) {
        hero = ActorRandom(2).a;
        self = rd16(actor_now);
        wr16(actor_nearest_hero + self, hero);
        return VER(0xDFC2, 0xDFE6);
    }

    hero = ActorFindNearestHero().a;
    self = rd16(actor_now);
    wr16(actor_nearest_hero + self, hero);
    look = ActorHeroDirection4((u8)hero);
    wr16(actor_hero_direction + look.x, look.a);
    if (look.a & 1) {
        return VER(0xDFBC, 0xDFE0);
    }
    if ((look.a & 2) == 0) {
        return VER(0xDFBE, 0xDFE2);
    }
    return VER(0xDFC0, 0xDFE4);
}

/*
 * @routine C2:630F EnemyOrbitChooseAttack
 * WHAT IT DOES: Picks the boss's next attack.
 * HOW: With the nearest character in direction 1 and near (under 3 in the common count) the form in $42
 * picks the script; one time in three it does so in another table. Otherwise by chance from the form's own
 * list. One script of the third form needs a character whose $190 is 0; if it is not there is no attack.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the attack's script and false; or true, with the character's $190,
 * if there is none.
 */
struct r_a16_c EnemyOrbitChooseAttack(void)
{
    enum { NEEDS_WELL_HERO = VER(0xDFD4, 0xDFF8) };
    u16 self = rd16(actor_now);
    u16 hero, form, swapped, condition;
    struct r_a16_x16 look;
    struct r_a16_c choice;

    wr16(actor_mode + self, rd16(word_ones));
    hero = ActorFindNearestHero().a;
    self = rd16(actor_now);
    wr16(actor_nearest_hero + self, hero);
    look = ActorHeroDirection4((u8)hero);
    wr16(actor_hero_direction + look.x, look.a);
    if (look.a == 1 && ActorNearnessOfHero((u8)rd16(actor_nearest_hero + look.x)).a < 3) {
        self = rd16(actor_now);
        return script_of(orbit_near_attacks, rd16(actor_variant + self));
    }
    if (ActorRandom(2).a == 0) {
        self = rd16(actor_now);
        return script_of(orbit_special_attacks, rd16(actor_variant + self));
    }

    self = rd16(actor_now);
    form = rd16(actor_variant + self);
    if (form == 0) {
        return random_script(orbit_attacks_first, 1);
    }
    if (form != 2) {
        return random_script(orbit_attacks_second, 1);
    }
    choice = random_script(orbit_attacks_third, 2);
    if (choice.a != NEEDS_WELL_HERO) {
        return choice;
    }
    self = rd16(actor_now);
    hero = rd16(actor_nearest_hero + self);
    swapped = (u16)(hero << 8 | hero >> 8);
    condition = rd16(actor_conditions + (u16)((u16)(swapped << 1) + HERO_RECORDS));
    if (condition == 0) {
        return choice;
    }
    wr16(actor_mode + self, 0);
    return (struct r_a16_c){ condition, true };
}

/*
 * @routine C2:63AB EnemyOrbitNothing
 * WHAT IT DOES: Nothing: the boss has nothing to put right when it ends.
 * HOW: An empty routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyOrbitNothing(void)
{
}

/*
 * @routine C2:63AC EnemyOrbitChase
 * WHAT IT DOES: Flies after the nearest character, gaining speed.
 * HOW: The direction to him, one of 8, picks what is added to the speed from the table at DC:E2F3, 1 a
 * frame along either axis, with 4 as the limit. The pointer to the table is written bank first. Then the
 * common movement that turns away from walls.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyOrbitChase(void)
{
    enum { TOP_SPEED = 4, GAINS = 0xDCE2F3 };
    u16 hero = ActorFindNearestHero().a;
    u16 self = rd16(actor_now);
    u16 direction;

    wr16(actor_nearest_hero + self, hero);
    direction = ActorHeroDirection8((u8)hero).a;
    self = rd16(actor_now);
    wr16(actor_hero_direction + self, direction);
    wr16(setup_progress, TOP_SPEED);
    wr16(actor_scratch_pointer + 1, W(BANK(GAINS), 0));
    wr16(actor_scratch_pointer, PTR(GAINS));
    ActorSpeedUpTowards(self);
    (void)ActorMoveChoosing(rd16(word_zero), self);
}

/*
 * @routine C2:63D4 EnemyOrbitMakeParts
 * WHAT IT DOES: Script order: sends out the six parts that circle about the boss.
 * HOW: Each is an actor of its own. From tables come the middle of its circle ($B6, $B8, seen from the
 * boss) and the two angles it starts with ($B0, $B2); the boss's record goes to $BA. Stops early when no
 * actor is free.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyOrbitMakeParts(void)
{
    enum { PARTS = 6 };

    wr16(actor_scratch_1, rd16(actor_now));
    wr16(setup_progress, 0);
    do {
        struct r_x16_c part = ActorMake(at_EnemyOrbitPartUpdate, 0xA901);
        u16 entry;

        if (part.c) {
            break;
        }
        entry = (u16)(rd16(setup_progress) << 2);
        wr16(actor_move_choice + part.x, rd16(orbit_part_middles + entry));
        wr16(actor_attack_choice + part.x, rd16(orbit_part_middles + 2 + entry));
        entry = (u16)(rd16(setup_progress) << 1);
        wr16(actor_owner + part.x, rd16(orbit_part_angles_x + entry));
        wr16(actor_script_place + part.x, rd16(orbit_part_angles_y + entry));
        wr16(actor_struck_choice + part.x, rd16(actor_scratch_1));
        inc16(setup_progress);
    } while (rd16(setup_progress) != PARTS);
}

/*
 * @routine C2:641D EnemyOrbitPartUpdate
 * WHAT IT DOES: One frame of a circling part.
 * HOW: Goes at once if the boss is beaten (bit 15 of its $190). Else the state in $94 picks the routine:
 * start, out, round, in.
 * WAITS: no.
 * Entry: self, the part's record. Exit: true when the part is to go.
 */
bool EnemyOrbitPartUpdate(u16 self)
{
    u16 boss = rd16(actor_struck_choice + self);

    if (rd16(actor_conditions + boss) & 0x8000) {
        return true;
    }
    return EnemyOrbitPartStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:6437 EnemyOrbitPartStart
 * WHAT IT DOES: Start of a circling part.
 * HOW: Next state, animation $C0, in play, the circle's size in $B4 at 1. The first step comes at once.
 * WAITS: no.
 * Entry: nothing. Exit: false, the part stays.
 */
bool EnemyOrbitPartStart(void)
{
    u16 self = rd16(actor_now);

    inc16(actor_state + self);
    ActorSetAnimation(0x00C0, self);
    wr16(actor_in_use + self, 1);
    wr16(actor_start_routine + self, 1);
    return EnemyOrbitPartOut();
}

/*
 * @routine C2:644B EnemyOrbitPartOut
 * WHAT IT DOES: The part circles outward.
 * HOW: The size grows by 4 a frame; when it would reach $50 the next state begins, in the same frame, for
 * which the angles then turn a second time.
 * WAITS: no.
 * Entry: nothing. Exit: true when the part is to go.
 */
bool EnemyOrbitPartOut(void)
{
    u16 self = rd16(actor_now);
    u16 size;

    EnemyCirclerTurn(self);
    self = rd16(actor_now);
    size = (u16)(rd16(actor_start_routine + self) + ORBIT_STEP);
    if (size < ORBIT_WIDEST) {
        wr16(actor_start_routine + self, size);
        EnemyCirclerPlace(self);
        return false;
    }
    inc16(actor_state + self);
    wr16(actor_frames + self, 0);
    return EnemyOrbitPartRound();
}

/*
 * @routine C2:646C EnemyOrbitPartRound
 * WHAT IT DOES: The part circles at its widest for 80 frames.
 * HOW: Watches the frame count in $96; the angles turn and the place is worked out by common steps.
 * WAITS: no.
 * Entry: nothing. Exit: true when the part is to go.
 */
bool EnemyOrbitPartRound(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) < 0x0050) {
        EnemyCirclerTurn(self);
        EnemyCirclerPlace(rd16(actor_now));
        return false;
    }
    inc16(actor_state + self);
    return EnemyOrbitPartIn();
}

/*
 * @routine C2:6483 EnemyOrbitPartIn
 * WHAT IT DOES: The part circles inward again and goes.
 * HOW: The size shrinks by 4 a frame; when it would fall below 0 the part is done.
 * WAITS: no.
 * Entry: nothing. Exit: true when the part is to go.
 */
bool EnemyOrbitPartIn(void)
{
    u16 self = rd16(actor_now);
    u16 size;

    EnemyCirclerTurn(self);
    self = rd16(actor_now);
    size = (u16)(rd16(actor_start_routine + self) - ORBIT_STEP);
    if (size & 0x8000) {
        return true;
    }
    wr16(actor_start_routine + self, size);
    EnemyCirclerPlace(self);
    return false;
}
