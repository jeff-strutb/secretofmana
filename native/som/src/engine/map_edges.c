/* New rows and columns of the map while it scrolls: finding out which are wanted, and drawing them. */
#include "engine/map_parts.h"
#include "engine/map_scroll.h"

enum { BELOW_PICTURE = 240, RIGHT_OF_PICTURE = 256 };

/* Has the scrolling passed into another field since the last time? At the map's first field the one before it is the last: there a
   step is told from a step round by whether it is one field long. */
static FieldEdge passed_edge(u16 *noted, u16 scroll)
{
    u16 before = *noted;
    u16 now = (u16)(scroll - scroll % FIELD_DOTS);

    *noted = now;
    if (now == before)
        return NO_EDGE;
    if (before == 0)
        return now == FIELD_DOTS ? EDGE_AHEAD : EDGE_BEHIND;
    if (now == 0)
        return before == FIELD_DOTS ? EDGE_BEHIND : EDGE_AHEAD;
    return now > before ? EDGE_AHEAD : EDGE_BEHIND;
}

/* A row that lies `line` dots below the picture's upper edge. */
static void draw_row_at(const MapLayer *layer, u16 line)
{
    u16 y = (u16)(*layer->scroll_y + line);

    if (y >= *layer->wrap_height)
        y = (u16)(y - *layer->wrap_height);
    MapDrawRow(layer, y, (u16)(*layer->shown_y + line));
}

/*
 * @routine C0:C820 MapRowPrepareChanged
 * WHAT IT DOES: Draws the row of a changed field, so that the change is seen.
 * HOW: The row's line in the picture goes 16 dots up for the next time. When the row above is to be done too, that is all that is left
 * of the order; else, and the second time, nothing.
 */
static void draw_changed_row(void)
{
    enum { SECOND = 0x80, TWO_ROWS = 0x40 };
    u8 change = g.changed_field_layer;
    MapLayer layer = MapLayerOf(change & SECOND ? SECOND_LAYER : FIRST_LAYER);

    draw_row_at(&layer, g.changed_field_line);
    g.changed_field_line = (u8)(g.changed_field_line - FIELD_DOTS);
    g.changed_field_layer = change & TWO_ROWS ? change ^ TWO_ROWS : 0;
}

/*
 * @routine C0:C59F MapScrollFindEdges
 * @routine C0:C7C3 MapRowPrepare
 * @routine C0:C7CE MapRowPrepareIfChanged
 * @routine C0:C7E3 MapRowPrepareWanted
 * @routine C0:C8EF MapColumnPrepare
 * @routine C0:C908 MapColumnPrepareWanted
 * WHAT IT DOES: Finds the rows and columns that scrolling has brought to the edge, and draws them.
 * HOW: Each scroll, rounded down to 16 dots, is compared with the one noted. A changed row has its turn when no other row is wanted. On a
 * map whose ground turns nothing at all is drawn; but the original asks for that only when the map has a second layer.
 */
void MapScrollFindEdges(void)
{
    enum { TURNED = 0x04 };
    int layers = g.layer_2_scrolls != 0 ? LAYERS : 1;
    FieldEdge columns[LAYERS], rows[LAYERS];
    bool any_row = false;

    for (int i = 0; i < layers; i++) {
        MapLayer layer = MapLayerOf(i);
        columns[i] = passed_edge(layer.edge_x, *layer.scroll_x);
        rows[i] = passed_edge(layer.edge_y, *layer.scroll_y);
        any_row = any_row || rows[i] != NO_EDGE;
    }
    if (layers == LAYERS && g.map_screen_mode & TURNED)
        return;

    for (int i = 0; i < layers; i++) {
        MapLayer layer = MapLayerOf(i);
        if (columns[i] != NO_EDGE)
            MapDrawColumn(&layer, columns[i] == EDGE_AHEAD ? RIGHT_OF_PICTURE : 0);
    }
    for (int i = 0; i < layers; i++) {
        MapLayer layer = MapLayerOf(i);
        if (rows[i] != NO_EDGE)
            draw_row_at(&layer, rows[i] == EDGE_AHEAD ? BELOW_PICTURE : 0);
    }
    if (!any_row && g.changed_field_layer != 0)
        draw_changed_row();
}
