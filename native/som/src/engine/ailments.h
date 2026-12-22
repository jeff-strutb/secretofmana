/* ailments.h: the ailments of an actor put into force, and the look they give him. */
#ifndef SOM_AILMENTS_H
#define SOM_AILMENTS_H

#include "system/state.h"

/*
 * Puts what has changed about a->condition into force: the ailments in g.rules_ailments_given, which is emptied, less those
 * he is guarded against, and what the callers have set or cleared by themselves. What shuts out what is settled, the timers
 * are started (their time comes from g.rules_strength, whatever left it), and his values, his look and the messages follow.
 * Nothing happens when nothing has changed.
 */
void StatusAilmentsEnforce(Actor *a);

/* a->weapon_in_hand by his ailments: his weapon, or the number of the picture that stands in its place; with CHANGED_LOOK
   when it differs. Also StatusLookSetHeldFar. */
void StatusLookSetHeld(Actor *a);

/* ---- between ailment_rules.c and ailment_looks.c ---- */
void StatusLookSetBody(Actor *a);               /* a->kind by his ailments, with CHANGED_KIND when it differs */

#endif
