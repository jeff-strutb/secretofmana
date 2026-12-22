/* Drawing the whole picture of a map: on entering it, and again after it has changed. */
#include "som.h"

enum { FIELD = 16, PICTURE_ROWS = 16 };

/* Asks for the picture's upper row of each layer the map has, and has it laid out. */
static void lay_out_upper_row(void)
{
    enum { FIRST_UPPER = 0x02, BOTH_UPPER = 0x0A };

    u8 second = rd8(layer_2_scrolls);
    wr8(map_rows_wanted, second != 0 ? BOTH_UPPER : FIRST_UPPER);
    wr8(map_columns_wanted, 0);
    (void)MapRowPrepare(second);
}

/* Puts the picture's edge where the hero comes to stand in its middle. */
static u16 edge_before(u16 field, u16 middle, u32 map_size)
{
    u16 at = (u16)(field * FIELD - middle);
    if (at & 0x8000) {
        at += rd16(map_size);
    }
    return at;
}

/* A place on the first layer, brought onto a second one that may be smaller. */
static u16 onto_second(u16 at, u32 size)
{
    while (at >= rd16(size)) {
        at -= rd16(size);
    }
    return at;
}

/* Keeps a layer's place, and with it the field of 16 dots it is in. */
static void put_place(u32 place, u32 place_field, u16 at)
{
    wr16(place, at);
    wr16(place_field, at & 0xFFF0);
}

/*
 * @routine C0:C9E6 MapPictureDrawFar
 * WHAT IT DOES: Door for other banks to drawing the whole picture.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapPictureDrawFar(void)
{
    MapPictureDraw();
}

/*
 * @routine C0:C9EA MapEnter
 * WHAT IT DOES: Puts a map together, sets the picture to where the heroes come
 * in, and draws it.
 * HOW: The pieces of the map are unpacked and the fields that can change get tiles
 * of their own. With bit 7 of $E8 the picture's place is the one noted when the map
 * was left; else it comes from the column in $DE and the row in $DF, so that they
 * are in the middle. Bit 0 of $DF goes to bit 7 of $BF. A second layer gets the
 * same place, less its own size as often as needed.
 * WAITS: no.
 * Entry: the map's number in $DC. Exit: nothing.
 */
void MapEnter(void)
{
    enum { AS_NOTED = 0x80, FIRST_MAP = 0x0000, SECOND_MAP = 0x4000, MIDDLE_X = 0x78, MIDDLE_Y = 0x68 };

    wr8(layer_1_tiles_x, 0);
    wr8(layer_2_tiles_x, 0);
    wr8(layer_2_scrolls, 0);
    MapPiecesLay();
    MapTilesOwn();
    wr16(layer_1_fields, FIRST_MAP);
    wr16(layer_2_fields, SECOND_MAP);
    if (rd8(map_arrival_kind) & AS_NOTED) {
        MapScrollAsNoted();
        MapPictureDraw();
        return;
    }

    u16 at = edge_before(rd16(map_next_x) & 0x7F, MIDDLE_X, map_wrap_width);
    put_place(map_scroll_x, map_x_tile_or_show_way_y, at);
    if (rd8(layer_2_scrolls) != 0) {
        put_place(map_second_scroll_x, second_x_tile_or_flight_show, onto_second(at, map_second_wrap_width));
    }

    u8 row = rd8(map_next_y);
    wr8(arrival_plane_or_entering, (u8)(rd8(arrival_plane_or_entering) >> 1 | (row & 1) << 7));
    at = edge_before(row >> 1, MIDDLE_Y, map_wrap_height);
    put_place(map_scroll_y, map_y_tile_or_show_part_y, at);
    if (rd8(layer_2_scrolls) != 0) {
        put_place(map_second_scroll_y, second_y_tile_or_show_frames, onto_second(at, second_wrap_or_hover_drift));
    }
    MapPictureDraw();
}

/*
 * @routine C0:CA71 MapPictureDraw
 * WHAT IT DOES: Draws the whole picture of the map while the screen is off.
 * HOW: The scroll in the tile maps is set to the part of a field. Then the upper
 * row is laid out and sent 16 times, with the places down going on by a field each
 * time; at the end they get back what they had.
 * WAITS: no.
 * Entry: the places of the layers in $A8 to $AF. Exit: nothing.
 */
void MapPictureDraw(void)
{
    enum { IN_FIELD = 0x000F };

    wr16(layer_1_shown_x, rd16(map_scroll_x) & IN_FIELD);
    wr16(layer_2_shown_x, rd16(map_second_scroll_x) & IN_FIELD);
    u16 first_y = rd16(map_scroll_y);
    wr16(layer_1_shown_y, first_y & IN_FIELD);
    u16 second_y = rd16(map_second_scroll_y);
    wr16(layer_2_shown_y, second_y & IN_FIELD);

    for (u8 left = PICTURE_ROWS; left != 0; left--) {
        lay_out_upper_row();
        MapSendEdges();
        MapPictureRowDown();
    }

    wr16(layer_2_shown_y, second_y & IN_FIELD);
    wr16(map_second_scroll_y, second_y);
    wr16(layer_1_shown_y, first_y & IN_FIELD);
    wr16(map_scroll_y, first_y);
}

/*
 * @routine C0:CAC6 MapPictureRowDown
 * WHAT IT DOES: Moves the place of the picture down by a field.
 * HOW: The places on the map go round at its lower edge, those in the tile maps
 * just count up. The second layer only when the map has one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapPictureRowDown(void)
{
    u16 at = (u16)(rd16(map_scroll_y) + FIELD);
    if (at >= rd16(map_wrap_height)) {
        at -= rd16(map_wrap_height);
    }
    wr16(map_scroll_y, at);
    wr16(layer_1_shown_y, (u16)(rd16(layer_1_shown_y) + FIELD));

    if (rd8(layer_2_scrolls) == 0) {
        return;
    }
    at = (u16)(rd16(map_second_scroll_y) + FIELD);
    if (at >= rd16(second_wrap_or_hover_drift)) {
        at -= rd16(second_wrap_or_hover_drift);
    }
    wr16(map_second_scroll_y, at);
    wr16(layer_2_shown_y, (u16)(rd16(layer_2_shown_y) + FIELD));
}

/*
 * @routine C0:CB43 MapPictureRedraw
 * WHAT IT DOES: Draws the whole picture anew while the map is shown.
 * HOW: As when a map is entered, a row in each frame, from the upper edge down.
 * The scroll stays as it is.
 * WAITS: for the vertical blank, which clears bit 1 of $EC; 16 times.
 * Entry: the places of the layers. Exit: nothing.
 */
void MapPictureRedraw(void)
{
    enum { BLANK_WANTED = 0x02 };

    u16 first_y = rd16(map_scroll_y);
    u16 first_shown = rd16(layer_1_shown_y);
    u16 second_y = rd16(map_second_scroll_y);
    u16 second_shown = rd16(layer_2_shown_y);

    for (u8 left = PICTURE_ROWS; left != 0; left--) {
        lay_out_upper_row();
        set8(blank_wanted, BLANK_WANTED);
        while (rd8(blank_wanted) & BLANK_WANTED) {
        }
        MapSendEdges();
        MapPictureRowDown();
    }

    wr16(layer_2_shown_y, second_shown);
    wr16(map_second_scroll_y, second_y);
    wr16(layer_1_shown_y, first_shown);
    wr16(map_scroll_y, first_y);
}

/*
 * @routine C0:CB8C MapPictureRedrawFar
 * WHAT IT DOES: Door for other banks to drawing the picture anew.
 * HOW: A near call and a far return.
 * WAITS: as the drawing does.
 * Entry: nothing. Exit: nothing.
 */
void MapPictureRedrawFar(void)
{
    MapPictureRedraw();
}

/*
 * @routine C0:D1F9 MapScrollFirstLeadsDoor
 * WHAT IT DOES: Scrolls the first layer by $84 and $86 and lets the second follow.
 * HOW: Sets the register widths and goes on in the routine that does it.
 * WAITS: no.
 * Entry: the steps in $84 and $86; only the high byte of a is handed on. Exit: a as
 * that routine leaves it.
 */
u16 MapScrollFirstLeadsDoor(u16 a)
{
    return MapScrollFirstLeads(a);
}
