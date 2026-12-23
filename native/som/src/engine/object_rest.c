/* object_rest.c: bringing an object to rest: its colours, its attack and its speed. */
#include "engine/object_rest.h"

#include "engine/effect_pictures.h"
#include "engine/object_orders.h"
#include "engine/objects.h"
#include "engine/party.h"
#include "plus/plus.h"

/* Beside a boss only the heroes are objects like all others. */
static bool boss_has_record(const Actor *a)
{
    return g.boss_in_play && !actor_is_hero(a);
}

/*
 * @routine C1:CACD ObjectStartRecharge
 * WHAT IT DOES: Takes back an object's charged attack and starts its recharging: 50 turns, and half of what the agility lacks to 100.
 */
static void ObjectStartRecharge(Actor *a)
{
    u8 lacking = (u8)(100 - a->agility);        /* more than 100 would wrap round, as in the original */

    a->charge_step = 0;
    a->charge_level = 0;
    a->charge = 0;
    if (plus(PLUS_TURBO_MODE))
        PartyGaugeAtRest(a);
    else
        a->recharge = (u8)(lacking / 2 + 50);
    a->may_run = false;
    a->figure_time = 0;
}

/*
 * @routine C1:CA58 ObjectDropAttack
 * WHAT IT DOES: Ends an object's charged attack if one is under way.
 */
void ObjectDropAttack(Actor *a)
{
    if (!boss_has_record(a) && (a->deed & DEED_STRIKES_CHARGED)) {
        ObjectStartRecharge(a);
    }
}

/*
 * @routine C1:CA6C ObjectBringToRest
 * WHAT IT DOES: Stops all an object is doing: attack, moving colours, speed, forced frame. Of a boss only the moving colours.
 */
void ObjectBringToRest(Actor *a)
{
    if (boss_has_record(a)) {
        a->part_cycle.flags = 0;
        a->colour_orders.order = 0;
        return;
    }
    if ((a->deed & DEED_STRIKES_CHARGED) || a->charge_step != 0 || a->charge_level != 0) {
        ObjectStartRecharge(a);
    }
    ObjectColoursRest(a);
    a->rise = 0;
    a->forced_time = 0;
    a->speed_x = 0;
    a->speed_y = 0;
    a->slant = 0;
    a->walking = false;
    a->animated = ANIMATE_ANEW;
}

/*
 * @routine C1:CAAC ObjectColoursRest
 * @routine C1:CA4F ObjectColoursRestOfY
 * WHAT IT DOES: Puts back an object's plain colours if some of them are moving.
 * HOW: Two movements are told apart, that of all its colours and that of the few of its weapon. A boss has only the second one; what
 * stands in the place of the first is an order of his own.
 */
void ObjectColoursRest(Actor *a)
{
    if (!boss_has_record(a) && (a->palette_cycle.flags & CYCLE_RUNS)) {
        ObjectRestoreColours(a);
    }
    if (a->part_cycle.flags & CYCLE_RUNS) {
        EffectColoursLoad(a, a->colours);
    }
}
