/*
 * spells.h: "New Game +": what other spells do than in the game as it was, and the time a hero has to wait between two of his spells.
 */
#ifndef SOM_PLUS_SPELLS_H
#define SOM_PLUS_SPELLS_H

#include "engine/spell_work.h"

SpellRule plus_spell_rule(int spell);           /* what it does instead; NULL: what it always did */
int plus_stat_defence(const Actor *who);        /* the defence against magic of one, less a quarter while his defence is down */

/* ---- the barriers of fire and ice ---- */
void plus_raise_barrier(Actor *who, u16 ailment, int times);    /* that many who strike him get the ailment */
bool plus_fire_barrier(const Actor *who);       /* the barrier around him is one of these: it takes no damage, but burns who strikes him */
void plus_fire_barrier_burns(Actor *who);       /* a blow has reached him */

/* A blow with the shade on the weapon has done damage: it takes magic points as well. */
void plus_blow_takes_magic(Actor *struck, Actor *attacker);

/* ---- the time between two spells ---- */
void plus_spell_wait_begin(Actor *hero);        /* his spell sets out */
void plus_spell_wait_step(Actor *hero);         /* once a frame */
bool plus_spell_waits(const Actor *hero);       /* he cannot cast yet */

/* ---- the levels of the spirits ---- */
void plus_spirit_levels(Actor *hero);           /* once a frame: his are no lower than those they begin at, for the two who cast */

#endif
