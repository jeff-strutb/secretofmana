/* The moon spirit's spell whose outcome nobody can foresee: one of eight things, often for all at once. */
#include "som.h"

enum {
    LAST_ACTOR = 0x0A00,        /* records of 512 bytes: three characters, three enemies */
    LAST_HERO = 0x0400,
    FIRST_ENEMY = 0x0600,
    DEAD = 0x80                 /* $E191 */
};

/* Sets a bit in all records from one down to the first; $03CC goes through them. */
static void set_down_from(u16 last, u32 field, u8 bit)
{
    wr16(rules_place, last);
    do {
        u16 who = rd16(rules_place);
        set8(field + who, bit);
        (void)dec8(rules_place + 1);
    } while (!(dec8(rules_place + 1) & 0x80));
}

/* Gives the target all four kinds of magic of $E1B0 at once. */
static void set_all_magic(u8 magic)
{
    u16 target = rd16(rules_second);
    u8 time = rd8(rules_effect_time);

    wr8(actor_attack_magic_time + target, time);
    wr8(actor_hit_magic_time + target, time);
    wr8(actor_evade_magic_time + target, time);
    wr8(actor_defence_magic_time + target, time);
    wr8(actor_magic + target, magic);
}

/*
 * @routine C8:EEF5 MagicLunarRandom
 * WHAT IT DOES: The moon spirit's spell with a random outcome.
 * HOW: The strength is worked out for those outcomes that last. A random number from 0 to 7 picks the message
 * and the outcome. The table has a ninth entry, more magic points, which the number never reaches.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicLunarRandom(void)
{
    enum { OUTCOMES = 8 };
    u16 target = rd16(rules_second);
    u16 outcome, index;

    MagicElement(target);
    (void)MagicStrength(target);
    outcome = StatusRandomBelowFar(OUTCOMES) & 0x0F;
    TextSayRandomEffect(outcome);
    index = (u16)(outcome << 1);
    return MagicLunarEffectTable(index, index);
}

/*
 * @routine C8:EF2B MagicLunarHealAll
 * WHAT IT DOES: Outcome 0: characters and enemies alike get all their hit points back.
 * HOW: The most hit points of each become its healing, except for the dead; from the last record down.
 * WAITS: no.
 * Entry: only the high byte of A means anything. Exit: the last healing given, or A as it was; only the high
 * byte is wanted.
 */
u16 MagicLunarHealAll(u16 a)
{
    wr16(rules_place, LAST_ACTOR);
    do {
        u16 who = rd16(rules_place);
        if (!(rd8(actor_condition_now + 1 + who) & DEAD)) {
            a = rd16(object_hit_points_most + who);
            wr16(actor_healing + who, a);
        }
        (void)dec8(rules_place + 1);
    } while (!(dec8(rules_place + 1) & 0x80));
    return a;
}

/*
 * @routine C8:EF48 MagicLunarAllUp
 * WHAT IT DOES: Outcome 1: attack, hit, evade and defence of the target go up.
 * HOW: Each pair of bits in $E1B0 becomes 1; the time is a quarter of the spell's strength.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: nothing.
 */
void MagicLunarAllUp(void)
{
    set_all_magic(0x55);
}

/*
 * @routine C8:EF5E MagicLunarAllDown
 * WHAT IT DOES: Outcome 2: attack, hit, evade and defence of the target go down.
 * HOW: Each pair of bits in $E1B0 becomes 2; the time is a quarter of the spell's strength.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: nothing.
 */
void MagicLunarAllDown(void)
{
    set_all_magic(0xAA);
}

/*
 * @routine C8:EF74 MagicLunarConfuseAll
 * WHAT IT DOES: Outcome 3: characters and enemies are all confused.
 * HOW: Bit 7 of $E190 in all six records, without a look at whether they are in use or guarded.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MagicLunarConfuseAll(void)
{
    set_down_from(LAST_ACTOR, actor_condition_now, 0x80);
}

/*
 * @routine C8:EF8A MagicLunarMoogles
 * WHAT IT DOES: Outcome 4: characters and enemies all turn into moogles.
 * HOW: Bit 4 of $E191 in all six records.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MagicLunarMoogles(void)
{
    set_down_from(LAST_ACTOR, actor_condition_now + 1, 0x10);
}

/*
 * @routine C8:EFA0 MagicLunarTinyHeroes
 * WHAT IT DOES: Outcome 5: the three characters become tiny.
 * HOW: Bit 1 of $E191 in the three records.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MagicLunarTinyHeroes(void)
{
    set_down_from(LAST_HERO, actor_condition_now + 1, 0x02);
}

/*
 * @routine C8:EFB6 MagicLunarWeakEnemies
 * WHAT IT DOES: Outcome 6: the three enemies change to something weaker, as the message has it.
 * HOW: Bit 3 of $E191 in the three records, from the first enemy up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MagicLunarWeakEnemies(void)
{
    enum { PAST_LAST = 0x0C };

    wr16(rules_place, FIRST_ENEMY);
    do {
        u16 who = rd16(rules_place);
        set8(actor_condition_now + 1 + who, 0x08);
        (void)inc8(rules_place + 1);
        (void)inc8(rules_place + 1);
    } while (rd8(rules_place + 1) != PAST_LAST);
}

/*
 * @routine C8:EFD0 MagicLunarSenseless
 * WHAT IT DOES: Outcome 7: characters and enemies are all knocked senseless.
 * HOW: Bit 4 of $E190 in all six records.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MagicLunarSenseless(void)
{
    set_down_from(LAST_ACTOR, actor_condition_now, 0x10);
}

/*
 * @routine C8:EFE6 MagicLunarMagicPoints
 * WHAT IT DOES: Outcome 8, which is never drawn; its message says that magic points come back.
 * HOW: It would halve the most magic points the caster can have and give none.
 * WAITS: no.
 * Entry: the caster's offset at $0383. Exit: nothing.
 */
void MagicLunarMagicPoints(void)
{
    u16 caster = rd16(rules_first);

    wr8(object_magic_points_most + caster, rd8(object_magic_points_most + caster) >> 1);
}
