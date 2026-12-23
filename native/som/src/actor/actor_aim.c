/* actor_aim.c: how a big enemy finds the characters: the nearest, the farthest, their direction, and speed towards them. */
#include "actor/actor_aim.h"

#include "actor/actor_math.h"
#include "plus/plus.h"
#include "sprite/script_run.h"

static bool is_in_play(const Actor *hero) { return hero->state == 1 && !(hero->condition & AILMENT_DEAD); }

/*
 * @routine C2:3224 ActorFindNearestHero
 * WHAT IT DOES: Finds the character nearest to an actor, across plus down.
 */
int ActorFindNearestHero(const Actor *a)
{
    int nearest = 0x7FFF;
    int found = 0;

    for (int hero = 0; hero < HEROES; hero++) {
        if (is_in_play(&g.actors[hero])) {
            int far = ActorDistanceToHero(a, hero);

            if (far < nearest) {
                nearest = far;
                found = hero;
            }
        }
    }
    return found;
}

/*
 * @routine C2:325A ActorFindFarthestHero
 * WHAT IT DOES: Finds the character farthest from an actor.
 */
int ActorFindFarthestHero(const Actor *a)
{
    int farthest = 0;
    int found = 0;

    for (int hero = 0; hero < HEROES; hero++) {
        if (is_in_play(&g.actors[hero])) {
            int far = ActorDistanceToHero(a, hero);

            if (far >= farthest) {
                farthest = far;
                found = hero;
            }
        }
    }
    return found;
}

/*
 * @routine C2:3A41 ActorLookAtNearestEight
 * WHAT IT DOES: Notes the nearest character and his direction, out of eight.
 */
void ActorLookAtNearestEight(Actor *a)
{
    int hero = ActorFindNearestHero(a);

    a->boss.nearest_hero = (u16)hero;
    a->boss.hero_direction = (u16)ActorHeroDirection8(a, hero);
}

/*
 * @routine C2:3A52 ActorLookAtNearestFour
 * WHAT IT DOES: Notes the nearest character and his direction, out of four.
 */
void ActorLookAtNearestFour(Actor *a)
{
    int hero = ActorFindNearestHero(a);

    a->boss.nearest_hero = (u16)hero;
    a->boss.hero_direction = (u16)ActorHeroDirection4(a, hero);
}

/*
 * @routine C2:3A63 ActorIsOffHeroLines
 * WHAT IT DOES: Tells whether an actor stands neither above or below a character nor beside him.
 */
bool ActorIsOffHeroLines(const Actor *a, int hero)
{
    int across = (s16)(whole(a->boss.place_x) - g.actors[hero].x);
    int down = (s16)(whole(a->boss.place_y) - g.actors[hero].y);

    return (across < 0 ? -across : across) >= 16 && (down < 0 ? -down : down) >= 8;
}

/* A speed with a step added, no further than the limit either way. */
static s16 sped_up(s32 speed, int step, int limit)
{
    s16 now = (s16)(whole(speed) + step);

    if (now < 0)
        return now < -limit ? (s16)-limit : now;
    return now > limit ? (s16)limit : now;
}

/*
 * @routine C2:32BC ActorSpeedUpTowards
 * WHAT IT DOES: Pulls an actor's speed towards the direction it has noted, up to a limit.
 */
void ActorSpeedUpTowards(Actor *a, int limit, const s16le *steering)
{
    const s16le *step = &steering[a->boss.hero_direction * 2];

    set_whole(&a->boss.speed_x, sped_up(a->boss.speed_x, step[0], limit));
    set_whole(&a->boss.speed_y, sped_up(a->boss.speed_y, step[1], limit));
}

/*
 * @routine C2:3313 ActorSpeedStraightAtHero
 * WHAT IT DOES: Sets an actor's speed so that it goes straight at its character.
 * HOW: The step of one dot along the way to him, times the speed wanted; what is left of the whole dots, rounded down, is
 * the speed each way.
 */
void ActorSpeedStraightAtHero(Actor *a, int speed)
{
    const Actor *hero = &g.actors[(u8)a->boss.nearest_hero];
    AimVector aim = ActorAimVector(whole(a->boss.place_x), whole(a->boss.place_y), hero->x, hero->y);
    int64_t across = (int64_t)aim.step_x * (speed * 0x10000);
    int64_t down = (int64_t)aim.step_y * (speed * 0x10000);

    set_whole(&a->boss.speed_x, (s16)(across >> 32));
    set_whole(&a->boss.speed_y, (s16)(down >> 32));
    walk_on_mark_long((uint64_t)down);
}

/*
 * @routine C2:3372 ActorSetAttackWait
 * WHAT IT DOES: Sets how many frames an enemy waits between two attacks: the more agile, the fewer.
 */
void ActorSetAttackWait(Actor *a)
{
    a->boss.pause = (u16)((u16)(100 - a->agility) >> (plus(PLUS_FASTER_BOSSES) ? 2 : 1));
}
