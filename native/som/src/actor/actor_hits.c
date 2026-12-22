/* actor_hits.c: hits that count for somebody else, or without a blow. */
#include "actor/actor_strikes.h"

#include "engine/objects.h"

/* The bit an actor behind the characters has in hit_by. */
static u8 enemy_bit(const Actor *a)
{
    return (u8)(1 << (actor_number(a) - HEROES));
}

/*
 * @routine C2:3CAB ActorMarkHitOnHero
 * WHAT IT DOES: Notes that this enemy hits the character it looks at.
 */
void ActorMarkHitOnHero(Actor *a)
{
    Actor *hero = &g.actors[a->boss.nearest_hero];

    hero->hit_by |= enemy_bit(a);
    a->has_hit |= hero_bit(hero);
}

/*
 * @routine C2:3CE8 ActorOwnerHitsHero
 * WHAT IT DOES: Looks whether the actor touches a character, and if so counts it as a hit by its owner, once for each
 * character.
 */
HeroTouch ActorOwnerHitsHero(Actor *a)
{
    int touched = EnemyFindStruckHero(a);
    Actor *hero;

    if (touched < 0)
        return TOUCH_NONE;
    hero = &g.actors[touched];
    if (a->boss.owner->has_hit & hero_bit(hero))
        return TOUCH_NOTED;
    a->boss.owner->has_hit |= hero_bit(hero);
    hero->hit_by |= enemy_bit(a->boss.owner);
    return TOUCH_NEW;
}

/*
 * @routine C2:3F64 ActorMissileIsOver
 * WHAT IT DOES: Tells whether something an enemy has thrown is done: its owner has fallen, or it hits a character.
 */
Actor *ActorMissileIsOver(Actor *a)
{
    if (a->boss.owner->condition & AILMENT_DEAD)
        return a->boss.owner;
    return ActorOwnerHitsHero(a) == TOUCH_NEW ? a : NULL;
}
