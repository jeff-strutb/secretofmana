/* boss_scripts.h: small helpers of the bosses from enemy_thrower.c to enemy_marksman.c: choosing a script, coming into play. */
#ifndef SOM_ACTOR_BOSS_SCRIPTS_H
#define SOM_ACTOR_BOSS_SCRIPTS_H

#include "actor/actor_math.h"
#include "data/data.h"
#include "system/state.h"

/* Entry of a table of links to scripts; NULL where the table has none. */
static inline const u8 *boss_script(const u16le *links, int entry) { return data_at(SET_ENEMY_SCRIPTS, links[entry]); }

/* One of the first `count` of a table, two or more, all as likely. */
static inline const u8 *boss_script_by_chance(const u16le *links, int count)
{
    return boss_script(links, ActorRandom(count - 1));
}

/* The one for the direction its character is in. */
static inline const u8 *boss_script_by_direction(const u16le *links, const Actor *a)
{
    return boss_script(links, a->boss.hero_direction);
}

/* The character it is after. */
static inline Actor *boss_target(const Actor *a) { return &g.actors[a->boss.nearest_hero]; }

/* Shown and in play, or not. The original wrote a word, so that effect_done behind it is cleared either way. */
static inline void boss_show(Actor *a, bool shown)
{
    a->state = shown;
    a->effect_done = 0;
}

#endif
