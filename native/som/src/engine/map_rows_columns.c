/* The map's picture, a row or a column of fields at a time. */
#include "engine/map_parts.h"
#include "engine/map_view.h"
#include "video/video.h"

/*
 * A layer is drawn into a tile map of 64 by 32 tiles, 512 dots wide and 256 high. As it scrolls, the row or column of fields that comes
 * into sight is drawn at the edge, over the one that has gone out of it on the other side. A field is two tiles wide and high.
 */
enum { MAP_WIDTH = 64, MAP_HEIGHT = 32, ROW_FIELDS = 17, COLUMN_FIELDS = 16 };
enum { STORE_ROWS = 0x07F0 };           /* a place down on the map as that of its row: a store has 128 */

MapLayer MapLayerOf(int layer)
{
    if (layer == FIRST_LAYER) {
        return (MapLayer){ g.map_fields, g.map_tile_grounds, g.map_tile_pictures, &g.layer_1_tiles_x, &g.layer_1_tiles_y,
                           &g.map_wrap_width, &g.map_wrap_height, &g.map_scroll_x, &g.map_scroll_y, &g.map_x_tile, &g.map_y_tile,
                           &g.layer_1_shown_x, &g.layer_1_shown_y, MAP_LAYER_1 };
    }
    return (MapLayer){ g.map_second_fields, g.map_second_tile_grounds, g.map_second_tile_pictures, &g.layer_2_tiles_x, &g.layer_2_tiles_y,
                       &g.map_second_wrap_width, &g.map_second_wrap_height, &g.map_second_scroll_x, &g.map_second_scroll_y,
                       &g.map_second_x_tile, &g.map_second_y_tile, &g.layer_2_shown_x, &g.layer_2_shown_y, MAP_LAYER_2 };
}

/* A place on a map that joins up with itself. */
static u16 wrapped(u16 at, u16 size)
{
    return at >= size ? (u16)(at - size) : at;
}

/* Tiles beside each other, some of which may be over the right edge of the tile map: they go on at its left one. */
static void put_line(TileMap map, int x, int y, const u16 *words, int count)
{
    int fit = MAP_WIDTH - x;

    if (fit >= count) {
        video_map(map, x, y, count, 1, words);
        return;
    }
    video_map(map, x, y, fit, 1, words);
    video_map(map, 0, y, count - fit, 1, words + fit);
}

/*
 * @routine C0:C859 MapRowLayOutFirst
 * @routine C0:D0C2 MapRowLayOutSecond
 * WHAT IT DOES: Draws a row of fields of a layer.
 */
void MapDrawRow(const MapLayer *layer, u16 y, u16 shown_y)
{
    const u8 *row = layer->fields[(y & STORE_ROWS) / FIELD_DOTS];
    int field = *layer->scroll_x / FIELD_DOTS;
    u16 upper[ROW_FIELDS * 2], lower[ROW_FIELDS * 2];

    for (int i = 0; i < ROW_FIELDS * 2; i += 2) {
        const TilePicture *tile = &layer->pictures[row[field]];
        upper[i] = tile->upper_left;
        upper[i + 1] = tile->upper_right;
        lower[i] = tile->lower_left;
        lower[i + 1] = tile->lower_right;
        if (++field >= *layer->tiles_x)
            field -= *layer->tiles_x;
    }

    int to_x = *layer->shown_x / FIELD_DOTS * 2;
    int to_y = shown_y / FIELD_DOTS * 2 % MAP_HEIGHT;
    put_line(layer->map, to_x, to_y, upper, COUNT(upper));
    put_line(layer->map, to_x, to_y + 1, lower, COUNT(lower));
    MapViewRowDrawn(layer, (y & STORE_ROWS) / FIELD_DOTS);
}

/*
 * @routine C0:C945 MapColumnLayOutFirst
 * @routine C0:D158 MapColumnLayOutSecond
 * WHAT IT DOES: Draws a column of fields of a layer.
 * HOW: Below the lower edge of the map it goes on with the first row; that happens once, so on a map lower than the picture the rest comes
 * from the store's rows behind the map's.
 */
void MapDrawColumn(const MapLayer *layer, u16 across)
{
    u16 y = *layer->scroll_y & STORE_ROWS;
    int row = y / FIELD_DOTS;
    int until_edge = (u16)(*layer->wrap_height - y) / FIELD_DOTS;
    int field = wrapped((u16)(*layer->scroll_x + across), *layer->wrap_width) / FIELD_DOTS;
    int to_x = (*layer->shown_x + across) / FIELD_DOTS * 2 % MAP_WIDTH;
    int to_y = *layer->shown_y / FIELD_DOTS * 2;

    for (int i = 0; i < COLUMN_FIELDS; i++, to_y += 2) {
        const TilePicture *tile = &layer->pictures[layer->fields[row][field]];
        u16 words[4] = { tile->upper_left, tile->upper_right, tile->lower_left, tile->lower_right };
        video_map(layer->map, to_x, to_y % MAP_HEIGHT, 2, 2, words);
        MapViewFieldDrawn(layer, row, field);
        row++;
        if (--until_edge == 0)
            row = 0;
    }
}
