/* The flying boss in its fighting place: the spells it casts from there. */
#include "som.h"

enum { HERO_RECORDS = 0xE000, DIRECT_PAGE = 0x0200, DYING = 18 };

/* The low byte of Y comes through the random number routine unharmed; the high one is that routine's. */
static u16 y_after_random(u16 left, u16 before)
{
    return (u16)((left & 0xFF00) | (before & 0x00FF));
}

/*
 * @routine C2:9381 FlyerFight
 * WHAT IT DOES: State 11: the boss stands before the characters and casts a spell each time its wait is over.
 * HOW: $AD counts up to the wait in $2D; then a new wait is set and a spell is cast. After 240 frames it
 * leaves (next state). When the top bit of $190 says it is beaten, colour sets 13 and 14 fade
 * to palettes $84 and $85 and state 18 follows.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerFight(void)
{
    u16 self = rd16(actor_now);
    u16 waited;

    if (rd16(actor_conditions + self) & 0x8000) {
        wr16(actor_state + self, DYING);
        wr16(actor_frames + self, 0);
        (void)EffectFadeStart(0x0078, 0x0084, 0x000D);
        (void)EffectFadeStart(0x0078, 0x0085, 0x000E);
        return false;
    }
    waited = rd16(actor_rested + self);
    if (waited >= rd16(actor_pause + self)) {
        ActorSetAttackWait(self);
        wr16(actor_rested + self, 0);
        FlyerCastSpell();
    }
    self = rd16(actor_now);
    if (rd16(actor_frames + self) >= 0x00F0) {
        inc16(actor_state + self);
    }
    return false;
}

/*
 * @routine C2:93CB FlyerCastSpell
 * WHAT IT DOES: Picks the boss's spell: the first one, unless it already has its effect.
 * HOW: Looks for the nearest character. With bit 6 of $1B1 of the boss's record clear it takes spell 0,
 * else it chooses by the character's state.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlyerCastSpell(void)
{
    struct r_x16_y16 look = ActorLookAtNearestEight();
    u16 self = rd16(actor_now);

    if (rd16(actor_shield_marks + self) & 0x0040) {
        FlyerCastOnHero(self);
        return;
    }
    FlyerCastNumber(0, look.y);
}

/*
 * @routine C2:93DD FlyerCastRandom
 * WHAT IT DOES: An unused way to pick the spell: one of four by chance, unless byte $1B0 of the record is
 * set.
 * HOW: A random number from 0 to 3, plus 1. Nothing found calls it.
 * WAITS: no.
 * Entry: self, the actor's record; low, the low byte of Y, which goes along. Exit: nothing.
 */
void FlyerCastRandom(u16 self, u8 low)
{
    if ((rd16(actor_magic_marks + self) & 0x00FF) != 0) {
        FlyerCastOnHero(self);
        return;
    }
    struct r_a16_x16_y16_z chance = ActorRandom(3);
    FlyerCastNumber((u16)(chance.a + 1), y_after_random(chance.y, low));
}

/*
 * @routine C2:93EE FlyerCastOnHero
 * WHAT IT DOES: Picks a spell by the state of the character the boss looks at.
 * HOW: With bit 6 of $1B1 of the character's record set it takes spell 5. Else it takes spell 6 one time
 * in three and nothing the other two times.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void FlyerCastOnHero(u16 self)
{
    u16 number = rd16(actor_nearest_hero + self);
    u16 swapped = (u16)(number << 8 | number >> 8);
    u16 hero = (u16)((u16)(swapped << 1) + HERO_RECORDS);

    if (rd16(actor_shield_marks + hero) & 0x0040) {
        FlyerCastNumber(5, hero);
        return;
    }
    struct r_a16_x16_y16_z chance = ActorRandom(2);
    if (!chance.z) {
        return;
    }
    FlyerCastNumber(6, y_after_random(chance.y, hero));
}

/*
 * @routine C2:9411 FlyerCastNumber
 * WHAT IT DOES: Casts the spell with the given number of the boss's own list of seven.
 * HOW: Jumps through a table to a routine that knows the spell.
 * WAITS: no.
 * Entry: number, 0 to 6; y, which goes along. Exit: nothing.
 */
void FlyerCastNumber(u16 number, u16 y)
{
    FlyerSpellTable((u16)(number << 1), y);
}

/*
 * @routine C2:9424 FlyerSpellFirst
 * WHAT IT DOES: Casts spell $22 on the boss itself.
 * HOW: The high byte 2 says that the target is the boss.
 * WAITS: no.
 * Entry: y, which goes along. Exit: nothing.
 */
void FlyerSpellFirst(u16 y)
{
    FlyerSpellCast(0x0222, y);
}

/*
 * @routine C2:9429 FlyerSpellSecond
 * WHAT IT DOES: Casts spell $05 on the boss itself.
 * HOW: The high byte 2 says that the target is the boss.
 * WAITS: no.
 * Entry: y, which goes along. Exit: nothing.
 */
void FlyerSpellSecond(u16 y)
{
    FlyerSpellCast(0x0205, y);
}

/*
 * @routine C2:942E FlyerSpellThird
 * WHAT IT DOES: Casts spell $1C on the boss itself.
 * HOW: The high byte 2 says that the target is the boss.
 * WAITS: no.
 * Entry: y, which goes along. Exit: nothing.
 */
void FlyerSpellThird(u16 y)
{
    FlyerSpellCast(0x021C, y);
}

/*
 * @routine C2:9433 FlyerSpellFourth
 * WHAT IT DOES: Casts spell $04 on the boss itself.
 * HOW: The high byte 2 says that the target is the boss.
 * WAITS: no.
 * Entry: y, which goes along. Exit: nothing.
 */
void FlyerSpellFourth(u16 y)
{
    FlyerSpellCast(0x0204, y);
}

/*
 * @routine C2:9438 FlyerSpellFifth
 * WHAT IT DOES: Casts spell $29 on the boss itself.
 * HOW: The high byte 2 says that the target is the boss.
 * WAITS: no.
 * Entry: y, which goes along. Exit: nothing.
 */
void FlyerSpellFifth(u16 y)
{
    FlyerSpellCast(0x0229, y);
}

/*
 * @routine C2:943D FlyerSpellSixth
 * WHAT IT DOES: Casts spell $26 on the character the boss looks at.
 * HOW: The high byte 0 says that the target is that one character.
 * WAITS: no.
 * Entry: y, which goes along. Exit: nothing.
 */
void FlyerSpellSixth(u16 y)
{
    FlyerSpellCast(0x0026, y);
}

/*
 * @routine C2:9442 FlyerSpellSeventh
 * WHAT IT DOES: Casts spell $28 on the character the boss looks at.
 * HOW: The high byte 0 says that the target is that one character.
 * WAITS: no.
 * Entry: y, which goes along. Exit: nothing.
 */
void FlyerSpellSeventh(u16 y)
{
    FlyerSpellCast(0x0028, y);
}

/*
 * @routine C2:9445 FlyerSpellCast
 * WHAT IT DOES: Casts a spell: writes the order into the boss's record and carries it out.
 * HOW: Sets the targets, then calls the spell program. If that answers 0 in its low byte, $60 of the
 * record is cleared and the screen program is told, by the record's offset.
 * WAITS: no.
 * Entry: order, the spell and the kind of target in the high byte; y, which goes along. Exit: nothing.
 */
void FlyerSpellCast(u16 order, u16 y)
{
    struct r_x16_y16 set = EnemyPrepareSpell(order, rd16(actor_now), y);
    struct r_a16_x8_y8 answer = StatusDoorPairHit(set.x, set.y, DIRECT_PAGE);

    if ((answer.a & 0x00FF) == 0) {
        wr16(actor_effect + rd16(actor_now), 0);
        (void)EffectDoorCastSpell(rd16(actor_now) & 0x1FFF, answer.y);
    }
}
