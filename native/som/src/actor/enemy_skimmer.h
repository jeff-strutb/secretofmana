/* enemy_skimmer.h: the boss that floats low over the ground. All are named by the data. */
#ifndef SOM_ACTOR_ENEMY_SKIMMER_H
#define SOM_ACTOR_ENEMY_SKIMMER_H

#include "system/state.h"

/* The scripts the code names by itself: data.skimmer_scripts. */
enum {
    SKIMMER_MIDDLE
};

void EnemySkimmerStart(Actor *a);
const u8 *EnemySkimmerChooseMove(Actor *a);     /* the script */
const u8 *EnemySkimmerChooseAttack(Actor *a);   /* the script; there always is one */
void EnemySkimmerFly(Actor *a);                 /* one frame of its flight */
void EnemySkimmerPlainColours(Actor *a);        /* its usual colours */
void EnemySkimmerModeColours(Actor *a);         /* the colours of the mode it is in, with a sound */

#endif
