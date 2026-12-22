/* What the big enemies show besides sprites, and the random number each of their turns draws. */
#include "actor/actor_vblank.h"

#include "actor/actor_math.h"
#include "video/video.h"

enum { ROWS = 16, WIDTH = 32 };

/* What has been shown since the last turn. */
static KEEP struct {
    enum { NO_LAYER, MAP_LAYER, TURNING_LAYER } layer;
    bool turn_tiles, burst;
    u8 turn_tiles_at;           /* a trace of the place these went to, see ActorSendTurnTiles */
} shown;

void ActorBlankForget(void)
{
    shown.layer = NO_LAYER;
    shown.turn_tiles = false;
    shown.burst = false;
}

/* The text's flags as the byte the original keeps them in. */
static u8 text_status_byte(void)
{
    const TextStatus *text = &g.text_status;

    return (u8)(text->runs | text->tiles << 1 | text->update << 2 | text->window_open << 5 | text->map_changed << 6 |
                text->answered << 7);
}

/* Whether the layer is near the screen, and what is left of the comparison. */
static bool layer_near(u8 *left)
{
    enum { TO_THE_LEFT = 288, SEEN = 448 };
    int across = (s16)(g.actor_layer_scroll_x + TO_THE_LEFT);

    *left = (u8)across;
    if (across < 0)
        return false;
    *left = (u8)(across - SEEN);
    return across < SEEN;
}

/*
 * @routine C2:0266 ActorBlankTransfers
 * WHAT IT DOES: Draws a random number at the end of a boss's turn.
 * HOW: The highest number asked for is a byte that the last thing sent has left behind. A layer goes first, then the tiles of
 * the turning one, then the burst, which waits while the text's window is to be shown.
 */
void ActorBlankTransfers(void)
{
    enum { LINES_SENT = 8 * ROWS, LEFT_BY_TURNING = 0xC0 };
    u8 left = 0;

    if (shown.layer == TURNING_LAYER) {
        left = LEFT_BY_TURNING;
    } else if (shown.layer == MAP_LAYER && layer_near(&left)) {
        g.actor_layer_screen_y += LINES_SENT;
        left = (u8)g.actor_layer_screen_y;
    }
    shown.layer = NO_LAYER;

    if (shown.turn_tiles) {
        left = shown.turn_tiles_at;
        shown.turn_tiles = false;
    }
    if (shown.burst) {
        if (g.text_status.map_changed) {
            left = text_status_byte();
        } else {
            left = 0;
            shown.burst = false;
        }
    }
    (void)ActorRandom(left);
}

/*
 * @routine C2:03D1 ScreenSendLayerMap
 * WHAT IT DOES: Shows the map of the layer a big enemy is drawn on, 16 rows of 32 tiles.
 * HOW: Rows that would stand above or below the picture are empty, so that they do not come round.
 */
void ScreenSendLayerMap(void)
{
    enum { EMPTY = 0x0300, ROW_LINES = 8, SEEN_ABOVE = 16, SEEN = 256 };
    u16 empty[WIDTH];
    u8 unused;

    shown.layer = MAP_LAYER;
    if (!layer_near(&unused) && !view_is_larger())
        return;
    for (int i = 0; i < WIDTH; i++)
        empty[i] = EMPTY;
    for (int row = 0; row < ROWS; row++) {
        u16 line = (u16)(g.actor_layer_screen_y + row * ROW_LINES + SEEN_ABOVE);

        /* in a larger view the layer does not come round */
        video_map(MAP_LAYER_2, 0, row, WIDTH, 1, line < SEEN || view_is_larger() ? g.actor_layer_map[row] : empty);
    }
}

/*
 * @routine C2:0439 ScreenSendTurnLayer
 * WHAT IT DOES: Sets how the turning layer is turned, and shows the big enemy's map on it.
 */
void ScreenSendTurnLayer(void)
{
    shown.layer = TURNING_LAYER;
    picture.ground.a = g.turn.a;
    picture.ground.b = g.turn.b;
    picture.ground.c = g.turn.c;
    picture.ground.d = g.turn.d;
    picture.ground.centre_x = g.turn.centre_x;
    picture.ground.centre_y = g.turn.centre_y;
    for (int row = 0; row < ROWS; row++)
        video_map_tiles(MAP_GROUND, 0, row, WIDTH, 1, g.actor_turn_map[row]);
}

/* What the original leaves behind is the lower byte of a place in video memory, 64 words for each tile. */
void ActorSendTurnTiles(int first, const u8 *dots, int count)
{
    enum { TILE_WORDS = 64 };

    shown.turn_tiles = true;
    shown.turn_tiles_at = (u8)(first * TILE_WORDS);
    video_ground_tiles(TILES_GROUND, first, dots, count);
}

void ActorSendBurst(const u8 *tiles)
{
    enum { FIRST_TILE = 32, TILES = 64 };

    shown.burst = true;
    video_tiles(TILES_SPRITES, FIRST_TILE, tiles, TILES);
}
