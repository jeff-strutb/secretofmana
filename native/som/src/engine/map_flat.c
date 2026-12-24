/* The world shown as a flat map with a marker on it. */
#include "engine/world_maps.h"

#include "data/data.h"
#include "engine/flight.h"
#include "engine/flight_map.h"
#include "engine/map_run.h"
#include "engine/pads.h"
#include "input/controls.h"
#include "plus/art.h"
#include "plus/plus.h"
#include "system/state.h"
#include "video/video.h"

/* A dot of the map is four fields, so that the world is 32 tiles each way. The screen has 28 of its rows; scrolled down by
   32 lines, the lower piece, it shows the last ones. */
enum { ROW_TILES = 32, TILE_LINES = 8, FIELDS_A_DOT = 2, FIELDS_A_TILE = TILE_LINES * FIELDS_A_DOT, LOWER_SCROLL = 32 };
/* The first two rows of tiles serve both ends of the map: its rows 0 and 1, or 30 and 31. */
enum { ROWS_KEPT = 30, ROWS_SHARED = 2 };

/*
 * The map is drawn from its top while the player watches, as fast as the original can work it out, four tiles at a time. In
 * cycles of the console's clock:
 *     a dot 2458, 256 of them, and 110 for each of the 32 columns' ends                                 632,768
 *     a frame: 262 lines of 1364, less 40 a line for the memory's refresh, less some 1500 for the vertical blank   345,388
 * That is 1.8 frames, so the piece goes out in the second blank. Before the first piece of a row of tiles 16 rows of the
 * world are unpacked, for which 2.0 to 2.9 frames go: with the piece 3.8 to 4.7, so nearly always the fifth blank.
 */
enum { PIECE_TILES = 4, PIECES_A_ROW = ROW_TILES / PIECE_TILES, PIECES = ROWS_KEPT * PIECES_A_ROW };
enum { PIECE_FRAMES = 2, FIRST_PIECE_FRAMES = 5 };

typedef enum FlatMapState { DRAWS, DRAWN, SWAPS, MOVES } FlatMapState;

static KEEP struct {
    FlatMapState state;
    int piece;                  /* the next one to be drawn */
    int wait;                   /* frames until it is there */
    int x, y;                   /* the marker's field in the world, 0 to 511 */
    bool lower;                 /* the lower piece of the map is shown */
} flat;

/* The mean colour of a square of four fields, each colour by itself: red in the low three bits, green, blue in the top two. */
static u8 mix_dot(const u8 *upper, const u8 *under)
{
    const u8 kinds[4] = { upper[0], upper[1], under[0], under[1] };
    int red = 0, green = 0, blue = 0;

    for (int i = 0; i < 4; i++) {
        u8 colour = data.field_colours[plus_kind_of_field(kinds[i])];
        red += colour & 0x07;
        green += colour & 0x38;
        blue += colour >> 6;
    }
    return (u8)(red >> 2 | (green >> 2 & 0x38) | blue >> 2 << 6);
}

/*
 * @routine C0:AE96 MapFlatDrawTiles
 * WHAT IT DOES: Makes some tiles of a row of the map and shows them.
 */
static void draw_tiles(int first_tile, int row, int column, int count)
{
    u8 dots[ROW_TILES][TILE_LINES][TILE_LINES];

    for (int line = 0; line < TILE_LINES; line++) {
        u8 rooms[2][WORLD_FIELDS];
        int world_row = row * FIELDS_A_TILE + line * FIELDS_A_DOT;
        const u8 *upper = WorldRow(world_row, rooms[0]) + column * FIELDS_A_TILE;
        const u8 *under = WorldRow(world_row + 1, rooms[1]) + column * FIELDS_A_TILE;

        for (int dot = 0; dot < count * TILE_LINES; dot++)
            dots[dot / TILE_LINES][line][dot % TILE_LINES] = mix_dot(&upper[dot * FIELDS_A_DOT], &under[dot * FIELDS_A_DOT]);
    }
    video_ground_tiles(TILES_WORLD, first_tile, dots, count);
}

/*
 * @routine C0:ADF9 MapFlatSwapRows
 * @routine C0:AFC4 MapFlatKeepRows
 * @routine C0:AFF9 MapFlatDrawLast
 * WHAT IT DOES: Puts the rows that belong to this piece of the map in the place they share and scrolls to the piece.
 */
static void show_piece(void)
{
    int row = flat.lower ? ROWS_KEPT : 0;

    for (int i = 0; i < ROWS_SHARED; i++)
        draw_tiles(i * ROW_TILES, row + i, 0, ROW_TILES);
    picture.scroll[0].y = flat.lower ? LOWER_SCROLL : 0;
}

/*
 * @routine C0:ADE3 MapFlatShowLower
 * @routine C0:ADF0 MapFlatShowUpper
 * WHAT IT DOES: Asks for a piece of the map: it is there in the next frame, for which the marker stands still.
 */
static void ask_piece(bool lower)
{
    flat.lower = lower;
    flat.state = SWAPS;
}

/*
 * @routine C0:AD17 MapFlatSetUp
 * @routine C0:B00D MapFlatClearRows
 * WHAT IT DOES: Sets the screen up for the flat map: one layer of 256 colours whose dots are the colours themselves.
 */
static void set_up_screen(void)
{
    enum { TILES = ROWS_KEPT * ROW_TILES, MAP_ROWS = 32 };
    static const u8 no_dots[TILE_LINES * TILE_LINES];
    static const u16 black = 0;
    u16 words[MAP_ROWS][ROW_TILES];

    video_screen(SCREEN_WORLD);
    video_plain();
    video_sums(0);
    picture.direct_colours = true;
    picture.main = SHOW_1 | SHOW_SPRITES;
    picture.sub = 0;
    video_colours(0, 1, &black);

    for (int tile = 0; tile < TILES; tile++)
        video_ground_tiles(TILES_WORLD, tile, no_dots, 1);
    for (int place = 0; place < MAP_ROWS * ROW_TILES; place++)
        words[place / ROW_TILES][place % ROW_TILES] = (u16)(place % TILES);
    video_map(MAP_WORLD, 0, 0, ROW_TILES, MAP_ROWS, words[0]);
}

/*
 * @routine C0:ABB3 MapFlatShow
 * @routine C0:AC14 MapFlatSetBlank
 * WHAT IT DOES: Begins the flat map, dark and empty, with the marker at the place of the flight.
 */
void FlatMapSetUp(void)
{
    ScreenSwitchOff();
    FlightClear();
    set_up_screen();
    MapWorldMarksSetUp();
    flat.x = g.world_x >> 3 & (WORLD_FIELDS - 1);
    flat.y = g.world_y >> 3 & (WORLD_FIELDS - 1);
    flat.lower = false;
    flat.state = DRAWS;
    flat.piece = 0;
    flat.wait = FIRST_PIECE_FRAMES;
    picture.brightness = 0;
    if (plus(PLUS_ENHANCED_WORLD_MAP)) {        /* which has the whole of it drawn beforehand */
        for (int row = 0; row < ROWS_KEPT; row++)
            draw_tiles(row * ROW_TILES, row, 0, ROW_TILES);
        flat.state = DRAWN;
    }
}

/*
 * @routine C0:AC49 MapFlatFade
 * WHAT IT DOES: Brings the brightness one step nearer to the full one.
 */
static void brighten(void)
{
    picture.dark = false;
    if (picture.brightness < 15)
        picture.brightness++;
}

/*
 * @routine C0:AFAE MapFlatDraw
 * @routine C0:AE35 MapFlatDrawMost
 * @routine C0:AE43 MapFlatDrawRows
 * @routine C0:AFA3 MapFlatWaitFrame
 * WHAT IT DOES: One frame of drawing the map. With each piece that is ready the picture becomes lighter too.
 */
static void draw_on(void)
{
    if (--flat.wait != 0)
        return;
    brighten();
    draw_tiles(flat.piece * PIECE_TILES, flat.piece / PIECES_A_ROW, flat.piece % PIECES_A_ROW * PIECE_TILES, PIECE_TILES);
    flat.piece++;
    flat.wait = flat.piece % PIECES_A_ROW == 0 ? FIRST_PIECE_FRAMES : PIECE_FRAMES;
    if (flat.piece == PIECES)
        flat.state = DRAWN;
}

/*
 * @routine C0:AC95 MapFlatSteer
 * WHAT IT DOES: Reads the pad for the flat map: L, in a "New Game +" Select too, asks for the globe, B leaves, the directions move the
 * marker.
 * HOW: The marker goes 4 fields a frame and round the world's edge. Going up past row $80, or down over the edge to row 0,
 * the upper piece is brought back; going down to row $180, or up over the edge, the lower one. The two buttons count in every
 * frame; the original reads the pad only once the whole map is drawn.
 */
static WorldMapEnd look_at_buttons(void)
{
    FlightReadPads();
    if (flow_leaving())
        return WORLD_MAP_GOES_ON;
    const u16 other = plus(PLUS_ENHANCED_WORLD_MAP) ? BUTTON_L | BUTTON_SELECT : BUTTON_L;
    if (g.pads_pressed[0] & other) {
        g.pads_pressed[0] &= (u16)~other;
        return WORLD_MAP_OTHER;
    }
    if (g.pads_pressed[0] & BUTTON_B) {
        g.pads_pressed[0] &= (u16)~BUTTON_B;
        return WORLD_MAP_LEFT;
    }
    return WORLD_MAP_GOES_ON;
}

static void steer(void)
{
    enum { STEP = 4, PLACES = 0x1FC, TO_UPPER = 0x80, TO_LOWER = 0x180 };
    u16 held = g.pads_held[0];

    if (held & BUTTON_RIGHT)
        flat.x = (flat.x + STEP) & PLACES;
    else if (held & BUTTON_LEFT)
        flat.x = (flat.x - STEP) & PLACES;

    if (held & BUTTON_DOWN) {
        flat.y = (flat.y + STEP) & PLACES;
        if (flat.y == 0)
            ask_piece(false);
        else if (flat.y == TO_LOWER && !flat.lower)
            ask_piece(true);
    } else if (held & BUTTON_UP) {
        flat.y = (flat.y - STEP) & PLACES;
        if (flat.y == PLACES)
            ask_piece(true);
        else if (flat.y == TO_UPPER && flat.lower)
            ask_piece(false);
    }
}

/*
 * @routine C0:AC5E MapFlatRun
 * @routine C0:AC26 MapFlatVerticalBlank
 * WHAT IT DOES: One frame of the flat map. When the marker begins in the lowest quarter the lower piece is shown as
 * soon as the map is drawn.
 */
WorldMapEnd FlatMapFrame(void)
{
    enum { LOWEST_QUARTER = 0x180 };
    WorldMapEnd end = look_at_buttons();

    if (end != WORLD_MAP_GOES_ON || flow_leaving())
        return end;
    if (flat.state != DRAWS)
        brighten();
    switch (flat.state) {
    case DRAWS:
        draw_on();
        break;
    case DRAWN:
        flat.state = MOVES;
        if (flat.y >= LOWEST_QUARTER)
            ask_piece(true);
        break;
    case SWAPS:
        show_piece();
        flat.state = MOVES;
        break;
    case MOVES:
        /* this frame is counted when it ends (system/frame.h) */
        MapWorldMarksShow((u16)(g.frame_counter + 1), flat.x, flat.y, flat.lower ? LOWER_SCROLL : 0);
        steer();
        break;
    }
    return WORLD_MAP_GOES_ON;
}
