/* actor_defeat.h: the end of a big enemy: it flashes, bursts into dots and is gone, and its event is started. */
#ifndef SOM_ACTOR_ACTOR_DEFEAT_H
#define SOM_ACTOR_ACTOR_DEFEAT_H

#include "system/state.h"

/* The states of the common end, in this order; true when the enemy is done with. */
bool EnemyDefeatBegin(Actor *a);        /* waits until nothing is under way on it, then EnemyDefeatFlash */
bool EnemyDefeatSparks(Actor *a);       /* some frames of blasts, in one of which the fight is settled */
bool EnemyDefeatVanish(Actor *a);       /* the burst; its event when that is over and nothing holds it up */
bool EnemyDefeatVanishOwn(Actor *a);    /* the same with boss.vanish_routine before the burst */

/* Parts of it that some bosses put together in their own way. */
void EnemyDefeatFlash(Actor *a);
void EnemyDefeatMakeFlash(Actor *a);    /* one blast near it, with its colours in set 15 */
void ActorMakeFlashNear(Actor *a);      /* the same without the colours */
void EnemyBurstMake(Actor *a);          /* enemy_burst.c: the enemy's picture goes and the dots fly, sent by ActorSendBurst */

/* Starts an event at the end of a fight, in both versions: the American one also marks the first player who leads a
   hero in g.player_hero_bits, the Japanese one (EventDoorStart at the callers) does not. */
void EnemyStartEvent(int event);
bool EnemyEndWaits(Actor *a, int event_frame);

#endif
