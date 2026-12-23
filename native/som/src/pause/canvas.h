/*
 * canvas.h: windows, letters and heroes like the game's own, drawn on a sheet that lies over its picture dot for dot: the pause menu's and the
 * notices'.
 *
 * A window is the one that talk on a map opens: the frame, the pattern and the main colour the players have chosen, and the game shows
 * through the pattern. The letters are half as wide as a talk's, as on the game's menu screens, with the black edge they have on a map.
 * So the sheet has two columns for each dot; places are in dots of the original's screen, 256 by 224.
 */
#ifndef SOM_PAUSE_CANVAS_H
#define SOM_PAUSE_CANVAS_H

#include "nshvc/nshvc.h"
#include "system/types.h"
#include "video/view.h"

typedef struct Area { int x, y, w, h; } Area;

typedef struct Canvas {
    u32 dot[SCREEN_DOWN][SCREEN_ACROSS * 2];    /* 0xAARRGGBB, 0 where the game is seen */
} Canvas;

enum { WINDOW_CELL = 8 };                       /* the frame is so wide, on each side */

/* The colours the menus of the game have for their letters; the blue one is ours, for the names of lists. */
typedef enum Ink { INK_WHITE, INK_GREY, INK_YELLOW, INK_BLUE } Ink;

void canvas_clear(Canvas *c);
/* A window with its frame; its sides are whole cells, two rows at least. Lit: the frame has the colours of a menu's choice.
   Full: the main colour has no gaps. */
void canvas_window(Canvas *c, Area window, bool lit, bool full);
/* A page of the pause menu: one full window, in it a heading and a line below. The heading has no frame, as only what can be chosen has one. */
enum { PAGE_HEAD = 24 };                        /* it takes so much of the window, below the frame */
void canvas_page(Canvas *c, Area window, const char *heading);
u32 canvas_colour(u16 colour);                  /* one of the game's, 15 bits, as a canvas has it */
u32 canvas_grey(u32 colour);                    /* without its colour */
u16 canvas_main_colour(void);                   /* the windows', as the players have chosen it */
void canvas_dot(Canvas *c, int x, int y, u32 colour);
/* Letters in a line 16 dots high; those that would pass `right` are left out. */
void canvas_text(Canvas *c, const char *s, int x, int y, int right, Ink ink);
void canvas_text_centred(Canvas *c, const char *s, Area line, Ink ink);
int text_width(const char *s);                  /* in dots */
/* A hero as the game's menu screens show one: 16 by 32 dots, the third 32 by 32. */
void canvas_hero(Canvas *c, int hero, int x, int y);
/* A sprite's tile, with its colours from 1 on; `flips` as in Sprite.look. */
void canvas_sprite_tile(Canvas *c, int x, int y, const u8 tile[32], u16 flips, const u16le *colours);
/* A picture of the ring menu, a number of data.ring_icons, 16 by 16 dots; and a hero's face from the line with the points. */
void canvas_icon(Canvas *c, int number, int x, int y, bool grey);
void canvas_face(Canvas *c, const u8 *tiles, const u16 colours[15], int x, int y, bool grey);
/* The four corners the game puts round what is pointed at. */
void canvas_corners(Canvas *c, Area round);

/* The canvas as an image, and that over the game's picture. Each dot is repeated in it as often as the window asks for, and there is an
   image for each such number, since the engine keeps an image for good. */
enum { SHEET_SCALES = 8 };
typedef struct Sheet {
    nshvc_image images[SHEET_SCALES];
    int scale;                  /* of the one that is shown; 0: none yet */
} Sheet;
bool sheet_fits(const Sheet *s);                /* it is as fine as the window asks for */
void sheet_take(Sheet *s, const Canvas *c);
void sheet_lay(const Sheet *s, u32 overlay);
void sheet_lift(u32 overlay);
/* The upper left part of a canvas likewise, `w` by `h` dots, the same for all of a patch's pictures; it is laid with its corner at a place
   of the screen. */
typedef struct Patch {
    nshvc_image images[SHEET_SCALES];
    int scale, w, h;
} Patch;
bool patch_fits(const Patch *p);
void patch_take(Patch *p, const Canvas *c, int w, int h);
void patch_lay(const Patch *p, u32 overlay, int x, int y);
/* A place in the window as one of the original's screen, and the other way round; false: there is no window yet. */
void place_on_screen(float x, float y, int *screen_x, int *screen_y);
bool place_in_window(float screen_x, float screen_y, float *x, float *y);

#endif
