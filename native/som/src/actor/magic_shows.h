/* magic_shows.h: the actors that show an enemy's spell flying or striking. */
#ifndef SOM_ACTOR_MAGIC_SHOWS_H
#define SOM_ACTOR_MAGIC_SHOWS_H

#include "system/state.h"

/* What such an actor keeps for itself; boss.owner is the caster. */
typedef struct __attribute__((may_alias)) MagicShowOwn {
    Actor *target;                      /* the character it is on now */
    u8 spell;                           /* its number, an index into data.magic_hit_animations and so on */
    u8 aim;                             /* number of the character it was aimed at, 4 for all, and counted on */
    u8 first_colours, colours_now;      /* lists of colours: the spell's own, and the one shown now */
    u8 colour_count;                    /* frames of the running colours */
    bool to_right;                      /* the side of the caster the dragging spell pulls to */
} MagicShowOwn;
_Static_assert(sizeof(MagicShowOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline MagicShowOwn *magic_own(Actor *a) { return (MagicShowOwn *)&a->boss.own; }

/* Makes the actor that shows an enemy's spell, x and y away from the caster. `target` is the number of a character, 4
   for all. Without a free actor nothing is made. (enemy_commands.c) */
void EnemyMakeSpellActor(Actor *caster, int spell, int target, int x, int y);

/* State routines, named by data.spell_actor_routines; true when the spell is over. */
bool MagicStrikeUpdate(Actor *a);       /* a sign at the caster, then a picture on each target */
bool MagicBoltUpdate(Actor *a);         /* flies from the caster to the target */
bool MagicShimmerUpdate(Actor *a);      /* on each target, with running colours */
bool MagicPlainUpdate(Actor *a);        /* holds each target for a moment */
bool MagicColourUpdate(Actor *a);       /* its picture changes colours */
bool MagicPullUpdate(Actor *a);         /* drags the target to the caster */
bool MagicHoldUpdate(Actor *a);         /* holds each target until its picture is over */
bool MagicDropUpdate(Actor *a);         /* falls on the target from above */

#endif
