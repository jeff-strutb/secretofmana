/* object_draw.h: the objects and what they hold, on their way into g.sprites. */
#ifndef SOM_OBJECT_DRAW_H
#define SOM_OBJECT_DRAW_H

#include "system/state.h"

enum { TURNED_ACROSS = 0x40, TURNED_DOWN = 0x80 };      /* in Piece.look, Actor.flags and Actor.flips */

void SpriteTableClear(void);            /* takes all sprites off the picture and sorts the objects for drawing */
void ObjectDrawAll(void);               /* the heroes' icons, all objects, and a boss */
void ObjectFindOnScreen(Actor *a);      /* screen_x and screen_y, from the scroll as it is now */
void ObjectDrawForMenu(void);           /* all objects from sprite 64 on, the heroes with empty hands: the first 64 are the menu's */

/* Puts pieces into the sprites, those that can be seen, with x and y as the middle of the picture. */
void SpritePutPieces(const Piece *pieces, int count, int x, int y);

/* A place on the screen, from the picture's upper left corner. */
typedef struct ScreenSpot { s16 x, y; } ScreenSpot;

/* A place on the map as seen from the scroll of its layer, in one direction. One that lies behind the picture's edge is tried once
   round the map, and taken when that brings it near enough to be seen. */
enum { NEAR_ACROSS = 0x180, NEAR_DOWN = 0x140 };
static inline s16 place_seen(u16 at, u16 scroll, u16 map_size, u16 near)
{
    u16 round = (u16)(at - scroll + map_size);

    return (s16)(at < scroll && round < near ? round : at - scroll);
}
/* The same for the view as it is now, for something on the first or the second plane: in one that is larger than the original's screen it can
   also lie before that or behind it. */
s16 place_seen_across(u16 at, bool second, u16 scroll);
s16 place_seen_down(u16 at, bool second, u16 scroll);

/* A place in the air beside an object: `y` is counted from where it stands, and its height over the ground is taken off. By a slip of the
   original all places above that spot, whose y is below 0, come out a dot too low, and those at least as far below it as it is high. */
static inline ScreenSpot spot_beside(const Actor *a, s16 x, s16 y)
{
    int height = a->height + a->lift;
    bool slip = (u16)y >= (u16)height;

    return (ScreenSpot){ (s16)(a->screen_x + x), (s16)(a->screen_y + y - height + slip) };
}

/* ---- between the files of the drawing (sprite_pieces.c for object_draw.c) ---- */
void SpritePutObjectBody(Actor *a);
void SpritePutBodyUnlessDone(Actor *a);                                 /* not for one whose body the boss's own code draws */
void SpritePutPiecesAtObject(Actor *a, const Piece *pieces, int count); /* where the object stands */
void SpritePutHeldFlipped(Actor *a);                                    /* HELD_IN_CHAIN: the held picture, then the body */
void SpritePutHeldParts(Actor *a);                                      /* the shots of his spell and the sparks, then the body */
void SpritePutShadow(const Actor *a);

#endif
