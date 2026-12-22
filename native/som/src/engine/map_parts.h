/* map_parts.h: what the files that load, draw and scroll a map share among themselves. Nobody else includes it. */
#ifndef SOM_ENGINE_MAP_PARTS_H
#define SOM_ENGINE_MAP_PARTS_H

#include "data/data.h"
#include "system/state.h"

/* A layer of the map: where its stores and its numbers are kept in g. */
typedef struct MapLayer {
    u8 (*fields)[MAP_FIELDS];           /* [row][column]: the number of the tile */
    TileGround *grounds;                /* [MAP_TILES] */
    TilePicture *pictures;              /* [MAP_TILES] */
    u8 *tiles_x, *tiles_y;              /* size in fields */
    u16 *wrap_width, *wrap_height;      /* size in dots */
    u16 *scroll_x, *scroll_y;           /* where in the map the picture stands */
    u16 *edge_x, *edge_y;               /* the same, rounded down to 16 dots, when rows and columns were last looked for */
    u16 *shown_x, *shown_y;             /* where in the 512 dots of the tile map it stands */
    TileMap map;
} MapLayer;
MapLayer MapLayerOf(int layer);         /* FIRST_LAYER or SECOND_LAYER */

enum { FIELD_DOTS = 16 };

/* A moving tile, or a pair of them. All its frames are made when the map is loaded. */
typedef struct MovingTile {
    u8 kind;                            /* 0 to 15, of its MovingTileEntry */
    u16 tile;                           /* number in the map's tiles */
    u8 pace, timer;                     /* frames from step to step less one; frames until the next */
    u16 at;                             /* the frame shown, as an offset in `frames`; for the kinds that send single rows, the row */
    u8 frames[2048];                    /* one behind the other, of 32 or 64 bytes: at most 32 of a pair */
} MovingTile;
enum { MOVING_TILES = 16 };

/* ---- loading ---- */
/* The map's 896 tiles, its colours, the status line's tiles and the shadows; the two bytes are the header's. */
void MapLoadTilesAndColours(u8 tiles, u8 colours);
/* One of the map's tiles as it was loaded, 32 bytes, and those behind it: a copy kept here, for the screen is never read back. */
const u8 *MapTileDots(int tile);
void MapPicturesSetUp(u8 tiles);                       /* the turning pictures */
void MapTilesSetUp(u8 tiles);                          /* the moving tiles */
void MapTileMakeFrames(MovingTile *moving);            /* all frames by the kind, from the first, which is there */
void MapLoadTiles(u8 blocks);                          /* grounds and pictures of the 192 tiles of 16 dots of each layer */

/* ---- putting it together and drawing it ---- */
void MapEnter(void);                                   /* the map of g.map_number laid, the picture put to where the heroes come in, and drawn */
void MapPiecesLay(void);
void MapPieceLay(int piece, bool second_layer, int column, int row);
void MapTilesOwn(void);                                /* each field whose ground has GROUND_OWN_TILE gets a tile of its own */
/* A row of 17 fields from the picture's left edge, `y` dots down on the map, goes to the line `shown_y` of the tile map. */
void MapDrawRow(const MapLayer *layer, u16 y, u16 shown_y);
/* A column of 16 fields from the picture's upper edge, `across` dots right of its left edge. */
void MapDrawColumn(const MapLayer *layer, u16 across);

/* ---- the layers' own motion ---- */
void MapDriftSetUp(void);                              /* g.layer_motion, by g.layer_movement and by which layers there are */

#endif
