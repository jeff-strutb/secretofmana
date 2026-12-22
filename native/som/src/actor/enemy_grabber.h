/* enemy_grabber.h: the boss that lifts a character off the ground, and what it sends out. */
#ifndef SOM_ACTOR_ENEMY_GRABBER_H
#define SOM_ACTOR_ENEMY_GRABBER_H

#include "system/state.h"

/* The scripts the code names by itself: data.grabber_scripts. */
enum {
    GRABBER_RISE, GRABBER_HIGH, GRABBER_HIGH_SELDOM, GRABBER_DIVE
};

/* grabber_shot.c: state routines for ActorMake; true when it is over */
bool EnemyGrabberShotUpdate(Actor *a);          /* the shot that follows a character */
bool EnemyGrabberPuffUpdate(Actor *a);          /* the short picture at the boss's place */

/* named by the data */
void EnemyGrabberStart(Actor *a);
const u8 *EnemyGrabberChooseMove(Actor *a);     /* the script */
const u8 *EnemyGrabberChooseAttack(Actor *a);   /* the script; there always is one */
void EnemyGrabberShoot(Actor *a);               /* sends the shot out, if an actor is free */
void EnemyGrabberMakePuff(Actor *a);
void EnemyGrabberLift(Actor *a);                /* takes hold of the character it is after and carries him along */
void EnemyGrabberDrop(Actor *a);                /* lets him go */
void EnemyGrabberRise(Actor *a);                /* one frame of movement with a change of height */
bool EnemyGrabberIsHigh(Actor *a);              /* it is 96 dots up or more */
void EnemyGrabberChase(Actor *a);               /* one frame of flight, pulled towards the character */
void EnemyGrabberFlyByHero(Actor *a);           /* one frame of flight at two dots a frame, by where the character is */

#endif
