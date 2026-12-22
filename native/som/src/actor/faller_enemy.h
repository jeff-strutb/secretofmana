/* faller_enemy.h: the boss that comes down from above. */
#ifndef SOM_FALLER_ENEMY_H
#define SOM_FALLER_ENEMY_H

#include "system/state.h"

/* The scripts the code names by itself: data.faller_scripts. */
enum {
    FALLER_STRUCK, FALLER_CLOSE, FALLER_LAST, FALLER_GREAT, FALLER_FORM2_LAST
};

typedef struct __attribute__((may_alias)) FallerOwn {
    bool great_attack_done;     /* second form: the attack it makes once, when it is badly hurt */
} FallerOwn;
_Static_assert(sizeof(FallerOwn) <= sizeof(((Boss *)0)->own), "FallerOwn does not fit");
static inline FallerOwn *faller_own(Actor *a) { return (FallerOwn *)&a->boss.own; }

/* named by the boss's description */
void EnemyFallerStart(Actor *a);
const u8 *EnemyFallerChooseMove(Actor *a);      /* the script of its next move */
const u8 *EnemyFallerChooseAttack(Actor *a);    /* that of its next attack; there always is one */
const u8 *EnemyFallerHurtScript(Actor *a);      /* the script when it was struck */

/* named by its steps */
void EnemyFallerDie(Actor *a);                  /* starts the common end of a boss */
void EnemyFallerDeathFlash(Actor *a);           /* each frame of its end: bursts and turning colours */
void EnemyFallerWake(Actor *a);                 /* ends the effect it is under and puts its colours right */
void EnemyFallerCatch(Actor *a);                /* each frame: catches the character it is after and draws him to it */
void EnemyFallerThrow(Actor *a);                /* lets go of him */
void EnemyFallerAim(Actor *a);                  /* the speed straight at the character */
void EnemyFallerBounce(Actor *a);               /* movement: straight on, back from walls and characters */
void EnemyFallerChase(Actor *a);                /* movement: straight after the character */
bool EnemyFallerLanded(Actor *a);               /* condition: 32 dots high or less, and is then put on the ground */

#endif
