/* video.c: the picture as the game sets it, handed to the engine. */
#include "video/video.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nshvc/nshvc.h"

enum { COLOURS = 256, LAYERS = 4, TILE_DOTS = 64, TILE_LINES = 8, FULL_BRIGHT = 15 };
enum { SPRITE_LAYER = 4 };      /* the sprites' place behind the four layers where the engine counts both together */
enum { NO_SET = TILE_SETS, NO_MAP = TILE_MAPS };

Picture picture;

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
    [TILES_TITLE_GROUND] = { 256, 8, 0 }
};
static nshvc_tiles sets[TILE_SETS];
static u8 *tiles_given[TILE_SETS];      /* each set as it was given: the engine takes whole tiles, the game changes some by parts */

static void check_tiles(TileSet set, int first, int count)
{
    if ((unsigned)set >= TILE_SETS)
        stop("there is no tile set %d", (int)set);
    if (first < 0 || count < 0 || first + count > set_forms[set].tiles)
        stop("tiles %d to %d of tile set %d, which has %d", first, first + count - 1, (int)set, set_forms[set].tiles);
}

static int tile_bytes(TileSet set) { return set_forms[set].planes * TILE_LINES; }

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
    if (set_forms[set].bits != 8)
        stop("tile set %d does not take a byte a dot", (int)set);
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
    [MAP_FLIGHT_1] = { 64, 32 },
    [MAP_FLIGHT_2] = { 64, 32 },
    [MAP_GROUND] = { 128, 128 },
    [MAP_WORLD] = { 32, 32 },
    [MAP_TITLE_1] = { 32, 32 },
    [MAP_TITLE_2] = { 32, 32 },
    [MAP_TITLE_3] = { 64, 32 },
    [MAP_TITLE_GROUND] = { 128, 128 }
};
enum { WIDEST = 128 };
static nshvc_map maps[TILE_MAPS];
static u16 map_words[TILE_MAPS][WIDEST * WIDEST];       /* what stands in them, for whoever changes one half of a word */

static void check_map(TileMap map, int x, int y, int w, int h)
{
    if ((unsigned)map >= TILE_MAPS)
        stop("there is no tile map %d", (int)map);
    if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > map_forms[map].width || y + h > map_forms[map].height)
        stop("%d by %d fields at %d, %d of tile map %d, which is %d by %d", w, h, x, y, (int)map, map_forms[map].width,
             map_forms[map].height);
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
    nshvc_map_write_snes(maps[map], (u32)x, (u32)y, (u32)w, 1, map_row(map, x, y));
}

void video_map(TileMap map, int x, int y, int w, int h, const u16 *words)
{
    check_map(map, x, y, w, h);
    for (int row = 0; row < h; row++) {
        memcpy(map_row(map, x, y + row), (const u8 *)words + (size_t)row * (size_t)w * sizeof(u16), (size_t)w * sizeof(u16));
        show_row(map, x, y + row, w);
    }
}

void video_map_fill(TileMap map, u16 word)
{
    check_map(map, 0, 0, 1, 1);
    for (int y = 0; y < map_forms[map].height; y++) {
        for (int x = 0; x < map_forms[map].width; x++)
            *map_row(map, x, y) = word;
        show_row(map, 0, y, map_forms[map].width);
    }
}

void video_map_tiles(TileMap map, int x, int y, int w, int h, const u8 *tiles)
{
    check_map(map, x, y, w, h);
    for (int row = 0; row < h; row++) {
        u16 *to = map_row(map, x, y + row);

        for (int column = 0; column < w; column++)
            to[column] = (u16)((to[column] & 0xFF00) | *tiles++);
        show_row(map, x, y + row, w);
    }
}

void video_map_look(TileMap map, int x, int y, int w, int h, u8 look)
{
    check_map(map, x, y, w, h);
    for (int row = 0; row < h; row++) {
        u16 *to = map_row(map, x, y + row);

        for (int column = 0; column < w; column++)
            to[column] = (u16)(look << 8 | (to[column] & 0x00FF));
        show_row(map, x, y + row, w);
    }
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

void video_colours(int first, int count, const u16 *colours)
{
    if (first < 0 || count < 0 || first + count > COLOURS)
        stop("colours %d to %d", first, first + count - 1);
    nshvc_palette_write((u32)first, (u32)count, colours);
}

static Sprite sprites[SPRITES];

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
static Screen screen;
static bool logo_shown;

void video_logo(bool shown) { logo_shown = shown; }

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

typedef struct EffectLines { bool used; bool set[LINES]; s32 value[LINES]; } EffectLines;
static EffectLines effects[LINE_EFFECTS];

/* The colours that change on a line; most lines have none. */
typedef struct LineColours { int count; bool set[COLOURS]; u16 value[COLOURS]; } LineColours;
static LineColours line_colours[LINES];

static void check_lines(LineEffect e, int first, int count)
{
    if ((unsigned)e >= LINE_EFFECTS)
        stop("there is no line effect %d", (int)e);
    if (first < 0 || count < 0 || first + count > LINES)
        stop("lines %d to %d of line effect %d", first, first + count - 1, (int)e);
}

void video_lines(LineEffect e, int first, int count, const s32 *values)
{
    check_lines(e, first, count);
    for (int i = 0; i < count; i++) {
        effects[e].set[first + i] = true;
        effects[e].value[first + i] = values[i];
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

void video_init(void)
{
    static const u16 black[COLOURS];

    for (int i = 0; i < TILE_SETS; i++) {
        if (is_fine((TileSet)i))
            sets[i] = nshvc_tiles_create(4, (u32)(set_forms[i].tiles * quarters((TileSet)i)), FINE);
        else
            sets[i] = nshvc_tiles_create(set_forms[i].bits, set_forms[i].tiles, 1);
        tiles_given[i] = calloc((size_t)set_forms[i].tiles, (size_t)tile_bytes((TileSet)i) + 1);
        if (tiles_given[i] == NULL)
            stop("no memory for tile set %d", i);
    }
    for (int i = 0; i < TILE_MAPS; i++) {
        maps[i] = nshvc_map_create(map_forms[i].width, map_forms[i].height);
        video_map_fill((TileMap)i, 0);
    }
    for (int i = 0; i < SPRITES; i++)
        sprites[i] = (Sprite){ .y = SPRITE_OFF };
    video_colours(0, COLOURS, black);
    picture = (Picture){ .dark = true, .mosaic = 1 };
    video_plain();
    video_screen(SCREEN_TITLE);
}

static void draw_layers(const ScreenForm *form)
{
    for (int i = 0; i < LAYERS; i++) {
        nshvc_layer layer = {
            .enabled_main = picture.main >> i & 1,
            .enabled_sub = picture.sub >> i & 1,
            .tile_size = 8,
            .scroll_x = picture.scroll[i].x,
            .scroll_y = picture.scroll[i].y,
            .mosaic = picture.mosaic_layers >> i & 1 ? picture.mosaic : 1,
            .wrap = 1,
            .direct_colour = picture.direct_colours
        };
        TileMap map = form->layer_maps[i];

        if (form->layer_sets[i] != NO_SET) {
            if (map == MAP_TEXT && logo_shown)
                map = MAP_LOGO;
            layer.tiles = sets[form->layer_sets[i]];
            layer.map = maps[map];
        }
        nshvc_layer_set((u8)i, &layer);
    }
}

static void draw_ground(const ScreenForm *form)
{
    nshvc_mode7 ground = {
        .a = picture.ground.a, .b = picture.ground.b, .c = picture.ground.c, .d = picture.ground.d,
        .centre_x = picture.ground.centre_x, .centre_y = picture.ground.centre_y,
        .scroll_x = picture.ground.x, .scroll_y = picture.ground.y,
        .outside = picture.ground.outside,
        .flip_x = picture.ground.flip_x, .flip_y = picture.ground.flip_y
    };

    if (form->ground_set != NO_SET) {
        ground.tiles = sets[form->ground_set];
        ground.map = maps[form->ground_map];
    }
    nshvc_mode7_set(&ground);
}

static void draw_sprites(const ScreenForm *form)
{
    enum { TILE = 0x01FF, PALETTE_AT = 9, PRIORITY_AT = 12, ACROSS = 0x4000, DOWN = 0x8000 };
    nshvc_sprite list[SPRITES];
    int count = 0;

    for (int i = 0; i < SPRITES; i++) {
        const Sprite *s = &sprites[i];
        u8 size = s->large ? picture.large_sprite : picture.small_sprite;

        if (s->y == SPRITE_OFF)
            continue;
        list[count++] = (nshvc_sprite){
            .x = s->x, .y = s->y, .width = size, .height = size,
            .tiles = sets[s->effect ? TILES_EFFECT : form->sprite_set],
            .tile = s->look & TILE,
            .palette = s->look >> PALETTE_AT & 7,
            .priority = s->look >> PRIORITY_AT & 3,
            .hflip = (s->look & ACROSS) != 0,
            .vflip = (s->look & DOWN) != 0
        };
    }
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

static void draw_windows_and_sums(void)
{
    nshvc_windows windows = { 0 };
    nshvc_blend sums = {
        .subtract = picture.subtract, .half = picture.half, .use_fixed = !picture.add_sub_screen,
        .layers = picture.sum_layers, .clip = picture.clip, .prevent = picture.prevent, .fixed_bgr15 = picture.fixed_colour
    };

    for (int i = 0; i < COUNT(picture.window); i++)
        windows.w[i] = (nshvc_window){ picture.window[i].left, picture.window[i].right };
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
        bool any = false;
        s32 now = 0;

        if (!lines->used)
            continue;
        for (int line = 0; line < LINES; line++) {
            if (!lines->set[line] || (any && lines->value[line] == now))
                continue;
            any = true;
            now = lines->value[line];
            line_changes(line, (LineEffect)e, now);
        }
    }
}

static void draw_line_colours(void)
{
    for (int line = 0; line < LINES; line++) {
        const LineColours *at = &line_colours[line];

        for (int colour = 0, left = at->count; left > 0; colour++) {
            if (at->set[colour]) {
                nshvc_line((u32)line, (nshvc_line_field)(NSHVC_LINE_PALETTE + colour), at->value[colour]);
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
    if (picture.ground_ends >= LINES)
        return;
    nshvc_line(picture.ground_ends, NSHVC_LINE_MODE, 1);
    nshvc_line(picture.ground_ends, NSHVC_LINE_BG3_PRIORITY, 1);
    line_shows(picture.ground_ends, false, SHOW_3 | SHOW_SPRITES);
}

void video_draw(void)
{
    static const nshvc_limits limits = { .sprite_wrap = 1 };    /* a sprite at 240 to 255 comes in at the top */
    const ScreenForm *form = &screen_forms[screen];
    nshvc_screen shown = { .brightness = picture.brightness, .blank = picture.dark };

    if (picture.brightness > FULL_BRIGHT)
        stop("brightness %d", picture.brightness);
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
}
