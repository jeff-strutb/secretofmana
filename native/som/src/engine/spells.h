/* spells.h: a spell from the gathering of power to its picture on the targets. What it does to them is in spell_levels.h. */
#ifndef SOM_SPELLS_H
#define SOM_SPELLS_H

#include "system/flow.h"
#include "system/state.h"

/* Spells the code names: the places in data.spells. */
enum {
    SPELL_MANA_BY_INTELLIGENCE = 0x20, SPELL_MANA_BY_WISDOM = 0x23,     /* the two halves of the Mana Magic */
    SPELL_TAKES_MAGIC_OFF = 0x26,
    /* "New Game +": spells that only enemies have, since the heroes have others in their places */
    SPELL_SABER_EARTH_OF_ENEMIES = 0x39, SPELL_WALL_OF_FIRE_OF_ENEMIES = 0x3B, SPELL_GATE_OF_ENEMIES = 0x3D,
    SPELL_WATERSPOUT = 0x2D, SPELL_BARRIER_OF_ICE = 0x2E        /* only seen (plus/bosses.h) */
};
int MagicTakerOff(void);                /* the spell that takes magic off */
int MagicReviver(void);                 /* the spell that raises the dead; in a "New Game +" another spirit has it */
enum { SPELL_LEVEL_MOST = 8 };

/* He starts to gather power for the spell in a->spell, at a->spell_level, for a->spell_targets. Nothing while the party
   is held, for the led hero in an event, for one out of play and for one under an effect. */
void MagicSpellGather(Actor *caster);

/* The gathering is over. A hero gets the casting picture before him, an enemy's spell sets out at once; while the party
   is held it is dropped. WAITING as EffectScriptStep: call it again with the same actor. */
Progress MagicSpellLetGo(Actor *caster);

/* One frame of his spell's shots (EFFECT_SHOTS); when the last has landed he has his weapon back. */
void MagicShotsMove(Actor *caster);

/* ---- between the files of the spells' pictures ---- */
Progress MagicSpellRelease(Actor *caster);              /* sends it to its targets; WAITING likewise */
/* It reaches one of them. If he throws it back, the one it is thrown at, who is reached next; else NULL. The target takes
   the kind of the caster's first shot. The original keeps that in the byte it uses for what has landed on an actor, so a
   caster who is a target himself loses his kind to it: the later ones see 0. */
Actor *MagicSpellLand(Actor *caster, Actor *target);
void MagicTargetBegin(Actor *target);                   /* the picture of the spell that has landed begins */
void MagicTargetRestore(Actor *target);                 /* it is over: the spell's event, and he goes on where he was */
void MagicWeaponBack(Actor *a);                         /* its tiles and colours; a boss is only marked effect_done */
void MagicShotsFly(Actor *caster);
void MagicTrailPrepare(Actor *caster);                  /* SPELL_TRAIL */
void MagicTrailAim(Actor *caster);                      /* its script starts over */
void MagicTrailTurn(Actor *caster);                     /* one frame of it */
void EffectBeginOnTarget(Actor *target, int item);      /* the picture of an item */
enum { ITEM_FREE_X = 1 };                               /* Actor.free_x when an item's picture begins; a spell's is 0 */
void EffectKeepAndStop(Actor *target);                  /* for both pictures: a->kept, then he stands still */

#endif
