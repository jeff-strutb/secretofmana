/* The scenery: the packed picture behind the prologue, and its thread. */
#include "title/scenery.h"

#include "video/painting.h"
#include "video/video.h"

static KEEP_HERE TitleBits reader;
static KEEP_HERE int first_light;
static KEEP_HERE int next_tile;

/*
 * @routine E0:BE5B TitleSceneryLayTilemap
 * WHAT IT DOES: Gets the scenery's map ready, layer 1, before the picture is unpacked.
 * HOW: The tiles are numbered in the order in which they will come (picture.h). What lies below the picture is never seen.
 */
static void TitleSceneryLayTilemap(void)
{
    static KEEP_HERE u16 words[2 * PICTURE_SQUARES_DOWN_MOST][TITLE_COLUMNS];
    const int ROWS = 2 * PICTURE_SQUARES_DOWN;
    u16 tile = 0;

    for (int row = ROWS - 2; row >= 0; row -= 2) {
        for (int column = 0; column < TITLE_COLUMNS; column += 2) {
            words[row][column] = tile++;
            words[row + 1][column] = tile++;
            words[row + 1][column + 1] = tile++;
            words[row][column + 1] = tile++;
        }
    }
    picture.scroll[0].x = 0;
    picture.scroll[0].y = 0;
    video_map_fill(MAP_TITLE_1, 0);
    video_map(MAP_TITLE_1, 0, 0, TITLE_COLUMNS, ROWS, words[0]);
    next_tile = 0;
}

/*
 * @routine E0:BF2A TitleSceneryAddTile
 */
void TitleSceneryAddTile(const u8 dots[64])
{
    video_ground_tiles(TILES_TITLE_1, next_tile++, dots, 1);
}

/*
 * @routine E0:968D TitleSceneryThread
 * @routine E0:964B TitleSceneryInit
 * WHAT IT DOES: The scenery's thread: unpacks the picture behind the prologue and shows it. It tells the intro when the
 * colours are there, and again when the picture is, and waits for an answer each time.
 */
static Progress TitleSceneryThread(TitleThread *t)
{
    enum { BEGIN, LOADED, FINISHED };

    for (;;) {
        switch (step_at(&t->step)) {
        case BEGIN:
            TitleSceneryLayTilemap();
            first_light = TitleBitsOpen(&reader, data_at(SET_TITLE_SCENERY, 0));
            TitleSceneryReadColors(&reader);
            TitleColorCubeFill();
            TitleScenerySendColors();
            TitleMessageSend(t, t->parent, TITLE_SCENERY_LOADED);
            step_to(&t->step, LOADED);
            break;
        case LOADED:
            if (TitleMessageWait(t) == WAITING)
                return WAITING;
            if (!painting_is_there())
                TitlePictureUnpack(&reader, first_light);
            TitleMessageSend(t, t->parent, TITLE_SCENERY_DONE);
            step_to(&t->step, FINISHED);
            break;
        case FINISHED:
            if (TitleMessageWait(t) == WAITING)
                return WAITING;
            return step_end(&t->step);
        }
    }
}
const TitlePlan title_scenery_plan = { TitleSceneryThread, NULL, 0x90 };
