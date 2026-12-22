/* recolour_boss.h: the boss that changes its colours. All its routines are named by the data. */
#ifndef SOM_ACTOR_RECOLOUR_BOSS_H
#define SOM_ACTOR_RECOLOUR_BOSS_H

#include "system/state.h"

/* data.recolour_scripts: attacks it takes only seldom */
typedef enum RecolourScript {
    RECOLOUR_SELDOM,                            /* any variant */
    RECOLOUR_SELDOM_FIRST,                      /* the first variant */
    RECOLOUR_SELDOM_OTHERS,
    RECOLOUR_SCRIPTS
} RecolourScript;

void EnemyRecolourStart(Actor *a);              /* EnemyRecolourStartMarked too, which only set a bank before it */
const u8 *EnemyRecolourChooseMove(Actor *a);    /* the script */
const u8 *EnemyRecolourChooseAttack(Actor *a);  /* the script, NULL for no attack now */
bool EnemyRecolourNearEnough(Actor *a);         /* the end of a step that waits for a character */
void EnemyRecolourChange(Actor *a);             /* fades it to its other colours */
bool EnemyRecolourChangeDone(Actor *a);
void EnemyRecolourChangeBack(Actor *a);
void EnemyRecolourGlide(Actor *a);              /* one frame of movement */

#endif
