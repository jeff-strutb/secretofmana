/* video.c: the picture as the game sets it, handed to the engine. */
#include "video/video.h"
#include "video/painting.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nshvc/nshvc.h"

enum { COLOURS = 256, LAYERS = 4, TILE_DOTS = 64, TILE_LINES = 8, FULL_BRIGHT = 15 };
enum { SPRITE_LAYER = 4 };      /* the sprites' place behind the four layers where the engine counts both together */
enum { NO_SET = TILE_SETS, NO_MAP = TILE_MAPS };

KEEP Picture picture;

/* The game asked for something that does not exist: a mistake in it or in its data. */
static void stop(const char *what, ...)
{
    va_list values;

    fprintf(stderr, "the picture: ");
    va_start(values, what);
    vfprintf(stderr, what, values);
    va_end(values);
    fprintf(stderr, "\n");
    exit(1);
}

/* The game goes on, but the engine is told nothing: video_quiet(). */
static bool quiet;

/* ---- the sets of tiles ---- */

/* bits: of a dot's number, as the layer that shows the set reads it. planes: how many of them the tiles of the game's data
   have; 0 for sets that come a byte a dot only. */
typedef struct SetForm { u16 tiles; u8 bits, planes; } SetForm;
static const SetForm set_forms[TILE_SETS] = {
    [TILES_MAP] = { 896, 4, 4 },
    [TILES_TEXT] = { 512, 2, 2 },
    [TILES_SPRITES] = { 512, 4, 4 },
    [TILES_EFFECT] = { 512, 4, 4 },
    [TILES_MENU] = { 1024, 2, 2 },
    [TILES_MENU_BACK] = { 32, 4, 4 },
    [TILES_MENU_SPRITES] = { 512, 4, 4 },
    [TILES_FLIGHT] = { 128, 4, 4 },
    [TILES_GROUND] = { 256, 8, 0 },
    [TILES_WORLD] = { 1024, 8, 0 },
    [TILES_TITLE_1] = { 832, 8, 4 },     /* the scenery: 12 lines of 64 tiles, in Japan 13 */
    [TILES_TITLE_2] = { 512, 4, 4 },
    [TILES_TITLE_3] = { 512, 2, 2 },
    [TILES_TITLE_GROUND] = { 256, 8, 0 },
    [TILES_STATUS] = { 144, 4, 0 }
};
static nshvc_tiles sets[TILE_SETS];

/* Each set as it was given: the engine takes whole tiles, the game changes some by parts, and a quick save has them all. */
enum { TILE_BYTES_ALL = 896 * 32 + 1024 * 16 + 3 * 512 * 32 + 1024 * 16 + 32 * 32 + 128 * 32 + 256 * 64 + 1024 * 64
    + 832 * 32 + 512 * 32 + 256 * 64
    + 144 * 64 };
static KEEP u8 tile_bytes_given[TILE_BYTES_ALL];
static u8 *tiles_given[TILE_SETS];      /* where each one begins in them */

static void check_tiles(TileSet set, int first, int count)
{
    if ((unsigned)set >= TILE_SETS)
        stop("there is no tile set %d", (int)set);
    if (first < 0 || count < 0 || first + count > set_forms[set].tiles)
        stop("tiles %d to %d of tile set %d, which has %d", first, first + count - 1, (int)set, set_forms[set].tiles);
}

static int tile_bytes(TileSet set) { return set_forms[set].planes == 0 ? TILE_DOTS : set_forms[set].planes * TILE_LINES; }

/* A set of 256 colours whose tiles come with 16: the other planes are empty. */
static void show_with_empty_planes(TileSet set, int first, const u8 *tiles, int count)
{
    u8 tile[TILE_DOTS] = { 0 };         /* eight planes are a byte a dot too */

    for (int i = 0; i < count; i++) {
        memcpy(tile, tiles + (size_t)i * (size_t)tile_bytes(set), (size_t)tile_bytes(set));
        nshvc_tiles_write(sets[set], (u32)(first + i), tile, 1, NSHVC_TILES_PLANAR);
    }
}

/* ---- the menus' fine tiles ----
   The menus are drawn twice as fine across as the rest of the game, 512 dots in a line. Two tiles of the data stand side by side
   in a field, so the engine gets the pair as one tile of 16 by 16 texels in a field of 8 by 8 dots, each line twice. */

enum { FINE = 2, FINE_SIDE = TILE_LINES * FINE, FINE_TEXELS = FINE_SIDE * FINE_SIDE };

static bool is_fine(TileSet set) { return set == TILES_MENU || set == TILES_MENU_BACK; }

/* The windows' colours come in fours, but their layer has palettes of 16: the engine has each tile four times, once for each
   quarter of a palette. */
static int quarters(TileSet set) { return set == TILES_MENU ? 4 : 1; }

static int dot_of(TileSet set, int tile, int line, int column)
{
    const u8 *at = tiles_given[set] + (size_t)tile * (size_t)tile_bytes(set) + line * 2;
    int dot = 0;

    for (int plane = 0; plane < set_forms[set].planes; plane++)
        dot |= (at[plane / 2 * TILE_LINES * 2 + plane % 2] >> (7 - column) & 1) << plane;
    return dot;
}

/* The field's tile that begins with a tile of the data. */
static void show_pair(TileSet set, int tile)
{
    int tiles = set_forms[set].tiles;

    for (int quarter = 0; quarter < quarters(set); quarter++) {
        u8 texels[FINE_TEXELS];

        for (int i = 0; i < FINE_TEXELS; i++) {
            int column = i % FINE_SIDE;
            int dot = dot_of(set, (tile + column / 8) % tiles, i / FINE_SIDE / FINE, column % 8);

            texels[i] = (u8)(dot ? dot + quarter * 4 : 0);
        }
        nshvc_tiles_write(sets[set], (u32)(quarter * tiles + tile), texels, 1, NSHVC_TILES_PACKED);
    }
}

static void show_pairs(TileSet set, int first, int count)
{
    int tiles = set_forms[set].tiles;

    for (int i = -1; i < count; i++)            /* the tile before shows the first one too, as its right half */
        show_pair(set, (first + i + tiles) % tiles);
}

void video_tiles(TileSet set, int first, const void *tiles, int count)
{
    check_tiles(set, first, count);
    if (set_forms[set].planes == 0)
        stop("tile set %d takes a byte a dot", (int)set);
    memmove(tiles_given[set] + (size_t)first * (size_t)tile_bytes(set), tiles, (size_t)count * (size_t)tile_bytes(set));
    if (quiet)
        return;
    if (is_fine(set))
        show_pairs(set, first, count);
    else if (set_forms[set].planes == set_forms[set].bits)
        nshvc_tiles_write(sets[set], (u32)first, tiles, (u32)count, NSHVC_TILES_PLANAR);
    else
        show_with_empty_planes(set, first, tiles, count);
}

void video_tile_rows(TileSet set, int tile, int row, const void *pairs, int rows)
{
    u8 *at;

    check_tiles(set, tile, 1);
    if (row < 0 || rows <= 0 || (row + rows) * 2 > tile_bytes(set))
        stop("pairs %d to %d of a tile of set %d", row, row + rows - 1, (int)set);
    at = tiles_given[set] + (size_t)tile * (size_t)tile_bytes(set);
    memcpy(at + row * 2, pairs, (size_t)rows * 2);
    video_tiles(set, tile, at, 1);
}

void video_ground_tiles(TileSet set, int first, const void *dots, int count)
{
    check_tiles(set, first, count);
    if (set_forms[set].bits != 8 && set_forms[set].planes != 0)
        stop("tile set %d does not take a byte a dot", (int)set);
    if (set_forms[set].planes == 0)     /* the title's scenery comes in both forms: there the dots are not kept */
        memmove(tiles_given[set] + (size_t)first * TILE_DOTS, dots, (size_t)count * TILE_DOTS);
    if (!quiet)
        nshvc_tiles_write(sets[set], (u32)first, dots, (u32)count, NSHVC_TILES_PACKED);
}

/* ---- the tile maps ---- */

typedef struct MapForm { u8 width, height; } MapForm;
static const MapForm map_forms[TILE_MAPS] = {
    [MAP_LAYER_1] = { 64, 32 },
    [MAP_LAYER_2] = { 64, 32 },
    [MAP_TEXT] = { 32, 32 },
    [MAP_LOGO] = { 32, 32 },
    [MAP_MENU] = { 32, 32 },
    [MAP_MENU_BACK] = { 32, 32 },
    [MAP_FLIGHT_1] = { 128, 64 },
    [MAP_FLIGHT_2] = { 128, 64 },
    [MAP_GROUND] = { 128, 128 },
    [MAP_WORLD] = { 32, 32 },
    [MAP_TITLE_1] = { 32, 32 },
    [MAP_TITLE_2] = { 32, 32 },
    [MAP_TITLE_3] = { 64, 32 },
    [MAP_TITLE_GROUND] = { 128, 128 },
    [MAP_WIDE_1] = { 104, 92 },
    [MAP_WIDE_2] = { 104, 92 }
};
enum { WIDEST = 128 };
static nshvc_map maps[TILE_MAPS];
static KEEP u16 map_words[TILE_MAPS][WIDEST * WIDEST];  /* what stands in them, for whoever changes one half of a word */

static void check_map(TileMap map, int x, int y, int w, int h)
{
    if ((unsigned)map >= TILE_MAPS)
        stop("there is no tile map %d", (int)map);
    if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > map_forms[map].width || y + h > map_forms[map].height)
        stop("%d by %d fields at %d, %d of tile map %d, which is %d by %d", w, h, x, y, (int)map, map_forms[map].width,
             map_forms[map].height);
}

/* The text's map has room round the 32 by 32 tiles that the game knows, for a larger view, and has them twice, one below the other, so
   that it can still be scrolled round. */
enum { TEXT_SIDE = 128, TEXT_COLUMNS = 32, TEXT_ROWS = 32, TEXT_LEFT = 48, TEXT_TOP = 48, TEXT_DOTS = 8 };

static void show_text_row(int x, int y, int w, const u16 *words)
{
    if (quiet)
        return;
    for (int copy = 0; copy < 2; copy++)
        nshvc_map_write_snes(maps[MAP_TEXT], (u32)x, (u32)(TEXT_TOP + copy * TEXT_ROWS + y), (u32)w, 1, words);
}

static KEEP u16 text_sides[TEXT_ROWS][2];

void video_text_sides(int y, int rows, const u16 (*pairs)[2])
{
    check_map(MAP_TEXT, 0, y, 1, rows);
    memmove(text_sides[y], pairs, (size_t)rows * sizeof *pairs);
    for (int row = 0; row < rows; row++) {
        u16 words[TEXT_LEFT];

        for (int x = 0; x < TEXT_LEFT; x++)
            words[x] = pairs[row][x % 2];
        show_text_row(0, y + row, TEXT_LEFT, words);
        show_text_row(TEXT_LEFT + TEXT_COLUMNS, y + row, TEXT_LEFT, words);
    }
}

static void empty_text_sides(void)
{
    static const u16 empty[TEXT_ROWS][2];

    video_text_sides(0, TEXT_ROWS, empty);
}

static u16 *map_row(TileMap map, int x, int y) { return &map_words[map][y * map_forms[map].width + x]; }

/* The windows' fields: a palette of four colours is a quarter of one of 16. */
static void show_window_row(int x, int y, int w)
{
    enum { TILE = 0x03FF, PALETTE_AT = 10, IN_FRONT = 0x2000, ACROSS = 0x4000, DOWN = 0x8000 };
    const u16 *words = map_row(MAP_MENU, x, y);
    nshvc_map_entry fields[WIDEST];

    for (int i = 0; i < w; i++) {
        int palette = words[i] >> PALETTE_AT & 7;

        fields[i] = (nshvc_map_entry){
            .tile = (u16)((words[i] & TILE) + palette % 4 * set_forms[TILES_MENU].tiles), .palette = (u8)(palette / 4),
            .priority = (words[i] & IN_FRONT) != 0, .hflip = (words[i] & ACROSS) != 0, .vflip = (words[i] & DOWN) != 0
        };
    }
    nshvc_map_write(maps[MAP_MENU], (u32)x, (u32)y, (u32)w, 1, fields);
}

static void show_row(TileMap map, int x, int y, int w)
{
    if (map == MAP_MENU) {
        show_window_row(x, y, w);
        return;
    }
    if (map == MAP_TEXT) {
        show_text_row(TEXT_LEFT + x, y, w, map_row(map, x, y));
        return;
    }
    nshvc_map_write_snes(maps[map], (u32)x, (u32)y, (u32)w, 1, map_row(map, x, y));
}

/* All rows in one piece where the engine's map has the game's words: each piece costs the graphics chip as much as a large one. */
static void show_rows(TileMap map, int x, int y, int w, int h)
{
    u16 words[WIDEST * WIDEST];

    if (quiet)
        return;
    if (h == 1 || map == MAP_MENU || map == MAP_TEXT) {
        for (int row = 0; row < h; row++)
            show_row(map, x, y + row, w);
        return;
    }
    for (int row = 0; row < h; row++)
        memcpy(&words[row * w], map_row(map, x, y + row), (size_t)w * sizeof *words);
    nshvc_map_write_snes(maps[map], (u32)x, (u32)y, (u32)w, (u32)h, words);
}

/* What stands there already is not sent again: a flight asks for the whole horizon at every step. */
void video_map(TileMap map, int x, int y, int w, int h, const u16 *words)
{
    bool changes = false;

    check_map(map, x, y, w, h);
    for (int row = 0; row < h; row++) {
        u16 *to = map_row(map, x, y + row);
        const u8 *from = (const u8 *)words + (size_t)row * (size_t)w * sizeof(u16);

        changes = changes || memcmp(to, from, (size_t)w * sizeof(u16)) != 0;
        memcpy(to, from, (size_t)w * sizeof(u16));
    }
    if (changes)
        show_rows(map, x, y, w, h);
}

void video_map_fill(TileMap map, u16 word)
{
    check_map(map, 0, 0, 1, 1);
    for (int y = 0; y < map_forms[map].height; y++)
        for (int x = 0; x < map_forms[map].width; x++)
            *map_row(map, x, y) = word;
    show_rows(map, 0, 0, map_forms[map].width, map_forms[map].height);
    if (map == MAP_TEXT)
        empty_text_sides();
}

void video_map_tiles(TileMap map, int x, int y, int w, int h, const u8 *tiles)
{
    check_map(map, x, y, w, h);
    for (int row = 0; row < h; row++) {
        u16 *to = map_row(map, x, y + row);

        for (int column = 0; column < w; column++)
            to[column] = (u16)((to[column] & 0xFF00) | *tiles++);
    }
    show_rows(map, x, y, w, h);
}

void video_map_look(TileMap map, int x, int y, int w, int h, u8 look)
{
    check_map(map, x, y, w, h);
    for (int row = 0; row < h; row++) {
        u16 *to = map_row(map, x, y + row);

        for (int column = 0; column < w; column++)
            to[column] = (u16)(look << 8 | (to[column] & 0x00FF));
    }
    show_rows(map, x, y, w, h);
}

void video_send(ScreenPlace to, const void *what, int count)
{
    if (to.is_map) {
        TileMap map = (TileMap)to.which;

        check_map(map, 0, 0, 1, 1);
        video_map(map, to.at % map_forms[map].width, to.at / map_forms[map].width, count, 1, what);
    } else {
        video_tiles((TileSet)to.which, to.at, what, count);
    }
}

/* ---- colours and sprites ---- */

static KEEP u16 colours_given[COLOURS];

void video_colours(int first, int count, const u16 *colours)
{
    if (first < 0 || count < 0 || first + count > COLOURS)
        stop("colours %d to %d", first, first + count - 1);
    memmove(&colours_given[first], colours, (size_t)count * sizeof *colours);
    if (!quiet)
        nshvc_palette_write((u32)first, (u32)count, colours);
}

enum { SHADOW_PALETTE = 8 };            /* the first of the sprites' palettes behind the original's */
static KEEP u16 shadow_colour;

void video_shadow_colour(u16 colour)
{
    enum { FIRST_BEHIND = COLOURS + 1 };

    shadow_colour = colour;
    nshvc_palette_write(FIRST_BEHIND, 1, &shadow_colour);
}

/* ---- the status line of a "New Game +" ---- */

enum { STATUS_PALETTE = SHADOW_PALETTE + 1, SPRITE_TILE_ROW = 16 };     /* tiles from one row of a sprite to the next */
static KEEP u16 status_colours[STATUS_COLOURS];

void video_status_colours(const u16 colours[STATUS_COLOURS])
{
    memmove(status_colours, colours, sizeof status_colours);
    nshvc_palette_write(COLOURS + STATUS_COLOURS, STATUS_COLOURS, status_colours);
}

static int status_tile(int number) { return number * STATUS_DOWN / TILE_LINES * SPRITE_TILE_ROW; }

void video_status(int picture_number, const u8 dots[STATUS_DOWN][STATUS_ACROSS])
{
    for (int row = 0; row < STATUS_DOWN / TILE_LINES; row++) {
        u8 tiles[STATUS_ACROSS / TILE_LINES][TILE_DOTS];

        for (int i = 0; i < TILE_LINES * STATUS_ACROSS; i++)
            tiles[i % STATUS_ACROSS / TILE_LINES][i / STATUS_ACROSS * TILE_LINES + i % TILE_LINES] =
                dots[row * TILE_LINES + i / STATUS_ACROSS][i % STATUS_ACROSS];
        video_ground_tiles(TILES_STATUS, status_tile(picture_number) + row * SPRITE_TILE_ROW, tiles, COUNT(tiles));
    }
}

static nshvc_sprite status_sprite(const Sprite *s)
{
    enum { FRONT = 3 };

    return (nshvc_sprite){
        .x = s->x + view.x, .y = s->y + view.y, .width = STATUS_ACROSS / TILE_LINES, .height = STATUS_DOWN / TILE_LINES,
        .tiles = sets[TILES_STATUS], .tile = (u16)status_tile(s->look), .palette = STATUS_PALETTE, .priority = FRONT
    };
}

static KEEP Sprite sprites[SPRITES];

void video_sprites(const Sprite shown[SPRITES])
{
    memcpy(sprites, shown, sizeof sprites);
}

/* ---- the kinds of screen ---- */

typedef struct ScreenForm {
    u8 mode;
    bool text_in_front;
    u8 small_sprite, large_sprite;
    TileSet sprite_set, ground_set;
    TileMap ground_map;
    TileSet layer_sets[LAYERS];
    TileMap layer_maps[LAYERS];
} ScreenForm;
static const ScreenForm screen_forms[SCREENS] = {
    [SCREEN_MAP] = { 1, true, 2, 4, TILES_SPRITES, NO_SET, NO_MAP,
                     { TILES_MAP, TILES_MAP, TILES_TEXT, NO_SET }, { MAP_LAYER_1, MAP_LAYER_2, MAP_TEXT, NO_MAP } },
    [SCREEN_TURNED_MAP] = { 7, false, 2, 4, TILES_SPRITES, TILES_GROUND, MAP_GROUND,
                            { TILES_MAP, TILES_MAP, TILES_TEXT, NO_SET }, { MAP_LAYER_1, MAP_LAYER_2, MAP_TEXT, NO_MAP } },
    [SCREEN_MENU] = { 2, false, 1, 2, TILES_MENU_SPRITES, NO_SET, NO_MAP,
                      { TILES_MENU_BACK, TILES_MENU, NO_SET, NO_SET }, { MAP_MENU_BACK, MAP_MENU, NO_MAP, NO_MAP } },
    [SCREEN_FLIGHT] = { 7, false, 1, 2, TILES_SPRITES, TILES_GROUND, MAP_GROUND,
                        { TILES_FLIGHT, TILES_FLIGHT, NO_SET, NO_SET }, { MAP_FLIGHT_1, MAP_FLIGHT_2, NO_MAP, NO_MAP } },
    [SCREEN_WORLD] = { 3, false, 1, 2, TILES_SPRITES, NO_SET, NO_MAP,
                       { TILES_WORLD, NO_SET, NO_SET, NO_SET }, { MAP_WORLD, NO_MAP, NO_MAP, NO_MAP } },
    [SCREEN_GLOBE] = { 7, false, 1, 2, TILES_SPRITES, TILES_GROUND, MAP_GROUND,
                       { NO_SET, NO_SET, NO_SET, NO_SET }, { NO_MAP, NO_MAP, NO_MAP, NO_MAP } },
    [SCREEN_TITLE] = { 1, true, 1, 2, TILES_SPRITES, TILES_TITLE_GROUND, MAP_TITLE_GROUND,
                       { TILES_TITLE_1, TILES_TITLE_2, TILES_TITLE_3, NO_SET }, { MAP_TITLE_1, MAP_TITLE_2, MAP_TITLE_3, NO_MAP } }
};
static KEEP Screen screen;

bool video_shows_map(void) { return screen == SCREEN_MAP; }

static KEEP bool logo_shown;
static KEEP int logo_across;

void video_logo(bool shown) { logo_shown = shown; }

void video_logo_scroll(int across) { logo_across = across; }

void video_screen(Screen s)
{
    enum { GROUND_LINES = 196 };

    if ((unsigned)s >= SCREENS)
        stop("there is no screen %d", (int)s);
    screen = s;
    picture.mode = screen_forms[s].mode;
    picture.text_in_front = screen_forms[s].text_in_front;
    picture.small_sprite = screen_forms[s].small_sprite;
    picture.large_sprite = screen_forms[s].large_sprite;
    picture.ground_ends = GROUND_LINES;
    picture.shadow_tiles = 0;
    memset(picture.scroll, 0, sizeof picture.scroll);
    picture.ground.x = 0;
    picture.ground.y = 0;
    video_lines_clear_all();
    video_line_colours_clear();
}

/* ---- the settings ---- */

void video_sums(u8 sums)
{
    enum { TAKES_AWAY = 0x80, HALVES = 0x40, WHAT = 0x3F };

    picture.subtract = (sums & TAKES_AWAY) != 0;
    picture.half = (sums & HALVES) != 0;
    picture.sum_layers = sums & WHAT;
}

void video_plain(void)
{
    for (int i = 0; i < COUNT(picture.window); i++) {
        picture.window[i].left = 0;
        picture.window[i].right = 255;
    }
    memset(picture.window_use, 0, sizeof picture.window_use);
    picture.window_main = 0;
    picture.window_sub = 0;
    picture.add_sub_screen = true;
    picture.clip = NOWHERE;
    picture.prevent = NOWHERE;
}

/* ---- what changes from line to line ---- */

enum { ALL_LINES = VIEW_Y_MOST + LINES + VIEW_Y_MOST };         /* the first is VIEW_Y_MOST lines above the screen */
typedef struct EffectLines { bool used; bool set[ALL_LINES]; s32 value[ALL_LINES]; } EffectLines;
static KEEP EffectLines effects[LINE_EFFECTS];

/* The colours that change on a line; most lines have none. */
typedef struct LineColours { int count; bool set[COLOURS]; u16 value[COLOURS]; } LineColours;
static KEEP LineColours line_colours[LINES];

static void check_lines(LineEffect e, int first, int count)
{
    if ((unsigned)e >= LINE_EFFECTS)
        stop("there is no line effect %d", (int)e);
    if (first < -VIEW_Y_MOST || count < 0 || first + count > LINES + VIEW_Y_MOST)
        stop("lines %d to %d of line effect %d", first, first + count - 1, (int)e);
}

void video_lines(LineEffect e, int first, int count, const s32 *values)
{
    check_lines(e, first, count);
    for (int i = 0; i < count; i++) {
        effects[e].set[VIEW_Y_MOST + first + i] = true;
        effects[e].value[VIEW_Y_MOST + first + i] = values[i];
        effects[e].used = true;
    }
}

void video_lines_same(LineEffect e, int first, int count, s32 value)
{
    check_lines(e, first, count);
    for (int i = 0; i < count; i++)
        video_lines(e, first + i, 1, &value);
}

void video_lines_clear(LineEffect e)
{
    check_lines(e, 0, 0);
    memset(&effects[e], 0, sizeof effects[e]);
}

void video_lines_clear_all(void)
{
    memset(effects, 0, sizeof effects);
}

void video_line_colour(int line, int colour, u16 value)
{
    LineColours *at;

    if (line < 0 || line >= LINES || colour < 0 || colour >= COLOURS)
        stop("colour %d on line %d", colour, line);
    at = &line_colours[line];
    if (!at->set[colour]) {
        at->set[colour] = true;
        at->count++;
    }
    at->value[colour] = value;
}

void video_line_colours_clear(void)
{
    memset(line_colours, 0, sizeof line_colours);
}

/* ---- the engine's part ---- */

static int engine_tiles(TileSet set) { return set_forms[set].tiles * quarters(set); }

void video_open(void)
{
    size_t given = 0;

    for (int i = 0; i < TILE_SETS; i++) {
        sets[i] = nshvc_tiles_create(is_fine((TileSet)i) ? 4 : set_forms[i].bits, (u32)engine_tiles((TileSet)i), is_fine((TileSet)i) ? FINE : 1);
        tiles_given[i] = tile_bytes_given + given;
        given += (size_t)set_forms[i].tiles * (size_t)tile_bytes((TileSet)i);
    }
    if (given != sizeof tile_bytes_given)
        stop("the tile sets have %d bytes, not %d", (int)given, (int)sizeof tile_bytes_given);
    for (int i = 0; i < TILE_MAPS; i++)
        maps[i] = i == MAP_TEXT ? nshvc_map_create(TEXT_SIDE, TEXT_SIDE) : nshvc_map_create(map_forms[i].width, map_forms[i].height);
    video_init();
}

static void empty_tiles(TileSet set)
{
    enum { AT_ONCE = 128 };
    static const u8 empty[AT_ONCE * FINE_TEXELS];
    int tiles = engine_tiles(set);

    memset(tiles_given[set], 0, (size_t)set_forms[set].tiles * (size_t)tile_bytes(set));
    for (int first = 0; first < tiles; first += AT_ONCE)
        nshvc_tiles_write(sets[set], (u32)first, empty, (u32)(tiles - first < AT_ONCE ? tiles - first : AT_ONCE), NSHVC_TILES_PACKED);
}

void video_init(void)
{
    static const u16 black[COLOURS];

    for (int i = 0; i < TILE_SETS; i++)
        empty_tiles((TileSet)i);
    for (int i = 0; i < TILE_MAPS; i++)
        video_map_fill((TileMap)i, 0);
    for (int i = 0; i < SPRITES; i++)
        sprites[i] = (Sprite){ .y = SPRITE_OFF };
    video_colours(0, COLOURS, black);
    picture = (Picture){ .dark = true, .mosaic = 1 };
    video_plain();
    video_screen(SCREEN_TITLE);
}

void video_show_all(void)
{
    for (int set = 0; set < TILE_SETS; set++) {
        if (set_forms[set].planes == 0)
            video_ground_tiles((TileSet)set, 0, tiles_given[set], set_forms[set].tiles);
        else
            video_tiles((TileSet)set, 0, tiles_given[set], set_forms[set].tiles);
    }
    for (int map = 0; map < TILE_MAPS; map++)
        show_rows((TileMap)map, 0, 0, map_forms[map].width, map_forms[map].height);
    video_text_sides(0, TEXT_ROWS, text_sides);
    video_colours(0, COLOURS, colours_given);
    video_shadow_colour(shadow_colour);
    video_status_colours(status_colours);
}

/* ---- a picture of a state that was put in place (video.h) ---- */

/* What the engine has. */
static struct Shown {
    u8 tiles[TILE_BYTES_ALL];
    u16 words[TILE_MAPS][WIDEST * WIDEST];
    u16 sides[TEXT_ROWS][2];
    u16 colours[COLOURS];
} shown;

static void note_shown(void)
{
    memcpy(shown.tiles, tile_bytes_given, sizeof shown.tiles);
    memcpy(shown.words, map_words, sizeof shown.words);
    memcpy(shown.sides, text_sides, sizeof shown.sides);
    memcpy(shown.colours, colours_given, sizeof shown.colours);
}

void video_quiet(bool on)
{
    if (on && !quiet)
        note_shown();
    quiet = on;
}

/* The tiles of a set that are others now, each row of them in one piece. */
static void show_new_tiles(TileSet set)
{
    const u8 *now = tiles_given[set], *had = shown.tiles + (now - tile_bytes_given);
    const size_t each = (size_t)tile_bytes(set);
    const int tiles = set_forms[set].tiles;

    if (memcmp(now, had, (size_t)tiles * each) == 0)
        return;
    for (int first = 0; first < tiles; first++) {
        int count = 0;

        while (first + count < tiles && memcmp(now + (size_t)(first + count) * each, had + (size_t)(first + count) * each, each) != 0)
            count++;
        if (count == 0)
            continue;
        if (set_forms[set].planes == 0)
            video_ground_tiles(set, first, now + (size_t)first * each, count);
        else
            video_tiles(set, first, now + (size_t)first * each, count);
        first += count;
    }
}

static void show_new_rows(TileMap map)
{
    const int width = map_forms[map].width, height = map_forms[map].height;
    const size_t each = (size_t)width * sizeof(u16);

    if (memcmp(map_words[map], shown.words[map], (size_t)height * each) == 0)
        return;
    for (int first = 0; first < height; first++) {
        int count = 0;

        while (first + count < height && memcmp(map_row(map, 0, first + count), &shown.words[map][(first + count) * width], each) != 0)
            count++;
        if (count == 0)
            continue;
        show_rows(map, 0, first, width, count);
        first += count;
    }
}

void video_show_new(void)
{
    const bool before = quiet;

    quiet = false;
    for (int set = 0; set < TILE_SETS; set++)
        show_new_tiles((TileSet)set);
    for (int map = 0; map < TILE_MAPS; map++)
        show_new_rows((TileMap)map);
    if (memcmp(shown.sides, text_sides, sizeof shown.sides) != 0)
        video_text_sides(0, TEXT_ROWS, text_sides);
    if (memcmp(shown.colours, colours_given, sizeof shown.colours) != 0)
        video_colours(0, COLOURS, colours_given);
    note_shown();
    quiet = before;
}

/* How the original's screen lies in this picture. The engine counts the lines on which something changes from the original's first one, so
   that nothing can change above it. Where a map is seen in a view that is higher, its count begins at the view's first line instead, and
   everything that goes by lines is moved down here. The status line then stands at the foot of the view, away from the rest of its layer;
   that is not done while the text's layer is scrolled, as the staff roll is. */
static struct {
    bool on_map;
    bool foot_apart;
    int above;                  /* lines by which the engine's first one lies above the original's */
} frame;

static void lay_frame(void)
{
    frame.on_map = screen == SCREEN_MAP || screen == SCREEN_TURNED_MAP;
    frame.foot_apart = frame.on_map && view.y != 0 && !logo_shown && picture.scroll[2].x == 0 && picture.scroll[2].y == 0;
    frame.above = frame.foot_apart ? view.y : 0;
}

/* The title's painting takes the place of its first layer, and fills the window. */
static bool shows_painting(void) { return screen == SCREEN_TITLE && picture.painting.open > 0 && painting_is_there(); }

/* These show the original's picture as it was, in the middle of black. */
static bool is_fixed(void)
{
    if (shows_painting())
        return false;
    return screen == SCREEN_WORLD || screen == SCREEN_GLOBE || screen == SCREEN_TITLE;
}

static bool is_wide(int layer)
{
    return frame.on_map && layer < COUNT(picture.wide) && picture.wide[layer].on && view_is_larger();
}

static bool is_text(int layer) { return screen_forms[screen].layer_maps[layer] == MAP_TEXT && !logo_shown; }
static bool is_logo(int layer) { return screen_forms[screen].layer_maps[layer] == MAP_TEXT && logo_shown; }

/* The way between two scrolls of a map that comes round, the shorter way. */
static int way_round(int from, int to, int size)
{
    int way = (to - from) & (size - 1);

    return way >= size / 2 ? way - size : way;
}

static int engine_scroll_x(int layer, int x)
{
    enum { ROUND = 512 };

    if (is_wide(layer))
        return picture.wide[layer].at_x + way_round(picture.wide[layer].from_x, x, ROUND);
    if (is_logo(layer))
        return logo_across;
    return is_text(layer) ? x + TEXT_LEFT * TEXT_DOTS : x;
}

static int engine_scroll_y(int layer, int y)
{
    enum { ROUND = 256 };

    if (is_wide(layer))
        y = picture.wide[layer].at_y + way_round(picture.wide[layer].from_y, y, ROUND);
    else if (is_text(layer))
        y += TEXT_TOP * TEXT_DOTS;
    return y - frame.above;
}

static nshvc_map map_of(int layer, TileMap map)
{
    if (is_wide(layer))
        return maps[MAP_WIDE_1 + layer];
    return maps[is_logo(layer) ? MAP_LOGO : map];
}

static bool comes_round(int layer)
{
    bool alone = frame.on_map && layer == 1 && picture.second_alone && view_is_larger();

    return !is_wide(layer) && !is_logo(layer) && !alone;
}

static void draw_layers(const ScreenForm *form)
{
    for (int i = 0; i < LAYERS; i++) {
        nshvc_layer layer = {
            .enabled_main = picture.main >> i & 1,
            .enabled_sub = picture.sub >> i & 1,
            .tile_size = 8,
            .scroll_x = picture.scroll[i].x,
            .scroll_y = picture.scroll[i].y - frame.above,
            .mosaic = picture.mosaic_layers >> i & 1 ? picture.mosaic : 1,
            .wrap = 1,
            .direct_colour = picture.direct_colours
        };

        if (form->layer_sets[i] != NO_SET) {
            layer.scroll_x = engine_scroll_x(i, picture.scroll[i].x);
            layer.scroll_y = engine_scroll_y(i, picture.scroll[i].y);
            layer.wrap = comes_round(i);
            layer.tiles = sets[form->layer_sets[i]];
            layer.map = map_of(i, form->layer_maps[i]);
        }
        if (i == 0 && shows_painting())
            layer.draw_list = painting_lay(picture.painting.open, picture.painting.up);
        nshvc_layer_set((u8)i, &layer);
    }
}

static void draw_ground(const ScreenForm *form)
{
    nshvc_mode7 ground = {
        .a = picture.ground.a, .b = picture.ground.b, .c = picture.ground.c, .d = picture.ground.d,
        .centre_x = picture.ground.centre_x, .centre_y = picture.ground.centre_y,
        .scroll_x = picture.ground.x, .scroll_y = picture.ground.y - frame.above,
        .outside = picture.ground.outside,
        .flip_x = picture.ground.flip_x, .flip_y = picture.ground.flip_y
    };

    if (form->ground_set != NO_SET) {
        ground.tiles = sets[form->ground_set];
        ground.map = maps[form->ground_map];
    }
    nshvc_mode7_set(&ground);
}

/* The sprites' palettes once more, as light as they are and grey. */
enum { GREY_PALETTE = STATUS_PALETTE + 1, SPRITE_COLOURS = COLOURS / 2 };
static void write_greys(void)
{
    enum { PART = 31, GREEN_AT = 5, BLUE_AT = 10 };
    u16 greys[SPRITE_COLOURS];

    for (int i = 0; i < SPRITE_COLOURS; i++) {
        const u16 colour = colours_given[SPRITE_COLOURS + i];
        const int light = (3 * (colour & PART) + 6 * (colour >> GREEN_AT & PART) + (colour >> BLUE_AT & PART)) / 10;

        greys[i] = (u16)(light | light << GREEN_AT | light << BLUE_AT);
    }
    nshvc_palette_write(SPRITE_COLOURS + GREY_PALETTE * STATUS_COLOURS, SPRITE_COLOURS, greys);
}

static void draw_sprites(const ScreenForm *form)
{
    enum { TILE = 0x01FF, PALETTE_AT = 9, PRIORITY_AT = 12, ACROSS = 0x4000, DOWN = 0x8000 };
    nshvc_sprite list[SPRITES];
    int count = 0;
    bool greys = false;

    for (int i = 0; i < SPRITES; i++) {
        const Sprite *s = &sprites[i];
        u8 size = s->large ? picture.large_sprite : picture.small_sprite;
        bool shadow = s->from != SPRITE_EFFECT && (s->look & TILE) < picture.shadow_tiles;

        if (s->y == SPRITE_OFF)
            continue;
        if (s->from == SPRITE_STATUS) {
            list[count++] = status_sprite(s);
            continue;
        }
        greys = greys || s->from == SPRITE_GREY;
        list[count++] = (nshvc_sprite){
            .x = s->x + view.x, .y = s->y + view.y, .width = size, .height = size,
            .tiles = sets[s->from == SPRITE_EFFECT ? TILES_EFFECT : form->sprite_set],
            .tile = s->look & TILE,
            .palette = shadow ? SHADOW_PALETTE : (u32)(s->look >> PALETTE_AT & 7) + (s->from == SPRITE_GREY ? GREY_PALETTE : 0),
            .priority = s->look >> PRIORITY_AT & 3,
            .hflip = (s->look & ACROSS) != 0,
            .vflip = (s->look & DOWN) != 0
        };
    }
    if (greys)
        write_greys();
    nshvc_sprites_set(list, (u32)count, 0);
    nshvc_sprites_show((picture.main & SHOW_SPRITES) != 0, (picture.sub & SHOW_SPRITES) != 0);
}

static u8 window_use(const WindowUse *use)
{
    int bits = use->join << 4;

    if (use->first)
        bits |= use->first_outside ? NSHVC_WIN1 | NSHVC_WIN1_INVERT : NSHVC_WIN1;
    if (use->second)
        bits |= use->second_outside ? NSHVC_WIN2 | NSHVC_WIN2_INVERT : NSHVC_WIN2;
    return (u8)bits;
}

/* A window's edges as columns of the view. One at the edge of the original's screen goes on to that of the view. */
static int left_edge(int column) { return column == 0 ? 0 : column + view.x; }
static int right_edge(int column) { return column == SCREEN_ACROSS - 1 ? SCREEN_ACROSS + 2 * view.x - 1 : column + view.x; }

static void draw_windows_and_sums(void)
{
    nshvc_windows windows = { 0 };
    nshvc_blend sums = {
        .subtract = picture.subtract, .half = picture.half, .use_fixed = !picture.add_sub_screen,
        .layers = picture.sum_layers, .clip = picture.clip, .prevent = picture.prevent, .fixed_bgr15 = picture.fixed_colour
    };

    for (int i = 0; i < COUNT(picture.window); i++)
        windows.w[i] = (nshvc_window){ left_edge(picture.window[i].left), right_edge(picture.window[i].right) };
    for (int i = 0; i < COUNT(picture.window_use); i++)
        windows.layer_use[i] = window_use(&picture.window_use[i]);
    for (int i = 0; i <= SPRITE_LAYER; i++) {
        windows.mask_main[i] = picture.window_main >> i & 1;
        windows.mask_sub[i] = picture.window_sub >> i & 1;
    }
    nshvc_windows_set(&windows);
    nshvc_blend_set(&sums);
}

/* From a line on another choice of layers, on the main or the sub screen. */
static void line_shows(int line, bool sub, int shows)
{
    for (int i = 0; i < LAYERS; i++)
        nshvc_line((u32)line, (nshvc_line_field)((sub ? NSHVC_LINE_SUB : NSHVC_LINE_MAIN) + i), shows >> i & 1);
    nshvc_line((u32)line, sub ? NSHVC_LINE_SPRITES_SUB : NSHVC_LINE_SPRITES_MAIN, (shows & SHOW_SPRITES) != 0);
}

static void line_changes(int line, LineEffect e, s32 value)
{
    static const int fields[LINE_EFFECTS] = {
        [LINE_SCROLL_X_1] = NSHVC_LINE_SCROLL_X,
        [LINE_SCROLL_X_2] = NSHVC_LINE_SCROLL_X + 1,
        [LINE_SCROLL_X_3] = NSHVC_LINE_SCROLL_X + 2,
        [LINE_SCROLL_Y_1] = NSHVC_LINE_SCROLL_Y,
        [LINE_SCROLL_Y_2] = NSHVC_LINE_SCROLL_Y + 1,
        [LINE_SCROLL_Y_3] = NSHVC_LINE_SCROLL_Y + 2,
        [LINE_SCROLL_Y_2_PART] = NSHVC_LINE_SCROLL_Y_SUB + 1,
        [LINE_MODE] = NSHVC_LINE_MODE,
        [LINE_TEXT_IN_FRONT] = NSHVC_LINE_BG3_PRIORITY,
        [LINE_BRIGHTNESS] = NSHVC_LINE_BRIGHTNESS,
        [LINE_FIXED_COLOUR] = NSHVC_LINE_FIXED,
        [LINE_WINDOW_1_LEFT] = NSHVC_LINE_WIN1_LEFT,
        [LINE_WINDOW_1_RIGHT] = NSHVC_LINE_WIN1_RIGHT,
        [LINE_WINDOW_2_LEFT] = NSHVC_LINE_WIN2_LEFT,
        [LINE_WINDOW_2_RIGHT] = NSHVC_LINE_WIN2_RIGHT,
        [LINE_GROUND_A] = NSHVC_LINE_M7_A,
        [LINE_GROUND_B] = NSHVC_LINE_M7_B,
        [LINE_GROUND_C] = NSHVC_LINE_M7_C,
        [LINE_GROUND_D] = NSHVC_LINE_M7_D,
        [LINE_GROUND_X] = NSHVC_LINE_M7_SCROLL_X,
        [LINE_GROUND_Y] = NSHVC_LINE_M7_SCROLL_Y,
        [LINE_GROUND_CENTRE_X] = NSHVC_LINE_M7_CENTRE_X,
        [LINE_GROUND_CENTRE_Y] = NSHVC_LINE_M7_CENTRE_Y,
        [LINE_SUM_LAYERS] = NSHVC_LINE_BLEND_LAYERS
    };

    switch (e) {
    case LINE_SCROLL_X_1:
    case LINE_SCROLL_X_2:
    case LINE_SCROLL_X_3:
        value = engine_scroll_x((int)(e - LINE_SCROLL_X_1), value);
        break;
    case LINE_SCROLL_Y_1:
    case LINE_SCROLL_Y_2:
    case LINE_SCROLL_Y_3:
        value = engine_scroll_y((int)(e - LINE_SCROLL_Y_1), value);
        break;
    case LINE_GROUND_Y:
        value -= frame.above;
        break;
    case LINE_WINDOW_1_LEFT:
    case LINE_WINDOW_2_LEFT:
        value = left_edge(value);
        break;
    case LINE_WINDOW_1_RIGHT:
    case LINE_WINDOW_2_RIGHT:
        value = right_edge(value);
        break;
    default:
        break;
    }

    switch (e) {
    case LINE_MAIN:
        line_shows(line, false, value);
        break;
    case LINE_SUB:
        line_shows(line, true, value);
        break;
    case LINE_MOSAIC:
        for (int i = 0; i < LAYERS; i++) {
            if (picture.mosaic_layers >> i & 1)
                nshvc_line((u32)line, (nshvc_line_field)(NSHVC_LINE_MOSAIC + i), value);
        }
        break;
    default:
        nshvc_line((u32)line, (nshvc_line_field)fields[e], value);
        break;
    }
}

/* A value goes to the engine where it differs from that of the line above, for it holds until the next. */
static void draw_line_effects(void)
{
    for (int e = 0; e < LINE_EFFECTS; e++) {
        const EffectLines *lines = &effects[e];
        bool any = false, sent = true;
        s32 now = 0;

        if (!lines->used)
            continue;
        for (int i = 0; i < ALL_LINES; i++) {
            int line = i - VIEW_Y_MOST + frame.above;

            if (lines->set[i] && (!any || lines->value[i] != now)) {
                any = true;
                sent = false;
                now = lines->value[i];
            }
            if (!sent && line >= 0) {
                line_changes(line, (LineEffect)e, now);
                sent = true;
            }
        }
    }
}

static void draw_line_colours(void)
{
    for (int line = 0; line < LINES; line++) {
        const LineColours *at = &line_colours[line];

        for (int colour = 0, left = at->count; left > 0; colour++) {
            if (at->set[colour]) {
                nshvc_line((u32)(line + frame.above), (nshvc_line_field)(NSHVC_LINE_PALETTE + colour), at->value[colour]);
                left--;
            }
        }
    }
}

/*
 * @routine C0:C1CF ScreenLineInterrupt
 * WHAT IT DOES: On a map whose ground turns, shows the status line's layer and the sprites alone below the ground.
 */
static void end_ground(void)
{
    int line = picture.ground_ends + view.y + frame.above;

    if (picture.ground_ends >= LINES)
        return;
    nshvc_line((u32)line, NSHVC_LINE_MODE, 1);
    nshvc_line((u32)line, NSHVC_LINE_BG3_PRIORITY, 1);
    line_shows(line, false, SHOW_3 | SHOW_SPRITES);
}

/* The status line, from row 24 of the text's layer on, goes to the foot of the view, and nothing stands where it was. */
static void put_foot_apart(void)
{
    enum { TEXT = 2, FOOT = 24 * TEXT_DOTS - 1 };       /* row 1 is on line 0 */
    int line = FOOT + frame.above;

    nshvc_line((u32)line, (nshvc_line_field)(NSHVC_LINE_SCROLL_Y + TEXT), -line);
    nshvc_line((u32)(line + view.y), (nshvc_line_field)(NSHVC_LINE_SCROLL_Y + TEXT), engine_scroll_y(TEXT, 0) - view.y);
}

/* In the menus the background alone fills a larger view. */
static nshvc_limits limits_now(void)
{
    nshvc_limits limits = { .sprite_wrap = 1 };         /* a sprite at 240 to 255 comes in at the top */

    if (shows_painting())
        limits.layer_clip[1] = limits.layer_clip[2] = 1;
    else if (screen == SCREEN_MENU)
        limits.layer_clip[1] = limits.layer_clip[SPRITE_LAYER] = 1;
    else if (!is_fixed() && view.y != 0)
        limits.sprite_wrap = 0;
    if (frame.on_map && view.y != 0 && !frame.foot_apart)
        limits.layer_clip[2] = 1;
    return limits;
}

void video_draw(void)
{
    const ScreenForm *form = &screen_forms[screen];
    nshvc_limits limits;
    nshvc_screen shown = {
        .width = SCREEN_ACROSS + 2 * view.x, .height = SCREEN_DOWN + 2 * view.y, .aspect = view.shape,
        .brightness = picture.brightness, .blank = picture.dark
    };

    if (picture.brightness > FULL_BRIGHT)
        stop("brightness %d", picture.brightness);
    if (screen == SCREEN_TITLE)
        painting_prepare();
    lay_frame();
    limits = limits_now();
    shown.origin_x = view.x;
    shown.origin_y = view.y - frame.above;
    if (is_fixed()) {
        shown.show_left = view.x;
        shown.show_right = view.x + SCREEN_ACROSS;
        shown.show_top = view.y;
        shown.show_bottom = view.y + SCREEN_DOWN;
    }
    nshvc_screen_set(&shown);
    nshvc_limits_set(&limits);
    nshvc_mode_set(picture.mode, picture.text_in_front, 0);
    draw_layers(form);
    draw_ground(form);
    draw_sprites(form);
    draw_windows_and_sums();
    draw_line_effects();
    draw_line_colours();
    if (screen == SCREEN_TURNED_MAP)
        end_ground();
    if (frame.foot_apart)
        put_foot_apart();
}
