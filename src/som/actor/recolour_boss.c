/* A boss that changes its colours: its choice of moves and attacks, and the changes. */
#include "som.h"

enum { SECOND_MODE = 8 };

/* Turns to the nearest character: number and direction go to the record. Hands back how far he is. */
static struct r_a16_x16 look_at_nearest(void)
{
    u16 hero = ActorFindNearestHero().a;
    u16 self = rd16(actor_now);
    struct r_a16_x16 side;

    wr16(actor_nearest_hero + self, hero);
    side = ActorHeroDirection4((u8)hero);
    wr16(actor_hero_direction + side.x, side.a);
    return ActorNearnessOfHero((u8)rd16(actor_nearest_hero + side.x));
}

/* The script for the direction in the row that the variant and the mode have picked. */
static u16 script_in_row(u32 table)
{
    u16 self = rd16(actor_now);
    u16 entry = (u16)(rd16(actor_hero_direction + self) << 1);

    entry = (u16)(entry + rd16(boss_own_word_1));
    return rd16(table + entry);
}

/* Gives rows 13 and 14 of the colours new palettes, and lets both fade there. */
static void fade_two_rows(u8 noted_13, u8 noted_14, u16 fade_14, u16 steps)
{
    wr8(colour_row_palettes + 13, noted_13);
    wr8(colour_row_palettes + 14, noted_14);
    (void)EffectFadeStart(steps, noted_13, 13);
    (void)EffectFadeStart(steps, fade_14, 14);
}

#if !JP
/*
 * @routine C2:42E1 EnemyRecolourStartMarked
 * WHAT IT DOES: The start of the boss in the US version, which marks its record first.
 * HOW: The record's $A2 is set to $C7, then the start proper. The Japanese version begins with that.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyRecolourStartMarked(u16 self)
{
    ActorSetPictureC7(self);
    EnemyRecolourStart(self);
}
#endif

/*
 * @routine C2:42E4 EnemyRecolourStart
 * WHAT IT DOES: Start of the boss: first mode.
 * HOW: $7E of the record becomes 0.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyRecolourStart(u16 self)
{
    wr16(actor_mode + self, 0);
}

/*
 * @routine C2:42E8 EnemyRecolourChooseMove
 * WHAT IT DOES: Picks the boss's next move by the nearest character's distance and direction.
 * HOW: Two steps or more away: one table by direction. Nearer: one of two tables, by a chance of one in three
 * and two in three.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyRecolourChooseMove(void)
{
    u32 table = recolour_moves_far;
    u16 self;

    if (look_at_nearest().a < 2) {
        table = ActorRandom(2).a == 0 ? recolour_moves_near_rare : recolour_moves_near;
    }
    self = rd16(actor_now);
    return rd16(table + (u16)(rd16(actor_hero_direction + self) << 1));
}

/*
 * @routine C2:4330 EnemyRecolourHalfGone
 * WHAT IT DOES: Changes the boss to its second mode once half its hit points are gone.
 * HOW: Half of $0184 is compared with $0182; $7E becomes 8.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when it changed.
 */
bool EnemyRecolourHalfGone(u16 self)
{
    u16 half = (u16)(rd16(actor_hit_points_full + self) >> 1);

    if (half < rd16(actor_hit_points + self)) {
        return false;
    }
    wr16(actor_mode + self, SECOND_MODE);
    return true;
}

/*
 * @routine C2:4341 EnemyRecolourChooseAttack
 * WHAT IT DOES: Picks the boss's next attack.
 * HOW: The change to the second mode has a script of its own for each variant. Else the variant and the mode
 * pick a row of four words, kept in $0358. Right at a character half the time one of two scripts of the
 * variant; otherwise, and at one step, one of two tables by direction. Farther off, when he stands in line, a
 * third table, where 0 means no script. If nothing came of that, one time in 17 it still attacks, with one of
 * two scripts by chance.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: false and the script's address, or true for no attack.
 */
struct r_a16_c EnemyRecolourChooseAttack(u16 self)
{
    struct r_a16_x16 away;
    u16 row, steps, script, roll;

    if (rd16(actor_mode + self) == 0 && EnemyRecolourHalfGone(self)) {
        u16 entry = (u16)(rd16(actor_variant + self) << 1);

        return (struct r_a16_c){ rd16(recolour_mode_scripts + entry), false };
    }
    row = (u16)(rd16(actor_variant + self) << 4);
    wr16(boss_own_word_1, (u16)(row + rd16(actor_mode + self)));

    away = look_at_nearest();
    steps = away.a;
    if (steps < 1) {
        steps = ActorRandom(1).a;
        if (steps == 0) {
            wr16(setup_progress, (u16)(ActorRandom(1).a << 1));
            self = rd16(actor_now);
            row = (u16)(rd16(actor_variant + self) << 2);
            row = (u16)(row + rd16(setup_progress));
            return (struct r_a16_c){ rd16(recolour_attacks_close + row), false };
        }
    }
    if (steps < 2) {
        script = script_in_row(ActorRandom(1).a == 0 ? recolour_attacks_near_b : recolour_attacks_near_a);
        return (struct r_a16_c){ script, false };
    }
    if (!ActorIsOffHeroLines((u8)rd16(actor_nearest_hero + away.x)).c) {
        script = script_in_row(recolour_attacks_in_line);
        if (script != 0) {
            return (struct r_a16_c){ script, false };
        }
    }
    roll = ActorRandom(16).a;
    if (roll != 0) {
        return (struct r_a16_c){ roll, true };
    }
    if (ActorRandom(2).a == 0) {
        return (struct r_a16_c){ VER(0xD6A3, 0xD6C7), false };
    }
    self = rd16(actor_now);
    if (rd16(actor_variant + self) == 0) {
        return (struct r_a16_c){ VER(0xD6A5, 0xD6C9), false };
    }
    return (struct r_a16_c){ VER(0xD6C8, 0xD6EC), false };
}

/*
 * @routine C2:4412 EnemyRecolourNothing
 * WHAT IT DOES: Nothing: the boss has no doings of its own at its end.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyRecolourNothing(void)
{
}

/*
 * @routine C2:4413 EnemyRecolourNearEnough
 * WHAT IT DOES: Tells the script whether the second variant may stop waiting for a character.
 * HOW: The first variant never waits. The second waits at least 24 frames and at most 60; between them it
 * goes on when the nearest character is less than five steps of 16 away.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true to go on.
 */
bool EnemyRecolourNearEnough(u16 self)
{
    u16 frames;

    if (rd16(actor_variant + self) == 0) {
        return true;
    }
    frames = rd16(actor_frames + self);
    if (frames < 0x0018) {
        return false;
    }
    if (frames >= 0x003C) {
        return true;
    }
    self = ActorLookAtNearestFour();
    return ActorDistanceSteps((u8)rd16(actor_nearest_hero + self)).a < 5;
}

/*
 * @routine C2:4437 EnemyRecolourChange
 * WHAT IT DOES: Fades the second variant to its other colours.
 * HOW: Rows 13 and 14 go to palettes $1C and $1D in 16 steps, and the numbers are noted. The first variant
 * has no other colours.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyRecolourChange(u16 self)
{
    if (rd16(actor_variant + self) != 0) {
        fade_two_rows(0x1C, 0x1D, 0x1D, 0x0010);
    }
}

/*
 * @routine C2:4467 EnemyRecolourChangeDone
 * WHAT IT DOES: Tells the script whether the change of colours has had its time.
 * HOW: 16 frames for the second variant, none for the first.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true to go on.
 */
bool EnemyRecolourChangeDone(u16 self)
{
    if (rd16(actor_variant + self) == 0) {
        return true;
    }
    return rd16(actor_frames + self) >= 0x0010;
}

/*
 * @routine C2:4477 EnemyRecolourChangeBack
 * WHAT IT DOES: Fades the boss to another two palettes in 22 steps.
 * HOW: Rows 13 and 14 are noted as palettes $1E and $1F, but both fade to $1E; the second should have been
 * $1F.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyRecolourChangeBack(void)
{
    fade_two_rows(0x1E, 0x1F, 0x1E, 0x0016);
}

/*
 * @routine C2:44A2 EnemyRecolourGlide
 * WHAT IT DOES: Movement each frame: goes on at its speed and turns back at walls.
 * HOW: The common movement with the word that is always 0, which means turning back.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyRecolourGlide(u16 self)
{
    (void)ActorMoveChoosing(rd16(word_zero), self);
}
