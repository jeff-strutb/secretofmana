/* map_screen.h: the screen of a map: its layers, what is laid over each other, and coming back to it from a menu. */
#ifndef SOM_MAP_SCREEN_H
#define SOM_MAP_SCREEN_H

#include "system/flow.h"
#include "system/state.h"

enum { TWO_LAYERS = 1, TURNING_GROUND = 7 };        /* g.map_screen_mode, and the same as picture.mode */

/* ---- entering a map: map_screen.c, map_screen_mode.c, map_band.c ---- */
void MapScreenSetUp(void);              /* what is shown and mixed, and the colour behind it, by g.map_screen_setting */
void MapScreenShow(void);               /* its layers, sums and mosaic as g.map_ has them; nothing changes from line to line any more */
void MapSetScreenMode(void);            /* SCREEN_MAP, or SCREEN_TURNED_MAP by g.map_header_marks; the logo by g.map_arrival_kind */
/* `place` is the header's byte: bits 0 to 4 are g.layer_movement, bit 5 a dungeon. Going into one the door used last is noted
   in g.door_kept; coming out it is 0. Nothing is noted while all are put at places that were kept (g.map_arrival_kind $83). */
void MapNoteWayBack(u8 place);
void MapBandSetUp(void);                /* the band across the picture of the map behind door 0 */

/* A field of a layer gets a tile of its own, number $C0 + copy, with the same ground and picture as `tile`. The caller
   puts the number into the map's field and counts the copies; there is room for 64. */
int MapTileCopyFirst(int tile, int copy);
int MapTileCopySecond(int tile, int copy);

/* ---- menus over a map: screen_after_menu.c ---- */
void ScreenBeforeRing(void);            /* an event opens a ring: the first 64 sprites are free, the sprites' colours are kept */
void ScreenAfterRing(void);
void ScreenAfterMenu(void);             /* after a menu with the whole screen: the map's picture again, and a fade up over 15 frames */

/* ---- the opening scenes ---- */
void PartyShiftLeft(void);              /* map_screen_mode.c: the three heroes 1024 dots to the left, all where the first is */
Progress ScreenSwapLetters(void);       /* letter_swap.c: two tiles of the text's layer look otherwise for 64 frames */

#endif
