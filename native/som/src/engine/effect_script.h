/*
 * effect_script.h: the scripts of the pictures of spells and items (SET_SPELL_SCRIPTS).
 *
 * They have the form of the animations (SET_OBJECT_ANIMATIONS): from SCRIPT_ORDER on a byte is an order, which
 * ObjectScriptOrder carries out, SCRIPT_END the end or the way back from steps somewhere else; else two bytes are a
 * step: time and how it is turned over, then the number of the picture in a->held_list, 0xFF for none.
 *
 * The order 0xF1, steps somewhere else, holds a DataLink in both sets, since one reader serves both.
 */
#ifndef SOM_EFFECT_SCRIPT_H
#define SOM_EFFECT_SCRIPT_H

#include "system/flow.h"
#include "system/state.h"

/*
 * One frame of the script of the effect the object is under: EFFECT_CASTS, EFFECT_ON_TARGET or EFFECT_SHOTS; the others
 * have none. At its end the spell sets out, takes effect, or its flight's script starts over.
 *
 * WAITING while a great spell has a show of its own (EffectRun), in which the rest of the game stands still. It comes in the
 * middle of the objects' turn: whoever called goes on from this same object, by calling this again, in the next frame.
 */
Progress EffectScriptStep(Actor *a);

#endif
