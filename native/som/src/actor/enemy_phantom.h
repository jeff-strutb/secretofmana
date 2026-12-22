/* enemy_phantom.h: the boss one can see through, and the part that goes with it. All are named by the data. */
#ifndef SOM_ACTOR_ENEMY_PHANTOM_H
#define SOM_ACTOR_ENEMY_PHANTOM_H

#include "system/state.h"

/* The scripts the code names by itself: data.phantom_scripts. */
enum {
    PHANTOM_CHANGE, PHANTOM_CHANGE_BACK, PHANTOM_OTHER_ATTACK, PHANTOM_STRUCK, PHANTOM_OTHER_STRUCK
};

void EnemyPhantomStart(Actor *a);
const u8 *EnemyPhantomChooseMove(Actor *a);     /* the script */
const u8 *EnemyPhantomChooseAttack(Actor *a);   /* the script, NULL for no attack now */
const u8 *EnemyPhantomThirdScript(Actor *a);    /* the script for when it is struck, by the shape it is in */
void EnemyPhantomBlendOn(Actor *a);             /* makes the second layer see-through */
void EnemyPhantomBlendOff(Actor *a);
void EnemyPhantomColoursAway(Actor *a);         /* takes the colours of its lines away slowly */
void EnemyPhantomColoursOther(Actor *a);        /* the colours of its other shape */
void EnemyPhantomColoursFirst(Actor *a);        /* the colours of its first shape */

#endif
