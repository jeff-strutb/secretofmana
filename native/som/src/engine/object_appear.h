/* object_appear.h: the people, monsters and things of a map: read in with it, brought into play near the picture. */
#ifndef SOM_ENGINE_OBJECT_APPEAR_H
#define SOM_ENGINE_OBJECT_APPEAR_H

#include "data/data.h"
#include "system/state.h"

/* SET_MAP_OBJECTS begins with a MapObjects for each map; behind them lie the objects of all maps, counted from 0. */
enum { MAPS = 512 };
typedef struct MapObjects { u16le first, count; } MapObjects;
typedef struct MapObject {
    u8 flag, flag_least, flag_most;
    u8 tile_x, tile_y;
    u8 second_plane, facing, palette, cover;    /* all of this as in Place; facing is a FACING_ value */
    u8 kind;
    u8 event_by, can_be_pushed;
    u8 scriptless, stays;
    u16le event;
} MapObject;

/* What a new map forgets of the one before: the objects' table, the boss, the swapped palettes. */
void ObjectsForgetMap(void);
/* All objects of the map g.map_number, with their records emptied first; those near the picture come into play. */
void ObjectPlacesStart(void);
/* A record that is free: an object that should appear just outside the picture gets it, if there is one. */
void ObjectPlacesLookAhead(Actor *spare);
/* Takes an object out of play and gives its record to the first of the table that the story allows. */
void ObjectReplace(Actor *a);

/* The entry of the map's table an object came from. One that came from none, a boss, counts as the first's, as in the original. */
static inline Place *object_place(const Actor *a) { return a->place != NULL ? a->place : &g.places[0]; }
/* Where an object stands now, written into its entry of the map's table; it stays in play. */
void ObjectWritePlace(const Actor *a, Place *place);

/* What belongs to a->place_kind: values, shape, colours, pictures; its script starts. */
void ObjectLoadKind(Actor *a);
void ObjectLoadColoursAndLook(Actor *a);

/* The records (object_records.c, object_spare.c). */
void ObjectRecordsClear(void);                          /* all but the heroes', and the table of the map's objects */
void ObjectSetPalettePlaces(void);                      /* the colours of the three enemies: a palette and five more each */
void ObjectClearRecord(Actor *a);                       /* movement, counts and marks, for one that is placed anew */
Actor *ObjectFindSpare(const Actor *asks);              /* one of the three enemies' records, free or off the screen; or NULL */
void ObjectCopyRecord(Actor *copy, const Actor *from);  /* a second one like the first, at rest, with its own room for pictures */

#endif
