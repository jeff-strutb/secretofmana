/*
 * video.h: the picture, on the engine. The game says what is to be seen; every call takes hold at once, and
 * nothing of it is kept in the console's form.
 *
 * Lines are counted from 0 at the top of the picture. As the game's numbers mean it, a layer whose scroll down is 0 shows
 * row 1 of its map on line 0, and a sprite's upper edge stands on the line of its y. A sprite at y -16 to -1 (or 240 to
 * 255, which is the same) shows its lower lines.
 *
 * Lines and columns are always those of the original's screen. A larger view (view.h) also shows what lies before its first and behind
 * its last ones; that is added here and nowhere else.
 */
#ifndef SOM_VIDEO_H
#define SOM_VIDEO_H

#include "system/types.h"
#include "video/view.h"

/* ---- the kinds of screen: which sets of tiles and which tile maps the layers show ---- */
typedef enum Screen {
    SCREEN_MAP,                 /* two layers of 16 colours, the text in front */
    SCREEN_TURNED_MAP,          /* a boss's map: the turned ground, and from line picture.ground_ends on the text's layer and the sprites alone */
    SCREEN_MENU,                /* the big menus: text of double width */
    SCREEN_FLIGHT,              /* the turned ground below, the sky's two layers above */
    SCREEN_WORLD,               /* the flat map: a layer of 256 colours */
    SCREEN_GLOBE,               /* the globe: the turned layer alone */
    SCREEN_TITLE,               /* the opening's: title/ sets the parts by itself */
    SCREENS
} Screen;
/* Changes to a screen: its sets of tiles, its maps, its kind of layers (picture.mode, text_in_front) and the sizes of its
   sprites. All scrolls become 0, and what goes line by line is cleared; the rest of `picture`, the tiles, the maps and the
   colours stay as they are. For the turned map picture.ground_ends is 196 again. The globe, and the creature's show before the opening, are both SCREEN_GLOBE. */
void video_screen(Screen s);

bool video_shows_map(void);     /* it is SCREEN_MAP */

typedef enum TileSet {
    TILES_MAP, TILES_TEXT, TILES_SPRITES, TILES_EFFECT, TILES_MENU, TILES_MENU_BACK, TILES_MENU_SPRITES,
    TILES_FLIGHT, TILES_GROUND, TILES_WORLD,
    TILES_TITLE_1, TILES_TITLE_2, TILES_TITLE_3, TILES_TITLE_GROUND, TILES_STATUS, TILE_SETS
} TileSet;
typedef enum TileMap {
    MAP_LAYER_1, MAP_LAYER_2, MAP_TEXT, MAP_LOGO, MAP_MENU, MAP_MENU_BACK, MAP_FLIGHT_1, MAP_FLIGHT_2, MAP_GROUND, MAP_WORLD,
    MAP_TITLE_1, MAP_TITLE_2, MAP_TITLE_3, MAP_TITLE_GROUND,
    MAP_WIDE_1, MAP_WIDE_2, TILE_MAPS
} TileMap;

/* How large they are. Colours of a tile: TILES_TEXT and TILES_MENU 4, TILES_WORLD and TILES_TITLE_1 256, the others 16;
   the sky of the opening (picture.mode 1) has 16 in TILES_TITLE_1 and 4 in TILES_TITLE_3. The two sets of the ground
   are dots, a byte each.
   Tiles: TILES_MAP 896, TILES_TEXT 512, TILES_SPRITES 512, and as many each for the sprites of the menus
   (TILES_MENU_SPRITES) and of the spell effects (TILES_EFFECT), TILES_MENU 1024, TILES_MENU_BACK 32, TILES_FLIGHT 128,
   TILES_WORLD 1024, the grounds 256, those of the title 512 each. TILES_STATUS is for video_status alone.
   Maps, in tiles: 64 by 32 for MAP_LAYER_1, MAP_LAYER_2 and MAP_TITLE_3; 128 by 64 for MAP_FLIGHT_1 and MAP_FLIGHT_2; 128 by 128 for the
   two grounds; 104 by 92 for MAP_WIDE_1 and MAP_WIDE_2; 32 by 32 for the others. MAP_LOGO takes the place of MAP_TEXT while
   video_logo(true) holds.
   Nothing is read back: who needs a tile, a map or a colour again keeps it. */
void video_logo(bool shown);
/* The logo's map does not come round: this column of dots of it, which may lie before its first, is at the screen's left edge. */
void video_logo_scroll(int across);
/* What the text's map has beside the 32 columns of the screen, in rows from `y` on: two words in turn for each row. It is empty again
   when the map is filled. */
void video_text_sides(int y, int rows, const u16 (*pairs)[2]);

/* tiles in the form the game's data has them */
void video_tiles(TileSet set, int first, const void *tiles, int count);
/* part of a tile: `rows` pairs of bytes from the pair `row` on (a tile of 16 colours has 16 pairs) */
void video_tile_rows(TileSet set, int tile, int row, const void *pairs, int rows);
/* one byte a dot: for the turned grounds, and for the sets of 256 colours */
void video_ground_tiles(TileSet set, int first, const void *dots, int count);

/* tile words, w across and h down */
void video_map(TileMap map, int x, int y, int w, int h, const u16 *words);
void video_map_fill(TileMap map, u16 word);
/* tile numbers alone, a byte each: the ground's map, or the text's, whose other half stays as it is */
void video_map_tiles(TileMap map, int x, int y, int w, int h, const u8 *tiles);
/* the other half alone, the same for all: palette, priority and turning over (the upper byte of a tile word) */
void video_map_look(TileMap map, int x, int y, int w, int h, u8 look);

/* A place on the screen that comes out of the game's data. The converter has made it from the original's form, so it
   says which tile set or tile map it means. For a map, `at` is y * width + x; for tiles, the number of the tile. */
typedef struct ScreenPlace { u8 is_map, which; u16le at; } ScreenPlace;
void video_send(ScreenPlace to, const void *what, int count);      /* count tiles, or count tile words along the row */

/* colours, 15 bits each: 0 to 127 the layers', 128 to 255 the sprites' */
void video_colours(int first, int count, const u16 *colours);
/* The colour of the shadows, the sprites whose tile is one of the first picture.shadow_tiles. The original gives them the first colour of
   the boy's palette, so that they change with him when he is poisoned or gets his strength back. */
void video_shadow_colour(u16 colour);

/* Pictures of our own for the status line of a "New Game +" (plus/status_line.h): dots that are numbers of colours, which are apart from
   all others and are not moved with them. Colour 0 is see-through. */
enum { STATUS_PICTURES = 3, STATUS_ACROSS = 80, STATUS_DOWN = 24, STATUS_COLOURS = 16 };
void video_status(int picture_number, const u8 dots[STATUS_DOWN][STATUS_ACROSS]);
void video_status_colours(const u16 colours[STATUS_COLOURS]);

/* ---- the sprites ---- */
enum {
    SPRITE_COMMON,              /* its tile is one of TILES_SPRITES */
    SPRITE_GREY,                /* the same, without colour */
    SPRITE_EFFECT,              /* a spell effect's: one of TILES_EFFECT */
    SPRITE_STATUS               /* a picture of video_status, whose number is all of its look; it is in front of everything */
};
typedef struct Sprite {
    s16 x;
    s16 y;                      /* SPRITE_OFF: not shown */
    u16 look;                   /* tile in bits 0 to 8, palette 9 to 11, priority 12 and 13, turned over across 14, down 15 */
    bool large;
    u8 from;                    /* SPRITE_COMMON and so on */
} Sprite;
enum { SPRITES = 128, SPRITE_OFF = 0x7FE0 };
void video_sprites(const Sprite sprites[SPRITES]);

/* A sprite's line that was kept as a byte: the last ones reach in over the upper edge of the screen. */
static inline s16 sprite_line(u8 line) { return line > SCREEN_DOWN ? (s16)(line - 256) : line; }

/* ---- the settings of the picture ---- */
enum { SHOW_1 = 1, SHOW_2 = 2, SHOW_3 = 4, SHOW_4 = 8, SHOW_SPRITES = 16, SHOW_BACK = 32 };
typedef enum Where { NOWHERE, OUTSIDE, INSIDE, EVERYWHERE } Where;

/* What the game's data says of the colour sums in one byte: bit 7 takes away, bit 6 halves, the others SHOW_ bits. Sets
   picture.subtract, half and sum_layers. */
void video_sums(u8 sums);
/* No windows, the sums made with the sub screen and nowhere clipped or prevented; the fixed colour stays as it is. */
void video_plain(void);

typedef struct WindowUse { bool first, first_outside, second, second_outside; u8 join; } WindowUse; /* join: 0 or, 1 and, 2 xor, 3 xnor */

typedef struct Picture {
    u8 mode;                    /* the console's number of the kind of layers: 0 to 7 */
    bool text_in_front;
    bool dark;                  /* nothing shown */
    bool direct_colours;        /* the dots of a layer of 256 colours, and of the ground, are colours themselves: from the top bit
                                   down two bits of blue, three of green, three of red; 0 shows what lies behind. The flat map and
                                   the globe have it, the flight's ground and Flammie's picture have not */
    u8 brightness;              /* 0 to 15 */
    u8 main, sub;               /* SHOW_ bits */
    struct { s16 x, y; } scroll[4];
    u8 mosaic, mosaic_layers;   /* size 1 to 16; SHOW_ bits */
    u8 small_sprite, large_sprite;      /* tiles across: 1, 2, 4 or 8 */
    struct { u8 left, right; } window[2];
    WindowUse window_use[6];    /* layers 1 to 4, sprites, colour sums */
    u8 window_main, window_sub; /* SHOW_ bits: which are cut out of the main and the sub screen in the window */
    bool subtract, half, add_sub_screen;
    u8 sum_layers;              /* SHOW_ bits */
    u8 clip, prevent;           /* Where: main screen black; no colour sums */
    u16 fixed_colour;
    struct { s16 a, b, c, d, centre_x, centre_y, x, y; u8 outside; bool flip_x, flip_y; } ground;
                                /* outside its map the ground 0 begins again, 1 is not there, 2 is all of its tile 0 */
    u8 shadow_tiles;            /* 0 on every screen but a map's */
    u8 ground_ends;             /* SCREEN_TURNED_MAP: the first line below the ground */
    struct { bool on; s16 from_x, from_y, at_x, at_y; } wide[2];
                                /* for the first two layers of a map in a larger view: MAP_WIDE_1 or MAP_WIDE_2 is shown in place of the
                                   layer's own map; where the layer's scroll is `from`, the dot `at` of it is at the screen's corner */
    struct { s32 open, up; } painting;  /* the title's (video/painting.h), in 256ths of a dot: how high the band is that shows it, 0 for not at
                                   all; and how far it stands above its last place */
    bool second_alone;          /* the second layer of a map holds one picture, which in a larger view does not come round */
} Picture;
extern Picture picture;

/* ---- what changes from line to line ---- */
enum { LINES = 224 };
typedef enum LineEffect {
    LINE_SCROLL_X_1, LINE_SCROLL_X_2, LINE_SCROLL_X_3, LINE_SCROLL_Y_1, LINE_SCROLL_Y_2, LINE_SCROLL_Y_3,
    LINE_SCROLL_Y_2_PART,       /* 256ths of a dot, added to LINE_SCROLL_Y_2 */
    LINE_MODE, LINE_TEXT_IN_FRONT, LINE_MAIN, LINE_SUB, LINE_BRIGHTNESS, LINE_FIXED_COLOUR,
    LINE_WINDOW_1_LEFT, LINE_WINDOW_1_RIGHT, LINE_WINDOW_2_LEFT, LINE_WINDOW_2_RIGHT,
    LINE_GROUND_A, LINE_GROUND_B, LINE_GROUND_C, LINE_GROUND_D, LINE_GROUND_X, LINE_GROUND_Y, LINE_GROUND_CENTRE_X, LINE_GROUND_CENTRE_Y,
    LINE_SUM_LAYERS, LINE_MOSAIC, LINE_EFFECTS
} LineEffect;
/* From line `first` on, `count` lines, a value each, and below them the last one goes on; above the first line that has a value what
   `picture` holds. The lines can begin VIEW_Y_MOST before the screen and end as many behind it. It stays from picture to picture until
   cleared or set again. LINE_MOSAIC is the size for picture.mosaic_layers.
   A window from column 0, or up to column 255, goes on to the edge of a larger view. */
void video_lines(LineEffect e, int first, int count, const s32 *values);
void video_lines_same(LineEffect e, int first, int count, s32 value);
void video_lines_clear(LineEffect e);
void video_lines_clear_all(void);
/* A colour of the palette becomes another one from a line on, down to the next line that says something of it. */
void video_line_colour(int line, int colour, u16 value);
void video_line_colours_clear(void);

void video_open(void);          /* once, when the program starts: makes the sets and maps, and video_init() */
void video_init(void);          /* all of it empty and dark */
void video_show_all(void);      /* the engine gets all tiles, maps and colours again: another game's state has been put in place */

/* A network game puts states in place and runs steps that are never seen: with video_quiet() the engine is told nothing of it, until
   video_show_new() tells what is other than what it has. */
void video_quiet(bool on);
void video_show_new(void);
void video_draw(void);          /* hands the whole of it to the engine: from the game's draw */

#endif
