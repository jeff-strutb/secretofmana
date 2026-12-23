/*
 * actor_acts.h: the animations an actor goes into when it is struck, dodges, falls or is healed.
 */
#ifndef SOM_ACTOR_ACTS_H
#define SOM_ACTOR_ACTS_H

#include "system/state.h"

/* Actor.act, numbers in the list of animations all actors share. "Hero" is also one of the enemies with MARK_SPECIAL. */
enum {
    ACT_ENEMY_STRUCK = 0x08,            /* 9: struck so that it falls */
    ACT_ENEMY_ASLEEP = 0x0A,
    ACT_ENEMY_DODGES = 0x0C,            /* to $0E, by chance */
    ACT_HERO_STRUCK = 0x0D,             /* $0E: struck so that he falls */
    ACT_HERO_ASLEEP = 0x0F,
    ACT_HERO_DODGES = 0x11,             /* to $13, by chance */
    ACT_ENEMY_HEALED = 0x12,
    ACT_HERO_HEALED = 0x2B,             /* also when he has risen */
    ACT_LIES_DEAD = 0x2F,
    ACT_HERO_TURNS_AWAY = 0x92          /* "New Game +": a blow, with his weapon; bit 7: he can still be struck (DEED_TURNS_AWAY) */
};

/* Each does nothing while the actor's ailments keep it as it is. */
void StatusActDodge(Actor *who);
void StatusActStruck(Actor *who, u16 damage);   /* flinches or falls */
void StatusActMagicLost(Actor *who, u8 loss);
void StatusActHealed(Actor *who);

#endif
