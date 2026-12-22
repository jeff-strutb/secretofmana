/* Putting a map together: the pieces it is made of, the flags they hang on, and their unpacking. */
#include <stdio.h>
#include <stdlib.h>

#include "engine/map_parts.h"
#include "engine/map_view.h"
#include "engine/map_picture.h"
#include "engine/map_screen.h"

enum { MOST_PARTS = 8, MOST_NOTES = 56, FIRST_OF_CODES = 0xF8, LAST_PART_ENDS = 0xFF };

/* A small part of a piece, packed by itself. */
typedef struct PiecePart {
    u8 size;                            /* fields across less one in the low digit, down in the high one */
    const u8 *codes;
} PiecePart;

/* Where in the layer a part goes. */
typedef struct PartNote { u8 part; u8 *to; } PartNote;

/* A piece while it is laid. */
typedef struct Laying {
    PiecePart parts[MOST_PARTS];
    PartNote notes[MOST_NOTES];
    int noted;
    const u8 *codes;                    /* the next code */
    u8 *row;                            /* in the layer's store, at the piece's left edge */
    u8 column;                          /* the next field in it */
    u8 width;
    u8 rows_left;
} Laying;

/* On to the next row; false when the piece is full. */
static bool next_row(Laying *l)
{
    l->row += MAP_FIELDS;
    return --l->rows_left != 0;
}

/* Fills the next field, and goes to the next row at the piece's right edge; false when the piece is full. */
static bool put_field(Laying *l, u8 field)
{
    l->row[l->column++] = field;
    if (l->column < l->width)
        return true;
    l->column = 0;
    return next_row(l);
}

/* Codes 0xC0 to 0xDF: the field some fields back, over and over. */
static bool repeat_field(Laying *l, u8 code)
{
    u8 back = (u8)((code >> 3 & 3) + 1);
    const u8 *from = l->row;
    u8 column = (u8)(l->column - back);

    if (l->column < back) {
        column = (u8)(column + l->width);
        from -= MAP_FIELDS;
    }
    u8 field = from[column];
    for (int left = (code & 7) + 1; left != 0; left--) {
        if (!put_field(l, field))
            return false;
    }
    return true;
}

/* Fields copied from the place `rows` rows above. */
static bool copy_from_above(Laying *l, int rows, int count)
{
    for (; count != 0; count--) {
        if (!put_field(l, l->row[l->column - rows * MAP_FIELDS]))
            return false;
    }
    return true;
}

/* Codes 0xE8 to 0xEF: fields copied from up to 16 fields back. */
static bool copy_from_before(Laying *l, u8 code)
{
    u8 how = *l->codes++;
    u8 back = (u8)(((code & 7) << 1 | how >> 7) + 1);
    const u8 *from = l->row;
    u8 column = (u8)(l->column - back);

    /* Where `back` is more than the column and the width together, the column stays one of 256 counted from the row above, and the fields
       come from somewhere to the right. One small part does so, in three maps, and other pieces cover what it lays. */
    if (l->column < back) {
        column = (u8)(column + l->width);
        from -= MAP_FIELDS;
    }
    for (int left = (how & 0x7F) + 1; left != 0; left--) {
        u8 field = from[column++];
        if (column >= l->width) {
            column = (u8)(column - l->width);
            from += MAP_FIELDS;
        }
        if (!put_field(l, field))
            return false;
    }
    return true;
}

/* Fields whose numbers count up or down from the one before. */
static bool count_on(Laying *l, int count, int by)
{
    u8 field = l->column != 0 ? l->row[l->column - 1] : l->row[l->width - 1 - MAP_FIELDS];

    for (; count != 0; count--) {
        field = (u8)(field + by);
        if (!put_field(l, field))
            return false;
    }
    return true;
}

/* Codes 0xF8 to 0xFF: a small part goes here later. The field is left as it is. */
static bool note_part(Laying *l, u8 code)
{
    u8 *to = &l->row[l->column];

    l->notes[l->noted++] = (PartNote){ code & 7, to };
    return put_field(l, *to);
}

/* Carries out one code of a packed piece; false when the piece is full. */
static bool unpack_code(Laying *l)
{
    enum { REPEAT = 0xC0, ABOVE_LONG = 0xE0, BEFORE = 0xE8, COUNT_LONG = 0xF0 };
    u8 code = *l->codes++;

    if (code < REPEAT)
        return put_field(l, code);
    if (code < ABOVE_LONG)
        return repeat_field(l, code);
    if (code == ABOVE_LONG) {
        u8 how = *l->codes++;
        return copy_from_above(l, how & 0x80 ? 2 : 1, (how & 0x7F) + 1);
    }
    if (code < BEFORE)
        return copy_from_above(l, 1, (code & 7) + 1);
    if (code < COUNT_LONG)
        return copy_from_before(l, code);
    if (code == COUNT_LONG) {
        u8 how = *l->codes++;
        return count_on(l, (how & 0x7F) + 1, how & 0x80 ? -1 : 1);
    }
    if (code < FIRST_OF_CODES)
        return count_on(l, (code & 7) + 1, 1);
    return note_part(l, code);
}

/*
 * @routine C0:CD93 MapPieceUnpack
 * WHAT IT DOES: Unpacks a piece of a map, or a small part of one, into the map.
 * HOW: The fields are filled in row by row until the piece is full. A byte below 0xC0 is a field. The others stand for more: 0xC0 to
 * 0xDF repeats the field up to four back, up to eight times; 0xE0 copies from one or two rows above, as many as a second byte says,
 * 0xE1 to 0xE7 up to eight from the row above; 0xE8 to 0xEF copies from up to 16 fields back, as many as a second byte says; 0xF0
 * with a second byte goes on counting up or down from the field before, 0xF1 to 0xF7 only up; 0xF8 to 0xFF leaves the field and
 * notes that a small part begins there.
 */
static void unpack(Laying *l, const u8 *codes, u8 *to, int width, int height)
{
    l->codes = codes;
    l->row = to;
    l->column = 0;
    l->width = (u8)width;
    l->rows_left = (u8)height;
    while (unpack_code(l))
        ;
}

/* The first piece of a layer gives it its size: the first layer's until the map has a second one. */
static void set_layer_size(int width, int height)
{
    MapLayer layer = MapLayerOf(g.layer_2_scrolls == 0 ? FIRST_LAYER : SECOND_LAYER);

    if (*layer.tiles_x != 0)
        return;
    *layer.tiles_x = (u8)width;
    *layer.tiles_y = (u8)height;
    *layer.wrap_width = (u16)(width * FIELD_DOTS);
    *layer.wrap_height = (u16)(height * FIELD_DOTS);
}

/*
 * @routine C0:CC72 MapPieceLay
 * @routine C0:CBC2 MapPartsClear
 * WHAT IT DOES: Puts one piece into the map, with the small parts that lie in it.
 * HOW: Two bytes in front are the size less 1, times 2. When one of their low bits is set, a list of up to eight small parts follows,
 * each with a byte of its size and its packed data, ended by a byte from 0xF8 on, the last one by 0xFF. Unpacking the piece notes
 * where in it they belong, and they are unpacked over it one after the other, which may note some more.
 */
void MapPieceLay(int piece, bool second_layer, int column, int row)
{
    enum { HAS_PARTS = 1 };
    const u8 *from = data_wide(data.map_piece_places[piece]);
    if (from == NULL) {
        fprintf(stderr, "map %d wants piece %d, which there is not\n", g.map_number, piece);
        exit(EXIT_FAILURE);
    }
    Laying l = { .noted = 0 };
    int width = (from[0] >> 1) + 1;
    int height = (from[1] >> 1) + 1;
    bool has_parts = (from[0] | from[1]) & HAS_PARTS;

    set_layer_size(width, height);
    from += 2;
    for (int i = 0; has_parts; i++) {
        l.parts[i].size = *from++;
        l.parts[i].codes = from;
        while (*from < FIRST_OF_CODES)
            from++;
        has_parts = *from++ != LAST_PART_ENDS;
    }
    unpack(&l, from, &MapLayerOf(second_layer ? SECOND_LAYER : FIRST_LAYER).fields[row][column], width, height);
    for (int i = 0; i < l.noted; i++) {
        const PiecePart *part = &l.parts[l.notes[i].part];
        unpack(&l, part->codes, l.notes[i].to, (part->size & 0x0F) + 1, (part->size >> 4) + 1);
    }
    MapViewLaid();
}

/*
 * @routine C0:CB90 MapPiecesLay
 * @routine C0:CBD1 MapPieceTake
 * WHAT IT DOES: Puts a map together from the pieces of its list whose event flags have the right values.
 * HOW: An entry can begin the first or the second layer; the others go on in the one of the entry before. That the second one begins is
 * counted in g.layer_2_scrolls, whether its piece is laid or not. Where a layer begins was noted too, but in every map that is
 * field 0, 0.
 */
void MapPiecesLay(void)
{
    const MapPieceEntry *entry = (const MapPieceEntry *)data_at(SET_MAP_PIECE_LISTS, data.map_piece_lists[g.map_number]);
    bool second_layer = false;

    for (; entry->begins != MAP_LIST_END; entry++) {
        if (entry->begins == PIECE_BEGINS_FIRST)
            second_layer = false;
        if (entry->begins == PIECE_BEGINS_SECOND) {
            second_layer = true;
            g.layer_2_scrolls++;
        }
        u8 value = g.event_flags[entry->flag];
        if (value >= entry->least && value <= entry->most)
            MapPieceLay(entry->piece, second_layer, entry->column, entry->row);
    }
}

/*
 * @routine C0:D037 MapTilesOwn
 * WHAT IT DOES: Gives each field that can change by itself a tile of its own.
 */
void MapTilesOwn(void)
{
    for (int i = 0; i < LAYERS; i++) {
        MapLayer layer = MapLayerOf(i);
        int copies = 0;
        for (int row = 0; row < *layer.tiles_y; row++) {
            for (int column = 0; column < *layer.tiles_x; column++) {
                u8 *field = &layer.fields[row][column];
                if (layer.grounds[*field].flags & GROUND_OWN_TILE)
                    *field = (u8)(i == FIRST_LAYER ? MapTileCopyFirst(*field, copies++) : MapTileCopySecond(*field, copies++));
            }
        }
    }
}

/*
 * @routine C0:CAFF MapPiecesRefreshFar
 * @routine C0:CB27 MapPiecesRefresh
 * WHAT IT DOES: Puts the whole map together again, or one piece into it, and draws the picture anew.
 */
enum { LAY, DRAW };

Progress MapPiecesRefresh(void)
{
    static KEEP Step step;

    if (step_at(&step) == LAY) {
        MapPiecesLay();
        MapTilesOwn();
        step_to(&step, DRAW);
    }
    if (MapPictureRedraw() == WAITING)
        return WAITING;
    return step_end(&step);
}

Progress MapPieceRefresh(int piece, bool second_layer, int column, int row)
{
    static KEEP Step step;

    if (step_at(&step) == LAY) {
        MapPieceLay(piece, second_layer, column, row);
        step_to(&step, DRAW);
    }
    if (MapPictureRedraw() == WAITING)
        return WAITING;
    return step_end(&step);
}
