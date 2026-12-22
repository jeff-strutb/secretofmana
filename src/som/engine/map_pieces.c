/* Putting a map together: the pieces it is made of, the flags they hang on, and their unpacking. */
#include "som.h"

/* A layer's map in bank $7F has a byte a field, 128 to a row. */
enum { MAP_BANK = 0x7F, MAP_ROW = 0x80 };
/* A piece's list at $7F:FF00: small parts of it, 4 bytes each, and from $20 on where they are to go. */
enum { LIST_ENTRY = 4 };

/* A byte of the map's list of pieces. */
static u8 list_byte(u8 n)
{
    return rd8(rd24(map_mosaic) + n);
}

/* A size in two bytes, fields across and down, as the first piece of a layer sets it. */
static void set_layer_size(u32 across, u32 down, u32 high, u32 wide)
{
    wr8(across, rd8(object_now));
    u8 rows = rd8(work_f);
    wr8(down, rows);
    wr16(high, (u16)(rows << 4));
    wr16(wide, (u16)((rd16(across) & 0xFF) << 4));
}

/* The next byte of the packed piece. */
static u8 next_code(void)
{
    u8 code = rd8(rd24(work_n));
    if (inc8(work_n) == 0) {
        if (inc8(work_o) == 0) {
            inc8(work_p);
        }
    }
    return code;
}

/* A field in the row that is being filled, and one in the row copied from. */
static u32 field_here(u8 column)
{
    return AT(MAP_BANK, rd16(work_c)) + column;
}

static u32 field_there(u8 column)
{
    return AT(MAP_BANK, rd16(scratch_a)) + column;
}

/* Takes $00 to the row above the one that is being filled. */
static void copy_from_row_above(void)
{
    wr16(scratch_a, (u16)(rd16(work_c) - MAP_ROW));
}

/* On to the next row; false when the piece is full. */
static bool next_row(void)
{
    wr16(work_c, (u16)(rd16(work_c) + MAP_ROW));
    return dec8(work_f) != 0;
}

/* On by one field, to the next row at the piece's right edge; false when the piece is full. */
static bool next_field(u8 column)
{
    column++;
    wr8(scratch_e, column);
    if (column < rd8(object_now)) {
        return true;
    }
    wr8(scratch_e, (u8)(column - rd8(object_now)));
    return next_row();
}

/* The field some fields back, over and over. */
static bool repeat_field(u8 code)
{
    u8 left = code & 0x07;
    wr8(scratch_c, (u8)((code >> 3 & 0x03) + 1));

    u8 now = rd8(scratch_e);
    u8 back = rd8(scratch_c);
    u8 column = (u8)(now - back);
    u8 field = rd8(field_here(column));
    if (now < back) {
        column += rd8(object_now);
        copy_from_row_above();
        field = rd8(field_there(column));
    }
    wr8(scratch_c, field);

    column = rd8(scratch_e);
    do {
        wr8(field_here(column), field);
        column++;
        if (column >= rd8(object_now)) {
            column -= rd8(object_now);
            if (!next_row()) {
                return false;
            }
            field = rd8(scratch_c);
        }
    } while (left-- != 0);
    wr8(scratch_e, column);
    return true;
}

/* Fields copied from a row above, whose address is in $00; one more than `more`. */
static bool copy_from_above(u8 more)
{
    u8 column = rd8(scratch_e);
    wr8(scratch_c, more);
    u8 end = (u8)(more + rd8(scratch_e) + 1);

    if (end < rd8(object_now)) {
        wr8(scratch_e, end);
        u16 from = (u16)(column + rd16(scratch_a));
        u16 to = (u16)(column + rd16(work_c));
        u16 count = rd16(scratch_c) & 0x7F;
        move_up(AT(MAP_BANK, to), AT(MAP_BANK, from), count + 1u);
        return true;
    }

    /* it goes over the right edge: this row first, then the others from their left edge */
    u8 over = (u8)(end - rd8(object_now));
    wr8(scratch_e, over);
    wr8(scratch_c, (u8)(rd8(scratch_c) - over));
    u16 from = (u16)(column + rd16(scratch_a));
    u16 to = (u16)(column + rd16(work_c));
    u16 count = rd16(scratch_c) & 0x7F;
    for (;;) {
        move_up(AT(MAP_BANK, to), AT(MAP_BANK, from), count + 1u);
        wr16(scratch_a, (u16)(rd16(scratch_a) + MAP_ROW));
        if (!next_row()) {
            return false;
        }
        over = rd8(scratch_e);
        if (over == 0) {
            return true;
        }
        bool whole_row = over >= rd8(object_now);
        if (whole_row) {
            wr8(scratch_e, (u8)(over - rd8(object_now)));
        }
        from = rd16(scratch_a);
        to = rd16(work_c);
        count = (u16)((rd16(whole_row ? object_now : scratch_e) & 0x7F) - 1);
        if (!whole_row) {
            move_up(AT(MAP_BANK, to), AT(MAP_BANK, from), count + 1u);
            return true;
        }
    }
}

/* Code $E0: a second byte says how many, and in bit 7 whether one or two rows up. */
static bool copy_long_from_above(void)
{
    u8 how = next_code();
    wr8(scratch_a, how & 0x80);
    wr8(scratch_a + 1, 0);
    bool no_borrow = true;
    u16 from = rd16(work_c);
    from = sub16(from, rd16(scratch_a), &no_borrow);
    from = sub16(from, MAP_ROW, &no_borrow);
    wr16(scratch_a, from);
    return copy_from_above(how & 0x7F);
}

/* Codes $E8 to $EF: fields copied from up to 16 fields back. */
static bool copy_from_before(u8 code)
{
    wr8(scratch_c, code & 0x07);
    u8 how = next_code();
    wr8(scratch_c, (u8)(rd8(scratch_c) << 1 | how >> 7));
    inc8(scratch_c);
    u8 left = how & 0x7F;
    wr8(scratch_a, rd8(work_c));
    wr8(scratch_a + 1, rd8(work_d));

    u8 now = rd8(scratch_e);
    u8 back = rd8(scratch_c);
    u8 from = (u8)(now - back);
    wr8(scratch_c, from);
    if (now < back) {
        wr8(scratch_c, (u8)(from + rd8(object_now)));
        wr16(scratch_a, (u16)(rd16(scratch_a) - MAP_ROW));
    }
    do {
        u8 field = rd8(field_there(rd8(scratch_c)));
        u8 column = rd8(scratch_e);
        wr8(field_here(column), field);
        inc8(scratch_c);
        from = rd8(scratch_c);
        if (from >= rd8(object_now)) {
            wr8(scratch_c, (u8)(from - rd8(object_now)));
            wr16(scratch_a, (u16)(rd16(scratch_a) + MAP_ROW));
        }
        if (!next_field(column)) {
            return false;
        }
    } while (left-- != 0);
    return true;
}

/* Fields whose numbers count up or down from the one before; one more than `more`. */
static bool count_on(u8 more, bool down)
{
    u8 column = (u8)(rd8(scratch_e) - 1);
    u8 field = rd8(field_here(column));
    if (column >= 0x80) {
        column += rd8(object_now);
        copy_from_row_above();
        field = rd8(field_there(column));
    }

    column = rd8(scratch_e);
    u8 left = more;
    do {
        field = (u8)(down ? field - 1 : field + 1);
        wr8(field_here(column), field);
        column++;
        if (column >= rd8(object_now)) {
            column -= rd8(object_now);
            wr8(scratch_e, column);
            if (!next_row()) {
                return false;
            }
        }
    } while (left-- != 0);
    wr8(scratch_e, column);
    return true;
}

/* Codes $F8 to $FF: a small part goes here later. Its place is noted, and the field is left as it is. */
static bool note_part(u8 code)
{
    u8 column = rd8(scratch_e);
    u8 part = code & 0x07;
    (void)rd8(map_work_area + (u8)(part * LIST_ENTRY));
    u8 number = rd8(work_g);
    inc8(work_g);
    u8 entry = (u8)(number * LIST_ENTRY);
    u8 at = rd8(work_c);
    at += rd8(scratch_e);
    wr8(map_piece_part_places + 2 + entry, at);
    wr8(map_piece_part_places + 3 + entry, rd8(work_d));
    wr8(map_piece_part_places + entry, part | 0x80);
    return next_field(column);
}

/* Carries out one code of a packed piece; false when the piece is full. */
static bool unpack_code(u8 code)
{
    enum {
        REPEAT = 0xC0, ABOVE_LONG = 0xE0, ABOVE_SHORT = 0xE1, BEFORE = 0xE8, COUNT_LONG = 0xF0,
        COUNT_SHORT = 0xF1, PART = 0xF8
    };

    if (code < REPEAT) {
        u8 column = rd8(scratch_e);
        wr8(field_here(column), code);
        return next_field(column);
    }
    if (code < ABOVE_LONG) {
        return repeat_field(code);
    }
    if (code < ABOVE_SHORT) {
        return copy_long_from_above();
    }
    if (code < BEFORE) {
        copy_from_row_above();
        return copy_from_above(code & 0x07);
    }
    if (code < COUNT_LONG) {
        return copy_from_before(code);
    }
    if (code < COUNT_SHORT) {
        u8 how = next_code();
        return count_on(how & 0x7F, (how & 0x80) != 0);
    }
    if (code < PART) {
        return count_on(code & 0x07, false);
    }
    return note_part(code);
}

/* Goes over every field of a layer and gives those that can change a tile of their own. */
static void give_own_tiles(u8 across, u8 down, u32 map, u32 grounds, void (*copy)(u16 tile, u16 field))
{
    wr8(work_c, across);
    wr8(object_now, down);
    wr8(work_d, 0);
    wr8(work_f, 0);
    wr16(work_a, rd16(map));
    wr16(work_i, 0);
    do {
        u16 field = 0;
        do {
            u16 tile = (u16)((rd16(AT(MAP_BANK, rd16(work_a)) + field) & 0xFF) << 2);
            if (rd16(grounds + tile) & 0x8000) {
                copy(tile, field);
            }
            field++;
        } while (field < rd16(work_c));
        wr16(work_a, (u16)(rd16(work_a) + MAP_ROW));
    } while (dec16(object_now) != 0);
}

/*
 * @routine C0:CAFF MapPiecesRefreshFar
 * WHAT IT DOES: Door for the events to changing the map that is shown.
 * HOW: The 16 bytes from $20 on are kept at $05F0 and put back afterwards.
 * WAITS: as the drawing does.
 * Entry: carry set for the whole map, clear for one piece, whose number is in $00
 * and place in $12. Exit: nothing.
 */
void MapPiecesRefreshFar(bool c)
{
    enum { LAST_WORD = 14 };

    for (int i = LAST_WORD; i >= 0; i -= 2) {
        wr16(map_kept_places + (u32)i, rd16(DP(map_mosaic, i)));
    }
    MapPiecesRefresh(c);
    for (int i = LAST_WORD; i >= 0; i -= 2) {
        wr16(DP(map_mosaic, i), rd16(map_kept_places + (u32)i));
    }
}

/*
 * @routine C0:CB27 MapPiecesRefresh
 * WHAT IT DOES: Puts the whole map together again, or one piece into it, and draws
 * the picture anew.
 * HOW: For one piece the list of small parts is cleared first.
 * WAITS: as the drawing does.
 * Entry: carry set for the whole map, clear for one piece, whose number is in $00
 * and place in $12. Exit: nothing.
 */
void MapPiecesRefresh(bool c)
{
    if (c) {
        MapPiecesLay();
        MapTilesOwn();
    } else {
        MapPartsClear();
        wr16(work_g, 0);
        MapPieceLay();
    }
    MapPictureRedraw();
}

/*
 * @routine C0:CB90 MapPiecesLay
 * WHAT IT DOES: Puts a map together from its pieces.
 * HOW: The table at C8:5000 has where the list of each map begins, and with it
 * where the one before ends. An entry has five bytes; one that begins a layer has
 * a byte more in front, which the routine for the entry steps over.
 * WAITS: no.
 * Entry: the map's number in $DC. Exit: nothing.
 */
void MapPiecesLay(void)
{
    enum { ENTRY = 5 };

    u16 map = (u16)(rd16(map_number) << 1);
    wr16(map_mosaic, rd16(map_piece_lists + map));
    wr16(map_pieces_end, rd16(map_piece_lists + 2 + map));
    wr8(map_sub_screens, BANK(map_piece_lists));
    u16 at;
    do {
        MapPieceTake();
        at = (u16)(rd16(map_mosaic) + ENTRY);
        wr16(map_mosaic, at);
    } while (at < rd16(map_pieces_end));
}

/*
 * @routine C0:CBC2 MapPartsClear
 * WHAT IT DOES: Clears the lists of the small parts of a piece.
 * HOW: 256 bytes at $7F:FF00.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapPartsClear(void)
{
    for (u16 i = 0; i < 0x100; i += 2) {
        wr16(map_work_area + i, 0);
    }
}

/*
 * @routine C0:CBD1 MapPieceTake
 * WHAT IT DOES: Takes an entry of a map's list, and puts its piece into the map when
 * a flag has the right value.
 * HOW: A byte $FE or $FF in front begins the first or the second layer, and the
 * entry's place becomes the place of that layer's map ($FF also notes in $B9 that
 * there is a second layer). The entry has a flag's number, the lowest value it may
 * have in the high digit and the highest in the low digit, then the piece's number
 * in the first byte and the low bits of the two others, which are column and row
 * above that. A piece of the second layer goes to the map at $4000.
 * WAITS: no.
 * Entry: $20 the entry's address. Exit: nothing.
 */
void MapPieceTake(void)
{
    enum { NEW_LAYER = 0xFE, NEW_SECOND = 0xFF, IN_SECOND = 0x40 };

    MapPartsClear();
    wr8(work_g, 0);
    wr8(work_h, 0);
    u8 flag = list_byte(0);
    if (flag >= NEW_LAYER) {
        if (inc8(map_mosaic) == 0) {
            inc8(map_main_screens);
        }
        if (flag != NEW_SECOND) {
            wr8(layer_1_corner_x, list_byte(3) >> 1);
            u8 row = list_byte(4) >> 1;
            wr8(layer_1_corner_y, row);
            wr16(layer_1_fields, (u16)(row << 7 | rd8(layer_1_corner_x)));
            wr8(work_d, 0);
        } else {
            wr8(work_d, IN_SECOND);
            wr8(film_from_or_corner_x, list_byte(3) >> 1);
            u8 row = list_byte(4) >> 1;
            wr8(layer_2_corner_y, row);
            wr16(layer_2_fields, (u16)(IN_SECOND << 8 | row << 7 | rd8(film_from_or_corner_x)));
            inc8(layer_2_scrolls);
        }
        flag = list_byte(0);
    }

    wr8(scratch_a, rd8(event_flags + flag));
    u8 limits = list_byte(1);
    wr8(scratch_b, limits & 0x0F);
    wr8(scratch_c, limits >> 4);
    u8 value = rd8(scratch_a);
    if (value < rd8(scratch_c)) {
        return;
    }
    if (value > rd8(scratch_b)) {
        return;
    }

    /* $00 and $01 become the piece's number, $12 and $13 its place in the map */
    wr8(work_d, rd8(work_d) & IN_SECOND);
    wr8(scratch_a, list_byte(2));
    u8 column = list_byte(3);
    u8 number = (u8)(rd8(scratch_b) >> 1 | (column & 1) << 7);
    wr8(scratch_b, number);
    wr8(work_c, column & 0xFE);
    u8 row = list_byte(4);
    u8 bit_8 = number >> 7;
    number = (u8)(number << 1 | (row & 1));
    wr8(scratch_b, number);
    number = (u8)(number << 1 | bit_8);
    wr8(scratch_b, number);
    row >>= 1;
    wr8(work_d, row >> 1 | rd8(work_d));
    wr8(work_c, (u8)(rd8(work_c) >> 1 | (row & 1) << 7));
    MapPieceLay();
}

/*
 * @routine C0:CC72 MapPieceLay
 * WHAT IT DOES: Puts one piece into the map, with the small parts that lie in it.
 * HOW: The pieces are packed in four banks: the three words at the start of bank CD
 * are the first numbers of banks CE, CF and CC, and the table from the third word
 * on has their places. Two bytes in front are the size less 1, times 2. The first
 * piece of a layer gives the map its size. When one of the two low bits is set, a
 * list of up to eight small parts follows, each with a byte of its size and its
 * packed data, ended by a byte from $F8 on, the last one by $FF; their places are
 * noted in a list. Unpacking the piece notes where in it they belong, and they are
 * unpacked over it one after the other, which may note some more. A part's
 * address is made with the low byte of its offset alone, so that parts can only
 * be in the first 256 bytes.
 * WAITS: no.
 * Entry: the piece's number in $00, its place in the map in $12. Exit: nothing.
 */
void MapPieceLay(void)
{
    enum { NUMBER = 0x03FF, PART_END = 0xF8, LAST_PART_END = 0xFF, HAS_PARTS = 0x03 };

    u16 piece = rd16(scratch_a) & NUMBER;
    u8 bank = 0xCD;
    if (piece >= rd16(map_piece_bank_starts)) {
        bank = 0xCE;
        if (piece >= rd16(map_piece_bank_starts + 2)) {
            bank = 0xCF;
            if (piece >= rd16(map_piece_places)) {
                bank = 0xCC;
            }
        }
    }
    wr8(work_p, bank);
    wr16(work_n, rd16(map_piece_places + (u16)(piece << 1)));

    u8 size = rd8(rd24(work_n));
    wr8(scratch_a, (u8)(rd8(scratch_a) >> 1 | (size & 1) << 7));
    wr8(object_now, (u8)((size >> 1) + 1));
    size = rd8(rd24(work_n) + 1);
    u8 bits = rd8(scratch_a);
    u8 first_bit = bits >> 7;
    bits = (u8)(bits << 1 | (size & 1));
    wr8(scratch_a, bits);
    wr8(scratch_a, (u8)(bits << 1 | first_bit));
    wr8(work_f, (u8)((size >> 1) + 1));

    if (rd8(layer_2_scrolls) == 0) {
        if (rd8(layer_1_tiles_x) == 0) {
            set_layer_size(layer_1_tiles_x, layer_1_tiles_y, map_wrap_height, map_wrap_width);
        }
    } else if (rd8(layer_2_tiles_x) == 0) {
        set_layer_size(layer_2_tiles_x, layer_2_tiles_y, second_wrap_or_hover_drift, map_second_wrap_width);
    }

    u16 at = 2;
    if (rd8(scratch_a) & HAS_PARTS) {
        u16 entry = 0;
        u8 code;
        do {
            wr8(map_work_area + entry, rd8(rd24(work_n) + at));
            at++;
            bool carry = false;
            wr8(map_work_area + 1 + entry, add8(LO(at), rd8(work_n), &carry));
            wr8(map_work_area + 2 + entry, add8(rd8(work_o), 0, &carry));
            wr8(map_work_area + 3 + entry, add8(rd8(work_p), 0, &carry));
            entry += LIST_ENTRY;
            do {
                code = rd8(rd24(work_n) + at);
                at++;
            } while (code < PART_END);
        } while (code != LAST_PART_END);
    }
    bool carry = false;
    wr16(work_n, add16(at, rd16(work_n), &carry));
    if (carry) {
        inc8(work_p);
    }
    MapPieceUnpack();

    wr8(map_piece_note, 0);
    for (;;) {
        u8 note = rd8(map_piece_note);
        u8 part = rd8(map_piece_part_places + note);
        if (part == 0) {
            return;
        }
        wr8(work_c, rd8(map_piece_part_places + 2 + note));
        wr8(work_d, rd8(map_piece_part_places + 3 + note));
        u8 entry = (u8)(part * LIST_ENTRY);
        size = rd8(map_work_area + entry);
        wr8(object_now, (size & 0x0F) + 1);
        wr8(work_f, (size >> 4) + 1);
        wr8(work_n, rd8(map_work_area + 1 + entry));
        wr8(work_o, rd8(map_work_area + 2 + entry));
        wr8(work_p, rd8(map_work_area + 3 + entry));
        MapPieceUnpack();
        wr8(map_piece_note, (u8)(rd8(map_piece_note) + LIST_ENTRY));
    }
}

/*
 * @routine C0:CD93 MapPieceUnpack
 * WHAT IT DOES: Unpacks a piece of a map, or a small part of one, into the map.
 * HOW: The fields are filled in row by row until the piece is full. A byte below
 * $C0 is a field. The others stand for more: $C0 to $DF repeats the field up to
 * four back, up to eight times; $E0 copies from one or two rows above, as many as
 * a second byte says, $E1 to $E7 up to eight from the row above; $E8 to $EF copies
 * from up to 16 fields back, as many as a second byte says; $F0 with a second
 * byte goes on counting up or down from the field before, $F1 to $F7 only up; $F8
 * to $FF leaves the field and notes that a small part begins there.
 * WAITS: no.
 * Entry: the packed data's address in $1D, the size in $14 and $15, the place in
 * the map in $12, the number of parts noted in $16. Exit: nothing.
 */
void MapPieceUnpack(void)
{
    wr8(scratch_e, 0);
    while (unpack_code(next_code())) {
    }
}

/*
 * @routine C0:D037 MapTilesOwn
 * WHAT IT DOES: Gives each field that can change by itself a tile of its own.
 * HOW: Those are the fields whose tile has the top bit set in the first word of its
 * ground at $7F:B800, and for the second layer, when there is one, at $7F:BC00.
 * WAITS: no.
 * Entry: the maps of the layers put together. Exit: nothing.
 */
void MapTilesOwn(void)
{
    u8 across = rd8(layer_1_tiles_x);
    u8 down = rd8(layer_1_tiles_y);
    give_own_tiles(across, down, layer_1_fields, map_tile_grounds, MapTileCopyFirst);
    if (rd8(layer_2_tiles_x) == 0) {
        return;
    }
    across = rd8(layer_2_tiles_x);
    down = rd8(layer_2_tiles_y);
    give_own_tiles(across, down, layer_2_fields, map_second_tile_grounds, MapTileCopySecond);
}
