/* spell_work.h: what the files with the spells' work on a target share. */
#ifndef SOM_SPELL_WORK_H
#define SOM_SPELL_WORK_H

#include "data/tables.h"
#include "system/state.h"

/* A spell at work on one target. Its level is g.magic_level, its element's factor g.magic_element_factor and its strength
   before the defence is taken away g.rules_strength: what is left in those three has an effect later. */
typedef struct SpellWork {
    Actor *caster, *target;
    const Spell *spell;
    int ability;                /* the caster's intelligence or wisdom */
    int strength;               /* what it comes down on the target with, then the damage, healing or points it makes */
    int defence;                /* what the target has against it */
    u8 effect_time;             /* a quarter of the strength, a byte: how long what it gives lasts */
} SpellWork;

typedef void (*SpellRule)(SpellWork *w);

void MagicSpellWorks(Actor *caster, Actor *target);     /* everything a spell does to one it has reached */
void MagicSkillGain(Actor *caster);                     /* points for casting it, and perhaps the next level */

/* ---- the steps of the rules ---- */
void MagicElement(SpellWork *w);
void MagicStrength(SpellWork *w);
void MagicDefence(SpellWork *w, const Actor *who);      /* w->defence: what `who` has against it */
void MagicDealDamage(SpellWork *w);
void MagicGiveAilments(SpellWork *w);
void MagicShareLevel(SpellWork *w);

/* ---- the rules by number of spell ---- */
void MagicHarmPlain(SpellWork *w);
void MagicSlowDown(SpellWork *w);
void MagicHarmDefence(SpellWork *w);
void MagicDrainHitPoints(SpellWork *w);
void MagicHarmAttack(SpellWork *w);
void MagicHarmAilment(SpellWork *w);
void MagicAilment(SpellWork *w);
void MagicDrainMagicPoints(SpellWork *w);
void MagicHarmByHalf(SpellWork *w);

void MagicSaberEarth(SpellWork *w);
void MagicSaberWater(SpellWork *w);
void MagicSaberFire(SpellWork *w);
void MagicSaberWind(SpellWork *w);
void MagicSaberLight(SpellWork *w);
void MagicSaberMoon(SpellWork *w);
void MagicSaberShade(SpellWork *w);                     /* "New Game +" */
void MagicSpeedUp(SpellWork *w);
void MagicDefenceUp(SpellWork *w);
void MagicHeal(SpellWork *w);
void MagicAnalyze(SpellWork *w);
void MagicMoonBoost(SpellWork *w);
void MagicMoonEnergy(SpellWork *w);
void MagicManaFirst(SpellWork *w);
void MagicManaSecond(SpellWork *w);
void MagicWall(SpellWork *w);
void MagicBarrier(SpellWork *w);

void MagicRemedy(SpellWork *w);
void MagicRevive(SpellWork *w);
void MagicTakeOff(SpellWork *w);

void MagicLunarRandom(SpellWork *w);

#endif
