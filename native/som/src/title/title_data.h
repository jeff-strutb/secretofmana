/*
 * title_data.h: the opening's own tables, as the converter makes them (tools/formats/title_2.py) from the packed data of
 * the title program. Texts, tiles and the packed picture are sets of their own (data/sets.inc, TITLE_).
 */
#ifndef SOM_TITLE_DATA_H
#define SOM_TITLE_DATA_H

#include "data/data.h"

enum { TITLE_COLUMNS = 32, TITLE_ROWS = 29 };       /* a whole screen of tiles */
enum { FLYER_SPRITES = 9, FLYER_FRAMES = 10, SKY_FIGURES = 3, SKY_FIGURE_SPRITES = 4, SKY_BANDS = 16, PANEL_SPRITES = 9,
       PANEL_FRAMES = 4 };
enum { FADE_STEPS = 32, FADE_COLOURS = 3, RAMP_LINES = 8 };

/* where a sprite lies in its figure, in dots, and whether it is turned over */
typedef struct TitlePiece { u8 down, right, flip_x, flip_y; } TitlePiece;
typedef struct SkyPiece { TitlePiece at; u8 tile; } SkyPiece;

typedef struct TitleTables {
    /* the intro */
    u8 screens[2][TITLE_ROWS][TITLE_COLUMNS];       /* tile numbers of the logo and of the presenter's name (IntroScreen) */
    u16le text_colours[14];                         /* the text's palette, from its colour 1 on */
    u16le flyer_colours[8];                         /* the flyers' palette, from its colour 8 on */
    TitlePiece flyer_shapes[FLYER_FRAMES][FLYER_SPRITES];

    /* the text's colours 4, 5 and 6 while it fades */
    u16le fade[FADE_COLOURS][FADE_STEPS];           /* from black to full */
    u16le ramp[FADE_COLOURS][RAMP_LINES];           /* line by line from dark to full, where the prologue comes up; it goes
                                                       the same way backwards where it leaves */
    /* the scenery */
    u8 block_steps[64];                             /* what the numbers of a block of the packed picture are multiplied by */
    u8 colour_distances[8][3];                      /* how far a colour may be from its place in the cube, the nearest first */

    /* the sky */
    u8 picture[TITLE_ROWS][TITLE_COLUMNS];          /* tile numbers of the picture that comes out of the dark */
    u16le picture_colours[15];                      /* these from colour 1 on, as the two for the sprites */
    u16le star_colours[15];
    u16le panel_sprite_colours[15];
    u16le panel_colours[3];
    u16le band_colours[SKY_BANDS];                  /* the sky's bands from top to bottom; the last holds to the screen's end */
    u8 band_lines[SKY_BANDS];
    SkyPiece figures[SKY_FIGURES][SKY_FIGURE_SPRITES];
    struct { u8 down, right; } panel_places[PANEL_SPRITES];
    u8 panel_frame_tiles[PANEL_FRAMES];             /* the first of nine tiles in a row */
} TitleTables;

static inline const TitleTables *title_tables(void) { return (const TitleTables *)data_at(SET_TITLE_TABLES, 0); }

#endif
