/*
 * magic_common.h: what the actors that show a boss's spell have in common (magic_common.c), and the states of each kind
 * (magic_shows.c). For these two files alone; others use magic_shows.h.
 */
#ifndef SOM_ACTOR_MAGIC_COMMON_H
#define SOM_ACTOR_MAGIC_COMMON_H

#include "actor/magic_shows.h"

/* ---- the character it is on ---- */
void MagicTargetReact(Actor *a);        /* he shows that a spell is on him */
void MagicTargetDragged(Actor *a);      /* he shows that he was dragged to the caster */
void MagicTargetHold(Actor *a);         /* keeps him where he is for the next moment */
void MagicTargetHit(Actor *a);          /* lets him go; the harm is then worked out */
void MagicMoveOnTarget(Actor *a);       /* movement: stays on him */

/* ---- signs, pictures and sounds ---- */
void MagicCastSign(Actor *a);           /* first state of most: names the attack and shows the sign at the caster */
void MagicSignAlone(Actor *a);          /* the sign without the name */
void MagicHitSound(Actor *a);
void MagicFirstTarget(Actor *a);        /* the picture on the first target, where the movement keeps it */
bool MagicNextTarget(Actor *a);         /* goes on to the next one if it is for all; true when none is left */

/* ---- the states behind the first (magic_shows.c); true when the spell is over ---- */
void MagicStrikeBegin(Actor *a);
bool MagicStrikeShow(Actor *a);
void MagicBoltBegin(Actor *a);
bool MagicBoltFly(Actor *a);
void MagicShimmerBegin(Actor *a);
bool MagicShimmerShow(Actor *a);
void MagicPlainBegin(Actor *a);
bool MagicPlainShow(Actor *a);
bool MagicColourShow(Actor *a);
void MagicPullStart(Actor *a);          /* its first state */
void MagicPullBegin(Actor *a);
void MagicPullDrag(Actor *a);
bool MagicPullEnd(Actor *a);
void MagicHoldStart(Actor *a);          /* its first state */
void MagicHoldBegin(Actor *a);
bool MagicHoldShow(Actor *a);
void MagicDropStart(Actor *a);          /* its first state */
void MagicDropFall(Actor *a);
bool MagicDropLand(Actor *a);

#endif
