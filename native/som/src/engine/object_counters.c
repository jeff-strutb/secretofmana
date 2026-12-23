/* object_counters.c: what runs in every frame for the objects other than the heroes: counters, moving colours, going away. */
#include "engine/missiles.h"
#include "engine/object_life.h"
#include "engine/object_rest.h"
#include "engine/objects.h"
#include "engine/screen_colours.h"
#include "engine/views.h"
#include "video/view.h"

/*
 * @routine C0:FC2E ObjectLeaveScreen
 * WHAT IT DOES: Puts an object to sleep that is far off the screen, so that its record may be filled with another, or takes it away for
 * good if a script brought it. Only where the map has more objects than records, and not while an event runs.
 */
static void ObjectLeaveScreen(Actor *a)
{
    enum { BEFORE_EDGE = -64, RIGHT_END = 320, LOWER_END = 288, OTHER_RECORDS = ACTORS - HEROES };

    if (a->stays || g.event_state != EVENT_NONE || a == g.event_object) {
        return;
    }
    if (g.place_count <= (g.map_has_fights ? ENEMIES : OTHER_RECORDS)) {
        return;
    }

    a->asleep = false;
    if (a->screen_x >= BEFORE_EDGE - view.x && a->screen_x < RIGHT_END + view.x && a->screen_y >= BEFORE_EDGE - view.y
        && a->screen_y < LOWER_END + view.y) {
        return;
    }
    if (a->leaves_for_good) {
        a->state = ACTOR_FREE;
        a->leaves_for_good = false;
    } else {
        a->asleep = true;
    }
}

/* The time is over for which it could not act: it stands, and its script goes on. */
static void end_stun(Actor *a)
{
    a->animation = 0;
    a->event_waits = false;
    a->speed_x = 0;
    a->speed_y = 0;
    a->rise = 0;
    a->order_done = false;
    a->walk_length = 0;
}

/*
 * @routine C0:FBB0 ObjectUpdateOther
 * @routine C0:FBAF ObjectUpdateOtherNothing
 * WHAT IT DOES: Runs the counters of one object: its missiles, the recharging, the moving colours, the effect it is under, the stun
 * and the length of an ordered walk. While an effect is on it the last two and its going off the screen rest.
 */
static void ObjectUpdateOther(Actor *a)
{
    if (!actor_in_play(a)) {
        return;
    }

    if (g.map_has_fights) {
        if (!g.boss_in_play) {
            if (a->missiles_fly) {
                WeaponMissilesStep(a);
            }
            if (a->recharge != 0) {
                a->recharge--;
            }
            if (a->palette_cycle.flags & CYCLE_RUNS) {
                EffectCyclePalette(a);
            }
        }
        if (a->part_cycle.flags & CYCLE_RUNS) {
            EffectCyclePart(a);
        }
        if (a->effect != EFFECT_NONE) {
            ObjectEffectMove(a);
            return;
        }
    }

    if ((g.hold_marks & 0x40) || g.boss_in_play) {
        return;
    }
    ObjectLeaveScreen(a);
    if (a->stun != 0) {
        if (--a->stun == 0) {
            end_stun(a);
        }
    } else if (!a->order_done && a->walk_length != 0) {
        a->walk_length--;
    }
}

/*
 * @routine C0:FB8F ObjectUpdateOthers
 * WHAT IT DOES: Runs the counters of all objects but the heroes, from the last to the first.
 */
void ObjectUpdateOthers(void)
{
    int last = g.map_has_fights ? HEROES + ENEMIES : ACTORS;

    for (int i = last - 1; i >= HEROES; i--) {
        ViewsTurnTo(&g.actors[i]);
        ObjectUpdateOther(&g.actors[i]);
    }
}
