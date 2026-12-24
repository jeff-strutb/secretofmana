/* running.h: "New Game +": running that turns, and that goes on over doors, stairs and events. */
#ifndef SOM_PLUS_RUNNING_H
#define SOM_PLUS_RUNNING_H

#include "system/state.h"

/* One who runs turns the way his player holds, by an eighth at a time. */
void plus_turn_running(Actor *hero, u16 held);
/* Whether a hero who does not run begins to; it uses the press of A up when it ought to. */
bool plus_starts_running(u16 held, u16 *pressed);

/* With the magic that makes him faster he can run while his weapon recharges. */
bool plus_runs_tired(const Actor *hero);
/* In a barrel, which only running takes off, he neither strikes nor talks. */
bool plus_barrel_hinders(const Actor *hero);

#endif
