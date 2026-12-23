/* ring_member.c: whose ring menu it is: finding the hero it opens for, and the next one. */
#include "menu/ring_open.h"

#include "menu/ring_owner.h"
#include "menu/ring_wait.h"

static bool is_free(int hero)
{
    const Actor *a = &g.actors[hero];

    return hero != ring.hero && a->state == 1 && !(a->condition & AILMENT_DEAD) && !RingIsLed(hero);
}

bool RingMayGoTo(int hero) { return is_free(hero) || (hero == ring.opener && hero != ring.hero); }

/*
 * @routine C0:6986 RingNextMember
 * WHAT IT DOES: Goes on to the next hero whose menu may be opened.
 * HOW: Tries the three one after the other, from the one last shown on, but not the one shown now, one not in play, one
 * who is dead, or one whom a player leads.
 */
bool RingNextMember(void)
{
    for (int tried = 0; tried < HEROES; tried++) {
        int hero = (ring.other_hero + tried) % HEROES;

        if (!is_free(hero))
            continue;
        ring.hero = hero;
        return true;
    }
    ring.glow_shade = HEROES + 1;
    return false;
}

/*
 * @routine C0:69F0 RingFindMember
 * @routine C0:6A41 RingMemberDead
 * WHAT IT DOES: Works out whose menu opens, for whose pad and with which ring, and tells whether he is alive. The ring is
 * the one he had open last.
 */
bool RingFindMember(const Actor *shown, const Actor *opener)
{
    ring.hero = actor_number(shown);
    ring.opener = actor_number(opener);
    if (ring.hero != ring.opener)
        RingPickOther();
    RingFindPad(ring.opener);
    RingRecallRing();
    return !(RingHero()->condition & AILMENT_DEAD);
}
