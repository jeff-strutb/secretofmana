/* Drawing the whole picture of a map: on entering it, and again after it has changed. */
#include "engine/map_picture.h"

#include "engine/map_parts.h"
#include "engine/map_return.h"
#include "engine/map_view.h"

enum { PICTURE_ROWS = 16 };

/* Puts the picture's edge where the hero comes to stand in its middle. */
static u16 edge_before(int field, int middle, u16 map_size)
{
    int at = field * FIELD_DOTS - middle;
    return (u16)(at < 0 ? at + map_size : at);
}

/* A place on the first layer, brought onto a second one that may be smaller. */
static u16 onto_second(u16 at, u16 size)
{
    while (at >= size)
        at = (u16)(at - size);
    return at;
}

/* Keeps a layer's place, and with it the field it is in. */
static void put_place(u16 *place, u16 *place_field, u16 at)
{
    *place = at;
    *place_field = (u16)(at - at % FIELD_DOTS);
}

/*
 * @routine C0:C9EA MapEnter
 * WHAT IT DOES: Puts a map together, sets the picture to where the heroes come in, and draws it.
 * HOW: The picture's place is the one noted when the map was left, if all are put where they were; else it comes from the column and the
 * row the heroes come in at, so that they are in the middle. The lowest bit of g.map_next_y is the plane they come in on. A second layer
 * gets the same place, less its own size as often as needed.
 */
void MapEnter(void)
{
    enum { COLUMN = 0x7F, MIDDLE_X = 120, MIDDLE_Y = 104 };

    g.layer_1_tiles_x = 0;
    g.layer_2_tiles_x = 0;
    g.layer_2_scrolls = 0;
    MapPiecesLay();
    MapTilesOwn();
    if (g.map_arrival_kind & ARRIVAL_AS_NOTED) {
        MapScrollAsNoted();
        MapPictureDraw();
        return;
    }

    u16 x = edge_before(g.map_next_x & COLUMN, MIDDLE_X, g.map_wrap_width);
    u16 y = edge_before(g.map_next_y >> 1, MIDDLE_Y, g.map_wrap_height);
    g.arrival_second_plane = g.map_next_y & 1;
    put_place(&g.map_scroll_x, &g.map_x_tile, x);
    put_place(&g.map_scroll_y, &g.map_y_tile, y);
    if (g.layer_2_scrolls != 0) {
        put_place(&g.map_second_scroll_x, &g.map_second_x_tile, onto_second(x, g.map_second_wrap_width));
        put_place(&g.map_second_scroll_y, &g.map_second_y_tile, onto_second(y, g.map_second_wrap_height));
    }
    MapPictureDraw();
}

/*
 * @routine C0:CAC6 MapPictureRowDown
 * WHAT IT DOES: Draws one of the 16 rows of the picture, for each layer the map has.
 * HOW: The places on the map go round at its lower edge, as often as needed, those in the tile maps just count up.
 */
static void draw_row(int row)
{
    int layers = g.layer_2_scrolls != 0 ? LAYERS : 1;

    for (int i = 0; i < layers; i++) {
        MapLayer layer = MapLayerOf(i);
        u16 y = *layer.scroll_y;
        for (int above = row; above != 0; above--) {
            y = (u16)(y + FIELD_DOTS);
            if (y >= *layer.wrap_height)
                y = (u16)(y - *layer.wrap_height);
        }
        MapDrawRow(&layer, y, (u16)(*layer.shown_y + row * FIELD_DOTS));
    }
}

/*
 * @routine C0:CA71 MapPictureDraw
 * WHAT IT DOES: Draws the whole picture of the map while the screen is dark.
 * HOW: The scroll in the tile maps is set to the part of a field first, so that the picture begins in their first fields.
 */
void MapPictureDraw(void)
{
    for (int i = 0; i < LAYERS; i++) {
        MapLayer layer = MapLayerOf(i);
        *layer.shown_x = *layer.scroll_x % FIELD_DOTS;
        *layer.shown_y = *layer.scroll_y % FIELD_DOTS;
    }
    for (int row = 0; row < PICTURE_ROWS; row++)
        draw_row(row);
    MapViewAllDrawn();
}

/*
 * @routine C0:CB43 MapPictureRedraw
 * WHAT IT DOES: Draws the whole picture anew while the map is shown, a row in each frame, from the upper edge down.
 */
Progress MapPictureRedraw(void)
{
    enum { BEGIN, ROWS };
    static KEEP Step step;
    static KEEP int row;

    if (step_at(&step) == BEGIN) {
        row = 0;
        step_to(&step, ROWS);
    } else {
        draw_row(row++);
        if (row == PICTURE_ROWS) {
            MapViewAllDrawn();
            return step_end(&step);
        }
    }
    g.blank_wanted |= WANT_BLANK;
    return WAITING;
}
