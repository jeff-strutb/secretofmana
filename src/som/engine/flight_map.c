/* The flight: the map of the world, unpacked row by row and brought to the ground picture. */
#include "som.h"

/* Marks at $2E for a row and $2F for a column of the ground. */
enum {
    AHEAD = 1,          /* wanted, at the far side; anything else below 128 the near side */
    BEHIND = 2,
    READY = 0xFF        /* unpacked, waits for the vertical blank */
};
enum {
    WORLD_BITS = 0x1FF,         /* the world is 512 fields square */
    PICTURE_BITS = 0x7F,        /* the ground picture 128 */
    HALF_PICTURE = 0x40
};

/*
 * @routine C0:983A FlightMapFetch
 * WHAT IT DOES: Makes the row and the column of the ground ready that the flight has
 * come in reach of.
 * HOW: The row first, as the column is taken from the rows already unpacked.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightMapFetch(void)
{
    FlightMapFetchRow();
    FlightMapFetchColumn();
}

/*
 * @routine C0:9840 FlightMapSend
 * WHAT IT DOES: Sends the new column and row of the ground to video memory.
 * HOW: Only when bit 7 of $EC says that it is the flight that runs.
 * WAITS: no; it runs in the vertical blank.
 * Entry: a only handed back. Exit: a as the last of the two left it.
 */
u8 FlightMapSend(u8 a)
{
    if (!(rd8(blank_wanted) & 0x80)) {
        return a;
    }
    a = FlightMapSendColumn(a);
    return FlightMapSendRow(a);
}

/*
 * @routine C0:984D FlightMapSendColumn
 * WHAT IT DOES: Sends a column of 128 fields to the ground picture, if one is ready.
 * HOW: The bytes lie at $0B80; only the low bytes of video memory are written, a
 * step of 128 words apart.
 * WAITS: no.
 * Entry: a only handed back. Exit: a as given if there was nothing to do, else $80.
 */
u8 FlightMapSendColumn(u8 a)
{
    if (!(rd8(map_columns_wanted) & 0x80)) {
        return a;
    }
    wr8(map_columns_wanted, 0);
    wr8(VMAIN, 3);
    wr16(DMAP7, 0x1800);
    wr8(A1B7, 0);
    wr16(A1T7L, PTR(flight_column_fields));
    wr16(VMADDL, rd16(map_column_to));
    wr16(DAS7L, 0x0080);
    wr8(MDMAEN, 0x80);
    return 0x80;
}

/*
 * @routine C0:9881 FlightMapSendRow
 * WHAT IT DOES: Sends a row of 128 fields to the ground picture, if one is ready.
 * HOW: The row starts somewhere inside the picture's row and wraps at its end, so
 * it goes in two pieces. The second one goes on where the first ended, unless
 * that is the end of the unpacked row of 512, where it starts at its beginning.
 * WAITS: no.
 * Entry: a only handed back. Exit: a as given if there was nothing to do, $80 if
 * the row went in one piece, else the low byte of the place it was sent from.
 */
u8 FlightMapSendRow(u8 a)
{
    if (!(rd8(map_rows_wanted) & 0x80)) {
        return a;
    }
    wr8(map_rows_wanted, 0);
    wr8(VMAIN, 0);
    wr16(DMAP7, 0x1800);
    wr8(A1B7, 0x7F);
    wr16(A1T7L, rd16(row_from_or_logo_column_to));
    u16 to = rd16(map_row_to);
    wr16(VMADDL, to);
    u16 count = (u16)(((to & PICTURE_BITS) ^ PICTURE_BITS) + 1);
    wr16(DAS7L, count);
    wr8(MDMAEN, 0x80);
    if (count == 0x80) {
        return LO(count);
    }
    wr16(DAS7L, (u16)((count ^ PICTURE_BITS) + 1));
    wr16(VMADDL, rd16(map_row_to) & 0x3F80);
    u16 from = rd16(row_from_or_logo_column_to) & WORLD_BITS;
    if (from >= 0x180) {
        from = rd16(row_from_or_logo_column_to) & 0xFE00;
        wr16(A1T7L, from);
    }
    wr8(MDMAEN, 0x80);
    return LO(from);
}

/* The field at the edge of the picture around a place, ahead of it or behind. */
static u16 edge_field(u16 place, bool ahead)
{
    u16 field = place >> 3;
    return (u16)(ahead ? field + HALF_PICTURE - 1 : field - HALF_PICTURE);
}

/*
 * @routine C0:98E4 FlightMapFetchRow
 * WHAT IT DOES: Unpacks the row of the world that comes into the ground picture.
 * HOW: The row lies 63 fields after the middle or 64 before it, by the mark at $2E.
 * It is unpacked to $7F:0000, where 128 rows of 512 fields have room. $74 is
 * then where the 128 fields to send start and $76 where they go; the mark is
 * set to ready.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightMapFetchRow(void)
{
    u8 mark = rd8(map_rows_wanted);
    if (mark == 0 || mark & 0x80) {
        return;
    }
    u16 row = edge_field(rd16(world_y), mark == AHEAD);
    MapWorldUnpackRow(row);
    wr16(row_from_or_logo_column_to, (u16)(row << 9));

    u16 column = edge_field(rd16(world_x), false) & WORLD_BITS;
    column |= rd16(row_from_or_logo_column_to);
    wr16(row_from_or_logo_column_to, column);
    wr16(map_row_to, column & PICTURE_BITS);
    u16 row_place = rd16(row_from_or_logo_column_to) >> 2 & 0x3F80;
    wr16(map_row_to, row_place | rd16(map_row_to));
    wr8(map_rows_wanted, READY);
}

/*
 * @routine C0:993C FlightMapFetchColumn
 * WHAT IT DOES: Collects the column of the world that comes into the ground picture.
 * HOW: The column lies 63 fields after the middle or 64 before it, by the mark at
 * $2F. Its 128 fields are picked from the unpacked rows at $7F:0000, 512 apart, into
 * $0B80; $78 is where they go. The mark is set to ready.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightMapFetchColumn(void)
{
    u8 mark = rd8(map_columns_wanted);
    if (mark == 0 || mark & 0x80) {
        return;
    }
    u16 column = edge_field(rd16(world_x), mark == AHEAD) & WORLD_BITS;
    wr16(scratch_a, column);
    wr16(map_column_to, column & PICTURE_BITS);
    wr8(scratch_c, 0x7F);
    for (u8 i = 0; i < 128; i++) {
        wr8(flight_column_fields + i, rd8(rd24(scratch_a)));
        wr8(scratch_b, (u8)(rd8(scratch_b) + 2));
    }
    wr8(map_columns_wanted, READY);
}

/*
 * @routine C0:9985 MapWorldCopyUnpacker
 * WHAT IT DOES: Copies the loop that unpacks a row of the world to work RAM at $0B00.
 * HOW: The loop is changed there for each row, which it could not be in ROM. 64
 * bytes are copied, the last word first, a few more than the loop has.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapWorldCopyUnpacker(void)
{
    for (int i = 0x3E; i >= 0; i -= 2) {
        wr16(world_unpacker + (u32)i, rd16(world_unpacker_source + (u32)i));
    }
}

/*
 * @routine C0:9996 FlightMapFillPicture
 * WHAT IT DOES: Fills the whole ground picture and the backdrop at the start of a flight.
 * HOW: Moves the place at $FC down by a field 128 times, unpacking and sending
 * the row before it each time, and puts the place back. Then turns the heading
 * back by a quarter of the circle and forward again in 64 steps, with a column of
 * the two backdrop layers made and sent at each.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void FlightMapFillPicture(void)
{
    MapWorldCopyUnpacker();
    u16 place = rd16(world_y);
    for (u8 rows = 128; rows != 0; rows--) {
        wr8(map_rows_wanted, BEHIND);
        FlightMapFetchRow();
        (void)FlightMapSendRow(LO(rd16(map_row_to)));
        wr16(world_y, (u16)(rd16(world_y) + 8));
    }
    wr16(world_y, place);

    wr16(flight_heading, (u16)(rd16(flight_heading) - 0x100) & 0x3FF);
    wr8(work_b, 0x40);
    do {
        wr16(flight_heading, (u16)(4 + rd16(flight_heading)) & 0x3FF);
        FlightTurnHorizon(0, 4);
        (void)FlightSendHorizon();
    } while (dec8(work_b) != 0);
}

/*
 * @routine C0:99F3 MapWorldUnpackRow
 * WHAT IT DOES: Unpacks one row of the world map to its place among the 128 rows in
 * work RAM.
 * HOW: The place is the row's low seven bits times 512, in $7F.
 * WAITS: no.
 * Entry: a the row, of which 0 to 511 counts. Exit: nothing.
 */
void MapWorldUnpackRow(u16 a)
{
    u16 row = a & WORLD_BITS;
    wr16(WMADDL, (u16)(row << 9));
    MapWorldUnpackRowTo(row);
}

/*
 * @routine C0:9A06 MapWorldUnpackRowTo
 * WHAT IT DOES: Unpacks one row of the world map to the place set in the work RAM port.
 * HOW: A table of words at C6:8000 gives where the packed row starts and a table of
 * bits at C6:7FC0 whether it is in bank C6 or C7. The start's high byte is
 * written into the two loads of the copied loop and the low byte is the index
 * it begins with. The bank stays at $0B3E, from where it is made the data bank.
 * WAITS: no.
 * Entry: y the row; the low 16 bits of the place already in the port. Exit: nothing.
 */
void MapWorldUnpackRowTo(u16 y)
{
    u16 row = y;
    u16 start = rd16(world_row_starts + (u16)(row << 1));
    wr16(world_unpacker + 1, start & 0xFF00);
    wr16(world_unpacker + 23, start & 0xFF00);
    wr16(world_unpacker + 58, start & 0x00FF);
    wr8(WMADDH, 1);
    wr8(world_unpacker + 60, rd8(world_row_banks + LO(row >> 3)));
    u8 bank_bit = rd8(world_unpacker + 60) >> (row & 7) & 1;
    wr8(world_unpacker + 62, bank_bit | 0xC6);
    u16 from = rd16(world_unpacker + 58);
    wr8(world_unpacker + 59, 0);
    MapWorldUnpackFields(WORLD_BITS, from, bank_bit | 0xC6);
}

/*
 * @routine C0:9A60 MapWorldUnpackFields
 * WHAT IT DOES: Unpacks the 512 fields of a row of the world map.
 * HOW: Bytes below $C0 are fields. A byte from $C0 on says how often the next one
 * comes, less one, in its low six bits. The loop runs from its copy at $0B00;
 * the addresses of its two loads, at $0B01 and $0B17, are set for each row. In ROM both loads say $8400, which is never used.
 * WAITS: no.
 * Entry: x how many fields are wanted, less one; y the index of the first packed
 * byte; db its bank. Exit: nothing.
 */
void MapWorldUnpackFields(u16 x, u16 y, u8 db)
{
    u16 left = x;
    u16 from = y;

    do {
        u8 packed = rd8(AT(db, rd16(world_unpacker + 1)) + from);
        from++;
        if (packed < 0xC0) {
            wr8(WMDATA, packed);
            left--;
        } else {
            wr8(world_unpacker + 58, packed & 0x3F);
            u8 field = rd8(AT(db, rd16(world_unpacker + 23)) + from);
            from++;
            u16 more = rd16(world_unpacker + 58);
            do {
                wr8(WMDATA, field);
                more--;
            } while (!(more & 0x8000));
            left = (u16)(left - rd16(world_unpacker + 58) - 1);
        }
    } while (!(left & 0x8000));
}
