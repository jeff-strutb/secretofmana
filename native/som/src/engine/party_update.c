/* party_update.c: the three heroes' turn in each frame: counters and colours, then who follows. */
#include "engine/party.h"

#include "engine/missiles.h"
#include "engine/object_life.h"
#include "engine/object_rest.h"
#include "engine/objects.h"
#include "engine/party_walk.h"
#include "engine/screen_colours.h"
#include "engine/views.h"
#include "engine/weapon_charge.h"

/*
 * @routine C0:EB36 ObjectUpdateHero
 * @routine C0:EB35 ObjectUpdateHeroNothing
 * WHAT IT DOES: Runs one hero's counters: his missiles, the weapon's recharging, which waits while he strikes, the moving
 * colours, then the effect he is under or, while no great spell holds everybody, the stun and the length of an ordered walk.
 */
static void ObjectUpdateHero(Actor *hero)
{
    enum { ALL_HELD = 0x40 };           /* g.hold_marks */

    if (hero->hidden != 0 || !actor_in_play(hero))
        return;

    if (hero->missiles_fly)
        WeaponMissilesStep(hero);
    if (hero->recharge != 0 && !(hero->deed & (DEED_STRIKES | DEED_STRIKES_CHARGED))) {
        hero->recharge--;
        StatusRechargeStep(hero, hero->recharge);
    }
    if (hero->palette_cycle.flags & CYCLE_RUNS)
        EffectCyclePalette(hero);
    if (hero->part_cycle.flags & CYCLE_RUNS)
        EffectCyclePart(hero);
    if (hero->effect != EFFECT_NONE) {
        ObjectEffectMove(hero);
        return;
    }

    if (g.hold_marks & ALL_HELD)
        return;
    if (hero->stun != 0) {
        hero->stun--;
        if (hero->stun == 0) {
            hero->animation = 0;
            hero->event_waits = false;
            hero->speed_x = 0;
            hero->speed_y = 0;
            hero->rise = 0;
            hero->order_done = false;
            hero->walk_length = 0;
        }
        return;
    }
    if (!hero->order_done && hero->walk_length != 0)
        hero->walk_length--;
}

/*
 * @routine C0:EB06 ObjectUpdateParty
 * @routine C0:EB18 ObjectUpdateHeroes
 * WHAT IT DOES: Gives the three heroes their turn, lets those that are not led follow, and goes on to the other objects.
 */
void ObjectUpdateParty(void)
{
    if (g.party_gathering != 0)
        ObjectGatherParty();
    for (int i = 0; i < HEROES; i++) {
        ViewsTurnTo(&g.actors[i]);
        ObjectUpdateHero(&g.actors[i]);
    }
    ObjectFollowLeader();
    ObjectUpdateOthers();
    ViewsTurnToMain();
}
