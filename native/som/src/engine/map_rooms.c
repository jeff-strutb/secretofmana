/*
 * map_rooms.c: which fields of a map are seen beside the original's screen.
 *
 * Every map of the game joins up with itself at its edges, and many hold several rooms with one colour between them, which the original never
 * showed together. So it is found out where the heroes can go, which screens the original could show them there, and what of the rest
 * belongs to the same place. docs/som/native/VIEW.md tells the rules in order.
 *
 * All of it goes by one layer, the home of the heroes: most often the first, on some maps the second, before which clouds or nothing at all
 * hang. The other layer belongs to it if both stand still on the map.
 */
#include "engine/map_rooms.h"

#include <string.h>

#include "engine/map_beyond.h"
#include "engine/map_night.h"
#include "engine/map_parts.h"
#include "engine/map_return.h"
#include "engine/objects.h"
#include "video/video.h"

enum { NEW_TILES = 192 };               /* the numbers from here on are copies of others, see map_tile_copies.c */
enum { AROUND = BEYOND, WIDEST = BEYOND_WIDEST };
enum { SCREEN_COLUMNS = 17, SCREEN_ROWS = 15 };
enum { PLACES_ACROSS = 10, PLACES_DOWN = 7 };
enum { CELLS = MAP_FIELDS * MAP_FIELDS };
enum { MOST_STARTS = 8 };

typedef bool Marks[MAP_FIELDS][MAP_FIELDS];             /* [row][column] */
typedef struct Start { u8 plane, column, row; } Start;

static KEEP struct {
    bool made;
    int width, height;                  /* of the map, in fields */
    bool loops_across, loops_down;
    bool holds[LAYERS];                 /* the layers that make up the rooms: the home, and the other if it goes with it */
    int layer_width[LAYERS], layer_height[LAYERS];
    MapField drawn[LAYERS];             /* the size of a layer up to its last column and row that are not empty */
    bool joins_down[LAYERS];            /* a layer's first row goes on where its last one ends */
    int plain_from[LAYERS];             /* from this row on it is one single tile, 0 if it is not */
    bool goes_up[LAYERS][MAP_FIELDS];   /* the first rows show the same tile */
    int blank[SIDES];                   /* lines at the map's edges that were left empty beside ground that goes on */
    Marks reached[LAYERS];              /* by plane: the heroes can get there */
    Marks entered;                      /* some door of the map leads to it */
    bool seen[WIDEST][WIDEST];          /* the original could show this place; AROUND is the map's first field */
    bool well_seen[WIDEST][WIDEST];     /* and not only near the edge of its screen */
    bool has_empty, covers;             /* there is a field that stands for nothing; what does not belong here is covered with it */
    MapField empty;
    MapField cover;                     /* what is laid over the rest: the like of it that is seen round the heroes */
    Marks kept;
    FieldSeen fields[WIDEST][WIDEST];
} map;

/* Where the heroes were first seen, for each part of the map that hangs together. They stay when the map's fields change. */
static KEEP Start starts[MOST_STARTS];
static KEEP int start_count;
static KEEP int home;                   /* the layer; it too stays */

/* What can be told of a tile by its picture. */
typedef struct TileLook {
    u8 same;                            /* itself, or for a copy the first one with the same picture */
    u8 in_front;                        /* a bit for each quarter that is in front of the other layer */
    bool plain;                         /* each quarter has one colour alone */
    bool opaque;                        /* nothing behind it is seen */
    s16 edges[SIDES];                   /* the one colour along a side, 0 if one sees through; or MIXED */
} TileLook;

enum { MIXED = -1, TILE_SIDE = 8, QUARTERS = 4 };
enum { BEHIND = 0x100, LOOKS = 0x20000 };               /* in place of a tile of the second layer that the first hides */

static KEEP TileLook tile_looks[LAYERS][MAP_TILES];

/* ---- the tiles ---- */

/* Gives the dots of a field's picture as numbers of colours, 0 where one sees through; false for tiles that move. */
static bool read_dots(const TilePicture *shown, u8 dots[FIELD_DOTS][FIELD_DOTS])
{
    enum { NUMBER = 0x03FF, PALETTE_SHIFT = 10, PALETTE = 7, FLIP_X = 0x4000, FLIP_Y = 0x8000, PLANES = 4, MAP_TILE_COUNT = 896 };
    const u16 words[QUARTERS] = { shown->upper_left, shown->upper_right, shown->lower_left, shown->lower_right };

    for (int quarter = 0; quarter < QUARTERS; quarter++) {
        int word = words[quarter];

        if ((word & NUMBER) >= MAP_TILE_COUNT)
            return false;
        const u8 *tile = MapTileDots(word & NUMBER);
        for (int i = 0; i < TILE_SIDE * TILE_SIDE; i++) {
            int x = i % TILE_SIDE, y = i / TILE_SIDE, colour = 0;
            int bit = word & FLIP_X ? x : TILE_SIDE - 1 - x, line = word & FLIP_Y ? TILE_SIDE - 1 - y : y;

            for (int plane = 0; plane < PLANES; plane++)
                colour |= (tile[plane / 2 * TILE_SIDE * 2 + line * 2 + plane % 2] >> bit & 1) << plane;
            if (colour != 0)
                colour += (word >> PALETTE_SHIFT & PALETTE) << PLANES;
            dots[quarter / 2 * TILE_SIDE + y][quarter % 2 * TILE_SIDE + x] = (u8)colour;
        }
    }
    return true;
}

static int edge_of(u8 dots[FIELD_DOTS][FIELD_DOTS], Side side)
{
    enum { LAST = FIELD_DOTS - 1 };
    int first = -1;

    for (int i = 0; i < FIELD_DOTS; i++) {
        int x = side == LEFT_SIDE ? 0 : side == RIGHT_SIDE ? LAST : i;
        int y = side == UPPER_SIDE ? 0 : side == LOWER_SIDE ? LAST : i;

        if (first >= 0 && dots[y][x] != first)
            return MIXED;
        first = dots[y][x];
    }
    return first;
}

static void look_at_tile(TileLook *look, const TilePicture *shown)
{
    enum { IN_FRONT = 0x2000 };
    const u16 words[QUARTERS] = { shown->upper_left, shown->upper_right, shown->lower_left, shown->lower_right };
    u8 dots[FIELD_DOTS][FIELD_DOTS];
    bool still = read_dots(shown, dots);

    look->in_front = 0;
    for (int quarter = 0; quarter < QUARTERS; quarter++)
        look->in_front |= (u8)((words[quarter] & IN_FRONT ? 1 : 0) << quarter);
    look->plain = still;
    look->opaque = still;
    for (int side = 0; side < SIDES; side++)
        look->edges[side] = (s16)(still ? edge_of(dots, (Side)side) : MIXED);
    for (int y = 0; still && y < FIELD_DOTS; y++) {
        for (int x = 0; x < FIELD_DOTS; x++) {
            look->plain = look->plain && dots[y][x] == dots[y / TILE_SIDE * TILE_SIDE][x / TILE_SIDE * TILE_SIDE];
            look->opaque = look->opaque && dots[y][x] != 0;
        }
    }
}

static void look_at_tiles(void)
{
    for (int i = 0; i < LAYERS; i++) {
        const TilePicture *pictures = MapLayerOf(i).pictures;

        for (int tile = 0; tile < MAP_TILES; tile++) {
            int same = tile < NEW_TILES ? tile : 0;

            while (same < tile && memcmp(&pictures[same], &pictures[tile], sizeof *pictures) != 0)
                same++;
            look_at_tile(&tile_looks[i][tile], &pictures[tile]);
            tile_looks[i][tile].same = (u8)same;
        }
    }
}

/* ---- the fields ---- */

/* The first layer hides the second one's tile: it is opaque and in front of it, and the second is not mixed in. */
static bool is_hidden_behind(const TileLook *first, const TileLook *second)
{
    if (!(g.map_main_screens & SHOW_1) || (g.map_sub_screens & SHOW_2))
        return false;
    return first->opaque && (second->in_front & ~first->in_front) == 0;
}

/* The tile of a layer at a field of the map. The layer that is not the home can have another size and comes round by itself. */
static int tile_of(int layer, int column, int row)
{
    if (column >= map.layer_width[layer])
        column %= map.layer_width[layer];
    if (row >= map.layer_height[layer])
        row %= map.layer_height[layer];
    return layer == FIRST_LAYER ? g.map_fields[row][column] : g.map_second_fields[row][column];
}

/* What a field looks like, both layers in one number. */
static int look_at(int column, int row)
{
    const TileLook *first = NULL, *second = NULL;

    if (map.holds[FIRST_LAYER])
        first = &tile_looks[FIRST_LAYER][tile_of(FIRST_LAYER, column, row)];
    if (map.holds[SECOND_LAYER])
        second = &tile_looks[SECOND_LAYER][tile_of(SECOND_LAYER, column, row)];
    if (second == NULL)
        return first->same;
    if (first == NULL)
        return second->same << 8;
    return first->same | (is_hidden_behind(first, second) ? BEHIND : second->same) << 8;
}

/* The one colour along a side of a field, or MIXED. */
static int edge_at(int column, int row, Side side)
{
    enum { SECOND_SHIFT = 8 };
    int shown = g.map_main_screens | g.map_sub_screens, look = look_at(column, row);
    int first = map.holds[FIRST_LAYER] && (shown & SHOW_1) ? tile_looks[FIRST_LAYER][look & 0xFF].edges[side] : 0;

    if (!map.holds[SECOND_LAYER] || !(shown & SHOW_2) || look >> 8 == BEHIND || first == MIXED)
        return first;

    int second = tile_looks[SECOND_LAYER][look >> 8].edges[side];
    return second == MIXED ? MIXED : first | second << SECOND_SHIFT;
}

/* Goes on round the map; false where it does not join up. */
static bool step_onto(int *at, int size, bool loops)
{
    if (loops)
        *at = (*at + size) % size;
    return *at >= 0 && *at < size;
}

/* ---- where the heroes can go ---- */

static bool can_be_walked(int plane, int column, int row)
{
    enum { WALL = 3 };

    if (map.layer_width[plane] == 0 || map.layer_height[plane] == 0)
        return false;
    return (MapLayerOf(plane).grounds[tile_of(plane, column, row)].flags & GROUND_PLANE) != WALL;
}

/* A field where something happens to who steps on it: most often a way out. The fields with a tile of their own have the numbers behind. */
static bool has_event(int plane, int column, int row)
{
    return tile_of(plane, column, row) >= NEW_TILES - (g.map_header_marks & MAP_EVENT_FIELDS);
}

static const struct { s8 across, down; } four_ways[4] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };

/* Goes over the edge only where the map is a loop. */
static bool step_over(int *column, int *row)
{
    return step_onto(column, map.width, map.loops_across) && step_onto(row, map.height, map.loops_down);
}

/* Marks everything that can be walked to from a field. A field with an event is reached, but may lead elsewhere. */
static void walk_from(Marks marks[LAYERS], int plane, int column, int row)
{
    static struct { u8 plane, column, row; } waiting[CELLS * LAYERS];
    int count = 0;

    if (marks[plane][row][column] || !can_be_walked(plane, column, row))
        return;
    marks[plane][row][column] = true;
    waiting[count].plane = (u8)plane;
    waiting[count].column = (u8)column;
    waiting[count++].row = (u8)row;
    while (count > 0) {
        count--;
        plane = waiting[count].plane;
        column = waiting[count].column;
        row = waiting[count].row;

        MapLayer layer = MapLayerOf(plane);
        int tile = tile_of(plane, column, row);
        bool event = tile < NEW_TILES && has_event(plane, column, row);

        for (int i = 0; i <= COUNT(four_ways); i++) {
            int to_plane = plane, x = column, y = row;

            if (i == COUNT(four_ways)) {
                if (!(layer.grounds[tile].flags & GROUND_BETWEEN_PLANES))
                    continue;
                to_plane = plane ^ 1;
            } else {
                if (event)
                    continue;
                x += four_ways[i].across;
                y += four_ways[i].down;
                if (!step_over(&x, &y))
                    continue;
            }
            if (marks[to_plane][y][x] || !can_be_walked(to_plane, x, y))
                continue;
            marks[to_plane][y][x] = true;
            waiting[count].plane = (u8)to_plane;
            waiting[count].column = (u8)x;
            waiting[count++].row = (u8)y;
        }
    }
}

/* Whether a flood has come to a field. Where the second layer is the home the first is no ground of any room. */
static bool is_marked(Marks marks[LAYERS], int column, int row)
{
    return marks[SECOND_LAYER][row][column] || (home == FIRST_LAYER && marks[FIRST_LAYER][row][column]);
}

static bool is_reached(int column, int row) { return is_marked(map.reached, column, row); }

/* A wall for one at this level of his plane: that of the ground he came from, as in object_step_check.c. */
static bool is_wall_at(int plane, int level, int column, int row)
{
    enum { WALL = 3 };

    if (map.layer_width[plane] == 0 || map.layer_height[plane] == 0)
        return true;
    int ground = MapLayerOf(plane).grounds[tile_of(plane, column, row)].flags & GROUND_PLANE;
    return ground == WALL || (ground != 0 && (ground ^ level) == WALL);
}

/* Where somebody can go from a field without ever stepping over the map's edge. Stricter than walk_from(): it tells the levels apart. */
static void walk_inside(Marks marks[LAYERS], int plane, int column, int row)
{
    enum { LEVELS = 4 };
    static struct { u8 plane, level, column, row; } waiting[CELLS * LAYERS * LEVELS];
    static bool been[LAYERS][LEVELS][MAP_FIELDS][MAP_FIELDS];
    int count = 1;

    memset(been, 0, sizeof been);
    waiting[0].plane = (u8)plane;
    waiting[0].level = 0;
    waiting[0].column = (u8)column;
    waiting[0].row = (u8)row;
    been[plane][0][row][column] = true;
    while (count > 0) {
        count--;
        plane = waiting[count].plane;
        column = waiting[count].column;
        row = waiting[count].row;

        int level = waiting[count].level, tile = tile_of(plane, column, row);
        int flags = MapLayerOf(plane).grounds[tile].flags;
        bool event = tile < NEW_TILES && has_event(plane, column, row);

        marks[plane][row][column] = true;
        for (int i = 0; i <= COUNT(four_ways); i++) {
            int to_plane = plane, x = column, y = row;

            if (i == COUNT(four_ways)) {
                if (!(flags & GROUND_BETWEEN_PLANES))
                    continue;
                to_plane = plane ^ 1;
            } else {
                x += four_ways[i].across;
                y += four_ways[i].down;
                if (event || x < 0 || x >= map.width || y < 0 || y >= map.height)
                    continue;
            }
            if (is_wall_at(to_plane, to_plane == plane ? level : 0, x, y))
                continue;

            int ground = MapLayerOf(to_plane).grounds[tile_of(to_plane, x, y)].flags & GROUND_PLANE;
            int to_level = ground != 0 ? ground : level;
            if (been[to_plane][to_level][y][x])
                continue;
            been[to_plane][to_level][y][x] = true;
            waiting[count].plane = (u8)to_plane;
            waiting[count].level = (u8)to_level;
            waiting[count].column = (u8)x;
            waiting[count++].row = (u8)y;
        }
    }
}

/* Whether two fields stand side by side somewhere on the map, the second behind or below the first. */
static bool are_neighbours(int one, int other, int across, int down)
{
    for (int row = 0; row + down < map.height; row++) {
        for (int column = 0; column + across < map.width; column++) {
            if (look_at(column, row) == one && look_at(column + across, row + down) == other)
                return true;
        }
    }
    return false;
}

/* The picture goes on over the edge: most of what would meet there does so elsewhere on the map too. */
static bool edges_fit(bool across)
{
    enum { PARTS = 5, MOST_PARTS = 3 };
    int length = across ? map.height : map.width, fit = 0;

    for (int i = 0; i < length; i++)
        fit += across ? are_neighbours(look_at(map.width - 1, i), look_at(0, i), 1, 0)
                      : are_neighbours(look_at(i, map.height - 1), look_at(i, 0), 0, 1);
    return fit * PARTS >= length * MOST_PARTS;
}

/* The map is a loop where somebody who begins here can go over all of an edge and comes in at the other, and the edges fit. A way out at one
   edge and another at the other are no loop, though the original's map joins up there too. True if it is one that was not known yet. */
static bool find_loops(int plane, int column, int row)
{
    static Marks inside[LAYERS];
    bool across = map.loops_across, down = map.loops_down;
    int both = 0;

    memset(inside, 0, sizeof inside);
    walk_inside(inside, plane, column, row);
    for (int y = 0; y < map.height; y++)
        both += is_marked(inside, 0, y) && is_marked(inside, map.width - 1, y);
    map.loops_across = across || (both == map.height && edges_fit(true));
    both = 0;
    for (int x = 0; x < map.width; x++)
        both += is_marked(inside, x, 0) && is_marked(inside, x, map.height - 1);
    map.loops_down = down || (both == map.width && edges_fit(false));
    return map.loops_across != across || map.loops_down != down;
}

/* Any place some door of the game leads to on this map. */
static void find_entered(void)
{
    enum { DOORS = 1024, DOOR_BYTES = 4 };
    static Marks marks[LAYERS];

    memset(marks, 0, sizeof marks);
    for (int door = 0; door < DOORS; door++) {
        const u8 *at = &data.doors[door * DOOR_BYTES];

        if ((at[0] | (at[1] & 1) << 8) == g.map_number)
            walk_from(marks, at[2] & 1, (at[1] >> 1) % map.width, (at[2] >> 1) % map.height);
    }
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++)
            map.entered[row][column] = is_marked(marks, column, row);
    }
}

/* ---- what the original could show ---- */

static bool *seen_at(int column, int row) { return &map.seen[AROUND + row][AROUND + column]; }

static bool is_around(int column, int row)
{
    return column >= -AROUND && column < map.width + AROUND && row >= -AROUND && row < map.height + AROUND;
}

static bool is_on_map(int column, int row) { return column >= 0 && column < map.width && row >= 0 && row < map.height; }

/* A place that the original could show. Where the map is a loop it is noted on the map itself. */
static bool was_seen(int column, int row)
{
    if (map.loops_across)
        column = (column % map.width + map.width) % map.width;
    if (map.loops_down)
        row = (row % map.height + map.height) % map.height;
    return is_around(column, row) && *seen_at(column, row);
}

/* Notes a whole screen; true if some of it is new. */
static bool note_screen(int column, int row)
{
    enum { RIM_ACROSS = 4, RIM_DOWN = 3 };
    bool any = false;

    for (int down = 0; down < SCREEN_ROWS; down++) {
        for (int across = 0; across < SCREEN_COLUMNS; across++) {
            int x = column + across, y = row + down;

            if (map.loops_across)
                x = (x % map.width + map.width) % map.width;
            if (map.loops_down)
                y = (y % map.height + map.height) % map.height;
            if (!is_around(x, y))
                continue;

            bool *seen = seen_at(x, y), *well = &map.well_seen[AROUND + y][AROUND + x];
            bool inside = across >= RIM_ACROSS && across < SCREEN_COLUMNS - RIM_ACROSS && down >= RIM_DOWN && down < SCREEN_ROWS - RIM_DOWN;

            any = any || !*seen || (inside && !*well);
            *seen = true;
            *well = *well || inside;
        }
    }
    return any;
}

static int clamped(int at, int most) { return at < 0 ? 0 : at > most ? most : at; }

/*
 * Every screen that can come up while the heroes walk over the fields they reach. A hero can stand at ten places across the screen and at
 * seven down, 16 dots apart; when he goes on at the outermost the screen goes with him. All that can happen is gone through field by field.
 */
static void find_screens(void)
{
    enum { FIRST_X = 56, FIRST_Y = 72, MIDDLE = 8, START_ACROSS = 4, START_DOWN = 2, KINDS = PLACES_ACROSS * PLACES_DOWN };
    static bool been[CELLS * KINDS];
    static u32 waiting[CELLS * KINDS];
    static bool noted[WIDEST][WIDEST];          /* the screens with this corner */
    int count = 0;

    memset(been, 0, sizeof been);
    memset(noted, 0, sizeof noted);
    for (int i = 0; i < start_count; i++) {
        u32 state = (u32)((starts[i].row * MAP_FIELDS + starts[i].column) * KINDS + START_DOWN * PLACES_ACROSS + START_ACROSS);

        if (!been[state]) {
            been[state] = true;
            waiting[count++] = state;
        }
    }
    while (count > 0) {
        u32 state = waiting[--count];
        int across = (int)(state % PLACES_ACROSS), down = (int)(state / PLACES_ACROSS % PLACES_DOWN);
        int column = (int)(state / KINDS % MAP_FIELDS), row = (int)(state / KINDS / MAP_FIELDS);

        int left = column - across + (MIDDLE - FIRST_X) / FIELD_DOTS;
        int upper = row - down + (MIDDLE - FIRST_Y) / FIELD_DOTS;

        if (!noted[AROUND + upper][AROUND + left]) {
            noted[AROUND + upper][AROUND + left] = true;
            note_screen(left, upper);
        }
        for (int i = 0; i < COUNT(four_ways); i++) {
            int x = column + four_ways[i].across, y = row + four_ways[i].down;

            if (!step_onto(&x, map.width, map.loops_across) || !step_onto(&y, map.height, map.loops_down) || !is_reached(x, y))
                continue;

            int to_across = clamped(across + four_ways[i].across, PLACES_ACROSS - 1);
            int to_down = clamped(down + four_ways[i].down, PLACES_DOWN - 1);
            u32 to = (u32)((y * MAP_FIELDS + x) * KINDS + to_down * PLACES_ACROSS + to_across);

            if (!been[to]) {
                been[to] = true;
                waiting[count++] = to;
            }
        }
    }
}

/* ---- the field that stands for nothing ---- */

/* The field that is there most often, among those counted, and out of the count from then on. */
static int take_most(int counts[], int *how_often)
{
    int most = 0;

    for (int look = 1; look < LOOKS; look++) {
        if (counts[look] > counts[most])
            most = look;
    }
    *how_often = counts[most];
    counts[most] = 0;
    return most;
}

static bool can_be_empty(int look)
{
    int shown = g.map_main_screens | g.map_sub_screens;

    if (map.holds[FIRST_LAYER] && (shown & SHOW_1) && !tile_looks[FIRST_LAYER][look & 0xFF].plain)
        return false;
    if (!map.holds[SECOND_LAYER] || !(shown & SHOW_2) || look >> 8 == BEHIND)
        return true;
    return tile_looks[SECOND_LAYER][look >> 8].plain;
}

static bool is_rim(int column, int row)
{
    return column < 2 || column >= map.width - 2 || row < 2 || row >= map.height - 2;
}

/* Counts the map's fields, or those of its rim alone. */
static int count_looks(int counts[], bool rim_alone)
{
    int all = 0;

    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            if (rim_alone && !is_rim(column, row))
                continue;
            counts[look_at(column, row)]++;
            all++;
        }
    }
    return all;
}

static MapField first_that_looks(int look)
{
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            if (look_at(column, row) == look)
                return (MapField){ (u8)column, (u8)row };
        }
    }
    return (MapField){ 0, 0 };
}

/* It fills a twentieth of the rim at least, or else a tenth of the map and is one of the three most frequent fields. */
static void find_empty(void)
{
    enum { RIM_SHARE = 20, MAP_SHARE = 10, TRIES = 3 };
    static int counts[LOOKS];
    int found = -1, how_often;

    memset(counts, 0, sizeof counts);
    int all = count_looks(counts, true);
    for (;;) {
        int look = take_most(counts, &how_often);

        if (how_often == 0 || how_often * RIM_SHARE < all)
            break;
        if (can_be_empty(look)) {
            found = look;
            break;
        }
    }
    if (found < 0) {
        memset(counts, 0, sizeof counts);
        all = count_looks(counts, false);
        for (int i = 0; i < TRIES && found < 0; i++) {
            int look = take_most(counts, &how_often);

            if (how_often * MAP_SHARE >= all && can_be_empty(look))
                found = look;
        }
    }
    map.has_empty = found >= 0;
    if (map.has_empty)
        map.empty = first_that_looks(found);
}

/* How often each look was seen, and how often beside itself. */
static u16 seen_times[LOOKS];
static u16 seen_twice[LOOKS];

static void find_seen_looks(void)
{
    memset(seen_times, 0, sizeof seen_times);
    memset(seen_twice, 0, sizeof seen_twice);
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            int look = look_at(column, row);

            if (!was_seen(column, row))
                continue;
            seen_times[look]++;
            if (column + 1 < map.width && look_at(column + 1, row) == look)
                seen_twice[look]++;
        }
    }
}

/* ---- the pieces of the map between the empty fields ---- */

/* A room is drawn with an outline of one colour, and the outlines of two rooms can touch. So fields side by side hang together only if
   something is drawn across the edge between them. What is left over then, bits of outline, goes with the nearest room. */
typedef enum PieceFate { UNDECIDED, STAYS, GOES } PieceFate;
typedef struct RoomPiece {
    int first, count;
    PieceFate fate;
    s8 across, down;                    /* it belongs over this edge, on the other side of the map; 0 for where it stands */
} RoomPiece;

static KEEP MapField members[CELLS];                    /* piece after piece */
static KEEP RoomPiece pieces[CELLS];
static KEEP int piece_count;
static KEEP int piece_of[MAP_FIELDS][MAP_FIELDS];       /* one more than its number; 0 for an empty field */

/* The field stands for nothing: it is the empty one, or the one that stands round the rooms in its place. */
static bool is_nothing(int column, int row)
{
    int look = look_at(column, row);

    return look == look_at(map.empty.column, map.empty.row) || look == look_at(map.cover.column, map.cover.row);
}

/* The next field, round the map where it is a loop or if asked for; false if there is none or an empty one. */
static bool step_to(MapField from, int across, int down, bool over_edges, MapField *to)
{
    int x = from.column + across, y = from.row + down;

    if (!step_onto(&x, map.width, map.loops_across || over_edges) || !step_onto(&y, map.height, map.loops_down || over_edges))
        return false;
    if (is_nothing(x, y))
        return false;
    *to = (MapField){ (u8)x, (u8)y };
    return true;
}

static bool hang_together(MapField one, MapField other, Side side)
{
    static const Side facing[SIDES] = { RIGHT_SIDE, LEFT_SIDE, LOWER_SIDE, UPPER_SIDE };
    int edge = edge_at(one.column, one.row, side);

    if (is_reached(one.column, one.row) && is_reached(other.column, other.row))
        return true;
    return edge == MIXED || edge != edge_at(other.column, other.row, facing[side]);
}

static const struct { s8 across, down; } to_side[SIDES] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };

/* Gathers the piece that a field belongs to, behind the members of those before. */
static void gather_piece(MapField field)
{
    RoomPiece *piece = &pieces[piece_count];
    int first = piece_count == 0 ? 0 : pieces[piece_count - 1].first + pieces[piece_count - 1].count;

    *piece = (RoomPiece){ .first = first, .count = 1 };
    piece_count++;
    members[first] = field;
    piece_of[field.row][field.column] = piece_count;
    for (int i = 0; i < piece->count; i++) {
        MapField from = members[first + i], to;

        for (int side = 0; side < SIDES; side++) {
            if (!step_to(from, to_side[side].across, to_side[side].down, false, &to) || piece_of[to.row][to.column] != 0)
                continue;
            if (!hang_together(from, to, (Side)side))
                continue;
            piece_of[to.row][to.column] = piece_count;
            members[first + piece->count++] = to;
        }
    }
}

/* Whether any place that shows this field is marked as seen, on the map or round it. */
static bool field_was_seen(bool marks[WIDEST][WIDEST], int column, int row)
{
    for (int y = row - map.height; y <= row + map.height; y += map.height) {
        for (int x = column - map.width; x <= column + map.width; x += map.width) {
            if (is_around(x, y) && marks[AROUND + y][AROUND + x])
                return true;
        }
    }
    return false;
}

/* The heroes' own rooms stay. Another one stays if the original could show some of its floor together with the heroes; a strip of it at the
   screen's edge does not count. It is a room if some door leads to it, or if it has some floor. */
static PieceFate fate_of(const RoomPiece *piece)
{
    enum { SOME_FLOOR = 16 };
    bool entered = false, seen = false;
    int floor = 0;

    for (int i = piece->first; i < piece->first + piece->count; i++) {
        int x = members[i].column, y = members[i].row;

        if (is_reached(x, y))
            return STAYS;
        bool is_floor = map.entered[y][x] || can_be_walked(home, x, y);

        entered = entered || map.entered[y][x];
        floor += is_floor;
        seen = seen || (is_floor && field_was_seen(map.well_seen, x, y));
    }
    if (!entered && (floor < SOME_FLOOR || seen))
        return UNDECIDED;
    return seen ? STAYS : GOES;
}

/* The original could show some of it where it stands; or if asked for, more than a strip at the screen's edge. */
static bool stands_in_sight(const RoomPiece *piece, bool well)
{
    for (int i = piece->first; i < piece->first + piece->count; i++) {
        int x = members[i].column, y = members[i].row;

        if (well ? map.well_seen[AROUND + y][AROUND + x] : was_seen(x, y))
            return true;
    }
    return false;
}

/* What nobody can walk in goes with the piece it touches, over corners too, and first with one that stays. A room was sometimes drawn a little over the map's edge, so that its wall stands at the other one: what touches a piece only over
   the edge belongs there. */
static void decide_the_rest(bool over_edges)
{
    static MapField waiting[CELLS];
    int count = 0;

    for (int fate = STAYS; fate <= GOES; fate++) {
        for (int i = 0; i < piece_count; i++) {
            for (int k = 0; k < pieces[i].count && pieces[i].fate == (PieceFate)fate; k++)
                waiting[count++] = members[pieces[i].first + k];
        }
    }
    for (int next = 0; next < count; next++) {
        MapField from = waiting[next], to;
        const RoomPiece *with = &pieces[piece_of[from.row][from.column] - 1];

        for (int i = 0; i < 9; i++) {
            int across = i % 3 - 1, down = i / 3 - 1;

            if (!step_to(from, across, down, over_edges, &to))
                continue;
            RoomPiece *piece = &pieces[piece_of[to.row][to.column] - 1];
            if (piece->fate != UNDECIDED || (over_edges && with->fate == STAYS && stands_in_sight(piece, true)))
                continue;
            piece->fate = with->fate;
            piece->across = with->across;
            piece->down = with->down;
            if (from.column + across != to.column)
                piece->across = (s8)(piece->across + across);
            if (from.row + down != to.row)
                piece->down = (s8)(piece->down + down);
            for (int k = 0; k < piece->count; k++)
                waiting[count++] = members[piece->first + k];
        }
    }
}

/* What touches no room is scenery and stays, if the original could show it. */
static void decide_scenery(void)
{
    for (int i = 0; i < piece_count; i++) {
        if (pieces[i].fate == UNDECIDED && stands_in_sight(&pieces[i], false))
            pieces[i].fate = STAYS;
    }
    decide_the_rest(false);
    for (int i = 0; i < piece_count; i++) {
        if (pieces[i].fate == UNDECIDED)
            pieces[i].fate = GOES;
    }
}

/* The empty field that is seen most often from where the heroes can go: around them no other should stand. They do not walk on it. */
static void find_cover(void)
{
    static int counts[LOOKS];
    static bool walked[LOOKS];
    int most = -1;

    memset(counts, 0, sizeof counts);
    memset(walked, 0, sizeof walked);
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            if (is_reached(column, row) && !has_event(home, column, row))
                walked[look_at(column, row)] = true;
        }
    }
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            int look = look_at(column, row);

            if (walked[look] || !field_was_seen(map.seen, column, row) || !can_be_empty(look))
                continue;
            counts[look]++;
            if (most < 0 || counts[look] > counts[most])
                most = look;
        }
    }
    map.cover = most >= 0 ? first_that_looks(most) : map.empty;
}

/* Rooms in the dark have it round them: where the original could show the map's edge, much of it is nothing. */
static bool is_dark_round(void)
{
    enum { SHARE = 6 };
    int all = 0, dark = 0;

    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            bool at_edge = column == 0 || column == map.width - 1 || row == 0 || row == map.height - 1;

            if (!at_edge || !field_was_seen(map.seen, column, row))
                continue;
            all++;
            dark += is_nothing(column, row);
        }
    }
    return dark * SHARE >= all && seen_times[look_at(map.cover.column, map.cover.row)] > 0;
}

static void find_kept(void)
{
    int nothing = map.has_empty ? look_at(map.empty.column, map.empty.row) : -1;
    bool any = false;

    map.covers = false;
    memset(map.kept, 0, sizeof map.kept);
    if (!map.has_empty)
        return;
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            if (!is_reached(column, row))
                continue;
            if (look_at(column, row) != nothing)
                any = true;
            else if (!has_event(home, column, row))
                return;                 /* the heroes walk on it: it is something, unless it is the dark of a doorway */
        }
    }
    if (!any)
        return;
    find_cover();
    if (!is_dark_round())
        return;
    map.covers = true;
    piece_count = 0;
    memset(piece_of, 0, sizeof piece_of);
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            if (piece_of[row][column] == 0 && !is_nothing(column, row))
                gather_piece((MapField){ (u8)column, (u8)row });
        }
    }
    for (int i = 0; i < piece_count; i++)
        pieces[i].fate = fate_of(&pieces[i]);
    decide_the_rest(false);
    if (!map.loops_across && !map.loops_down)
        decide_the_rest(true);
    decide_scenery();
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            if (piece_of[row][column] == 0)
                continue;
            const RoomPiece *piece = &pieces[piece_of[row][column] - 1];
            map.kept[row][column] = piece->fate == STAYS && piece->across == 0 && piece->down == 0;
        }
    }
}

/* ---- what the map maker filled ---- */

/* A corner of the map that nobody could see was often filled with a single field, though it is a part of a pattern: half a tree beside half a
   tree. It can be told by standing beside itself, as it hardly ever does where it was seen. What stands at the very edge and is seen nowhere
   was left over there. */
static bool is_filling(int column, int row)
{
    enum { WELL_KNOWN = 4, SELDOM = 5 };
    int look = look_at(column, row);

    if (was_seen(column, row))
        return false;
    if (seen_times[look] == 0 && is_rim(column, row))
        return true;
    if (seen_times[look] < WELL_KNOWN || seen_twice[look] * SELDOM > seen_times[look])
        return false;
    return (column > 0 && look_at(column - 1, row) == look) || (column + 1 < map.width && look_at(column + 1, row) == look);
}

static FieldSeen another(int column, int row)
{
    MapField field = { (u8)column, (u8)row };

    return (FieldSeen){ .shown = { field, field } };
}

/* A line of the map along a side, counted from the edge: nothing at all, or ground from end to end. */
typedef enum LineSort { BLANK_LINE, FULL_LINE, OTHER_LINE } LineSort;

static LineSort sort_of_line(Side side, int line)
{
    bool across = side == LEFT_SIDE || side == RIGHT_SIDE;
    int length = across ? map.height : map.width, empty = 0, ground = 0;

    for (int i = 0; i < length; i++) {
        int column = side == LEFT_SIDE ? line : side == RIGHT_SIDE ? map.width - 1 - line : i;
        int row = side == UPPER_SIDE ? line : side == LOWER_SIDE ? map.height - 1 - line : i;

        empty += look_at(column, row) == look_at(map.empty.column, map.empty.row);
        ground += !can_be_empty(look_at(column, row));
    }
    return empty == length ? BLANK_LINE : ground == length ? FULL_LINE : OTHER_LINE;
}

static void find_blank(void)
{
    for (int side = 0; side < SIDES; side++) {
        int lines = side == LEFT_SIDE || side == RIGHT_SIDE ? map.width : map.height, count = 0;

        while (map.has_empty && count < lines && sort_of_line((Side)side, count) == BLANK_LINE)
            count++;
        map.blank[side] = count > 0 && count < lines && sort_of_line((Side)side, count) == FULL_LINE ? count : 0;
    }
}

static bool is_blank(int column, int row)
{
    return column < map.blank[LEFT_SIDE] || column >= map.width - map.blank[RIGHT_SIDE] || row < map.blank[UPPER_SIDE]
           || row >= map.height - map.blank[LOWER_SIDE];
}

static FieldSeen find_field(int column, int row)
{
    if (is_blank(column, row)) {
        FieldSeen blank = another(column, row);

        blank.is_covered = true;
        return blank;
    }
    if (map.covers && !map.kept[row][column]) {
        FieldSeen covered = another(map.cover.column, map.cover.row);
        FieldSeen nothing = another(map.empty.column, map.empty.row);

        covered.is_covered = true;
        nothing.is_itself = true;
        if (seen_times[look_at(map.empty.column, map.empty.row)] == 0)
            return covered;             /* the map maker's paper, which the original never shows */
        return look_at(column, row) == look_at(map.empty.column, map.empty.row) ? nothing : covered;
    }
    FieldSeen field = another(column, row);

    field.is_itself = map.covers || !is_filling(column, row);
    return field;
}

/* ---- beyond the edges ---- */

/* The two layers together, or one alone. */
enum { FIRST_ALONE = 1 << FIRST_LAYER, SECOND_ALONE = 1 << SECOND_LAYER, TOGETHER = FIRST_ALONE | SECOND_ALONE };

/* The kinds of field that this map shows, by their looks. */
typedef struct Kinds {
    int layers;
    int looks[MOST_KINDS];
    MapField fields[MOST_KINDS];        /* one that looks like it */
    KindSides sides[MOST_KINDS];
    BeyondMap shown;
} Kinds;

static int look_in(int layers, MapField field)
{
    enum { ONE_TILE = 0xFF };
    int look = look_at(field.column, field.row);

    if (layers == TOGETHER)
        return look;
    if (layers == FIRST_ALONE)
        return look & ONE_TILE;
    return tile_looks[SECOND_LAYER][tile_of(SECOND_LAYER, field.column, field.row)].same << 8;
}

/* The dots along the sides of a field, both layers together, the first in front. Of a tile that moves nothing is known. */
static void find_sides(int look, int layers, KindSides *sides)
{
    enum { LAST = FIELD_DOTS - 1, IN_FRONT = 0x2000 };
    u8 dots[LAYERS][FIELD_DOTS][FIELD_DOTS];
    u16 words[LAYERS][QUARTERS] = { { 0 } };

    memset(dots, 0, sizeof dots);
    for (int layer = 0; layer < LAYERS; layer++) {
        int tile = layer == FIRST_LAYER ? look & 0xFF : look >> 8;
        const TilePicture *shown = &MapLayerOf(layer).pictures[tile];

        if (!map.holds[layer] || !(layers >> layer & 1) || tile >= MAP_TILES || !((g.map_main_screens | g.map_sub_screens) & SHOW_1 << layer))
            continue;
        words[layer][0] = shown->upper_left;
        words[layer][1] = shown->upper_right;
        words[layer][2] = shown->lower_left;
        words[layer][3] = shown->lower_right;
        read_dots(shown, dots[layer]);
    }
    for (int side = 0; side < SIDES; side++) {
        for (int i = 0; i < FIELD_DOTS; i++) {
            int x = side == LEFT_SIDE ? 0 : side == RIGHT_SIDE ? LAST : i;
            int y = side == UPPER_SIDE ? 0 : side == LOWER_SIDE ? LAST : i;
            int quarter = y / TILE_SIDE * 2 + x / TILE_SIDE;
            int first = dots[FIRST_LAYER][y][x], second = dots[SECOND_LAYER][y][x];
            bool second_shown = second != 0 && (first == 0 || (words[SECOND_LAYER][quarter] & ~words[FIRST_LAYER][quarter] & IN_FRONT));

            sides->dots[side][i] = g.map_colours[second_shown ? second : first];
        }
    }
}

/* One more than the number of each look's kind, 0 for none. */
static u16 kind_numbers[LOOKS];

static u16 kind_of(Kinds *k, MapField shown)
{
    int look = look_in(k->layers, shown);
    u16 *number = &kind_numbers[look];

    if (*number == 0) {
        if (k->shown.kinds == MOST_KINDS)
            return MOST_KINDS - 1;
        k->looks[k->shown.kinds] = look;
        k->fields[k->shown.kinds] = shown;
        find_sides(look, k->layers, &k->sides[k->shown.kinds]);
        *number = ++k->shown.kinds;
    }
    return (u16)(*number - 1);
}

/* The pieces of rooms that belong over the edge. */
static void put_beyond(Kinds *k)
{
    for (int i = 0; i < piece_count; i++) {
        const RoomPiece *piece = &pieces[i];

        for (int m = piece->first; m < piece->first + piece->count && piece->fate == STAYS && (piece->across != 0 || piece->down != 0); m++) {
            int column = members[m].column + piece->across * map.width, row = members[m].row + piece->down * map.height;

            if (is_around(column, row) && !is_on_map(column, row))
                k->shown.at[AROUND + row][AROUND + column] = kind_of(k, members[m]);
        }
    }
}

/* The place just over this edge, beside a field that stands at it. */
static u16 *behind(Kinds *k, Side side, MapField field)
{
    return &k->shown.at[AROUND + field.row + to_side[side].down][AROUND + field.column + to_side[side].across];
}

/* Something of a room that stands at the map's edge, and what goes on behind it is not known yet: the field at this place along the edge. */
static bool is_at_edge(Kinds *k, Side side, int at, MapField *field)
{
    field->column = (u8)(side == LEFT_SIDE ? 0 : side == RIGHT_SIDE ? map.width - 1 : at);
    field->row = (u8)(side == UPPER_SIDE ? 0 : side == LOWER_SIDE ? map.height - 1 : at);
    return map.kept[field->row][field->column] && !is_nothing(field->column, field->row) && *behind(k, side, *field) == NO_KIND;
}

/* A room that stands at the map's edge ends there if the original showed so: it could show the places behind the edge, nothing was there, and
   nobody walks out. A way out is two fields wide at least. */
static void end_rooms(Kinds *k, Side side)
{
    int length = side == LEFT_SIDE || side == RIGHT_SIDE ? map.height : map.width;
    int first = 0, ends = 0;
    bool walked = false, way_out = false;

    for (int i = 0; i <= length; i++) {
        MapField field;

        if (i < length && is_at_edge(k, side, i, &field)) {
            int column = field.column + to_side[side].across, row = field.row + to_side[side].down;

            way_out = way_out || (walked && is_reached(field.column, field.row));
            walked = is_reached(field.column, field.row);
            ends += was_seen(column, row) && is_nothing((column + map.width) % map.width, (row + map.height) % map.height);
            continue;
        }
        for (int at = first; at < i && !way_out && ends * 2 > i - first; at++) {
            is_at_edge(k, side, at, &field);
            *behind(k, side, field) = k->shown.nothing;
        }
        first = i + 1;
        ends = 0;
        walked = way_out = false;
    }
}

/* The castle's roof on the right goes on as the one on the left does, whose first four columns come again and again. Taken from what stands
   side by side it would end in a wall, for the map has more walls than roofs. */
static void put_roof(Kinds *k)
{
    enum { CASTLE = 21, COLUMNS = 4 };

    if (g.map_number != CASTLE)
        return;
    for (int row = 0; row < map.height; row++) {
        for (int i = 0; i < AROUND; i++)
            k->shown.at[AROUND + row][AROUND + map.width + i] = k->shown.at[AROUND + row][AROUND + i % COLUMNS];
    }
}

/* Puts down which kinds the map shows and where. */
static void find_kinds(Kinds *k, int layers)
{
    memset(k, 0, sizeof *k);
    k->layers = layers;
    memset(kind_numbers, 0, sizeof kind_numbers);
    memset(k->shown.at, 0xFF, sizeof k->shown.at);              /* NO_KIND: to be found */
    k->shown.width = (u16)map.width;
    k->shown.height = (u16)map.height;
    k->shown.nothing = NO_KIND;
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            const FieldSeen *field = &map.fields[AROUND + row][AROUND + column];

            if ((map.covers && !is_blank(column, row)) || field->is_itself)
                k->shown.at[AROUND + row][AROUND + column] = kind_of(k, field->shown[home]);
        }
    }
    put_roof(k);
    if (map.covers) {
        put_beyond(k);
        if (!(layers >> home & 1))
            return;
        k->shown.nothing = kind_of(k, map.empty);
        for (int side = 0; side < SIDES; side++)
            end_rooms(k, (Side)side);
    }
}

/* The two layers have nothing to do with each other: shade that lies over the ground. They show far more pairs of tiles than tiles. */
static bool hang_loose(void)
{
    enum { FAR_MORE = 5, PARTS = 2 };   /* twice and a half as many */
    static bool been[LOOKS];
    int pairs = 0, tiles = 0;

    if (!map.holds[FIRST_LAYER] || !map.holds[SECOND_LAYER])
        return false;
    for (int layers = FIRST_ALONE; layers <= TOGETHER; layers++) {
        memset(been, 0, sizeof been);
        for (int row = 0; row < map.height; row++) {
            for (int column = 0; column < map.width; column++) {
                bool *known = &been[look_in(layers, (MapField){ (u8)column, (u8)row })];

                *(layers == TOGETHER ? &pairs : &tiles) += !*known;
                *known = true;
            }
        }
    }
    return pairs * PARTS > tiles * FAR_MORE;
}

/* Lets the map go on past its edges, and where it was only filled. That takes some milliseconds, so what was found is kept for as long as the
   map shows the same; it is no part of the game's state, for it always comes out the same. */
static void find_beyond(int layers)
{
    static Kinds kinds, asked[LAYERS];
    static BeyondMap made[LAYERS];
    int at = layers == SECOND_ALONE;

    find_kinds(&kinds, layers);
    if (memcmp(&kinds, &asked[at], sizeof kinds) != 0) {
        asked[at] = kinds;
        made[at] = kinds.shown;
        MapBeyondMake(&made[at], kinds.sides);
    }
    for (int row = 0; row < map.height + 2 * AROUND; row++) {
        for (int column = 0; column < map.width + 2 * AROUND; column++) {
            FieldSeen *field = &map.fields[row][column];

            if (kinds.shown.at[row][column] != NO_KIND && is_on_map(column - AROUND, row - AROUND))
                continue;
            for (int layer = 0; layer < LAYERS; layer++) {
                if (layers >> layer & 1)
                    field->shown[layer] = kinds.fields[made[at].at[row][column]];
            }
            field->is_itself = false;
            field->is_covered = true;
        }
    }
}

/* Where a cut goes through the original's own picture, a tile of the same map that closes it. The view of the original's size keeps the cut. */
static void mend_fields(void)
{
    static const struct { u16 map; u8 layer; MapField at, like; } mends[] = {
        { 128, SECOND_LAYER, { 44, 46 }, { 48, 50 } },      /* the high grass under the trees gets an edge */
        { 128, SECOND_LAYER, { 44, 47 }, { 47, 50 } },
    };

    for (size_t i = 0; i < sizeof mends / sizeof *mends; i++) {
        FieldSeen *field = &map.fields[AROUND + mends[i].at.row][AROUND + mends[i].at.column];

        if (g.map_number != mends[i].map)
            continue;
        field->shown[mends[i].layer] = mends[i].like;
        field->is_covered = true;
    }
}

/* The night of the prologue has a picture of its own round it. */
static bool find_night(void)
{
    MapField night;

    if (!MapNightField(0, 0, &night))
        return false;
    for (int row = 0; row < map.height + 2 * AROUND; row++) {
        for (int column = 0; column < map.width + 2 * AROUND; column++) {
            MapNightField(column - AROUND, row - AROUND, &night);
            map.fields[row][column] = another(night.column, night.row);
            map.fields[row][column].is_itself = night.column == column - AROUND && night.row == row - AROUND;
        }
    }
    return true;
}

static void find_fields(void)
{
    if (find_night())
        return;
    find_seen_looks();
    find_kept();
    find_blank();
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++)
            map.fields[AROUND + row][AROUND + column] = find_field(column, row);
    }
    if (hang_loose()) {
        find_beyond(FIRST_ALONE);
        find_beyond(SECOND_ALONE);
    } else {
        find_beyond(TOGETHER);
    }
    mend_fields();
}

/* ---- all of it ---- */

/* The layer goes only with the heroes, so it stands still on the map. */
static bool stands_still(int layer)
{
    for (int direction = 0; direction < DIRECTIONS; direction++) {
        const LayerMotion *motion = &g.layer_motion[layer][direction];

        if (motion->own != MOTION_NONE || motion->follows != FOLLOWS_ALIKE)
            return false;
    }
    return true;
}

/* Both layers are scrolled alike, though each comes round at its own size. */
static bool scrolled_alike(void)
{
    int x = g.map_scroll_x - g.map_second_scroll_x, y = g.map_scroll_y - g.map_second_scroll_y;

    return (x == 0 || x == g.map_wrap_width - g.map_second_wrap_width) && (y == 0 || y == g.map_wrap_height - g.map_second_wrap_height);
}

/* The size of a layer up to the last column and row that show more than the field in its last corner. If the columns go all the way, or it is
   empty altogether, that is all of it. */
static MapField find_drawn(int layer)
{
    int width = map.layer_width[layer], height = map.layer_height[layer];
    MapField all = { (u8)width, (u8)height }, drawn = { 0, 0 };

    if (width == 0 || height == 0)
        return all;
    int empty = tile_of(layer, width - 1, height - 1);
    for (int row = 0; row < height; row++) {
        for (int column = 0; column < width; column++) {
            if (tile_of(layer, column, row) == empty)
                continue;
            drawn.row = (u8)(row + 1);
            if (column >= drawn.column)
                drawn.column = (u8)(column + 1);
        }
    }
    return drawn.column == 0 || drawn.column == width ? all : drawn;
}

/* The layer's picture has no end below: most of what would meet there stands together elsewhere in it too. */
static bool joins_down(int layer)
{
    enum { PARTS = 5, MOST_PARTS = 3 };
    int width = map.layer_width[layer], height = map.layer_height[layer], joined = 0;

    for (int i = 0; i < width; i++) {
        int upper = tile_of(layer, i, height - 1), lower = tile_of(layer, i, 0);
        bool found = false;

        for (int row = 0; row + 1 < height && !found; row++) {
            for (int column = 0; column < width && !found; column++)
                found = tile_of(layer, column, row) == upper && tile_of(layer, column, row + 1) == lower;
        }
        joined += found;
    }
    return joined * PARTS >= width * MOST_PARTS;
}

/* Whether the layer's picture ends below in rows of one single tile. One that moves up or down by itself has no end. */
static int plain_from(int layer)
{
    int width = map.layer_width[layer], row = map.layer_height[layer];

    if (width == 0 || row == 0 || g.layer_motion[layer][DOWN].own != MOTION_NONE)
        return 0;
    int plain = tile_of(layer, 0, row - 1);
    for (; row > 0; row--) {
        for (int column = 0; column < width; column++) {
            if (tile_of(layer, column, row - 1) != plain)
                return row < map.layer_height[layer] ? row : 0;
        }
    }
    return 0;
}

/* What stands in the first row and goes on upwards, as a pillar does: the rows below it show the same tile. */
static void find_goes_up(int layer)
{
    enum { ROWS = 5 };

    for (int column = 0; column < map.layer_width[layer]; column++) {
        bool same = map.layer_height[layer] >= ROWS;

        for (int row = 1; row < ROWS && same; row++)
            same = tile_of(layer, column, row) == tile_of(layer, column, 0);
        map.goes_up[layer][column] = same;
    }
}

/* Which layer is the home, and whether the other one goes with it. Two of one size that lie on each other field for field are as one. */
static void find_layers(void)
{
    const Actor *hero = g.led_hero != NULL ? g.led_hero : &g.actors[BOY];
    bool has_second = g.layer_2_scrolls != 0 && g.layer_2_tiles_x != 0 && g.layer_2_tiles_y != 0;
    bool same_size = g.layer_1_tiles_x == g.layer_2_tiles_x && g.layer_1_tiles_y == g.layer_2_tiles_y;
    bool both = has_second && stands_still(FIRST_LAYER) && stands_still(SECOND_LAYER) && scrolled_alike();

    if (start_count == 0) {
        bool on_second = has_second && (hero->plane & PLANE_SECOND) && stands_still(SECOND_LAYER) && !(both && same_size);

        home = on_second ? SECOND_LAYER : FIRST_LAYER;
    }
    map.layer_width[FIRST_LAYER] = g.layer_1_tiles_x;
    map.layer_height[FIRST_LAYER] = g.layer_1_tiles_y;
    map.layer_width[SECOND_LAYER] = g.layer_2_tiles_x;
    map.layer_height[SECOND_LAYER] = g.layer_2_tiles_y;
    map.holds[FIRST_LAYER] = home == FIRST_LAYER || both;
    map.holds[SECOND_LAYER] = home == SECOND_LAYER || (both && same_size);
    map.width = map.layer_width[home];
    map.height = map.layer_height[home];
    for (int layer = 0; layer < LAYERS; layer++) {
        map.drawn[layer] = find_drawn(layer);
        map.joins_down[layer] = joins_down(layer);
        map.plain_from[layer] = plain_from(layer);
        find_goes_up(layer);
    }
}

/* Marks what can be reached from the starts, the one with this number and those behind it; from all when the map turns out to be a loop. */
static void walk_from_starts(int first)
{
    for (int i = first; i < start_count; i++) {
        if (find_loops(starts[i].plane, starts[i].column, starts[i].row))
            first = 0;
    }
    if (first == 0)
        memset(map.reached, 0, sizeof map.reached);
    for (int i = first; i < start_count; i++)
        walk_from(map.reached, starts[i].plane, starts[i].column, starts[i].row);
    find_entered();
}

/* Somebody can stand here: what is reached from here is part of the map that is shown. True if any of it is new. */
static bool begin_at(int plane, int column, int row)
{
    if (column < 0 || column >= map.width || row < 0 || row >= map.height)
        return false;
    if (map.reached[plane][row][column] || !can_be_walked(plane, column, row))
        return false;
    if (start_count == MOST_STARTS)
        start_count--;
    starts[start_count++] = (Start){ (u8)plane, (u8)column, (u8)row };
    walk_from_starts(start_count - 1);
    return true;
}

/* Begins where the heroes come in: where the door leads, or where they were noted; on a map that was looked at before, where it began then. */
static void begin(void)
{
    enum { COLUMN = 0x7F };
    const Actor *hero = g.led_hero != NULL ? g.led_hero : &g.actors[BOY];
    int plane = hero->plane & PLANE_SECOND ? SECOND_LAYER : FIRST_LAYER;

    if (start_count > 0) {
        walk_from_starts(0);
        return;
    }
    if (!(g.map_arrival_kind & ARRIVAL_AS_NOTED)
        && begin_at(g.map_next_y & 1, (g.map_next_x & COLUMN) % map.width, (g.map_next_y >> 1) % map.height))
        return;
    begin_at(plane, hero->x / FIELD_DOTS, hero->y / FIELD_DOTS);
}

static void find_from_starts(void)
{
    find_screens();
    find_fields();
}

void MapRoomsLookAgain(void) { map.made = false; }

void MapRoomsForget(void)
{
    map.made = false;
    start_count = 0;
}

void MapRoomsFind(void)
{
    if (map.made)
        return;
    memset(&map, 0, sizeof map);
    map.made = true;
    find_layers();
    look_at_tiles();
    find_empty();
    begin();
    find_from_starts();
}

bool MapRoomsLoopAcross(void) { return map.made && map.loops_across; }

bool MapRoomsLoopDown(void) { return map.made && map.loops_down; }

int MapRoomsHome(void) { return map.made ? home : FIRST_LAYER; }

bool MapRoomsHold(int layer) { return map.made && map.holds[layer] && (layer == home || scrolled_alike()); }

MapField MapRoomsDrawn(int layer) { return map.drawn[layer]; }

bool MapRoomsJoinsDown(int layer) { return map.joins_down[layer]; }

int MapRoomsPlainFrom(int layer) { return map.plain_from[layer]; }

bool MapRoomsGoesUp(int layer, int column) { return map.goes_up[layer][column]; }

void MapRoomsReach(bool second_plane, int column, int row)
{
    if (begin_at(second_plane ? SECOND_LAYER : FIRST_LAYER, column, row))
        find_from_starts();
}

void MapRoomsSee(int column, int row)
{
    if (note_screen(column, row))
        find_fields();
}

FieldSeen MapRoomsField(int column, int row)
{
    if (map.loops_across)
        column = (column % map.width + map.width) % map.width;
    if (map.loops_down)
        row = (row % map.height + map.height) % map.height;
    if (column < -AROUND || column >= map.width + AROUND)
        column = column < 0 ? -AROUND : map.width + AROUND - 1;
    if (row < -AROUND || row >= map.height + AROUND)
        row = row < 0 ? -AROUND : map.height + AROUND - 1;
    return map.fields[AROUND + row][AROUND + column];
}
