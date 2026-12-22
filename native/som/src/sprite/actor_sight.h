/*
 * actor_sight.h: what one actor can tell about another: how far it is, which way, whether it can be a target at all, and
 * the search for one. Places are those on the screen, down less the height over the ground.
 */
#ifndef SOM_SPRITE_ACTOR_SIGHT_H
#define SOM_SPRITE_ACTOR_SIGHT_H

#include "system/state.h"

/* ---- how far, and which way ---- */

/* The rings round an actor, in dots, from near to far: compare them with < and >. */
typedef enum ActorRange { RANGE_16, RANGE_32, RANGE_48, RANGE_64, RANGE_96, RANGE_FAR } ActorRange;

/* Two oddities are kept: actors 256 dots or more apart along one axis count as RANGE_64, and the sum of the squares is
   kept in 16 bits, so that some who are far apart come out near. */
ActorRange ActorRangeTo(const Actor *other, const Actor *self);

/* Which way `other` lies from `self`, in SIDE_ bits (script_run.h). Each gap is measured the shorter way about on a
   round of 256 dots. */
typedef struct ActorDirection {
    u8 aside;                   /* the smaller gap in steps of 16 dots: 0 when the two are in line */
    u8 main_side;               /* the side with the larger gap; across when both are alike */
    u8 both_sides;              /* always one across and one along */
    u8 sides;                   /* one of eight ways: the main side, or both when it lies on a slant */
} ActorDirection;
ActorDirection ActorDirectionTo(const Actor *other, const Actor *self);

int ActorSeenLine(const Actor *a);              /* the line of the screen it is seen on */
u8 ActorFacingDirection(const Actor *a);        /* the way it faces, one SIDE_ bit */

/* ---- who can be a target ---- */

bool ActorIsOnScreen(const Actor *a);           /* its record is in use and it is seen within 256 by 224 dots */
/* On the screen, not `self`, and in none of the conditions that put it out of reach. */
bool ActorIsTarget(const Actor *other, const Actor *self);
bool ActorIsMonsterTarget(const Actor *other, const Actor *self);       /* and of a kind below $80. The original's
                                                                           ActorIsNoMonsterTarget, turned round */
bool ActorIsBystanderTarget(const Actor *other, const Actor *self);     /* and of a kind from $83 on */

/* ---- finding one: NULL for nobody ---- */

typedef enum ActorGroup {
    GROUP_HEROES,               /* actors 0 to 2 */
    GROUP_MONSTERS,             /* actors 3 to 5, those who are monsters */
    GROUP_BYSTANDERS            /* all twelve, those who are bystanders */
} ActorGroup;

/* The first of them, not the nearest, whose ring lies from `nearest` to `farthest`. "Beyond 64" is RANGE_96 to RANGE_FAR,
   "anywhere" RANGE_16 to RANGE_FAR. */
Actor *ActorFind(const Actor *self, ActorGroup group, ActorRange nearest, ActorRange farthest);

/* The first of them that is less than 16 dots aside: straight to the left or right (`across`), or straight above or below.
   For GROUP_MONSTERS an original slip is kept: the search begins six bytes into the heroes' records. It takes other values
   of a hero for a monster's state, place, height, condition and kind, and it finds that hero. */
Actor *ActorFindInLine(const Actor *self, ActorGroup group, bool across);

/* A monster 96 dots away or less. With `first_reversed` (ScriptCall.nobody_on_screen) actor 3 is judged the wrong way round:
   it is found when it is farther away. An original slip. */
Actor *ActorFindMonsterWithin96(const Actor *self, bool first_reversed);

int ActorCountMonsters(void);                   /* how many of actors 3 to 5 are on the screen, whatever their kind */

/* The actors a script remembers in a->turn_targets: only while they are on the screen. */
Actor *ActorTargetFirst(const Actor *self);
Actor *ActorTargetSecond(const Actor *self);
Actor *ActorOfPlayer(int player);               /* the hero that player 0 to 2 controls */

#endif
