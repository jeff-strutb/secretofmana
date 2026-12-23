/* objects.h: what the fields of an actor's record hold that everybody in the engine looks at (system/state.h). */
#ifndef SOM_ENGINE_OBJECTS_H
#define SOM_ENGINE_OBJECTS_H

#include "system/state.h"

/* a->state */
enum { ACTOR_FREE = 0x00, ACTOR_IN_PLAY = 0x01, ACTOR_OUT_OF_PLAY = 0x80 };
static inline bool actor_in_play(const Actor *a) { return a->state != ACTOR_FREE && !(a->state & ACTOR_OUT_OF_PLAY); }

/* a->facing: the low bits choose the picture, FACES_LEFT turns it over */
enum { FACING_UP = 0x00, FACING_DOWN = 0x01, FACING_RIGHT = 0x02, FACES_LEFT = 0x80, FACING_LEFT = FACING_RIGHT | FACES_LEFT };
static inline u8 facing_opposite(u8 facing) { return facing < FACING_RIGHT ? facing ^ FACING_DOWN : facing ^ FACES_LEFT; }

/* a->animated: no facing and animation make this, so whatever comes next is started */
enum { ANIMATE_ANEW = 0x00FF };

/* a->deed */
enum {
    DEED_NONE = 0x00, DEED_TURNS_AWAY = 0x10 /* a blow, in a "New Game +" */, DEED_STRIKES = 0x20,
    DEED_EVENT_POSE = 0x30 /* over and over while the event runs */, DEED_POSE = 0x40,
    DEED_STRIKES_CHARGED = 0x80
};

/* a->met_flags: what the movement of an object runs into */
enum { MET_ACROSS = 0x01, MET_DOWN = 0x02, PUSHED_ACROSS = 0x04, PUSHED_DOWN = 0x08, MET_PUSHABLE = 0x80 };

/* a->look_flags */
enum { OBJECT_TREMBLES = 0x03, OBJECT_HELD_FLICKERS = 0x20, OBJECT_BODY_FLICKERS = 0x40, OBJECT_HIDDEN = 0x80 };

/* a->near_marks: the bit of a hero who is near, and three places up that of one who touches it */
enum { NEAR_TO_TOUCH = 3 };
static inline u8 hero_bit(const Actor *hero) { return (u8)(1 << actor_number(hero)); }

/* Whether two are on the same plane of the map, and neither is over the other, as on a bridge. */
static inline bool actors_on_one_level(const Actor *a, const Actor *b)
{
    u8 other = a->plane ^ b->plane;
    return !(other & PLANE_SECOND) && (other & PLANE_LEVEL) != 3;
}

/* A speed as the scripts and tables have it, its size and in bit 7 its way; nothing backwards is no speed. */
static inline s8 speed_of_data(u8 speed) { return (s8)(speed & 0x80 ? -(speed & 0x7F) : speed); }

#endif
