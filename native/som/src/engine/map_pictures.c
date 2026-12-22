/* The turning pictures of a map: groups of four tiles that change between four drawn frames. */
#include "engine/map_parts.h"
#include "engine/map_tiles.h"
#include "video/video.h"

enum { PICTURES = 8, FRAMES = 4, PICTURE_TILES = 4, FIRST_TILE = 864 };

/* How the frames follow each other. */
typedef enum FrameOrder {
    FRAMES_ROUND,                       /* 0 1 2 3 0 1 ... */
    FRAMES_THERE_AND_BACK,              /* 0 1 2 3 2 1 0 ... */
    FRAMES_TWO_ON_ONE_BACK,
    FRAMES_NOW_AND_THEN                 /* once round, then a rest of random length */
} FrameOrder;

typedef struct TurningPicture {
    bool in_use;
    FrameOrder order;
    u8 number;                          /* 0 to 63: its frames in SET_MAP_TILES_WHOLE */
    u8 step;                            /* step in the order of the frames */
    s8 rest;                            /* FRAMES_NOW_AND_THEN: turns left on the first frame; below 0 it goes round again */
    u8 frame;                           /* the one shown, 0 to 3 */
} TurningPicture;

static KEEP bool any_picture;
static KEEP TurningPicture turning[PICTURES];

/* The step the picture is at; the next one is noted, from 0 to below `steps`. */
static int count_step(TurningPicture *picture, int steps)
{
    int step = picture->step;
    picture->step = (u8)((step + 1) % steps);
    return step;
}

/* The picture rests on its first frame; then a new rest is drawn from the frame counter and the picture goes round. */
static void frame_now_and_then(TurningPicture *picture)
{
    enum { MOST = 0x7F };

    if (picture->frame == 0) {
        if (picture->rest >= 0) {
            picture->rest--;
            return;
        }
        picture->rest = (s8)(((g.frame_counter & 0xFF) + (g.frame_counter >> 8) + 1) & MOST);
    }
    picture->frame = (u8)((picture->frame + 1) % FRAMES);
}

/*
 * @routine C1:B052 MapPictureNextFrame
 * WHAT IT DOES: Shows the next frame of one turning picture.
 */
static void next_frame(int which)
{
    enum { FIRST_FRAME = 1024 };
    static const u8 there_and_back[] = { 0, 1, 2, 3, 2, 1 };
    TurningPicture *picture = &turning[which];

    if (!picture->in_use)
        return;
    switch (picture->order) {
    case FRAMES_ROUND:
        picture->frame = (u8)((picture->frame + 1) % FRAMES);
        break;
    case FRAMES_THERE_AND_BACK:
        picture->frame = there_and_back[count_step(picture, COUNT(there_and_back))];
        break;
    case FRAMES_TWO_ON_ONE_BACK:
        picture->frame = (u8)((picture->frame + (count_step(picture, 3) == 2 ? FRAMES - 1 : 1)) % FRAMES);
        break;
    case FRAMES_NOW_AND_THEN:
        frame_now_and_then(picture);
        break;
    }
    g.pictures_turned = true;
    u32 tile = (u32)(FIRST_FRAME + (picture->number * FRAMES + picture->frame) * PICTURE_TILES);
    video_tiles(TILES_MAP, FIRST_TILE + which * PICTURE_TILES, data_item(SET_MAP_TILES_WHOLE, tile, 32), PICTURE_TILES);
}

/*
 * @routine C1:B033 MapPicturesTurn
 * WHAT IT DOES: Gives one of the map's turning pictures its next frame.
 * HOW: The picture is chosen by the low three bits of the frame counter, so each comes round every eighth frame.
 */
void MapPicturesTurn(void)
{
    if (any_picture)
        next_frame(g.frame_counter % PICTURES);
}

/*
 * @routine C1:B0EC MapPicturesSetUp
 * @routine C1:B147 MapPictureMakeRecord
 * WHAT IT DOES: Sets up the turning pictures of a map that is being loaded.
 * HOW: Bit 7 of the header's byte says that there are such pictures, the low six bits which set. A set goes to where the next one begins,
 * in pairs; an empty one counts as one pair.
 */
void MapPicturesSetUp(u8 tiles)
{
    enum { HAS_PICTURES = 0x80, SET = 0x3F, NUMBER = 0x3F, ORDER_AT = 6 };

    any_picture = tiles & HAS_PICTURES;
    if (!any_picture)
        return;

    const u8 *starts = &data.map_picture_sets[tiles & SET];
    const u8 *list = &data.map_picture_list[starts[0] * 2];
    int count = starts[1] != starts[0] ? (starts[1] - starts[0]) * 2 : 2;
    for (int i = 0; i < PICTURES; i++) {
        turning[i] = (TurningPicture){ .in_use = false };
        if (i < count)
            turning[i] = (TurningPicture){ .in_use = true, .order = (FrameOrder)(list[i] >> ORDER_AT), .number = list[i] & NUMBER };
    }
}
