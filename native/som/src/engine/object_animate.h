/* object_animate.h: how the objects of a map look: their kind, what they hold, and their animations frame by frame. */
#ifndef SOM_ENGINE_OBJECT_ANIMATE_H
#define SOM_ENGINE_OBJECT_ANIMATE_H

#include "data/data.h"
#include "system/flow.h"
#include "system/state.h"

/* ---- the turns of MapRunShare ---- */
/* In each of them an object also has its turn to act: what has befallen it, its script, its next deed. WAITING while a
   great spell has a show of its own, in which the rest of the game stands still: call the same one again in the next frame, and
   it goes on from the object it had come to. */
Progress ObjectAnimateFirstThird(void);         /* of the objects that are no heroes; on a map with fights one enemy each */
Progress ObjectAnimateSecondThird(void);
Progress ObjectAnimateLastThird(void);
Progress ObjectAnimateParty(void);              /* the heroes, and what the first one holds */
Progress ObjectMakeHeldSecondThird(void);       /* what the other two hold */

/* ---- one object ---- */
/* The next step of its animation, or the start of the one it has been given. `nobody_on_screen` is that of ScriptCall
   (sprite/script_run.h), for the orders among the steps; a start makes it false. WAITING likewise. */
Progress ObjectAnimateBody(Actor *a, bool nobody_on_screen);
/* A picture of its kind, by its number in the list of a->body_set and turned over by a->flips: a->body_tiles, a->body_list_made, and
   on a map with fights the boxes. */
void ObjectMakeBodyFrame(Actor *a, int picture);

/* ---- what is held ---- */
/* Its next picture, when there is a new frame; the script of an effect has its turn before. WAITING likewise. */
Progress ObjectMakeHeldFrame(Actor *a);

/* The data of a held picture. */
typedef struct HeldFrame {
    u8 form;                            /* their first byte, of which the rest is made */
    int pieces;                         /* 0 to 10 */
    bool full_dots;                     /* the places are in dots, not in halves of them; the box has the long form */
    bool moves;                         /* under a spell: its pieces move by themselves (held_pictures.h) */
    bool has_box;
    const u8 *tiles;                    /* codes for four tiles a piece */
    const u8 *places;                   /* two bytes a piece, down and across, and behind them the box */
} HeldFrame;
/* The picture for a frame of the object's animation or of its effect's script: from a->held_list, in the set that a->effect
   asks for. False: there is none, as its data ask for more pieces than there can be. */
bool ObjectHeldFrame(const Actor *a, int frame, HeldFrame *held);

/* ---- kind and shape ---- */
void ObjectCopyKindValues(Actor *a);            /* the values of a->kind (data.object_kinds): pictures, lists, height, has_shadow */
void ObjectLoadColours(Actor *a);               /* the 15 colours of its kind, or of a hero's condition */
void ObjectSetShape(Actor *a);                  /* by the weapon in its hand: shape, colours, frame lists, a->held_list */
void ObjectLoadLook(Actor *a);                  /* the same, then the tiles and colours of what it holds */
void ObjectLoadPartyLooks(void);

#endif
