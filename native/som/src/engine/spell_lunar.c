/* spell_lunar.c: the moon spirit's spell whose outcome nobody can foresee: one of eight things, often for all at once. */
#include "engine/spell_work.h"
#include "menu/battle_messages.h"
#include "menu/status_random.h"

/* The heroes and the enemies on a map with fights are g.actors[0] to [FIGHTERS - 1]. */
enum { FIRST_ENEMY = HEROES, FIGHTERS = HEROES + ENEMIES };

/* Gives some fighters an ailment, whether they are in use or guarded or not. */
static void ail_from_to(int first, int end, u16 ailment)
{
    for (int i = first; i < end; i++)
        g.actors[i].condition |= ailment;
}

/* Gives the target magic on attack, hit, evade and defence at once. */
static void set_all_magic(SpellWork *w, u8 magic)
{
    Actor *target = w->target;

    target->attack_magic_time = w->effect_time;
    target->hit_magic_time = w->effect_time;
    target->evade_magic_time = w->effect_time;
    target->defence_magic_time = w->effect_time;
    target->magic = magic;
}

/* All fighters who are not dead get all their hit points back. */
static void MagicLunarHealAll(void)
{
    for (int i = 0; i < FIGHTERS; i++) {
        if (!(g.actors[i].condition & AILMENT_DEAD))
            g.actors[i].healing = g.actors[i].hit_points_most;
    }
}

/*
 * @routine C8:EEF5 MagicLunarRandom
 * @routine C8:EF2B MagicLunarHealAll
 * @routine C8:EF48 MagicLunarAllUp
 * @routine C8:EF5E MagicLunarAllDown
 * @routine C8:EF74 MagicLunarConfuseAll
 * @routine C8:EF8A MagicLunarMoogles
 * @routine C8:EFA0 MagicLunarTinyHeroes
 * @routine C8:EFB6 MagicLunarWeakEnemies
 * @routine C8:EFD0 MagicLunarSenseless
 * WHAT IT DOES: The moon spirit's spell with a random outcome. The strength counts only for the two outcomes that last.
 */
void MagicLunarRandom(SpellWork *w)
{
    enum { HEAL_ALL, ALL_UP, ALL_DOWN, CONFUSE_ALL, MOOGLES, TINY_HEROES, WEAK_ENEMIES, SENSELESS, OUTCOMES };

    MagicElement(w);
    MagicStrength(w);
    int outcome = StatusRandomBelow(OUTCOMES);
    TextSayRandomEffect(outcome);
    switch (outcome) {
    case HEAL_ALL:
        MagicLunarHealAll();
        break;
    case ALL_UP:
        set_all_magic(w, MAGIC_ATTACK_UP | MAGIC_HIT_UP | MAGIC_EVADE_UP | MAGIC_DEFENCE_UP);
        break;
    case ALL_DOWN:
        set_all_magic(w, MAGIC_ATTACK_DOWN | MAGIC_HIT_DOWN | MAGIC_EVADE_DOWN | MAGIC_DEFENCE_DOWN);
        break;
    case CONFUSE_ALL:
        ail_from_to(0, FIGHTERS, AILMENT_CONFUSED);
        break;
    case MOOGLES:
        ail_from_to(0, FIGHTERS, AILMENT_MOOGLE);
        break;
    case TINY_HEROES:
        ail_from_to(0, HEROES, AILMENT_TINY);
        break;
    case WEAK_ENEMIES:
        ail_from_to(FIRST_ENEMY, FIGHTERS, AILMENT_OTHER_SHAPE);
        break;
    case SENSELESS:
        ail_from_to(0, FIGHTERS, AILMENT_ASLEEP);
        break;
    }
}
