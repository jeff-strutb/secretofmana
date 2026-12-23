/* actor_growth.c: what the heroes learn from a beaten enemy: weapon skill and experience. */
#include "menu/actor_growth.h"

#include "data/data.h"
#include "engine/objects.h"
#include "menu/actor_values.h"
#include "menu/battle_messages.h"
#include "menu/status_money.h"
#include "plus/plus.h"

enum {
    MOST_SKILL = 8,
    MOST_LEVEL = 98,            /* one less than shown */
    SOUND_SKILL_UP = 0xCE,
    SOUND_LEVEL_UP = 0xAF
};

/*
 * @routine C0:419C StatusSkillPercent
 * WHAT IT DOES: Turns the points of a weapon skill into a percentage of what the next level takes, 99 for all of it. As
 * each level takes 99 the points come out as they went in.
 */
u8 StatusSkillPercent(const Actor *hero, u8 points, int weapon_kind)
{
    return (u8)(points * 99 / data.skill_points_needed[hero->weapon_skills[weapon_kind]]);
}

/*
 * @routine C0:43B7 StatusSkillGain
 * @routine C0:444A StatusSkillKeepPoints
 * WHAT IT DOES: Gives one hero points for the kind of weapon in his hand, and maybe a level, which a message and a sound
 * tell. Only one who is in play and alive.
 * HOW: The level can go as far as the weapon has been forged; there the points stay at 0. At the last level they stay
 * full.
 */
static void StatusSkillGain(Actor *who, u8 gained)
{
    if (who->state != ACTOR_IN_PLAY || (who->condition & AILMENT_DEAD)) {
        return;
    }
    u8 *points = &who->weapon_skill_points[who->weapon_type];
    u8 needed = data.skill_points_needed[who->weapon_skill];

    if (who->weapon_skill == g.event_flags[FLAG_WEAPON_LEVELS + who->weapon_type] + 1) {
        *points = 0;
        return;
    }
    if (*points + gained < needed) {
        *points += gained;
        return;
    }
    if (who->weapon_skill == MOST_SKILL) {
        *points = needed;
        return;
    }
    *points = 0;
    who->weapon_skills[who->weapon_type]++;
    StatusActorUpdate(who);
    TextSayWeaponSkillUp(who);
    StatusPlaySound(SOUND_SKILL_UP);
}

/*
 * @routine C0:4358 StatusSkillForAll
 * WHAT IT DOES: Gives the heroes weapon skill points for a beaten enemy: 9 less the skill level of the one who beat it, half
 * of that if his level is above the enemy's, and to the other two half of what he gets.
 * HOW: Who the others are goes by who struck it last, which a spell sets to nobody: then no one gets any. When that is
 * not the one who beat it, he is among the two and gets some again, and the one who struck last goes without.
 */
void StatusSkillForAll(const Actor *enemy, Actor *winner)
{
    u8 points = (u8)((plus(PLUS_FASTER_WEAPON_GRINDING) ? 10 : 9) - winner->weapon_skill);

    if (enemy->level < winner->level) {
        points /= 2;
    }
    if (enemy->attacker == ACTOR_NOBODY) {
        return;
    }
    int striker = enemy->attacker < HEROES ? enemy->attacker : GIRL;    /* any other number counts as the girl's */
    StatusSkillGain(winner, points);
    for (int i = 0; i < HEROES; i++) {
        if (i != striker) {
            StatusSkillGain(&g.actors[i], points / 2);
        }
    }
}

/*
 * @routine C0:445B StatusExperienceForAll
 * WHAT IT DOES: Gives each hero in play with hit points left the whole experience for a beaten enemy, and the levels it
 * makes. A new level is told, and gives back all hit points.
 */
void StatusExperienceForAll(const Actor *enemy)
{
    for (int i = HEROES - 1; i >= 0; i--) {
        Actor *who = &g.actors[i];

        if (who->state != ACTOR_IN_PLAY || who->hit_points == 0) {
            continue;
        }
        who->experience = StatusCapSum(who->experience + enemy->experience);
        while (who->level != MOST_LEVEL && who->experience >= who->next_level_at) {
            who->level++;
            StatusActorUpdate(who);
            TextSayLevelUp(who);
            StatusPlaySound(SOUND_LEVEL_UP);
            if (!plus(PLUS_NO_HEAL_AT_LEVEL_UP))
                who->hit_points = who->hit_points_most;
            g.party_changed = true;
        }
    }
}
