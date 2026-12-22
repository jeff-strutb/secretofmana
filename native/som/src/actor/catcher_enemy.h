/* catcher_enemy.h: the boss that catches a character and holds him. */
#ifndef SOM_CATCHER_ENEMY_H
#define SOM_CATCHER_ENEMY_H

#include "system/state.h"

/* The scripts the code names by itself: data.catcher_scripts. */
enum {
    CATCHER_REST, CATCHER_WAKE, CATCHER_HOLDING, CATCHER_REST_ATTACK, CATCHER_FAR_ATTACK,
    CATCHER_FORM2_FAR_ATTACK
};

/* named by the boss's description */
void EnemyCatcherStart(Actor *a);
const u8 *EnemyCatcherChooseMove(Actor *a);     /* the script of its next move */
const u8 *EnemyCatcherChooseAttack(Actor *a);   /* that of its next attack, NULL for none now */
const u8 *EnemyCatcherHurtScript(Actor *a);     /* the script when it was struck */
void EnemyCatcherCleanUp(Actor *a);             /* when it vanishes: whoever it holds comes free */

/* its own four states of its end; true when it is gone */
bool EnemyCatcherDeathStart(Actor *a);
bool EnemyCatcherDeathEvent(Actor *a);
bool EnemyCatcherDeathVanish(Actor *a);
bool EnemyCatcherDeathEnd(Actor *a);

/* named by its steps */
void EnemyCatcherSetWeapon(Actor *a);           /* the attack values that go with its form */
bool EnemyCatcherReady(Actor *a);               /* condition: the second form always, the first with a character near */
void EnemyCatcherRandomWay(Actor *a);           /* a random speed, up to a dot a frame each way */
void EnemyCatcherCatch(Actor *a);               /* catches the character it is after; if it cannot, the script goes on one further */
void EnemyCatcherHideHeld(Actor *a);            /* takes the held character out of sight; the pouncing boss uses it too */
void EnemyCatcherSpit(Actor *a);                /* lets him go and hunts again */
void EnemyCatcherFree(Actor *a);                /* lets him go without more ado, and its usual colours */
void EnemyCatcherLoadValues(Actor *a);          /* the values of enemy number 0x7A */
void EnemyCatcherColours(Actor *a);             /* its usual colours, and sound order 1 with the number 4 */

#endif
