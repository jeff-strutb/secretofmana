/* enemy_leaper.h: the boss that leaps between fixed places of its room, and the two parts at its sides. */
#ifndef SOM_ACTOR_ENEMY_LEAPER_H
#define SOM_ACTOR_ENEMY_LEAPER_H

#include "system/state.h"

/* The scripts the code names by itself: data.leaper_scripts. */
enum {
    LEAPER_FROM_FRONT
};

/* What a part at its side keeps for itself; boss.owner is the boss. */
typedef struct __attribute__((may_alias)) EnemyLeaperSideOwn {
    u8 side;                    /* 0 or 1 */
    u8 picture_seen;            /* the boss's picture for which the part got its animation */
} EnemyLeaperSideOwn;
_Static_assert(sizeof(EnemyLeaperSideOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline EnemyLeaperSideOwn *leaper_side_own(Actor *a) { return (EnemyLeaperSideOwn *)&a->boss.own; }

bool EnemyLeaperSideUpdate(Actor *a);           /* leaper_sides.c: the parts' state routine; true when it is over */

/* named by the data */
void EnemyLeaperStart(Actor *a);
const u8 *EnemyLeaperChooseMove(Actor *a);      /* the script */
const u8 *EnemyLeaperChooseAttack(Actor *a);    /* the script; there always is one */
void EnemyLeaperTurnColours(Actor *a);          /* moves five colours of the palette round by one place */
void EnemyLeaperLeap(Actor *a);                 /* sets the speeds for a leap to the place in boss.mode */
void EnemyLeaperStand(Actor *a);                /* puts it exactly on that place */
void EnemyLeaperFly(Actor *a);                  /* one frame of the leap */
bool EnemyLeaperLanded(Actor *a);               /* ends the leap once it is down; true then */

#endif
