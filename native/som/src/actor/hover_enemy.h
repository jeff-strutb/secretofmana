/* hover_enemy.h: the hovering boss and its two loose parts (hover_enemy.c, hover_parts.c). */
#ifndef SOM_HOVER_ENEMY_H
#define SOM_HOVER_ENEMY_H

#include "system/state.h"

/* The scripts the code names by itself: data.hover_scripts. */
enum {
    HOVER_TURN, HOVER_FAR, HOVER_LINE_UP_ACROSS, HOVER_LINE_UP_DOWN, HOVER_COME_NEAR, HOVER_HIGH_ATTACK
};

typedef struct __attribute__((may_alias)) HoverOwn {
    u16 bob_angle;              /* place in the wave it bobs by, 1024 to a turn */
} HoverOwn;
_Static_assert(sizeof(HoverOwn) <= sizeof(((Boss *)0)->own), "HoverOwn does not fit");
static inline HoverOwn *hover_own(Actor *a) { return (HoverOwn *)&a->boss.own; }

/* A loose part. The boss is boss.owner. */
typedef struct __attribute__((may_alias)) HoverPartOwn {
    u16 animation_shown;        /* number of the animation last started, 0 for none */
} HoverPartOwn;
_Static_assert(sizeof(HoverPartOwn) <= sizeof(((Boss *)0)->own), "HoverPartOwn does not fit");
static inline HoverPartOwn *hover_part_own(Actor *a) { return (HoverPartOwn *)&a->boss.own; }

/* named by the boss's description */
void HoverStart(Actor *a);
const u8 *HoverChooseMove(Actor *a);            /* the script of its next move */
const u8 *HoverChooseAttack(Actor *a);          /* that of its next attack, NULL for none now */

/* named by its steps: movements */
void HoverBob(Actor *a);                        /* up and down in the air */
void HoverChase(Actor *a);                      /* gains speed towards the character, bobbing */
void HoverDrift(Actor *a);                      /* goes on at its speed, stopped by walls, bobbing */
/* commands */
void HoverAimAcross(Actor *a);                  /* two dots a frame left or right, towards the character */
void HoverAimDown(Actor *a);                    /* the same up or down */
/* conditions: true ends the step */
bool HoverFarAcross(Actor *a);                  /* 48 dots or more from the character, left and right */
bool HoverFarDown(Actor *a);                    /* the same up and down */
bool HoverFarEither(Actor *a);

/* state routines of the parts; true when the part may go */
bool HoverBodyUpdate(Actor *part);
bool HoverShadowUpdate(Actor *part);

#endif
