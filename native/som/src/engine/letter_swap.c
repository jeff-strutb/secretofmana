/* Two tiles of the text's letters that look different for about a second. */
#include "engine/map_screen.h"

#include "data/data.h"
#include "video/video.h"

enum { TILE_BYTES = 16 };

/*
 * @routine C2:CFE0 ScreenSendLetters
 * WHAT IT DOES: Shows one of two pictures for each of the two tiles: the other one, or the usual one of the status line's.
 */
static void show_letters(bool others)
{
    enum { FIRST = 0x17, SECOND = 0x28, SET_BEGINS = 8 };       /* the status line's own tiles follow eight empty ones */

    video_tiles(TILES_TEXT, FIRST, others ? data.swapped_letters : data_item(SET_LINE_TILES, FIRST - SET_BEGINS, TILE_BYTES), 1);
    video_tiles(TILES_TEXT, SECOND,
                others ? data.swapped_letters + TILE_BYTES : data_item(SET_LINE_TILES, SECOND - SET_BEGINS, TILE_BYTES), 1);
}

/*
 * @routine C2:CFB8 ScreenSwapLetters
 * @routine C2:CFD5 ScreenWaitBlank
 * WHAT IT DOES: Shows two tiles of the text's layer with other pictures for 64 frames.
 * HOW: One frame passes before they change, and one more before they change back.
 */
Progress ScreenSwapLetters(void)
{
    enum { BEGIN, WAITS };
    enum { CHANGES = 1, CHANGES_BACK = CHANGES + 64 + 1 };
    static KEEP Step step;
    static KEEP int frames;

    switch (step_at(&step)) {
    case BEGIN:
        frames = 0;
        step_to(&step, WAITS);
        break;
    case WAITS:
        frames++;
        if (frames == CHANGES)
            show_letters(true);
        if (frames == CHANGES_BACK) {
            show_letters(false);
            return step_end(&step);
        }
        break;
    }
    g.blank_wanted = WANT_BLANK;
    return WAITING;
}
