/* Loading a map's tiles and colours, and the small tiles every map shares. */
#include "som.h"

/* What the DMA channel gets for "two bytes to $2118 and $2119", and the bit that starts channel 7. */
enum { WORDS_TO_VIDEO = 0x1801, SAME_BYTE_TO_VIDEO = 0x1809, CHANNEL_7 = 0x80, STEP_AFTER_HIGH = 0x80 };

/* Tiles come in four kinds; the numbers are offsets into the table of their starts, three bytes each. */
enum { TWO_PLANES = 0, THREE_PLANES = 3, WHOLE = 6, WHOLE_PAIRS = 9 };

/*
 * @routine C1:F403 MapLoadTilesAndColours
 * WHAT IT DOES: Loads the colours and all the tiles a map needs.
 * HOW: The moving tiles, the colours, the status line's tiles, the shadows, and last the map's own set.
 * WAITS: no.
 * Entry: the set of colours in $1B, the set of tiles in $1C. Exit: a from the last step.
 */
u16 MapLoadTilesAndColours(void)
{
    MapLoadMovingTiles();
    MapLoadTileColours();
    MapLoadLineTiles();
    MapLoadShadows();
    return MapLoadTileSet();
}

/*
 * @routine C1:F413 MapLoadTileSet
 * WHAT IT DOES: Puts the map's set of tiles together in video memory.
 * HOW: A set is a list of runs in bank CC, from where the table at CC:E27E says up to where the next set
 * begins. A run has three bytes: a word with the first tile and its kind, and the number of tiles. They
 * follow each other from $0000 of video memory on.
 * WAITS: no.
 * Entry: the set in the low six bits of $1C. Exit: a from the last run.
 */
u16 MapLoadTileSet(void)
{
    enum { LISTS_BANK = 0xCC };

    wr8(VMAIN, STEP_AFTER_HIGH);
    wr8(work_c, LISTS_BANK);
    u8 set = (u8)((rd8(work_m) & 0x3F) << 1);
    wr16(work_a, rd16(tile_sets + set));
    u16 end = rd16(tile_sets + 2 + set);
    end = (u16)(end - rd16(work_a));
    wr16(object_now, end);
    wr16(VMADDL, 0);
    wr16(DMAP7, WORDS_TO_VIDEO);

    u16 last;
    u16 at = 0;
    do {
        u16 first = rd16(rd24(work_a) + at);
        at += 2;
        last = MapLoadTileRun(first, at);
        at++;
    } while (at < rd16(object_now));
    return last;
}

/* The word of a run: the kind is in the top three bits. For the thinner tiles it also tells which
   planes are filled with ones; that goes to $00 and $01. */
static u8 read_kind(u16 run)
{
    u8 bits = HI(run) & 0xE0;
    if (bits < 0x80) {
        wr8(scratch_a, bits & 0x40 ? 0xFF : 0);
        wr8(scratch_b, bits & 0x20 ? 0xFF : 0);
        return TWO_PLANES;
    }
    if (bits < 0xC0) {
        wr8(scratch_a, bits & 0x20 ? 0xFF : 0);
        return THREE_PLANES;
    }
    return bits == 0xC0 ? WHOLE : WHOLE_PAIRS;
}

/* The tile's number times 65536 as four bytes from $03 on, halved a few times: $04 to $06 then hold
   the number times 32 (three times) or 64 (twice). */
static void note_offset(u16 tile, int halvings)
{
    wr16(scratch_d, 0);
    for (; halvings != 0; halvings--) {
        u16 falls_out = tile & 1 ? 0x8000 : 0;
        tile >>= 1;
        wr16(scratch_d, (u16)(rd16(scratch_d) >> 1 | falls_out));
    }
    wr16(scratch_f, tile);
}

/* Sends whole tiles by DMA, in two parts if they lie across the end of a bank. Hands back the
   address behind them. */
static u16 send_whole(u8 kind, u16 bytes)
{
    wr16(DAS7L, bytes);
    bool carry = false;
    u16 from = rd16(tile_kind_starts + kind);
    from = add16(from, rd16(scratch_e), &carry);
    wr16(A1T7L, from);
    u8 bank = rd8(tile_kind_starts + 2 + kind) | 0xC0;
    bank = add8(bank, rd8(scratch_g), &carry);
    wr8(A1B7, bank);

    bool crosses = false;
    u16 end = rd16(A1T7L);
    end = add16(end, rd16(DAS7L), &crosses);
    if (crosses && end != 0) {
        bank = rd8(A1B7);
        wr16(DAS7L, (u16)-rd16(A1T7L));
        wr8(MDMAEN, CHANNEL_7);
        wr8(A1B7, (u8)(bank + 1));
        wr16(DAS7L, end);
    }
    wr8(MDMAEN, CHANNEL_7);
    return end;
}

/* One byte on, into the next bank at the end of one. */
static u16 next_byte(u16 at)
{
    at++;
    if (at == 0) {
        inc16(scratch_g);
    }
    return at;
}

/* The first two planes of a tile, eight words. */
static u16 send_two_planes(u16 at)
{
    for (int row = 0; row < 8; row++) {
        wr16(VMDATAL, rd16(rd24(scratch_e) + at));
        at = next_byte(at);
        at = next_byte(at);
    }
    return at;
}

/* Tiles kept with two planes, 16 bytes; the other two planes are all ones or all zeros. */
static u16 send_with_two_planes(u16 tile)
{
    u16 at = (u16)(tile << 4);
    u8 bank_over = tile & 0x1000 ? 1 : 0;
    at += rd16(tile_kind_starts + TWO_PLANES);
    wr16(scratch_e, 0);
    wr8(scratch_g, (u8)((rd8(tile_kind_starts + 2 + TWO_PLANES) | 0xC0) + bank_over));

    u16 fill;
    do {
        at = send_two_planes(at);
        fill = rd16(scratch_a);
        for (int row = 0; row < 8; row++) {
            wr16(VMDATAL, fill);
        }
    } while (dec16(scratch_i) != 0);
    return fill;
}

/* Tiles kept with three planes, 24 bytes; the fourth is all ones or all zeros. */
static u16 send_with_three_planes(u16 tile)
{
    wr16(scratch_e, (u16)(tile << 3));
    u16 at = (u16)(tile << 4);
    wr8(scratch_g, tile & 0x1000 ? 1 : 0);
    bool carry = false;
    at = add16(at, rd16(scratch_e), &carry);
    if (carry) {
        inc16(scratch_g);
        carry = false;
    }
    at = add16(at, rd16(tile_kind_starts + THREE_PLANES), &carry);
    wr16(scratch_e, 0);
    u8 bank = rd8(tile_kind_starts + 2 + THREE_PLANES) | 0xC0;
    wr8(scratch_g, add8(bank, rd8(scratch_g), &carry));

    u16 planes = 0;
    do {
        at = send_two_planes(at);
        u8 fill = rd8(scratch_a);
        for (int row = 0; row < 8; row++) {
            planes = W(fill, rd8(rd24(scratch_e) + at));
            wr16(VMDATAL, planes);
            at = next_byte(at);
        }
    } while (dec16(scratch_i) != 0);
    return planes;
}

/*
 * @routine C1:F456 MapLoadTileRun
 * WHAT IT DOES: Sends one run of tiles to video memory, whatever way they are kept in ROM.
 * HOW: The top three bits of the word are the kind. Below $80: two planes a tile, with bits 6 and 5 for
 * what fills the third and the fourth. $80 and $A0: three planes, with bit 5 for the fourth. $C0: whole
 * tiles, by DMA. $E0: whole tiles in pairs, with number and count doubled. Where each kind starts is in
 * the table at CC:E270. A bank's end inside a run is seen to. For tiles of two planes the carry out of
 * adding the start is lost, so a run of them must not begin behind the end of its first bank.
 * WAITS: no.
 * Entry: a the run's word, y where in the list its count stands, the list's pointer in $10.
 * Exit: a: only its high byte is made use of.
 */
u16 MapLoadTileRun(u16 run, u16 count_at)
{
    u8 count = rd8(rd24(work_a) + count_at);
    wr8(scratch_i + 1, 0);
    count++;
    wr8(scratch_i, count);
    if (count == 0) {
        inc8(scratch_i + 1);
    }
    wr8(scratch_e, 0);

    u8 kind = read_kind(run);
    u16 tile = run & 0x1FFF;
    if (kind == TWO_PLANES) {
        return send_with_two_planes(tile);
    }
    if (kind == THREE_PLANES) {
        return send_with_three_planes(tile);
    }
    u16 end;
    if (kind == WHOLE_PAIRS) {
        note_offset(tile, 2);
        end = send_whole(kind, (u16)(rd16(scratch_i) << 6));
    } else {
        note_offset(tile, 3);
        end = send_whole(kind, (u16)(rd16(scratch_i) << 5));
    }
    return W(HI(end), CHANNEL_7);
}

/*
 * @routine C1:F5CE MapLoadMovingTiles
 * WHAT IT DOES: Loads the first picture of the map's eight moving pieces of ground, four tiles each.
 * HOW: The table at C8:0400 gives each set of tiles a row in the list at C8:0441; its eight numbers
 * are pieces of $200 bytes in the upper half of bank DC. The first $80 bytes of each go to $3600 on in
 * video memory.
 * WAITS: no.
 * Entry: the set of tiles in $1C. Exit: nothing.
 */
void MapLoadMovingTiles(void)
{
    enum { PIECES = 8, PIECES_BANK = 0xDC, PIECE_BYTES = 0x80, FIRST_PLACE = 0x3600, PIECE_WORDS = 0x40 };

    u16 at = (u16)(rd8(map_picture_sets + rd8(work_m)) << 1);
    wr8(scratch_a, 0);
    do {
        u8 piece = (u8)((rd8(map_picture_list + at) & 0x3F) << 1 | 0x80);
        wr8(VMAIN, STEP_AFTER_HIGH);
        wr8(A1B7, PIECES_BANK);
        wr16(A1T7L, W(piece, 0));
        wr16(DMAP7, WORDS_TO_VIDEO);
        wr16(DAS7L, PIECE_BYTES);
        wr16(VMADDL, (u16)((rd16(scratch_a) & 7) * PIECE_WORDS + FIRST_PLACE));
        wr8(MDMAEN, CHANNEL_7);
        at++;
        inc8(scratch_a);
    } while (rd8(scratch_a) < PIECES);
}

/*
 * @routine C1:F62D MapLoadTileColours
 * WHAT IT DOES: Sets up the eight rows of background colours in work RAM for a map.
 * HOW: The first row is emptied. A set of colours is 210 bytes from CC:8000 on: 15 colours for each of
 * the other seven rows. While the logo is up (bit 0 of $E8) its colours fill the first row; else, once a
 * door has been used, the two colours of the recharge figures are put into it.
 * WAITS: no.
 * Entry: the set in the low seven bits of $1B. Exit: nothing.
 */
void MapLoadTileColours(void)
{
    enum { SET_BYTES = 210, ROW = 0x20, COLOURS = 15, END = 0x0100, LOGO = 1, LAST_OF_ROW = 0x1E };

    wr8(WRMPYA, rd8(work_l) & 0x7F);
    wr8(WRMPYB, SET_BYTES);
    for (u8 colour = 0; colour < ROW; colour += 2) {
        wr16(screen_palettes + colour, 0);
    }

    u16 to = ROW + 2;
    wr16(scratch_a, COLOURS);
    u16 from = rd16(RDMPYL);
    do {
        do {
            wr16(screen_palettes + to, rd16(map_colour_sets + from));
            from += 2;
            to += 2;
        } while (dec16(scratch_a) != 0);
        wr16(scratch_a, COLOURS);
        to += 2;
    } while (to < END);

    if (rd16(map_arrival_kind) & LOGO) {
        for (u16 colour = LAST_OF_ROW; colour != 0; colour -= 2) {
            wr16(screen_palettes + colour, rd16(logo_colours + colour));
        }
        return;
    }
    if (rd16(door_number) == 0) {
        return;
    }
    wr16(screen_palettes + 4 + 2, rd16(recharge_colours + 2));
    wr16(screen_palettes + 4, rd16(recharge_colours));
}

/*
 * @routine C1:F69B MapLoadLineTiles
 * WHAT IT DOES: Empties the third layer and loads the tiles it is made of, with the logo's if it is up.
 * HOW: $1000 zeros go to $5800 of video memory, the maps of the layer. The status line's tiles follow,
 * and while bit 0 of $E8 is set $800 bytes from C6:6C00 to $4900.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapLoadLineTiles(void)
{
    enum { LAYER_MAPS = 0x5800, LOGO = 1, LOGO_FROM = 0x6C00, LOGO_BANK = 0xC6, LOGO_TO = 0x4900 };

    wr16(scratch_a, 0);
    wr16(A1T7L, PTR(scratch_a));
    wr8(A1B7, 0);
    wr16(DMAP7, SAME_BYTE_TO_VIDEO);
    wr16(DAS7L, 0x1000);
    wr8(VMAIN, STEP_AFTER_HIGH);
    wr16(VMADDL, LAYER_MAPS);
    wr8(MDMAEN, CHANNEL_7);

    MapLoadStatusTiles();
    if (!(rd8(map_arrival_kind) & LOGO)) {
        return;
    }
    wr16(A1T7L, LOGO_FROM);
    wr16(DMAP7, WORDS_TO_VIDEO);
    wr16(DAS7L, 0x0800);
    wr8(A1B7, LOGO_BANK);
    wr8(VMAIN, STEP_AFTER_HIGH);
    wr16(VMADDL, LOGO_TO);
    wr8(MDMAEN, CHANNEL_7);
}

/* Eight words of zeros: the two planes a shadow has no use for. */
static void send_empty_planes(void)
{
    for (int row = 0; row < 8; row++) {
        wr16(VMDATAL, 0);
    }
}

/*
 * @routine C1:F702 MapLoadShadows
 * WHAT IT DOES: Loads the ten tiles that the shadows under the objects are made of.
 * HOW: Only the upper halves are kept, at D1:F5B0, eight bytes a tile in one plane. They go to $6000 of
 * video memory, and once more upside down to $6100, one row of tiles further down, as the lower
 * halves.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapLoadShadows(void)
{
    enum { UPPER_HALVES = 0x6000, ROW_OF_TILES = 0x0100, TILE_WORDS = 0x10, END = 0x50 };

    wr8(VMAIN, STEP_AFTER_HIGH);
    wr16(scratch_c, UPPER_HALVES);
    u8 at = 0;
    do {
        wr16(VMADDL, rd16(scratch_c));
        for (int row = 0; row < 8; row++) {
            wr16(VMDATAL, rd16(shadow_tiles + at) & 0x00FF);
            at++;
        }
        at--;
        send_empty_planes();

        wr16(VMADDL, (u16)(rd16(scratch_c) + ROW_OF_TILES));
        for (int row = 0; row < 8; row++) {
            wr16(VMDATAL, rd16(shadow_tiles + at) & 0x00FF);
            at--;
        }
        send_empty_planes();

        at += 9;
        wr16(scratch_c, (u16)(rd16(scratch_c) + TILE_WORDS));
    } while (at < END);
}

/*
 * @routine C1:F767 MapLoadStatusTiles
 * WHAT IT DOES: Loads the tiles of the third layer: the fixed ones, and eight small shapes in every
 * place they can have between two tiles.
 * HOW: $80 bytes at $4000 of video memory are emptied with what the channel was set to before (the same
 * zero again and again), so this only works right after the caller's own DMA. $300 bytes follow from
 * D2:7F00. Then each of the eight shapes at D2:7E70, 16 bytes, each a little wider than the last, is
 * put at $7F:FF10 and made into nine tiles.
 * WAITS: no.
 * Entry: DMA channel 7 set to send one byte of zero. Exit: nothing.
 */
void MapLoadStatusTiles(void)
{
    enum { TILES_TO = 0x4000, FIXED_FROM = 0x7F00, FIXED_BANK = 0xD2, FIXED_BYTES = 0x0300, SHAPES = 8 };

    wr16(DAS7L, 0x0080);
    wr16(VMADDL, TILES_TO);
    wr8(MDMAEN, CHANNEL_7);

    wr16(A1T7L, FIXED_FROM);
    wr16(DMAP7, WORDS_TO_VIDEO);
    wr8(A1B7, FIXED_BANK);
    wr8(VMAIN, STEP_AFTER_HIGH);
    wr16(DAS7L, FIXED_BYTES);
    wr8(MDMAEN, CHANNEL_7);

    wr16(A1T7L, PTR(map_work_area));
    wr8(A1B7, BANK(map_work_area));
    wr8(scratch_c, SHAPES);
    u8 from = 0;
    do {
        for (u8 to = 0; to < 0x10; to += 2) {
            wr16(map_work_area + 16 + to, rd16(status_shapes + from));
            from += 2;
        }
        MapLoadShiftedShape();
    } while (dec8(scratch_c) != 0);
}

/*
 * @routine C1:F7CF MapLoadShiftedShape
 * WHAT IT DOES: Makes nine tiles out of a shape, each one dot further right, and sends them.
 * HOW: The shape itself is the second tile at $7F:FF00. The first is made from it by a shift to the left,
 * the third to the ninth each from the one before by a shift to the right. $90 bytes go to video memory
 * behind what was sent last; only the low bytes of address and count are written, the high ones are
 * still right.
 * WAITS: no.
 * Entry: the shape at $7F:FF10. Exit: nothing.
 */
void MapLoadShiftedShape(void)
{
    enum { TILE = 0x10, SHIFTED_RIGHT = 7, ALL_BYTES = 9 * TILE };

    MapShiftShapeLeft(TILE, 0);
    struct r_x8_y8 at = { TILE, 2 * TILE };
    for (int tile = 0; tile < SHIFTED_RIGHT; tile++) {
        at = MapShiftShapeRight(at.x, at.y);
    }
    wr8(A1T7L, 0);
    wr8(DAS7L, ALL_BYTES);
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C1:F804 MapShiftShapeLeft
 * WHAT IT DOES: Copies a tile of 16 bytes one dot further left.
 * HOW: The dot at the right edge is doubled, so the shape goes on over the edge.
 * WAITS: no.
 * Entry: x where the tile is in $7F:FF00, y where the copy goes. Exit: nothing.
 */
void MapShiftShapeLeft(u8 from, u8 to)
{
    do {
        u8 dots = rd8(map_work_area + from);
        wr8(scratch_a, dots);
        u8 kept = rd8(scratch_a);
        wr8(scratch_a, kept >> 1);
        wr8(map_work_area + to, (u8)(dots << 1 | (kept & 1)));
        from++;
        to++;
    } while (to & 0x0F);
}

/*
 * @routine C1:F817 MapShiftShapeRight
 * WHAT IT DOES: Copies a tile of 16 bytes one dot further right.
 * HOW: The dot at the left edge is doubled, so the shape goes on over the edge.
 * WAITS: no.
 * Entry: x where the tile is in $7F:FF00, y where the copy goes. Exit: x and y behind both.
 */
struct r_x8_y8 MapShiftShapeRight(u8 from, u8 to)
{
    do {
        u8 dots = rd8(map_work_area + from);
        wr8(map_work_area + to, (u8)(dots >> 1 | (dots & 0x80)));
        from++;
        to++;
    } while (to & 0x0F);
    return (struct r_x8_y8){ from, to };
}
