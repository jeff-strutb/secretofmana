/* The game's logo, which slides in over the picture and out again. */
#include "engine/game_logo.h"

#include "engine/map_parts.h"
#include "engine/ring_scroll.h"
#include "engine/screen_fades.h"
#include "video/video.h"

enum { LOGO_COLUMNS = 24, LOGO_ROWS = 12, COLUMN_DOTS = 8, ROUND_COLUMNS = 32 };

/* The word of the tile map for a tile of the logo. */
static u16 logo_word(int row, int column, u16 turn)
{
    enum { TILES_FROM = 288, NO_TILE = 0x80, EMPTY = 0, IN_FRONT = 0x2000, COLOURS_AT = 10, TURNED_AT = 14 };
    u8 tile = data.logo_tiles[row * LOGO_COLUMNS + column];
    u8 looks = data.logo_looks[row * LOGO_COLUMNS / 2 + column / 2];
    u8 look = column % 2 != 0 ? looks >> 4 : looks & 0x0F;

    return (u16)((TILES_FROM + (tile & NO_TILE ? EMPTY : tile)) | (look & 3) << COLOURS_AT | IN_FRONT | ((look >> 2) ^ turn) << TURNED_AT);
}

/* How many columns the logo has gone since it began to come. */
static int columns_gone(void)
{
    int at = g.text_scroll_x / COLUMN_DOTS;
    int once_round = g.logo_stage == LOGO_GOES || g.logo_stage == LOGO_GOES_BACK ? ROUND_COLUMNS : 0;

    return once_round + (g.logo_stage >= LOGO_COMES_BACK ? (ROUND_COLUMNS - at) % ROUND_COLUMNS : at);
}

/* A wider view has a longer way from edge to edge, and the logo is that much quicker, without another step. In the middle it is where the
   original has it. */
static int further_on(int gone, int middle)
{
    enum { TO_EDGE = 30 };

    return view.x * (gone - middle) / (gone < middle ? middle - 2 : TO_EDGE);
}

/* The logo stands whole in its map, from the first column on, and the map is moved: its first column comes in at the right edge, or when it
   comes back turned over, its last one at the left. */
static void place_logo(bool back)
{
    enum { MIDDLE = LOGO_COLUMNS, MIDDLE_BACK = 28 };
    int gone = columns_gone();

    if (back)
        video_logo_scroll((LOGO_COLUMNS - gone) * COLUMN_DOTS - further_on(gone, MIDDLE_BACK));
    else
        video_logo_scroll((gone - (ROUND_COLUMNS - 1)) * COLUMN_DOTS + further_on(gone, MIDDLE));
}

/*
 * @routine C0:A4EE ScreenLogoColumn
 * WHAT IT DOES: Shows the logo as far as it has come.
 * HOW: The original draws the column that comes to the edge and empties it again when the logo goes; here the logo is in its map as a whole,
 * so that a wider view shows all of it. While it comes the layer also moves up and down a little, by a number that falls to 0 in the first
 * half of the way and grows again in the second. The logo coming back is turned over. Its first column is seen only then.
 */
static void show_logo(void)
{
    enum { FIRST_ROW = 8 };
    bool comes = g.logo_stage == LOGO_COMES || g.logo_stage == LOGO_COMES_BACK;
    bool back = g.logo_stage >= LOGO_COMES_BACK;

    if (comes) {
        int way = g.text_scroll_x < 128 ? g.text_scroll_x : 255 - g.text_scroll_x;
        g.text_scroll_y = (u16)((127 - way) / 8);
    }
    for (int column = 0; column < LOGO_COLUMNS; column++) {
        u16 words[LOGO_ROWS] = { 0 };

        for (int row = 0; row < LOGO_ROWS && (back || column > 0); row++)
            words[row] = logo_word(row, column, back ? 1 : 0);
        video_map(MAP_LOGO, back ? LOGO_COLUMNS - 1 - column : column, FIRST_ROW, 1, LOGO_ROWS, words);
    }
    place_logo(back);
}

/* The logo is out: the first row's colours are put back and the scrolling is cleared. The layer shows the text again a frame later. */
static void end_logo(void)
{
    enum { ROW = 16, FIGURES = 2 };

    g.logo_stage = LOGO_OFF;
    for (int i = 1; i < ROW; i++)
        g.screen_palettes[i] = g.map_colours[i] = 0;
    for (int i = 0; i < 2; i++)
        g.screen_palettes[FIGURES + i] = g.map_colours[FIGURES + i] = data.recharge_colours[i];
    g.text_scroll_x = 0;
    g.text_scroll_y = 0;
    g.blank_wanted = WANT_BLANK;
}

/*
 * @routine C0:A462 ScreenLogoStep
 * WHAT IT DOES: Moves the logo on by one frame.
 * HOW: The layer is scrolled 8 dots a frame, and a column of the logo is drawn or emptied at each step. The first way round the scroll counts
 * up: when the logo is in full, the scene that follows it comes; when it is out, a frame passes and the layer is the text's again. The
 * second way round it counts down, and when the logo is in full the screen begins to fade out.
 */
Progress ScreenLogoStep(void)
{
    enum { ROUND = 256, IN_FULL = LOGO_COLUMNS * COLUMN_DOTS };
    enum { STEP, SCENE, OUT };
    static KEEP Step step;

    if (step_at(&step) == SCENE) {
        if (MapScrollAtOpening() == WAITING)
            return WAITING;
        return step_end(&step);
    }
    if (step_at(&step) == OUT) {
        video_logo(false);
        return step_end(&step);
    }
    if (g.logo_stage == LOGO_OFF)
        return DONE;

    if (g.logo_stage >= LOGO_COMES_BACK) {
        g.text_scroll_x = (u16)((g.text_scroll_x + ROUND - COLUMN_DOTS) % ROUND);
        if (g.text_scroll_x == 0) {
            if (g.logo_stage == LOGO_GOES_BACK) {
                g.logo_stage = LOGO_OFF;
                return DONE;
            }
            g.logo_stage = LOGO_GOES_BACK;
            g.leave_state = LEAVING_FOR_FLIGHT;
            g.leave_way = LEAVE_BY_FADE;
            g.arrive_facing = ARRIVE_AS_BEFORE;
            ScreenFadeOut();
        }
        show_logo();
        return DONE;
    }

    g.text_scroll_x = (u16)((g.text_scroll_x + COLUMN_DOTS) % ROUND);
    if (g.text_scroll_x == IN_FULL && g.logo_stage == LOGO_GOES) {
        end_logo();
        step_to(&step, OUT);
        return WAITING;
    }
    if (g.text_scroll_x == 0)
        g.logo_stage = LOGO_GOES;
    show_logo();
    if (g.text_scroll_x != IN_FULL)
        return DONE;
    step_to(&step, SCENE);
    if (MapScrollAtOpening() == WAITING)
        return WAITING;
    return step_end(&step);
}
