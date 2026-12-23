/* The panel in front of the sky: a picture on layer 3 with a moving part made of nine sprites. */
#include "title/sky.h"

#include "video/video.h"

static KEEP_HERE struct {
    TitleSprite *sprites[PANEL_SPRITES];
    int frame;                  /* 0 to 3 */
    int delay;                  /* frames until the next one */
} panel;

/*
 * @routine E0:BA7F TitlePanelDraw
 * WHAT IT DOES: Puts the panel's picture on layer 3, 56 lines down.
 * HOW: Its 14 rows have 32 tiles each: 16 that go on from row to row, and beside them the 16 that lie 256 tiles further on.
 */
static void TitlePanelDraw(void)
{
    enum { TILES = 512, ROWS = 14, HALF = 16, HALF_TILES = 256, IN_FRONT = 0x2000, EMPTY = 0x210F };
    u16 words[ROWS][2 * HALF];
    int palette = TitlePaletteTake(0);

    video_tiles(TILES_TITLE_3, 0, data_at(SET_TITLE_PANEL_TILES, 0), TILES);
    TitlePaletteLoad(palette, 1, COUNT(title_tables()->panel_colours), title_tables()->panel_colours);
    TitlePaletteSend(palette);

    for (int row = 0; row < ROWS; row++) {
        for (int i = 0; i < HALF; i++) {
            words[row][i] = (u16)((row * HALF + i) | palette << 10 | IN_FRONT);
            words[row][HALF + i] = words[row][i] + HALF_TILES;
        }
    }
    video_map_fill(MAP_TITLE_3, EMPTY);
    video_map(MAP_TITLE_3, 0, 0, 2 * HALF, ROWS, words[0]);
    picture.scroll[2].x = 0;
    picture.scroll[2].y = -56;
}

/*
 * @routine E0:B97A TitlePanelInit
 * WHAT IT DOES: Draws the panel and makes its nine sprites.
 * HOW: A slip of the original, kept: only the first sprite is asked for with the kind meant for all. The others get a kind
 * whose priority is 0, so they lie further back than the first.
 */
static void TitlePanelInit(void)
{
    enum { SPRITE_PALETTES = 8, KIND = 9, WRONG_KIND = 0, TOP = 134, LEFT = 96 };
    int palette;

    TitlePanelDraw();
    palette = TitlePaletteTake(SPRITE_PALETTES);
    TitlePaletteLoad(palette, 1, COUNT(title_tables()->panel_sprite_colours), title_tables()->panel_sprite_colours);
    TitlePaletteSend(palette);

    for (int i = 0; i < PANEL_SPRITES; i++) {
        TitleSprite *s = TitleSpriteTake(i == 0 ? KIND : WRONG_KIND);

        s->palette = (u8)(palette - SPRITE_PALETTES);
        s->y = title_tables()->panel_places[i].down + TOP;
        s->x = title_tables()->panel_places[i].right + LEFT;
        panel.sprites[i] = s;
    }
    panel.frame = 0;
    panel.delay = 0;
}

/*
 * @routine E0:BA21 TitlePanelStep
 * WHAT IT DOES: Shows the next of the four frames of the panel's sprites.
 * HOW: After the last frame it starts again and lets chance choose how fast the next round goes: 8 frames a step in one of
 * four cases, else 16. The first round has no waits, so it is over in the frame it begins in.
 */
static void TitlePanelStep(void)
{
    enum { CHANCES = 4, FAST = 8, SLOW = 16 };

    if (++panel.frame >= PANEL_FRAMES) {
        panel.delay = TitleRandomBelow(CHANCES) == 0 ? FAST : SLOW;
        panel.frame = 0;
    }
    for (int i = 0; i < PANEL_SPRITES; i++) {
        panel.sprites[i]->tile = (u16)(title_tables()->panel_frame_tiles[panel.frame] + i);
        TitleSpriteDraw(panel.sprites[i]);
    }
}

/*
 * @routine E0:B949 TitlePanelThread
 * @routine E0:BA01 TitlePanelRun
 * WHAT IT DOES: The thread of the panel: draws it and then keeps its nine sprites moving.
 */
static Progress TitlePanelThread(TitleThread *t)
{
    enum { BEGIN, MOVE, REST };

    for (;;) {
        switch (step_at(&t->step)) {
        case BEGIN:
            TitlePanelInit();
            step_to(&t->step, MOVE);
            break;
        case MOVE:
            TitlePanelStep();
            step_to(&t->step, REST);
            break;
        case REST:
            if (TitleThreadWait(t, panel.delay) == WAITING)
                return WAITING;
            step_to(&t->step, MOVE);
            break;
        }
    }
}
const TitlePlan title_panel_plan = { TitlePanelThread, NULL, 0x70 };
