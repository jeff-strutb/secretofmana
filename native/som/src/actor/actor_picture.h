/*
 * actor_picture.h: the pictures of the big enemies as the data has them (SET_ACTOR_PICTURES), for actor_picture.c and
 * actor_tiles.c. A picture begins with a PictureHead. Then come, by `is_map`, `count` PicturePieces, or a MapPictureShift and
 * `count` PictureMapPieces; and last three boxes, that of the body, that which strikes and that which stops a blow: width
 * and height, both 0 for no box, and only for one that is there its place, s8 across and down.
 */
#ifndef SOM_ACTOR_PICTURE_H
#define SOM_ACTOR_PICTURE_H

#include "system/types.h"

typedef struct PictureHead {
    u8 count;
    u8 is_map;                  /* bit 7; the other bits are not looked at */
} PictureHead;

typedef struct PicturePiece {
    s8 x, y;                    /* corner, from the actor's place */
    u16le look;                 /* as Sprite.look, with the tile's number in g.actor_sheet; large with PIECE_LARGE. For an actor
                                   with LOOK_STORE_TILES each is turned over as if it were large */
} PicturePiece;
enum { PIECE_LARGE = 0x2000 };

typedef struct MapPictureShift { s16le x, y; } MapPictureShift;     /* added to the actor's place */

typedef struct PictureMapPiece {
    u8 column, row;             /* where in g.actor_layer_map, or g.actor_turn_map */
    u8 width, height;
    u16le squares;              /* in SET_ACTOR_MAP_SQUARES, row by row: tile words, or a byte each for the turning layer */
} PictureMapPiece;

#endif
