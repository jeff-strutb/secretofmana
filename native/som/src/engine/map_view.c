/* map_view.c: the map in a view larger than the original's screen: what is shown beside it, and the picture made of it. */
#include "engine/map_view.h"

#include <string.h>

#include "engine/map_night.h"
#include "engine/map_rooms.h"
#include "engine/map_screen.h"
#include "engine/objects.h"
#include "engine/views.h"
#include "video/video.h"

enum { WIDE_COLUMNS = 104, WIDE_ROWS = 92 };            /* tiles of MAP_WIDE_1 and MAP_WIDE_2 */
enum { SCREEN_FIELDS_ACROSS = SCREEN_ACROSS / FIELD_DOTS + 1, SCREEN_FIELDS_DOWN = SCREEN_DOWN / FIELD_DOTS + 1 };

/* How each field was drawn last. */
static KEEP TilePicture drawn[LAYERS][MAP_FIELDS][MAP_FIELDS];
static KEEP u16 sent[LAYERS][WIDE_ROWS][WIDE_COLUMNS];  /* what stands in the two wide maps */

/* Where the layers stood when the scrolls were set, in dots; on a map that is no loop it can lie before the first field. */
static KEEP struct { int x, y; } stands[LAYERS];

static int layer_number(const MapLayer *layer) { return layer->map == MAP_LAYER_1 ? FIRST_LAYER : SECOND_LAYER; }

void MapViewFieldDrawn(const MapLayer *layer, int row, int column)
{
    drawn[layer_number(layer)][row][column] = layer->pictures[layer->fields[row][column]];
}

void MapViewRowDrawn(const MapLayer *layer, int row)
{
    for (int column = 0; column < MAP_FIELDS; column++)
        MapViewFieldDrawn(layer, row, column);
}

void MapViewAllDrawn(void)
{
    int layers = g.layer_2_scrolls != 0 ? LAYERS : 1;

    for (int i = 0; i < layers; i++) {
        MapLayer layer = MapLayerOf(i);

        for (int row = 0; row < MAP_FIELDS; row++)
            MapViewRowDrawn(&layer, row);
    }
}

void MapViewEmptied(void) { memset(sent, 0, sizeof sent); }

/* ---- where the picture stands ---- */

static KEEP bool followed;              /* stands[] is right for this map */
static KEEP bool begins_before[DIRECTIONS];  /* the screen's edge lies before the map's first field */
static KEEP bool side_known;

void MapViewLaid(void) { MapRoomsLookAgain(); }

void MapViewForget(void)
{
    MapRoomsForget();
    followed = false;
    side_known = false;
}

void MapViewTurned(void) { side_known = false; }

/* The original keeps the scroll as if every map came round, so one that lies before the first field looks like one near the end. The hero
   tells which is meant, and when he is not in sight, the side on which the middle of the screen is on the map. While the party walks in or
   out he may be past the map's end himself, and nothing changes. */
static void choose_side(int direction, int scroll, int size, int hero, int length)
{
    enum { NEAR = 64 };
    bool walks = g.leave_state != 0;

    if (walks && side_known)
        return;
    begins_before[direction] = scroll + length / 2 >= size;
    if (walks)
        return;
    if (hero >= scroll && hero - scroll < length + NEAR)
        begins_before[direction] = false;
    else if (hero < scroll && hero + size - scroll < length + NEAR)
        begins_before[direction] = true;
}

static void choose_sides(void)
{
    const Actor *hero = ViewsApart() ? ViewsHero() : g.led_hero != NULL ? g.led_hero : &g.actors[BOY];

    MapLayer home = MapLayerOf(MapRoomsHome());

    choose_side(ACROSS, *home.scroll_x, *home.wrap_width, hero->x, SCREEN_ACROSS);
    choose_side(DOWN, *home.scroll_y, *home.wrap_height, hero->y, SCREEN_DOWN);
    side_known = true;
}

/* Where the screen's corner is on the layer that the heroes walk on. */
static int home_x(void)
{
    MapLayer home = MapLayerOf(MapRoomsHome());

    return *home.scroll_x - (!MapRoomsLoopAcross() && begins_before[ACROSS] ? *home.wrap_width : 0);
}

static int home_y(void)
{
    MapLayer home = MapLayerOf(MapRoomsHome());

    return *home.scroll_y - (!MapRoomsLoopDown() && begins_before[DOWN] ? *home.wrap_height : 0);
}

/* The layer's own map can stand a dot or two beside its place in the store, as behind door 0. */
static int set_beside(u16 shown, u16 scroll)
{
    int by = (shown - scroll) & (FIELD_DOTS - 1);

    return by >= FIELD_DOTS / 2 ? by - FIELD_DOTS : by;
}

/* On a map whose ground turns, or in a view of the original's size, the layers' own maps are shown. */
static bool is_wanted(void)
{
    return view_is_larger() && video_shows_map() && g.map_screen_mode == TWO_LAYERS && g.layer_1_tiles_x != 0 && g.layer_1_tiles_y != 0;
}

void MapViewFollow(void)
{
    if (!is_wanted())
        return;
    followed = true;
    MapRoomsFind();
    choose_sides();
    for (int i = 0; i < LAYERS; i++) {
        MapLayer layer = MapLayerOf(i);
        bool by_rooms = MapRoomsHold(i);

        stands[i].x = (by_rooms ? home_x() : *layer.scroll_x) + set_beside(*layer.shown_x, *layer.scroll_x);
        stands[i].y = (by_rooms ? home_y() : *layer.scroll_y) + set_beside(*layer.shown_y, *layer.scroll_y);
        picture.wide[i].from_x = (s16)*layer.shown_x;
        picture.wide[i].from_y = (s16)*layer.shown_y;
    }
}

/* ---- the picture ---- */

static int field_of(int dots) { return dots >= 0 ? dots / FIELD_DOTS : -((-dots + FIELD_DOTS - 1) / FIELD_DOTS); }

static int round_in(int at, int size)
{
    at %= size;
    return at < 0 ? at + size : at;
}

/* The field shown at a place, for a layer that goes by the map's rooms: on the original's screen the one that is there, unless it is the edge
   of a room that is covered. */
static const TilePicture *field_shown(const MapLayer *layer, int column, int row, bool on_screen)
{
    FieldSeen seen = MapRoomsField(column, row);

    if (!on_screen || seen.is_covered) {
        column = seen.shown[layer_number(layer)].column;
        row = seen.shown[layer_number(layer)].row;
    }
    return &drawn[layer_number(layer)][round_in(row, *layer->tiles_y)][round_in(column, *layer->tiles_x)];
}

/* The row of a layer that goes on above or below the original's screen without coming round, from the one at the screen's edge. */
static int row_that_goes_on(int row, int screen_row, int height)
{
    int last_row = screen_row + SCREEN_FIELDS_DOWN - 1;

    if (row < screen_row) {
        row = round_in(screen_row, height) - (screen_row - row);
        return row < 0 ? 0 : row;
    }
    if (row > last_row) {
        row = round_in(last_row, height) + row - last_row;
        return row >= height ? height - 1 : row;
    }
    return round_in(row, height);
}

/* The same for one whose picture ends in rows of a single tile, a sky or the dark: above and below there is more of that, but for what stands
   in the first row and goes on upwards. */
static int row_past_the_end(int layer, int column, int row, int screen_row, int height)
{
    int first = round_in(screen_row, height), below = row - screen_row;

    if (first >= MapRoomsPlainFrom(layer) && first + SCREEN_FIELDS_DOWN > height)
        first -= height;                /* it is the end that the screen shows above the first row */
    int at = first + below;
    if (at >= height)
        return below < SCREEN_FIELDS_DOWN ? at - height : height - 1;
    if (at >= 0)
        return at;
    return first >= 0 && MapRoomsGoesUp(layer, column) ? 0 : height - 1;
}

/* The same for a layer that moves by itself: it comes round. Beside the original's screen it does so where its picture ends. Above and below
   the picture's first and last row go on, unless they fit together or it ends in one single tile. */
static const TilePicture *field_that_comes_round(const MapLayer *layer, int column, int row, int screen_row, bool on_screen)
{
    int number = layer_number(layer);
    MapField drawn_there = MapRoomsDrawn(number);

    if (!on_screen) {
        if (MapRoomsPlainFrom(number) > 0)
            row = row_past_the_end(number, round_in(column, *layer->tiles_x), row, screen_row, *layer->tiles_y);
        else if (!MapRoomsJoinsDown(number))
            row = row_that_goes_on(row, screen_row, *layer->tiles_y);
        if (drawn_there.column < *layer->tiles_x) {
            column = round_in(column, drawn_there.column);
            if (row >= drawn_there.row)
                row = drawn_there.row - 1;
        }
    }
    MapField field = { (u8)round_in(column, *layer->tiles_x), (u8)round_in(row, *layer->tiles_y) };

    MapNightField(field.column, field.row, &field);
    return &drawn[number][field.row][field.column];
}

/* Sends the two rows of tiles of a row of fields, where they are new. */
static void send_rows(int layer, int at, const TilePicture *const fields[], int count)
{
    u16 words[2][WIDE_COLUMNS];

    for (int i = 0; i < count; i++) {
        words[0][i * 2] = fields[i]->upper_left;
        words[0][i * 2 + 1] = fields[i]->upper_right;
        words[1][i * 2] = fields[i]->lower_left;
        words[1][i * 2 + 1] = fields[i]->lower_right;
    }
    for (int i = 0; i < 2; i++) {
        u16 *before = sent[layer][at * 2 + i];
        size_t bytes = (size_t)count * 2 * sizeof(u16);

        if (memcmp(before, words[i], bytes) == 0)
            continue;
        memcpy(before, words[i], bytes);
        video_map((TileMap)(MAP_WIDE_1 + layer), 0, at * 2 + i, count * 2, 1, words[i]);
    }
}

/* Puts the fields in sight of a layer together, with one more on every side for the shaking. */
static void make_layer(int number)
{
    enum { SPARE = 1 };
    MapLayer layer = MapLayerOf(number);
    bool by_rooms = MapRoomsHold(number);
    int x = stands[number].x, y = stands[number].y;
    int first_column = field_of(x - view.x) - SPARE;
    int first_row = field_of(y - view.y) - SPARE;
    int columns = field_of(x + SCREEN_ACROSS + view.x) + SPARE + 1 - first_column;
    int rows = field_of(y + SCREEN_DOWN + view.y) + SPARE + 1 - first_row;
    int screen_column = field_of(x), screen_row = field_of(y);

    for (int down = 0; down < rows; down++) {
        const TilePicture *fields[WIDE_COLUMNS / 2];
        int row = first_row + down;

        for (int across = 0; across < columns; across++) {
            int column = first_column + across;
            bool on_screen = column >= screen_column && column < screen_column + SCREEN_FIELDS_ACROSS && row >= screen_row
                             && row < screen_row + SCREEN_FIELDS_DOWN;

            fields[across] = by_rooms ? field_shown(&layer, column, row, on_screen) : field_that_comes_round(&layer, column, row, screen_row, on_screen);
        }
        send_rows(number, down, fields, columns);
    }
    picture.wide[number].on = true;
    picture.wide[number].at_x = (s16)(x - first_column * FIELD_DOTS);
    picture.wide[number].at_y = (s16)(y - first_row * FIELD_DOTS);
}

/* A hero who has come to a place that was not reached before, or a screen that an event has moved to, shows more of the map. While the party
   walks in or out nobody counts. */
static void look_for_more(void)
{
    for (int i = 0; i < HEROES && g.leave_state == 0; i++) {
        const Actor *hero = &g.actors[i];

        if (actor_in_play(hero) && !(hero->look_flags & OBJECT_HIDDEN))
            MapRoomsReach(hero->plane & PLANE_SECOND, hero->x / FIELD_DOTS, hero->y / FIELD_DOTS);
    }
    MapRoomsSee(field_of(home_x()), field_of(home_y()));     /* where it is shown can still be the last map's */
}

void MapViewUpdate(void)
{
    if (!is_wanted()) {
        picture.wide[FIRST_LAYER].on = false;
        picture.wide[SECOND_LAYER].on = false;
        return;
    }
    if (!picture.wide[FIRST_LAYER].on || !followed)
        MapViewFollow();                /* the view has just grown, or the map is another one */
    MapRoomsFind();
    look_for_more();
    make_layer(FIRST_LAYER);
    if (g.layer_2_scrolls != 0 && g.layer_2_tiles_x != 0 && g.layer_2_tiles_y != 0)
        make_layer(SECOND_LAYER);
    else
        picture.wide[SECOND_LAYER].on = false;
}

/* ---- for the objects ---- */

/* They are asked for before the picture follows, so the rooms may still have to be found. */
static bool is_ready(void)
{
    if (!is_wanted())
        return false;
    MapRoomsFind();
    if (!side_known || g.leave_state == 0)
        choose_sides();
    return true;
}

bool MapViewEdgeAcross(bool second_plane, int *at)
{
    if (!is_ready() || MapRoomsLoopAcross())
        return false;

    int plane = second_plane ? SECOND_LAYER : FIRST_LAYER;
    if (plane != MapRoomsHome() && *MapLayerOf(plane).scroll_x != *MapLayerOf(MapRoomsHome()).scroll_x)
        return false;
    *at = home_x();
    return true;
}

bool MapViewEdgeDown(bool second_plane, int *at)
{
    if (!is_ready() || MapRoomsLoopDown())
        return false;

    int plane = second_plane ? SECOND_LAYER : FIRST_LAYER;
    if (plane != MapRoomsHome() && *MapLayerOf(plane).scroll_y != *MapLayerOf(MapRoomsHome()).scroll_y)
        return false;
    *at = home_y();
    return true;
}

/* A layer that moves by itself has no rooms. */
static bool has_rooms(bool second_plane) { return MapRoomsHold(second_plane ? SECOND_LAYER : FIRST_LAYER); }

bool MapViewHidesPlace(bool second_plane, int x, int y)
{
    if (x >= 0 && x < SCREEN_ACROSS && y >= 0 && y < SCREEN_DOWN)
        return false;
    if (!is_ready() || !has_rooms(second_plane))
        return false;
    return !MapRoomsField(field_of(home_x() + x), field_of(home_y() + y)).is_itself;
}

bool MapViewHidesField(bool second_plane, int column, int row)
{
    return is_ready() && has_rooms(second_plane) && !MapRoomsField(column, row).is_itself;
}
