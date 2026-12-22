/*
 * actor.h: the actors with a program of their own, the big enemies and what goes with them: made, given their turn,
 * animated, drawn. They are g.actors[3] to [11]; the first three can be fought, the others are parts, shots, shadows.
 */
#ifndef SOM_ACTOR_ACTOR_H
#define SOM_ACTOR_ACTOR_H

#include "system/flow.h"
#include "system/state.h"

/* boss.look */
enum {
    LOOK_SCROLLS = 0x0003,          /* the layer it goes with: 1 or 2; 0 stands still on the screen. With 2 it also meets
                                       the walls of the map's second layer */
    LOOK_ON_FIRST_LAYER = 0x0004,   /* one drawn as a layer: as the first one, or the turning one; else as the second */
    LOOK_IS_LAYER = 0x0008,         /* drawn as a layer, not with sprites */
    LOOK_SOLID = 0x0010,            /* the characters cannot walk through it, nor it through them */
    LOOK_OWN_LINE = 0x0020,         /* its line in the drawing order (screen_y) is not worked out from its place */
    LOOK_MIRROR_ACROSS = 0x0040,
    LOOK_MIRROR_DOWN = 0x0080,
    LOOK_TURN = 0x0300,             /* in which of four frames it has its turn, as number << 8 */
    LOOK_MEETS_WALLS = 0x0400,
    LOOK_ANIMATED = 0x0800,
    LOOK_FIRST_SLOTS = 0x1000,      /* its tiles go to the store's first slots, not to those from 48 on; and it is drawn while a
                                       menu is open */
    LOOK_HELPER = 0x2000,           /* gets a record behind the first three, and its routine is run whatever holds the
                                       others still */
    LOOK_EVERY_FRAME = 0x4000,      /* has a turn in every frame */
    LOOK_STORE_TILES = 0x8000       /* its tiles are blocks of the shared store */
};

/* boss.flags; nothing looks at the other bits */
enum {
    ACTOR_FALLS = 0x0001,           /* boss.rise moves it, and g.leap_pull that */
    ACTOR_FLICKER_TURN = 0x0002,    /* this time it is left out */
    ACTOR_FLICKERS = 0x0004,        /* drawn every second time */
    ACTOR_BEHIND = 0x0008           /* its sprites go one priority lower */
};

/* ---- setting up (actor_begin.c) ---- */
void ActorResetAll(u16 seed);           /* when a game or a map starts: the random numbers, the fighting's variables */
void ActorSetupBigEnemies(void);        /* clears what a big enemy leaves (g.turn, g.spell_caster, ...) and runs the setup
                                           scripts of those in the map's list whose event flag fits */
void ActorReloadBigEnemy(void);         /* the picture and colours of the last one again, after another screen; sets
                                           g.big_enemy_brought_back */
void ActorMarkGone(void);               /* a big enemy with a number over its head sends the number's tiles anew */
void ActorClearMemory(void);            /* takes all actors behind the heroes out of play. Their lists of sprites stay */

/* A new actor in the first free record: from actors[3] on, or for LOOK_HELPER from actors[6]. NULL when all are taken.
   Cleared are its hits, state, frames, rested, move_routine, flags, burst_offset, tile_and_palette and picture shift.
   The rest, boss.own among it, is as the one before left it: who makes it sets what it needs. */
Actor *ActorMake(ActorTest routine, u16 look);

/* ---- the turns (actor_turns.c, actor_step.c) ---- */
/* A frame of all of them, then the spell one of them has ready. WAITING while a spell has a show of its own (EffectRun), in
   which the rest of the game stands still: call it again in the next frame, and it goes on where it was. */
Progress ActorRunFrame(void);
/* For their routines: one casts its spell at once (EffectCastSpell). If the spell has a show the others wait for it. */
void ActorCastSpellNow(Actor *a);
void ActorBarHeroes(void);              /* the first three stop the characters who walk into them */
void ActorStepBetween(void);            /* moves and draws those with boss.every_other_frame, at their turn */
void ActorStep(Actor *a);               /* its fall and its move_routine, unless something holds it still */

/* ---- animation (actor_animation.c) ---- */
/* From its first step on, which comes at the actor's next turn. */
void ActorSetAnimation(Actor *a, int number);

/* ---- drawing (actor_display.c, actor_picture.c) ---- */
/* Its colour orders, its step, and its sprites from g.sprite_next on, or its layer. */
void ActorShowOne(Actor *a);
/* What a->boss.picture shows: boss.pieces with their tiles and places turned over as the actor is, or the map of its layer;
   and its three boxes. A box that is not in the picture has no size and keeps its place, turned over too. */
void ActorMakePicture(Actor *a);
void ActorRunColourOrders(Actor *a);    /* a->colour_orders */

#endif
