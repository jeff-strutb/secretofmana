/* bosses.c: see bosses.h. */
#include "plus/bosses.h"

#include <string.h>

#include "actor/actor.h"
#include "engine/objects.h"
#include "engine/spells.h"
#include "plus/spells.h"

/* A spell that is only seen. Nobody pays for it, and no name is told. */
static void show(Actor *caster, int spell)
{
    caster->spell = (u8)spell;
    caster->spell_level = 1;
    caster->spell_spirit = 0;
    ActorCastSpellNow(caster);
}

void plus_boss_waterspout(Actor *boss)
{
    if (boss->boss.mode == 0 || boss->effect != EFFECT_NONE)
        return;
    memset(boss->spell_targets, 0, sizeof boss->spell_targets);
    boss->spell_targets[0] = (u8)(actor_number(boss) + 1);
    boss->spell_target_count = 1;
    show(boss, SPELL_WATERSPOUT);
}

void plus_boss_pulls(const Actor *boss)
{
    enum { CLOSE = 0x30, OUT_OF_REACH = 0x40, SPEED = 2, ACT_KNEELS = 6 };

    for (int i = 0; i < HEROES && boss->boss.mode != 0; i++) {
        Actor *hero = &g.actors[i];
        const HeroGap *gap = &boss->gaps[i];

        if (hero->state != ACTOR_IN_PLAY || hero->lift >= OUT_OF_REACH || gap->across + gap->down < CLOSE)
            continue;
        hero->facing = gap->hero_left ? FACING_LEFT : FACING_RIGHT;
        hero->speed_x = gap->hero_left ? SPEED : -SPEED;
        hero->speed_y = gap->hero_above ? SPEED : -SPEED;
        hero->act = ACT_KNEELS;
    }
}

void plus_boss_avenged(Actor *beaten)
{
    enum { TIMES = 2 };

    memset(beaten->spell_targets, 0, sizeof beaten->spell_targets);
    beaten->spell_target_count = 0;
    for (int i = HEROES; i < HEROES + ENEMIES; i++) {
        Actor *other = &g.actors[i];

        if (other == beaten || other->state != ACTOR_IN_PLAY || (other->condition & AILMENT_DEAD))
            continue;
        plus_raise_barrier(other, AILMENT_FROZEN, TIMES);
        beaten->spell_targets[beaten->spell_target_count++] = (u8)(i + 1);
    }
    if (beaten->spell_target_count != 0)
        show(beaten, SPELL_BARRIER_OF_ICE);
}
