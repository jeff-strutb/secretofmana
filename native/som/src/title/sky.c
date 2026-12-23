/* The sky with blinking stars, and the picture on layer 1 that comes out of the dark in front of it. */
#include "title/sky.h"

#include "video/video.h"

enum { STAR_KIND = 0x0B, STARS = 16, SKY_TOP = 56, FULL_BRIGHT = 15, IN_FRONT = 0x2000 };

static KEEP_HERE TitleSprite *stars[STARS];
static KEEP_HERE TitleSprite *hidden;     /* the star that is not seen in this frame, or NULL */

/*
 * @routine E0:93F4 TitleSkyLoadSprites
 * WHAT IT DOES: Loads the tiles and colours of the sky's sprites.
 */
static void TitleSkyLoadSprites(void)
{
    enum { TILES = 46, SPRITE_PALETTES = 8 };
    int palette = TitlePaletteTake(SPRITE_PALETTES);

    video_tiles(TILES_SPRITES, 0, data_at(SET_TITLE_SKY_TILES, 0), TILES);
    TitlePaletteLoad(palette, 1, COUNT(title_tables()->star_colours), title_tables()->star_colours);
    TitlePaletteSend(palette);
}

/*
 * @routine E0:945D TitleSkyStars
 * WHAT IT DOES: Strews the sky's sixteen stars over it.
 * HOW: Chance gives each its place, any column and one of 104 lines from line 56 on, and one of four tiles.
 */
static void TitleSkyStars(void)
{
    enum { PLACES = 104, FIRST_TILE = 28, TILES = 4 };

    for (int i = STARS - 1; i >= 0; i--) {
        TitleSprite *star = TitleSpriteTake(STAR_KIND);

        star->x = (s16)TitleRandomBelow(256);
        star->y = (s16)(TitleRandomBelow(PLACES) + SKY_TOP);
        star->tile = (u16)(TitleRandomBelow(TILES) + FIRST_TILE);
        star->palette = 0;
        TitleSpriteDraw(star);
        stars[i] = star;
    }
}

/*
 * @routine E0:9373 TitleSkyFigure
 * WHAT IT DOES: Puts one of three figures of four sprites at the right side of the sky; chance chooses it.
 */
static void TitleSkyFigure(void)
{
    const SkyPiece *figure = title_tables()->figures[TitleRandomBelow(SKY_FIGURES)];

    for (int i = 0; i < SKY_FIGURE_SPRITES; i++) {
        TitleSprite *s = TitleSpriteTake(STAR_KIND);

        s->x = figure[i].at.right;
        s->y = (s16)(figure[i].at.down + SKY_TOP);
        s->flip_x = figure[i].at.flip_x;
        s->flip_y = figure[i].at.flip_y;
        s->tile = figure[i].tile;
        s->palette = 0;
        TitleSpriteDraw(s);
    }
}

/*
 * @routine E0:94BF TitleSkyBackdrop
 * WHAT IT DOES: Colours the sky in sixteen bands from top to bottom; the last goes on to the end of the screen.
 */
static void TitleSkyBackdrop(void)
{
    int line = 0;

    for (int band = 0; band < SKY_BANDS; band++) {
        int end = band + 1 < SKY_BANDS ? line + title_tables()->band_lines[band] : LINES;

        for (; line < end; line++)
            video_line_colour(line, 0, title_tables()->band_colours[band]);
    }
}

/*
 * @routine E0:95E8 TitleSkyBlink
 * WHAT IT DOES: One frame of the sky: the star that was hidden the last time comes back, and one in sixteen times another
 * is hidden for a frame. Now and then a star falls.
 */
static void TitleSkyBlink(TitleThread *t)
{
    int number;

    if (hidden != NULL) {
        hidden->hidden = false;
        TitleSpriteDraw(hidden);
        hidden = NULL;
    }
    number = TitleRandomBelow(256);
    if (number < STARS) {
        hidden = stars[number];
        hidden->hidden = true;
        TitleSpriteDraw(hidden);
    } else if (number == STARS && TitleRandomBelow(8) == 0) {
        TitleThreadStart(t, &title_faller_plan);
    }
}

/*
 * @routine E0:934F TitleSkyThread
 * @routine E0:9558 TitleSkyBuild
 * @routine E0:95C0 TitleSkyFadeIn
 * WHAT IT DOES: The thread of the sky: builds it, starts the threads of the panel and the picture, fades it in, a step every
 * four frames, and then keeps it blinking.
 */
static Progress TitleSkyThread(TitleThread *t)
{
    enum { BEGIN, PANEL_FIRST, FADE_IN, BLINK };

    for (;;) {
        switch (step_at(&t->step)) {
        case BEGIN:
            TitleSpriteInit(STAR_KIND);
            hidden = NULL;
            TitleSkyBackdrop();
            TitleSkyLoadSprites();
            TitleSkyStars();
            TitleSkyFigure();
            TitleThreadStart(t, &title_panel_plan);
            step_to(&t->step, PANEL_FIRST);
            break;
        case PANEL_FIRST:
            if (TitleThreadWait(t, 1) == WAITING)
                return WAITING;
            TitleThreadStart(t, &title_picture_plan);
            picture.mode = 1;
            picture.text_in_front = true;
            picture.main = SHOW_1 | SHOW_3 | SHOW_SPRITES;
            picture.sub = 0;
            step_to(&t->step, FADE_IN);
            break;
        case FADE_IN:
            if (TitleThreadWait(t, 4) == WAITING)
                return WAITING;
            if (picture.brightness < FULL_BRIGHT)
                picture.brightness++;
            if (picture.brightness == FULL_BRIGHT)
                step_to(&t->step, BLINK);
            break;
        case BLINK:
            if (TitleThreadWait(t, 1) == WAITING)
                return WAITING;
            TitleSkyBlink(t);
            break;
        }
    }
}
const TitlePlan title_sky_plan = { TitleSkyThread, NULL, 0x80 };

/* Takes light away from layer 1, 0 to 31. */
static void darken_picture(int dark)
{
    picture.fixed_colour = (u16)(dark | dark << 5 | dark << 10);
}

/*
 * @routine E0:CA65 TitlePictureDraw
 * WHAT IT DOES: Loads the picture's tiles and colours and lays its map on layer 1.
 */
static void TitlePictureDraw(void)
{
    enum { TILES = 17 };
    u16 words[TITLE_ROWS][TITLE_COLUMNS];
    int palette = TitlePaletteTake(0);

    video_tiles(TILES_TITLE_1, 0, data_at(SET_TITLE_PICTURE_TILES, 0), TILES);
    TitlePaletteLoad(palette, 1, COUNT(title_tables()->picture_colours), title_tables()->picture_colours);
    TitlePaletteSend(palette);

    for (int row = 0; row < TITLE_ROWS; row++)
        for (int column = 0; column < TITLE_COLUMNS; column++)
            words[row][column] = (u16)(title_tables()->picture[row][column] | palette << 10 | IN_FRONT);
    picture.scroll[0].x = 0;
    picture.scroll[0].y = 0;
    video_map_fill(MAP_TITLE_1, 0);
    video_map(MAP_TITLE_1, 0, 0, TITLE_COLUMNS, TITLE_ROWS, words[0]);
}

/*
 * @routine E0:CAF8 TitlePictureStart
 * WHAT IT DOES: Draws the picture and makes it black: all light is taken away from layer 1.
 */
static void TitlePictureStart(void)
{
    TitlePictureDraw();
    picture.clip = NOWHERE;
    picture.prevent = NOWHERE;
    picture.add_sub_screen = false;
    picture.subtract = true;
    picture.half = false;
    picture.sum_layers = SHOW_1;
    darken_picture(31);
}

/*
 * @routine E0:CA41 TitlePictureThread
 * @routine E0:CB2B TitlePictureLighten
 * WHAT IT DOES: The thread that puts up the picture and after six seconds lets it come out of the dark, a step every four
 * frames. Then it stands.
 */
static Progress TitlePictureThread(TitleThread *t)
{
    enum { BEGIN, DARK, LIGHTEN };
    static KEEP_HERE int dark;

    for (;;) {
        switch (step_at(&t->step)) {
        case BEGIN:
            TitlePictureStart();
            dark = 31;
            step_to(&t->step, DARK);
            break;
        case DARK:
            if (TitleThreadWait(t, 360) == WAITING)
                return WAITING;
            darken_picture(--dark);
            step_to(&t->step, LIGHTEN);
            break;
        case LIGHTEN:
            if (TitleThreadWait(t, 4) == WAITING)
                return WAITING;
            if (dark != 0)
                darken_picture(--dark);
            break;
        }
    }
}
const TitlePlan title_picture_plan = { TitlePictureThread, NULL, 0x80 };
