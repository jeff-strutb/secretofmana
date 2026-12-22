/* enemy_marksman.h: the boss that lines up with a character and shoots along his row, and its shot. */
#ifndef SOM_ACTOR_ENEMY_MARKSMAN_H
#define SOM_ACTOR_ENEMY_MARKSMAN_H

#include "system/state.h"

/* The scripts the code names by itself: data.marksman_scripts. */
enum {
    MARKSMAN_RIGHT_ON_ROW, MARKSMAN_LEFT_ON_ROW, MARKSMAN_RIGHT_OFF_ROW, MARKSMAN_LEFT_OFF_ROW, MARKSMAN_RAISE, MARKSMAN_WALL
};

bool EnemyMarksmanShotUpdate(Actor *a);         /* marksman_shot.c: the shot's state routine; true when it is over */

/* named by the data */
void EnemyMarksmanStart(Actor *a);
const u8 *EnemyMarksmanChooseMove(Actor *a);    /* the script */
const u8 *EnemyMarksmanChooseAttack(Actor *a);  /* the script; there always is one */
void EnemyMarksmanShotColours(Actor *a);        /* loads the colours of the shot */
void EnemyMarksmanShoot(Actor *a);              /* sends the shot out, if an actor is free */
bool EnemyMarksmanGoToRow(Actor *a);            /* one frame of the way to the character's row; true once it is there */
bool EnemyMarksmanIsNear(Actor *a);             /* the character is less than 64 dots away across */
void EnemyMarksmanFly(Actor *a);                /* one frame of its flight */
void EnemyMarksmanWaveStart(Actor *a);          /* prepares the flight in waves */
void EnemyMarksmanWaveFly(Actor *a);            /* one frame of it */
/* the three states of its end; true when it may go */
bool EnemyMarksmanEndStart(Actor *a);
bool EnemyMarksmanEndBursts(Actor *a);
bool EnemyMarksmanEndLast(Actor *a);

#endif
