/* New rows and columns of the map while it scrolls: finding out which are wanted, and sending them. */
#include "som.h"

/* What a layer wants in one direction: nothing, the edge ahead or the one behind. */
enum { NO_EDGE = 0, EDGE_AHEAD = 1, EDGE_BEHIND = 2, FIELD = 0x0010, FIELD_BITS = 0xFFF0 };
/* In $2E and $2F, once the tiles are ready to be sent. */
enum { FIRST_LAYER = 0x80, SECOND_LAYER = 0x40 };

/* Has the scrolling passed into another field of 16 dots since the last time?
   0 and one field are looked at apart, for a map that joins up with itself. */
static u8 passed_edge(u32 noted_at, u32 scroll_at)
{
    if (rd16(noted_at) == 0) {
        u16 now = rd16(scroll_at) & FIELD_BITS;
        if (now == 0) {
            return NO_EDGE;
        }
        wr16(noted_at, now);
        return now == FIELD ? EDGE_AHEAD : EDGE_BEHIND;
    }
    u16 now = rd16(scroll_at) & FIELD_BITS;
    if (now == 0) {
        u16 before = rd16(noted_at);
        wr16(noted_at, 0);
        return before == FIELD ? EDGE_BEHIND : EDGE_AHEAD;
    }
    u16 before = rd16(noted_at);
    if (now == before) {
        return NO_EDGE;
    }
    wr16(noted_at, now);
    return (u16)(now - before) & 0x8000 ? EDGE_BEHIND : EDGE_AHEAD;
}

/*
 * @routine C0:C59F MapScrollFindEdges
 * WHAT IT DOES: Finds the rows and columns that scrolling has brought to the edge,
 * and has their tiles made ready.
 * HOW: Each scroll value, rounded down to 16 dots, is compared with the one noted.
 * A step on gives 1, a step back 2; the second layer's marks stand two bits
 * higher. $2F is for columns, $2E for rows. A second layer is looked at only when
 * $B9 is set. With bit 2 of the screen mode in $29 nothing at all is wanted.
 * WAITS: no.
 * Entry: nothing. Exit: a and y as the making of the columns leaves them, or the
 * screen mode and the last row mark.
 */
struct r_a8_y8 MapScrollFindEdges(void)
{
    enum { NO_ROWS_MODE = 0x04 };

    u8 column = passed_edge(map_x_tile_or_show_way_y, map_scroll_x);
    u8 row = passed_edge(map_y_tile_or_show_part_y, map_scroll_y);
    wr8(map_columns_wanted, column);
    wr8(map_rows_wanted, row);

    if (rd8(layer_2_scrolls) != 0) {
        column = passed_edge(second_x_tile_or_flight_show, map_second_scroll_x);
        row = passed_edge(second_y_tile_or_show_frames, map_second_scroll_y);
        u8 mode = rd8(map_screen_mode);
        if (mode & NO_ROWS_MODE) {
            wr8(map_columns_wanted, 0);
            wr8(map_rows_wanted, 0);
            return (struct r_a8_y8){ mode, row };
        }
        set8(map_columns_wanted, (u8)(column << 2));
        set8(map_rows_wanted, (u8)(row << 2));
    }
    row = MapRowPrepare(row);
    return MapColumnPrepare(row);
}

static void send_bytes(u8 count)
{
    enum { CHANNEL_7 = 0x80 };

    wr8(DAS7L, count);
    wr8(MDMAEN, CHANNEL_7);
}

/* A column of fields: two columns of tiles, 32 high. */
static void send_column(u16 tiles, u32 place_at)
{
    enum { COLUMN_BYTES = 0x40 };

    wr16(A1T7L, tiles);
    wr16(VMADDL, rd16(place_at));
    send_bytes(COLUMN_BYTES);
    wr16(VMADDL, (u16)(rd16(place_at) + 1));
    send_bytes(COLUMN_BYTES);
}

/* A row of fields: two rows of tiles. Each is cut in two where the tile map's
   first screen of 32 columns ends and the other one begins. */
static void send_row(u16 tiles, u32 place_at, u32 first_bytes_at, u32 rest_bytes_at)
{
    enum { NEXT_ROW = 0x0020, OTHER_SCREEN = 0x0400, ROW_START = 0xFFE0 };

    wr16(A1T7L, tiles);
    wr16(VMADDL, rd16(place_at));
    send_bytes(rd8(first_bytes_at));

    u16 place = rd16(place_at) | NEXT_ROW;
    wr16(place_at, place);
    wr16(VMADDL, (place ^ (OTHER_SCREEN | NEXT_ROW)) & ROW_START);
    send_bytes(rd8(rest_bytes_at));

    wr16(VMADDL, rd16(place_at));
    send_bytes(rd8(first_bytes_at));

    wr8(DAS7L, rd8(rest_bytes_at));
    wr16(VMADDL, (rd16(place_at) ^ OTHER_SCREEN) & ROW_START);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine C0:C692 MapSendEdges
 * WHAT IT DOES: Sends the new columns and rows of both layers to video memory.
 * HOW: Bit 7 of $2F and $2E is for the first layer, bit 6 for the second. The tiles
 * lie in bank 7F: rows at $D000 and $D100, columns at $D200 and $D280. Both marks
 * are cleared.
 * WAITS: no; to be called in the vertical blank or with the screen off.
 * Entry: nothing. Exit: nothing.
 */
void MapSendEdges(void)
{
    enum { DOWN_A_COLUMN = 0x81, ALONG_A_ROW = 0x80, WORDS_TO_VRAM = 0x1801 };

    wr8(DAS7H, 0);
    wr8(A1B7, 0x7F);
    wr16(DMAP7, WORDS_TO_VRAM);
    wr8(VMAIN, DOWN_A_COLUMN);
    if (rd8(map_columns_wanted) & FIRST_LAYER) {
        send_column(0xD200, map_column_to);
    }
    if (rd8(map_columns_wanted) & SECOND_LAYER) {
        send_column(0xD280, map_second_column_to);
    }
    wr8(map_columns_wanted, 0);

    wr8(VMAIN, ALONG_A_ROW);
    if (rd8(map_rows_wanted) & FIRST_LAYER) {
        send_row(0xD000, map_row_to, map_row_first_part, map_row_rest);
    }
    if (rd8(map_rows_wanted) & SECOND_LAYER) {
        send_row(0xD100, second_row_or_film_to, map_second_row_first_part, map_second_row_rest);
    }
    wr8(map_rows_wanted, 0);
}
