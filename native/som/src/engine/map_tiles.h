/* map_tiles.h: the tiles of a map that change by themselves. */
#ifndef SOM_ENGINE_MAP_TILES_H
#define SOM_ENGINE_MAP_TILES_H

/* The turning pictures, eight at most: each frame one of them, by g.frame_counter, shows its next frame. */
void MapPicturesTurn(void);

/* The moving tiles, 16 at most: each whose time is up shows its next frame, or the next row of it. */
void MapAnimateTiles(void);

#endif
