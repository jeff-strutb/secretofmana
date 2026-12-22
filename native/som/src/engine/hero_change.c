/* Which hero a player goes over to when he changes. */
#include "engine/objects.h"
#include "engine/players.h"

/*
 * @routine C2:A9F4 ObjectHeroIsTaken
 * WHAT IT DOES: Tells if a player cannot take a hero: he has to be in play, led by nobody, and not kept from acting by an ailment.
 */
static bool ObjectHeroIsTaken(const Actor *hero)
{
    return !actor_in_play(hero) || hero->player != 0 || hero->player_waits != 0 || (hero->condition & AILMENTS_OUT_OF_HAND) != 0;
}

/*
 * @routine C2:A943 ObjectFindOtherHero
 * WHAT IT DOES: Finds the hero a player can take instead of his own. If both others are free, they take turns.
 */
Actor *ObjectFindOtherHero(int player)
{
    int own = (g.player_hero_bits[player] & 6) / 2;     /* the bit of a hero, and half of it his number */
    Actor *first = &g.actors[own == BOY ? GIRL : BOY];
    Actor *second = &g.actors[own == SPRITE_CHILD ? GIRL : SPRITE_CHILD];
    bool first_free = !ObjectHeroIsTaken(first);
    bool second_free = !ObjectHeroIsTaken(second);

    if (first_free && second_free) {
        g.hero_change_turn ^= 1;
        return g.hero_change_turn & 1 ? first : second;
    }
    return first_free ? first : second_free ? second : NULL;
}
