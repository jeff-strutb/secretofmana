/* object_orders.h: the orders between the steps of an animation, and the colours of an object. */
#ifndef SOM_ENGINE_OBJECT_ORDERS_H
#define SOM_ENGINE_OBJECT_ORDERS_H

#include "system/state.h"

/* A byte of an animation from here on is an order and no step. */
enum { SCRIPT_ORDER = 0x80, SCRIPT_END = 0xFF };

/*
 * One order of an object's animation, all of them, with what follows on the animation's end. `nobody_on_screen` is that of
 * ScriptCall (sprite/script_run.h): the orders change it, and a deed chosen at the animation's end depends on it.
 */
typedef enum ScriptGoes {
    SCRIPT_GOES_ON,             /* at *at, which has been moved */
    SCRIPT_RESTS,               /* nothing more is animated now: the object waits at the order, is gone, or has already been animated
                                   with its next deed */
    SCRIPT_WAITS                /* the spell it lets go has a show of its own, in which the rest of the game stands still: from the next
                                   frame on MagicSpellLetGo(a) is called until it is DONE, and then it is as SCRIPT_RESTS */
} ScriptGoes;
ScriptGoes ObjectScriptCommand(Actor *a, const u8 **at, bool *nobody_on_screen);

/* The orders that need nothing of the animation itself: speeds, sounds, colours, shaking, steps somewhere else. Also
   those of an effect's script. Hands back where the script goes on. 0xF1, steps somewhere else, has a DataLink behind it in the sets
   of both. */
const u8 *ObjectScriptOrder(Actor *a, const u8 *order, bool *nobody_on_screen);

/* One of these orders below 0xF0 by itself, `number` being the byte behind it. Also EffectDoorObjectOrder. */
void ObjectColoursOrder(Actor *a, u8 order, u8 number);

void ObjectColoursMarkHero(Actor *hero);                /* the moving colours that mark a hero begin */
void ObjectColoursUnmarkHero(Actor *a);                 /* and end, if it is these that run: the original's ObjectColoursMarkHero
                                                           with the carry set */
void ObjectColoursStopSpecial(Actor *a);                /* they stand still at a set of their own */
void ObjectRestoreColours(Actor *a);                    /* all 15 as they were loaded; their movement ends */
void ObjectShowColourSet(const Actor *a, u8 set);       /* all 15 of another set */

/* Where across the screen an object is heard, 16 places, the same digit twice; also left in g.object_sound_side. */
u8 ObjectSoundSide(const Actor *a);

#endif
