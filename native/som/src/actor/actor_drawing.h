/* actor_drawing.h: what the files that animate and draw the big enemies share among themselves. Others use actor.h. */
#ifndef SOM_ACTOR_ACTOR_DRAWING_H
#define SOM_ACTOR_ACTOR_DRAWING_H

#include "system/state.h"

/* The look of the actor last asked about its walls, given its sprites or drawn. By a slip of the original the layer an
   actor's place on the screen is worked out against comes from here, not always from its own look. */
extern u16 actor_look_seen;

/* How many blocks of tiles have been sent to the shared store in this frame. */
extern int actor_blocks_sent;

/* A frame of its animation, its picture with it. */
void ActorAnimate(Actor *a);

/* Its place on the screen, from that on the map: x, y, screen_x, screen_y and height of the actor. */
typedef struct ShownAt { s16 x, y; } ShownAt;
ShownAt ActorPlaceOnScreen(Actor *a);
/* "New Game +": its camera keeps the hero in the middle and so goes past the map's edges, by half a screen at most. Before the first dot the
   scroll is kept as if the map came round; this tells whether it is there. */
bool ActorCameraBeforeMap(u16 scroll, u16 map_size);

/* Its sprites from g.sprite_next on. */
void ActorShow(Actor *a);

/* The layer an actor is drawn on (actor_display.c). */
void ActorNoteLayerPlace(const Actor *a);       /* where it belongs on the map: g.actor_layer_x and y */
void ActorScrollLayer(const Actor *a);          /* scrolls it there */
void ActorLayerChanged(bool turning);           /* it has a new picture, which is sent when the actor is shown */
void ActorLayerForget(void);                    /* it has none */
bool ActorLayerPlace(s16 *x, s16 *y);           /* the second layer's scroll in a view larger than the screen; false: nobody is drawn as it */

#endif
