/* arms_boss.h: the boss with two arms on chains of links: its body (arms_boss.c), what an arm does (arms_states.c)
 * and how its chain moves and looks (arms_chain.c). */
#ifndef SOM_ACTOR_ARMS_BOSS_H
#define SOM_ACTOR_ARMS_BOSS_H

#include "system/state.h"

/* What the body tells an arm to do. */
typedef enum ArmOrder {
    ARM_NO_ORDER, ARM_HANG, ARM_WAVE, ARM_STRIKE, ARM_END, ARM_RETURN, ARM_FOLD, ARM_ORDERS
} ArmOrder;

enum { CHAIN_ARMS = 2 };

/* What the body keeps for itself. */
typedef struct __attribute__((may_alias)) ChainBodyOwn {
    Actor *arms[CHAIN_ARMS];    /* the left and the right one */
    u16 looks_ahead;            /* frames it still looks straight ahead */
    u16 fold_limit;             /* down to these hit points an arm folds up; 0 for never again */
} ChainBodyOwn;
_Static_assert(sizeof(ChainBodyOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline ChainBodyOwn *chain_body_own(Actor *a) { return (ChainBodyOwn *)&a->boss.own; }

/* What an arm keeps for itself; boss.owner is the body. Places and speeds are in 256ths of a dot, from the shoulder. */
typedef struct __attribute__((may_alias)) ChainArmOwn {
    u8 number;                  /* 0 the left arm, 1 the right */
    u8 order;                   /* ArmOrder of the body that is not taken up yet */
    u8 history_frame;           /* which of the last 16 frames of its links is this one */
    bool folded;                /* folded up, or on the way to it */
    u16 time;                   /* counts down: the frames it stays away, and what the swaying goes by */
    u16 wave_count;             /* frames it has waved */
    u16 fold_step;              /* how far the burst has run along the folding arm, 2 a frame */
    u16 tip_look;               /* tile and attributes of the tip */
    s16 tip_x, tip_y;
    s16 speed_x, speed_y;       /* of the tip */
    s16 wanted_x, wanted_y;     /* the speed it works up to */
    u16 left_over;              /* the last word it has worked out in a frame: a mistake of the body goes by it */
} ChainArmOwn;
_Static_assert(sizeof(ChainArmOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline ChainArmOwn *chain_arm_own(Actor *a) { return (ChainArmOwn *)&a->boss.own; }

/* arms_boss.c */
bool EnemyChainArmsStart(Actor *a);             /* state routine of the body in its first frame; named by the data */
void EnemyChainArmsBodySetLimit(Actor *body);   /* works out at how many hit points an arm folds up next */

/* arms_states.c: the state routines an order leads to; true when the arm is to go */
bool EnemyChainArmGrow(Actor *a);               /* its first frame */
bool EnemyChainArmHang(Actor *a);
bool EnemyChainArmWave(Actor *a);
bool EnemyChainArmStrike(Actor *a);
bool EnemyChainArmEnd(Actor *a);
bool EnemyChainArmReturn(Actor *a);
bool EnemyChainArmFold(Actor *a);

/* arms_chain.c */
void EnemyChainArmForgetLinks(Actor *a);        /* clears the history of its links */
void EnemyChainArmMoveTip(Actor *a);            /* the tip goes on by its speed */
void EnemyChainArmGainSpeed(Actor *a);          /* nearer to the speed it works up to, then the tip goes on */
void EnemyChainArmFollowBody(Actor *a);         /* the shoulder goes where the body is */
void EnemyChainArmTipLook(Actor *a);            /* turns the tip to the character nearest to it */
void EnemyChainArmChooseSway(Actor *a);         /* a new speed to work up to while it sways */
void EnemyChainArmCarryOn(Actor *a);            /* a frame's common work: order, shoulder, links, picture */
void EnemyChainArmHitHeroes(Actor *a);          /* the tip hits a character */
void EnemyChainArmTipOpen(Actor *a);            /* shows the tip in its other picture */
void EnemyChainArmTipClosed(Actor *a);
ArmOrder EnemyChainArmTakeOrder(Actor *a);      /* takes up a waiting order and hands it back */
void EnemyChainArmTrailLinks(Actor *a);         /* the links trail after the tip */
void EnemyChainArmPicture(Actor *a);            /* makes the sprites: shoulder, links, tip */

#endif
