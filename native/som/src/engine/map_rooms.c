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

#include "engine/map_night.h"
#include "engine/map_parts.h"
#include "engine/map_return.h"
#include "engine/objects.h"
#include "video/video.h"

enum { NEW_TILES = 192 };               /* the numbers from here on are copies of others, see map_tile_copies.c */
enum { AROUND = 40 };                   /* fields looked at on each side of the map */
enum { WIDEST = MAP_FIELDS + 2 * AROUND };
enum { SCREEN_COLUMNS = 17, SCREEN_ROWS = 15 };
enum { PLACES_ACROSS = 10, PLACES_DOWN = 7 };
enum { CELLS = MAP_FIELDS * MAP_FIELDS };
enum { MOST_STARTS = 8 };

typedef bool Marks[MAP_FIELDS][MAP_FIELDS];             /* [row][column] */
typedef struct Start { u8 plane, column, row; } Start;
typedef enum Side { LEFT_SIDE, RIGHT_SIDE, UPPER_SIDE, LOWER_SIDE, SIDES } Side;

static KEEP struct {
    bool made;
    int width, height;                  /* of the map, in fields */
    bool loops_across, loops_down;
    bool holds[LAYERS];                 /* the layers that make up the rooms: the home, and the other if it goes with it */
    int layer_width[LAYERS], layer_height[LAYERS];
    Marks reached[LAYERS];              /* by plane: the heroes can get there */
    Marks entered;                      /* some door of the map leads to it */
    bool seen[WIDEST][WIDEST];          /* the original could show this place; AROUND is the map's first field */
    bool well_seen[WIDEST][WIDEST];     /* and not only near the edge of its screen */
    bool has_empty, covers;             /* there is a field that stands for nothing; what does not belong here is covered with it */
    MapField empty;
    MapField cover;                     /* what is laid over the rest: the like of it that is seen round the heroes */
    Marks kept;
    int period[SIDES];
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
                x = (x + four_ways[i].across + map.width) % map.width;
                y = (y + four_ways[i].down + map.height) % map.height;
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

static void find_loops(void)
{
    map.loops_across = false;
    map.loops_down = false;
    for (int row = 0; row < map.height; row++)
        map.loops_across |= is_reached(0, row) && is_reached(map.width - 1, row);
    for (int column = 0; column < map.width; column++)
        map.loops_down |= is_reached(column, 0) && is_reached(column, map.height - 1);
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

/* ---- the pieces of the map between the empty fields ---- */

/* A room is drawn with an outline of one colour, and the outlines of two rooms can touch. So fields side by side hang together only if
   something is drawn across the edge between them. What is left over then, bits of outline, goes with the nearest room. */
typedef enum PieceFate { UNDECIDED, STAYS, GOES } PieceFate;
typedef struct RoomPiece { int first, count; PieceFate fate; } RoomPiece;

static KEEP MapField members[CELLS];                    /* piece after piece */
static KEEP RoomPiece pieces[CELLS];
static KEEP int piece_count;
static KEEP int piece_of[MAP_FIELDS][MAP_FIELDS];       /* one more than its number; 0 for an empty field */

/* The next field, round the map where it is a loop; false if there is none or an empty one. */
static bool step_to(MapField from, int across, int down, int nothing, MapField *to)
{
    int x = from.column + across, y = from.row + down;

    if (!step_onto(&x, map.width, map.loops_across) || !step_onto(&y, map.height, map.loops_down) || look_at(x, y) == nothing)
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

/* Gathers the piece that a field belongs to, behind the members of those before. */
static void gather_piece(MapField field, int nothing)
{
    static const struct { s8 across, down; } to_side[SIDES] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
    RoomPiece *piece = &pieces[piece_count];
    int first = piece_count == 0 ? 0 : pieces[piece_count - 1].first + pieces[piece_count - 1].count;

    *piece = (RoomPiece){ .first = first, .count = 1 };
    piece_count++;
    members[first] = field;
    piece_of[field.row][field.column] = piece_count;
    for (int i = 0; i < piece->count; i++) {
        MapField from = members[first + i], to;

        for (int side = 0; side < SIDES; side++) {
            if (!step_to(from, to_side[side].across, to_side[side].down, nothing, &to) || piece_of[to.row][to.column] != 0)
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

/* What nobody can walk in goes with the piece it touches, over corners too, and first with one that stays; what touches none is scenery and
   stays. */
static void decide_the_rest(int nothing)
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
        PieceFate fate = pieces[piece_of[from.row][from.column] - 1].fate;

        for (int i = 0; i < 9; i++) {
            if (!step_to(from, i % 3 - 1, i / 3 - 1, nothing, &to))
                continue;
            RoomPiece *piece = &pieces[piece_of[to.row][to.column] - 1];
            if (piece->fate != UNDECIDED)
                continue;
            piece->fate = fate;
            for (int k = 0; k < piece->count; k++)
                waiting[count++] = members[piece->first + k];
        }
    }
}

/* The empty field that is seen most often from where the heroes can go: around them no other should stand. */
static void find_cover(void)
{
    static int counts[LOOKS];
    int most = -1;

    memset(counts, 0, sizeof counts);
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            int look = look_at(column, row);

            if (!field_was_seen(map.seen, column, row) || !can_be_empty(look))
                continue;
            counts[look]++;
            if (most < 0 || counts[look] > counts[most])
                most = look;
        }
    }
    map.cover = most >= 0 ? first_that_looks(most) : map.empty;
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
    map.covers = true;
    find_cover();
    piece_count = 0;
    memset(piece_of, 0, sizeof piece_of);
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            if (piece_of[row][column] == 0 && look_at(column, row) != nothing)
                gather_piece((MapField){ (u8)column, (u8)row }, nothing);
        }
    }
    for (int i = 0; i < piece_count; i++)
        pieces[i].fate = fate_of(&pieces[i]);
    decide_the_rest(nothing);
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++)
            map.kept[row][column] = piece_of[row][column] != 0 && pieces[piece_of[row][column] - 1].fate != GOES;
    }
}

/* ---- beyond the edges ---- */

/* The field so many from a side of the map, `along` that side. */
static int look_from(Side side, int away, int along)
{
    switch (side) {
    case LEFT_SIDE: return look_at(away, along);
    case RIGHT_SIDE: return look_at(map.width - 1 - away, along);
    case UPPER_SIDE: return look_at(along, away);
    default: return look_at(along, map.height - 1 - away);
    }
}

/* The number of rows or columns at a side that repeats best: the least of the first ones differ from as many behind them, and of two that are
   nearly as good the smaller. */
static int period_at(Side side)
{
    static const u8 periods[] = { 2, 3, 4, 5, 6, 8 };
    bool across = side == LEFT_SIDE || side == RIGHT_SIDE;
    int deep = across ? map.width : map.height, along = across ? map.height : map.width;
    double least = 0;
    int best = 0;

    for (int i = 0; i < COUNT(periods); i++) {
        int period = periods[i], differ = 0;

        if (2 * period > deep)
            break;
        for (int away = 0; away < period; away++) {
            for (int at = 0; at < along; at++)
                differ += look_from(side, away, at) != look_from(side, away + period, at);
        }
        double share = (double)differ / (period * along);
        if (best == 0 || share < least - 0.02) {
            least = share;
            best = period;
        }
    }
    return best != 0 ? best : deep;
}

/* Where the unseen edge of a row was filled with one field and a pattern of two begins behind it, the pattern goes on up to the edge and past
   it. Gives the column to show, or the one asked for. */
static int go_on_with_pattern(int column, int row)
{
    enum { LEAST = 3, MOST = 32, LOOKED_AT = 3 };

    if (map.loops_across)
        return column;
    for (int i = 0; i < 2; i++) {
        Side side = i == 0 ? LEFT_SIDE : RIGHT_SIDE;
        int away = side == LEFT_SIDE ? column : map.width - 1 - column;
        int filled = look_from(side, 0, row), k = 0;

        while (k < MOST && k + LOOKED_AT < map.width && look_from(side, k, row) == filled)
            k++;
        if (k < LEAST || k >= MOST || away >= k || k + LOOKED_AT >= map.width)
            continue;
        if (look_from(side, k + 1, row) != filled || look_from(side, k + 2, row) != look_from(side, k, row))
            continue;
        int from = k + ((away - k) & 1);
        return side == LEFT_SIDE ? from : map.width - 1 - from;
    }
    return column;
}

static FieldSeen another(int column, int row)
{
    return (FieldSeen){ .shown = { (u8)column, (u8)row } };
}

/* Past an end of the map that is empty there nothing begins again. */
static bool is_past_empty_edge(int column, int row)
{
    int x = map.loops_across ? (column % map.width + map.width) % map.width : clamped(column, map.width - 1);
    int y = map.loops_down ? (row % map.height + map.height) % map.height : clamped(row, map.height - 1);
    bool is_outside = (!map.loops_across && x != column) || (!map.loops_down && y != row);

    return map.covers && is_outside && look_at(x, y) == look_at(map.empty.column, map.empty.row);
}

static FieldSeen find_field(int column, int row)
{
    int x = column, y = row;
    MapField night;

    if (MapNightField(column, row, &night)) {
        FieldSeen field = another(night.column, night.row);

        field.is_itself = night.column == column && night.row == row;
        return field;
    }
    if (!was_seen(x, y)) {
        if (is_past_empty_edge(x, y))
            return another(map.empty.column, map.empty.row);
        while (!map.loops_down && (y < 0 || y >= map.height) && !was_seen(x, y))
            y += y < 0 ? map.period[UPPER_SIDE] : -map.period[LOWER_SIDE];
        while (!map.loops_across && (x < 0 || x >= map.width) && !was_seen(x, y))
            x += x < 0 ? map.period[LEFT_SIDE] : -map.period[RIGHT_SIDE];
    }

    bool itself = x == column && y == row;

    x = (x % map.width + map.width) % map.width;
    y = (y % map.height + map.height) % map.height;
    if (map.covers && !map.kept[y][x]) {
        if (look_at(x, y) == look_at(map.empty.column, map.empty.row)) {
            FieldSeen nothing = another(map.empty.column, map.empty.row);

            nothing.is_itself = itself;
            return nothing;
        }
        FieldSeen covered = another(map.cover.column, map.cover.row);

        covered.is_covered = true;
        return covered;
    }
    if (!was_seen(column, row)) {
        int pattern = go_on_with_pattern(map.loops_across ? x : column, y);

        if (pattern != (map.loops_across ? x : column))
            return another(pattern, y);
    }
    FieldSeen field = another(x, y);
    field.is_itself = itself;
    return field;
}

static void find_fields(void)
{
    find_kept();
    for (int row = 0; row < map.height + 2 * AROUND; row++) {
        for (int column = 0; column < map.width + 2 * AROUND; column++)
            map.fields[row][column] = find_field(column - AROUND, row - AROUND);
    }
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
}

/* Somebody can stand here: what is reached from here is part of the map that is shown. True if any of it is new. */
static bool begin_at(int plane, int column, int row)
{
    if (column < 0 || column >= map.width || row < 0 || row >= map.height)
        return false;
    if (map.reached[plane][row][column] || !can_be_walked(plane, column, row))
        return false;
    walk_from(map.reached, plane, column, row);
    if (start_count == MOST_STARTS)
        start_count--;
    starts[start_count++] = (Start){ (u8)plane, (u8)column, (u8)row };
    return true;
}

/* Begins where the heroes come in: where the door leads, or where they were noted; on a map that was looked at before, where it began then. */
static void begin(void)
{
    enum { COLUMN = 0x7F };
    const Actor *hero = g.led_hero != NULL ? g.led_hero : &g.actors[BOY];
    int plane = hero->plane & PLANE_SECOND ? SECOND_LAYER : FIRST_LAYER;

    if (start_count > 0) {
        for (int i = 0; i < start_count; i++)
            walk_from(map.reached, starts[i].plane, starts[i].column, starts[i].row);
        return;
    }
    if (!(g.map_arrival_kind & ARRIVAL_AS_NOTED)
        && begin_at(g.map_next_y & 1, (g.map_next_x & COLUMN) % map.width, (g.map_next_y >> 1) % map.height))
        return;
    begin_at(plane, hero->x / FIELD_DOTS, hero->y / FIELD_DOTS);
}

static void find_from_starts(void)
{
    find_loops();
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
    find_entered();
    find_empty();
    for (int side = 0; side < SIDES; side++)
        map.period[side] = period_at((Side)side);
    begin();
    find_from_starts();
}

bool MapRoomsLoopAcross(void) { return map.made && map.loops_across; }

bool MapRoomsLoopDown(void) { return map.made && map.loops_down; }

int MapRoomsHome(void) { return map.made ? home : FIRST_LAYER; }

bool MapRoomsHold(int layer) { return map.made && map.holds[layer] && (layer == home || scrolled_alike()); }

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
