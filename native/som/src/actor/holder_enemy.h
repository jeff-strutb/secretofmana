/* holder_enemy.h: the boss that catches a character, with the row of parts that trail behind it (trail_parts.c). */
#ifndef SOM_ACTOR_HOLDER_ENEMY_H
#define SOM_ACTOR_HOLDER_ENEMY_H

#include "system/state.h"

/* data.enemy_holder_scripts */
typedef enum HolderScript {
    HOLDER_RARE,                /* first form, character far off: one time in eight */
    HOLDER_SCRIPTS
} HolderScript;

/* What the boss keeps for itself. boss.mode is the angle of its sway, 1024 steps a turn. */
typedef struct __attribute__((may_alias)) HolderOwn {
    u16 signal;                 /* 0xFFFF, set by a script: a bulge is to run down the row of parts. The first part
                                   takes it each frame and leaves 0 */
} HolderOwn;
_Static_assert(sizeof(HolderOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline HolderOwn *holder_own(Actor *a) { return (HolderOwn *)&a->boss.own; }

/* All of them are named by the data. */
void EnemyHolderStart(Actor *a);                /* puts it on the ground and makes its parts */
const u8 *EnemyHolderChooseStep(Actor *a);      /* the script of its next step: its move choice */
const u8 *EnemyHolderChooseMove(Actor *a);      /* the script of its attack; there always is one */
const u8 *EnemyHolderLookUpTurn(Actor *a);      /* the script for when it is struck */
void EnemyHolderCatch(Actor *a);                /* catches the character it is after, if he is free */
void EnemyHolderLetGo(Actor *a);                /* lets him go */
void EnemyHolderSwayDown(Actor *a);             /* one frame of its flight, swaying right and down together */
void EnemyHolderSwayUp(Actor *a);               /* the same, right and up together */
/* the states of its end; true when it is done */
bool EnemyHolderDeathStart(Actor *a);
bool EnemyHolderDeathFlash(Actor *a);
bool EnemyHolderDeathBurst(Actor *a);
bool EnemyHolderDeathVanish(Actor *a);
bool EnemyHolderDeathReward(Actor *a);
bool EnemyHolderDeathMessage(Actor *a);

#endif
