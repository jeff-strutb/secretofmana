/* The map's picture, a row or a column of fields at a time, made ready for video memory. */
#include "som.h"

/*
 * A layer is drawn into two tile maps side by side, 512 dots wide and 256 high.
 * As it scrolls, the row or column of fields that comes into sight is laid out
 * at $7F:D000 and sent in the vertical blank. $2E asks for rows and $2F for
 * columns: bits 0 and 1 for the first layer, 2 and 3 for the second, where 1 is
 * the lower or right edge and 2 the upper or left one. In the same byte bit 7
 * then says that the first layer's is ready, bit 6 the second's.
 */
enum { EDGE = 0x03, FAR_EDGE = 1, SECOND_LAYER_SHIFT = 2, FIRST_READY = 0x80, SECOND_READY = 0x40 };
enum { FIELD = 16, PICTURE_LOWER = 0xF0, PICTURE_RIGHT = 0x100 };
/* A layer's map in bank $7F: a byte a field, 128 to a row. */
enum { MAP_BANK = 0x7F, MAP_ROW = 0x80 };
/* A field is two tiles wide and high; a tile's word in a tile map has two bytes. */
enum { ROW_BYTES = 0x44, COLUMN_FIELDS = 16, LINE_BYTES = 0x40 };

/* Where the numbers of a layer are kept. */
struct layer {
    u32 map;                          /* its map's offset in bank $7F */
    u32 x, y;                         /* place of the picture on it */
    u32 wide, high;                   /* its size in dots */
    u32 fields_across;
    u32 shown_x, shown_y;             /* its scroll in the tile maps */
    u32 row_to, row_to_high;          /* place in video memory of the row */
    u32 row_first_part, row_rest;     /* bytes up to the edge of the tile maps, and beyond it */
    u32 column_to, column_to_high;
    u32 upper_left, upper_right, lower_left, lower_right;   /* the tiles each field is made of */
    u32 upper_line, lower_line, left_line, right_line;      /* the tiles laid out for sending */
    u16 tile_maps;                    /* its tile maps in video memory */
};

static const struct layer first_layer = {
    .map = layer_1_fields, .x = map_scroll_x, .y = map_scroll_y, .wide = map_wrap_width, .high = map_wrap_height,
    .fields_across = layer_1_tiles_x, .shown_x = layer_1_shown_x, .shown_y = layer_1_shown_y,
    .row_to = map_row_to, .row_to_high = map_row_to + 1, .row_first_part = map_row_first_part, .row_rest = map_row_rest,
    .column_to = map_column_to, .column_to_high = map_column_to + 1,
    .upper_left = map_tile_pictures, .upper_right = map_tile_pictures + 2, .lower_left = map_tile_pictures + 4, .lower_right = map_tile_pictures + 6,
    .upper_line = map_row_upper, .lower_line = map_row_lower, .left_line = map_column_left, .right_line = map_column_right,
    .tile_maps = 0x5000,
};

static const struct layer second_layer = {
    .map = layer_2_fields, .x = map_second_scroll_x, .y = map_second_scroll_y, .wide = map_second_wrap_width, .high = second_wrap_or_hover_drift,
    .fields_across = layer_2_tiles_x, .shown_x = layer_2_shown_x, .shown_y = layer_2_shown_y,
    .row_to = second_row_or_film_to, .row_to_high = second_row_or_film_to + 1, .row_first_part = map_second_row_first_part, .row_rest = map_second_row_rest,
    .column_to = map_second_column_to, .column_to_high = map_second_column_to + 1,
    .upper_left = map_second_tile_pictures, .upper_right = map_second_tile_pictures + 2, .lower_left = map_second_tile_pictures + 4, .lower_right = map_second_tile_pictures + 6,
    .upper_line = map_second_row_upper, .lower_line = map_second_row_lower, .left_line = map_second_column_left, .right_line = map_second_column_right,
    .tile_maps = 0x3800,
};

/* A place on a map that joins up with itself. */
static u16 wrapped(u16 at, u32 size)
{
    if (at >= rd16(size)) {
        at -= rd16(size);
    }
    return at;
}

/* Lays out the row of 17 fields that lies $00 dots below the picture's upper edge. */
static u8 lay_out_row(const struct layer *layer)
{
    u16 line = rd16(layer->y);
    line += rd16(scratch_a);
    line = wrapped(line, layer->high) & 0x07F0;
    wr16(work_a, (u16)((line << 3) + rd16(layer->map)));
    wr8(scratch_e, (u8)(rd16(layer->x) >> 4));

    u16 shown = rd16(scratch_a);
    shown += rd16(layer->shown_y);
    wr16(layer->row_to, (u16)((shown & 0xF0) << 2 | layer->tile_maps));
    shown = rd16(layer->shown_x);
    u8 column = LO(shown) >> 3 & 0x1E;
    wr8(layer->row_to, column | rd8(layer->row_to));
    wr8(layer->row_rest, (u8)(column * 2 + 4));
    wr8(layer->row_first_part, (u8)(LINE_BYTES - column * 2));
    if (HI(shown) != 0) {
        set8(layer->row_to_high, 0x04);
    }

    u16 tiles;
    u16 to = 0;
    do {
        u8 field = rd8(scratch_e);
        u8 next = (u8)(field + 1);
        wr8(scratch_e, next);
        if (next >= rd8(layer->fields_across)) {
            wr8(scratch_e, (u8)(next - rd8(layer->fields_across)));
        }
        tiles = (u16)(rd8(AT(MAP_BANK, rd16(work_a)) + field) << 3);
        wr16(layer->upper_line + to, rd16(layer->upper_left + tiles));
        wr16(layer->lower_line + to, rd16(layer->lower_left + tiles));
        to += 2;
        wr16(layer->upper_line + to, rd16(layer->upper_right + tiles));
        wr16(layer->lower_line + to, rd16(layer->lower_right + tiles));
        to += 2;
    } while (to < ROW_BYTES);
    return LO(tiles);
}

/* Lays out the column of 16 fields that lies $00 dots right of the picture's left edge. */
static u8 lay_out_column(const struct layer *layer)
{
    u16 line = rd16(layer->y) & 0x07F0;
    wr16(scratch_e, line);
    wr16(work_a, (u16)((line << 3) + rd16(layer->map)));
    u16 below = rd16(layer->high);
    below -= rd16(scratch_e);
    wr16(scratch_e, below >> 4);

    u16 across = rd16(layer->x);
    across += rd16(scratch_a);
    across = wrapped(across, layer->wide) >> 4;
    wr16(work_k, across);
    wr8(work_a, LO(across) | rd8(work_a));

    u16 shown = rd16(layer->shown_x);
    shown += rd16(scratch_a);
    wr8(layer->column_to, LO(shown) >> 3 & 0x1E);
    wr8(layer->column_to_high, (u8)(HI(layer->tile_maps) + (shown & 0x0100 ? 4 : 0)));

    wr8(scratch_a, COLUMN_FIELDS);
    wr8(scratch_b, 0);
    u16 to = rd8(layer->shown_y) >> 2 & 0xFC;
    u16 tiles;
    do {
        tiles = (u16)((rd16(AT(MAP_BANK, rd16(work_a))) & 0xFF) << 3);
        wr16(work_a, (u16)(rd16(work_a) + MAP_ROW));
        if (dec16(scratch_e) == 0) {
            /* over the lower edge of the map: on with its first row */
            u16 top = rd16(layer->map);
            top |= rd16(work_k);
            wr16(work_a, top);
        }
        wr16(layer->left_line + to, rd16(layer->upper_left + tiles));
        wr16(layer->right_line + to, rd16(layer->upper_right + tiles));
        to += 2;
        wr16(layer->left_line + to, rd16(layer->lower_left + tiles));
        wr16(layer->right_line + to, rd16(layer->lower_right + tiles));
        to += 2;
        if (to >= LINE_BYTES) {
            to = 0;
        }
    } while (dec16(scratch_a) != 0);
    return LO(tiles);
}

/*
 * @routine C0:C7C3 MapRowPrepare
 * WHAT IT DOES: Makes the rows of fields ready that the next vertical blank is
 * to send.
 * HOW: When $2E asks for none, a field that was changed gets its turn. From $C0
 * on both layers' rows are ready already.
 * WAITS: no.
 * Entry: y is only handed on. Exit: y the low byte of the last field's offset, or
 * as it came when nothing was made.
 */
u8 MapRowPrepare(u8 y)
{
    u8 wanted = rd8(map_rows_wanted);
    if (wanted == 0) {
        return MapRowPrepareIfChanged(y);
    }
    if (wanted < (FIRST_READY | SECOND_READY)) {
        return MapRowPrepareLayers(wanted, y);
    }
    MapRowPrepareNothing();
    return y;
}

/*
 * @routine C0:C7CD MapRowPrepareNothing
 * WHAT IT DOES: The end shared by the routines around it when no row is to be made.
 * HOW: A return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapRowPrepareNothing(void)
{
}

/*
 * @routine C0:C7CE MapRowPrepareIfChanged
 * WHAT IT DOES: Makes a row ready when a field in the picture was changed.
 * HOW: $82 is not 0 then.
 * WAITS: no.
 * Entry: y is only handed on. Exit: y as the row leaves it, or as it came.
 */
u8 MapRowPrepareIfChanged(u8 y)
{
    if (rd8(changed_field_layer) == 0) {
        MapRowPrepareNothing();
        return y;
    }
    return MapRowPrepareChanged();
}

/*
 * @routine C0:C7D5 MapRowPrepareLayers
 * WHAT IT DOES: Makes the wanted rows ready with the data bank at $7F.
 * HOW: Sets the bank for the routine that does it, and puts it back.
 * WAITS: no.
 * Entry: a what $2E holds, y handed on. Exit: y as the last row leaves it.
 */
u8 MapRowPrepareLayers(u8 a, u8 y)
{
    return MapRowPrepareWanted(a, y);
}

/*
 * @routine C0:C7E3 MapRowPrepareWanted
 * WHAT IT DOES: Makes a new row ready for each layer that wants one.
 * HOW: 1 is the row 240 dots down, 2 or 3 the one at the upper edge. $2E then
 * says which are ready.
 * WAITS: no.
 * Entry: a what $2E holds, y handed on. Exit: y the low byte of the last field's
 * offset, or as it came.
 */
u8 MapRowPrepareWanted(u8 a, u8 y)
{
    u8 edge = a & EDGE;
    if (edge != 0) {
        wr16(scratch_a, edge == FAR_EDGE ? PICTURE_LOWER : 0);
        y = MapRowLayOutFirst();
        set8(map_rows_wanted, FIRST_READY);
    }

    edge = rd8(map_rows_wanted) >> SECOND_LAYER_SHIFT & EDGE;
    if (edge == 0) {
        MapRowPrepareNothing();
        return y;
    }
    wr16(scratch_a, edge == FAR_EDGE ? PICTURE_LOWER : 0);
    y = MapRowLayOutSecond();
    set8(map_rows_wanted, SECOND_READY);
    return y;
}

/*
 * @routine C0:C820 MapRowPrepareChanged
 * WHAT IT DOES: Makes the row of a changed field ready, so that the change is seen.
 * HOW: $83 is the row's line in the picture; it goes 16 dots up for the next
 * time. Bit 6 of $82 means that the row above is to be done too: it is cleared
 * then, and the second time all of $82 is. Bit 7 chooses the second layer.
 * WAITS: no.
 * Entry: nothing. Exit: y the low byte of the last field's offset.
 */
u8 MapRowPrepareChanged(void)
{
    enum { SECOND = 0x80, TWO_ROWS = 0x40 };

    u16 line = rd16(changed_field_line) & 0xFF;
    wr16(scratch_a, line);
    wr8(changed_field_line, (u8)(LO(line) - FIELD));
    bool again = (rd8(changed_field_layer) & TWO_ROWS) != 0;
    u8 change = rd8(changed_field_layer);
    wr8(changed_field_layer, again ? change ^ TWO_ROWS : 0);

    if (change & SECOND) {
        wr8(map_rows_wanted, SECOND_READY);
        return MapRowLayOutSecond();
    }
    wr8(map_rows_wanted, FIRST_READY);
    return MapRowLayOutFirst();
}

/*
 * @routine C0:C859 MapRowLayOutFirst
 * WHAT IT DOES: Lays out a row of fields of the first layer for video memory.
 * HOW: From the picture's place and the line given, both going round at the map's
 * edges, come the fields; each gives four tiles from $7F:C000. The 17 fields are
 * two lines of tiles at $D000 and $D044. $76 is their place in video memory, $6C
 * the bytes that fit before the right edge of the two tile maps and $6D the rest.
 * WAITS: no.
 * Entry: $00 the row's line in the picture. Exit: y the low byte of the last
 * field's offset in the table of tiles.
 */
u8 MapRowLayOutFirst(void)
{
    return lay_out_row(&first_layer);
}

/*
 * @routine C0:C8EF MapColumnPrepare
 * WHAT IT DOES: Makes the columns of fields ready that the next vertical blank is
 * to send.
 * HOW: Nothing when $2F asks for none, or when both layers' are ready already.
 * WAITS: no.
 * Entry: y is only handed on. Exit: a what $2F held or as the last column leaves
 * it, y the low byte of the last field's offset or as it came.
 */
struct r_a8_y8 MapColumnPrepare(u8 y)
{
    u8 wanted = rd8(map_columns_wanted);
    if (wanted != 0 && wanted < (FIRST_READY | SECOND_READY)) {
        return MapColumnPrepareLayers(wanted, y);
    }
    MapColumnPrepareNothing();
    return (struct r_a8_y8){ wanted, y };
}

/*
 * @routine C0:C8F9 MapColumnPrepareNothing
 * WHAT IT DOES: The end shared by the routines around it when no column is to be
 * made.
 * HOW: A return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapColumnPrepareNothing(void)
{
}

/*
 * @routine C0:C8FA MapColumnPrepareLayers
 * WHAT IT DOES: Makes the wanted columns ready with the data bank at $7F.
 * HOW: Sets the bank for the routine that does it, and puts it back.
 * WAITS: no.
 * Entry: a what $2F holds, y handed on. Exit: a and y as that routine leaves them.
 */
struct r_a8_y8 MapColumnPrepareLayers(u8 a, u8 y)
{
    return MapColumnPrepareWanted(a, y);
}

/*
 * @routine C0:C908 MapColumnPrepareWanted
 * WHAT IT DOES: Makes a new column ready for each layer that wants one.
 * HOW: 1 is the column 256 dots to the right, 2 or 3 the one at the left edge.
 * $2F then says which are ready.
 * WAITS: no.
 * Entry: a what $2F holds, y handed on. Exit: a $40 when the second layer's was
 * made, else 0; y the low byte of the last field's offset, or as it came.
 */
struct r_a8_y8 MapColumnPrepareWanted(u8 a, u8 y)
{
    u8 edge = a & EDGE;
    if (edge != 0) {
        wr16(scratch_a, edge == FAR_EDGE ? PICTURE_RIGHT : 0);
        y = MapColumnLayOutFirst();
        set8(map_columns_wanted, FIRST_READY);
    }

    edge = rd8(map_columns_wanted) >> SECOND_LAYER_SHIFT & EDGE;
    if (edge == 0) {
        MapColumnPrepareNothing();
        return (struct r_a8_y8){ 0, y };
    }
    wr16(scratch_a, edge == FAR_EDGE ? PICTURE_RIGHT : 0);
    y = MapColumnLayOutSecond();
    set8(map_columns_wanted, SECOND_READY);
    return (struct r_a8_y8){ SECOND_READY, y };
}

/*
 * @routine C0:C945 MapColumnLayOutFirst
 * WHAT IT DOES: Lays out a column of fields of the first layer for video memory.
 * HOW: 16 fields from the picture's upper edge down. The count of rows left to
 * the lower edge of the map brings the place back to its first row. The tiles
 * become two columns at $7F:D200 and $D240, begun at the line where the tile map
 * has the picture's upper edge and going round after 32 tiles. $78 is their
 * place in video memory.
 * WAITS: no.
 * Entry: $00 the column's place in the picture. Exit: y the low byte of the last
 * field's offset in the table of tiles.
 */
u8 MapColumnLayOutFirst(void)
{
    return lay_out_column(&first_layer);
}

/*
 * @routine C0:D0C2 MapRowLayOutSecond
 * WHAT IT DOES: Lays out a row of fields of the second layer for video memory.
 * HOW: As for the first layer, with the tiles from $7F:C800 to $D100 and $D144,
 * the place in $A4 and the two lengths in $6E and $6F.
 * WAITS: no.
 * Entry: $00 the row's line in the picture. Exit: y the low byte of the last
 * field's offset in the table of tiles.
 */
u8 MapRowLayOutSecond(void)
{
    return lay_out_row(&second_layer);
}

/*
 * @routine C0:D158 MapColumnLayOutSecond
 * WHAT IT DOES: Lays out a column of fields of the second layer for video memory.
 * HOW: As for the first layer, with the tiles from $7F:C800 to $D280 and $D2C0 and
 * the place in $A6.
 * WAITS: no.
 * Entry: $00 the column's place in the picture. Exit: y the low byte of the last
 * field's offset in the table of tiles.
 */
u8 MapColumnLayOutSecond(void)
{
    return lay_out_column(&second_layer);
}
