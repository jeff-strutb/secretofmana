/*
 * actor_turn.h: once a frame, what the fight has done to an actor and what of it is to be seen.
 */
#ifndef SOM_ACTOR_TURN_H
#define SOM_ACTOR_TURN_H

#include "system/state.h"

/* What there is to show of an actor; one thing a turn, the others keep until the next. */
typedef enum ActorNewsKind {
    NEWS_NONE,
    NEWS_NUMBER,                        /* a number over its head: `number`, in the colours `manner` */
    NEWS_ACT,                           /* it goes into the animation `act` (menu/actor_acts.h) */
    NEWS_PARTY,                         /* the heroes' points on the screen are to be written anew */
    NEWS_CHANGED                        /* `changes`: CHANGED_ bits */
} ActorNewsKind;

typedef struct ActorNews {
    ActorNewsKind kind;
    u8 act;
    u8 manner;                          /* SHOW_ */
    u16 number;
    u8 changes;
    u16 ailments;                       /* with NEWS_CHANGED: the ailments that have begun or ended */
    u8 walk_on_mark;                    /* for EnemyCheckBlows, which leaves it in walk_on_marks[MARK_PRODUCT_LOW]: the high
                                           byte of the original's answer, a leftover unless `kind` is NEWS_ACT. Right for
                                           enemies only */
} ActorNews;

enum {                                  /* Actor.show_number and ActorNews.manner: the first of the number's colours */
    SHOW_NOTHING = 0, SHOW_DAMAGE = 0xD0, SHOW_HEALING = 0xD8, SHOW_MAGIC_LOST = 0xE0, SHOW_MAGIC_GIVEN = 0xE8
};

ActorNews StatusActorTurn(Actor *who);
ActorNews StatusActorRefresh(Actor *who);       /* only its ailments and its look (the original's mode $FF) */

#endif
