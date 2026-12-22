/* The world shown as a flat map with a marker on it. */
#include "som.h"

/* New presses at $CC. */
enum { PRESS_B = 0x08, PRESS_L = 0x20 };
/* Buttons held, at $43. */
enum { HELD_RIGHT = 0x01, HELD_ACROSS = 0x03, HELD_DOWN = 0x04, HELD_UP_DOWN = 0x0C };
/* What $0E asks of the vertical blank, which empties it: with bit 7 the brightness is left alone. */
enum { NEXT_FRAME = 0x01, NEXT_BLANK = 0x80 };
/* Where the first $1000 bytes of the map's two pieces are kept in bank 7F. */
enum { TOP_KEPT = 0x1000, BOTTOM_KEPT = 0x2000 };

/* Clears bits of a place and tells whether any of them was set. */
static bool take_bits(u32 at, u8 bits)
{
    u8 value = rd8(at);
    wr8(at, (u8)(value & ~bits));
    return (value & bits) != 0;
}

/* The jump of the vertical blank interrupt, as it was before the map. */
static void restore_blank_jump(u8 third, u8 second, u8 first)
{
    wr8(vertical_blank_jump + 2, third);
    wr8(vertical_blank_jump + 1, second);
    wr8(vertical_blank_jump, first);
}

/* Asks the vertical blank for something and waits until it has come. */
static void ask_blank(u8 what)
{
    wr8(scratch_o, what);
    while (rd8(scratch_o) & what) {
    }
}

/*
 * @routine C0:ABB3 MapFlatShow
 * WHAT IT DOES: Shows the whole world as a flat map until the player leaves it.
 * HOW: The first three bytes of the interrupt's jump at $0100 are kept and put back at the
 * end. The marker's place, at $08 and $0A, is an eighth of the flight's. The map is drawn
 * with the interrupts already on, dark at first ($0C) and to go up to brightness 15 ($0D).
 * When the marker is in the lowest quarter the lower piece is shown.
 * WAITS: for a whole vertical blank, then as drawing the map and the map's loop do.
 * Entry: nothing. Exit: nothing.
 */
void MapFlatShow(void)
{
    enum { LOWEST_QUARTER = 0x180 };

    ScreenSwitchOff();
    u8 first = rd8(vertical_blank_jump);
    u8 second = rd8(vertical_blank_jump + 1);
    u8 third = rd8(vertical_blank_jump + 2);
    MapFlatSetUp();
    MapWorldMarksSetUp();
    MapWorldCopyUnpacker();

    wr16(scratch_i, rd16(world_x) >> 3);
    wr16(scratch_k, rd16(world_y) >> 3);
    wr16(work_o, 0);
    MapFlatSetBlank();
    wr16(scratch_m, 0x0F00);
    wr16(scratch_o, 0);
    while (!(rd8(RDNMI) & 0x80)) {
    }
    while (rd8(RDNMI) & 0x80) {
    }
    wr8(NMITIMEN, 0x81);
    MapFlatDraw();
    if ((rd16(scratch_k) & 0x01FE) >= LOWEST_QUARTER) {
        (void)MapFlatShowLower();
    }
    MapFlatRun(third, second, first);
}

/*
 * @routine C0:AC14 MapFlatSetBlank
 * WHAT IT DOES: Sends the vertical blank interrupt to the flat map's own handler.
 * HOW: Copies a jump of four bytes to $0100, the last byte first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapFlatSetBlank(void)
{
    for (int i = 3; i >= 0; i--) {
        wr8(vertical_blank_jump + (u32)i, rd8(flat_map_blank_jump + (u32)i));
    }
}

/*
 * @routine C0:AC26 MapFlatVerticalBlank
 * WHAT IT DOES: The flat map's vertical blank: counts the frame, takes one step of the
 * brightness if asked, and tells the program that the blank has come.
 * HOW: $0E is what the program asks, $0F lets only a finished map be lit.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapFlatVerticalBlank(void)
{
    (void)rd8(RDNMI);
    inc8(frame_counter);
    u8 asked = rd8(scratch_o);
    asked &= rd8(scratch_p);
    if (asked != 0 && !(asked & NEXT_BLANK)) {
        MapFlatFade();
    }
    wr8(scratch_o, 0);
}

/*
 * @routine C0:AC49 MapFlatFade
 * WHAT IT DOES: Brings the brightness one step nearer to the one that is wanted.
 * HOW: $0C is the brightness, $0D the one wanted.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapFlatFade(void)
{
    u8 light = rd8(scratch_m);
    u8 wanted = rd8(scratch_n);
    if (light != wanted) {
        light = (u8)(light > wanted ? light - 1 : light + 1);
        wr8(scratch_m, light);
    }
    wr8(INIDISP, light);
}

/*
 * @routine C0:AC5E MapFlatRun
 * WHAT IT DOES: The flat map's loop: moves the marker by the pad until the player leaves the
 * map or asks for the globe.
 * HOW: Each pass waits for a frame, draws the marker and reads the pad. At the end the
 * interrupt's jump is put back.
 * WAITS: in each pass for the vertical blank to empty $0E.
 * Entry: s1, s2 and s3 the third, second and first byte of the jump that was at $0100.
 * Exit: nothing.
 */
void MapFlatRun(u8 s1, u8 s2, u8 s3)
{
    struct r_a8_c moved;
    do {
        ask_blank(NEXT_FRAME);
        MapWorldMarksShow();
        moved = MapFlatSteer();
    } while (!moved.c);

    restore_blank_jump(s1, s2, s3);
    if (moved.a != 0) {
        MapGlobeShow();
    }
}

/*
 * @routine C0:AC95 MapFlatSteer
 * WHAT IT DOES: Reads the pad for the flat map: L asks for the globe, B leaves, the directions
 * move the marker.
 * HOW: The marker goes 4 fields a frame and round the world's edge. The whole map does not fit
 * the screen; $15 is 1 while the lower piece shows. Going up past row $80, or down over the
 * edge to row 0, the upper piece is brought back; going down to row $180, or up over
 * the edge, the lower one.
 * WAITS: as reading the pads does, and for a vertical blank when the piece changes.
 * Entry: nothing. Exit: c set to end the map, with a 1 for the globe and 0 to leave; c
 * clear to go on, a then the last byte worked on.
 */
struct r_a8_c MapFlatSteer(void)
{
    enum { STEP = 4, PLACES = 0x1FC, TO_UPPER = 0x80, TO_LOWER = 0x180 };

    FlightReadPads();
    if (take_bits(pads_pressed, PRESS_L)) {
        return (struct r_a8_c){ 1, true };
    }
    if (take_bits(pads_pressed, PRESS_B)) {
        return (struct r_a8_c){ 0, true };
    }

    u8 across = rd8(pads_held + 1) & HELD_ACROSS;
    if (across != 0) {
        u16 x = rd16(scratch_i);
        x = (u16)((across & HELD_RIGHT) ? x + STEP : x - STEP);
        wr16(scratch_i, x & PLACES);
    }

    u8 held = rd8(pads_held + 1) & HELD_UP_DOWN;
    if (held == 0) {
        return (struct r_a8_c){ 0, false };
    }
    u16 y = rd16(scratch_k);
    if (held & HELD_DOWN) {
        y = (u16)(y + STEP) & PLACES;
        wr16(scratch_k, y);
        if (y == 0) {
            return (struct r_a8_c){ MapFlatShowUpper(), false };
        }
        if (y != TO_LOWER) {
            return (struct r_a8_c){ LO(y), false };
        }
        u16 lower = rd16(work_f);
        if (lower & 1) {
            return (struct r_a8_c){ LO(lower >> 1), false };
        }
        return (struct r_a8_c){ MapFlatShowLower(), false };
    }

    y = (u16)(y - STEP) & PLACES;
    wr16(scratch_k, y);
    if (y == PLACES) {
        return (struct r_a8_c){ MapFlatShowLower(), false };
    }
    if (y != TO_UPPER) {
        return (struct r_a8_c){ LO(y), false };
    }
    u16 lower = rd16(work_f);
    if (!(lower & 1)) {
        return (struct r_a8_c){ LO(lower >> 1), false };
    }
    return (struct r_a8_c){ MapFlatShowUpper(), false };
}

/*
 * @routine C0:AD17 MapFlatSetUp
 * WHAT IT DOES: Sets the screen up for the flat map: one layer of 256 colours whose dots are the
 * colours themselves.
 * HOW: $0001 to $00CE and $F000 bytes of video memory are cleared. The layer's map counts
 * through the 960 tiles there is room for and ends with the first 64 again. The colours of the
 * 192 kinds of fields at C6:4780 are taken apart into red ($7F:D800), green ($D900) and blue
 * ($DA00, moved down by two bits), so that four fields can be added up; the kind after the
 * last is black.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapFlatSetUp(void)
{
    enum { TILES = 0x3C0, AGAIN = 0x40, KINDS = 0xC0, CLEAR_TO = 0xCE };

    wr8(VMAIN, 0x80);
    for (u8 i = CLEAR_TO; i != 0; i--) {
        wr8(DP(scratch_a, i), 0);
    }
    wr8(BG1HOFS, 0);
    wr8(BG1HOFS, 0);
    wr8(BG1VOFS, 0);
    wr8(BG1VOFS, 0);
    wr8(BGMODE, 3);
    wr8(CGADSUB, 0);
    wr8(BG1SC, 0x78);
    wr8(BG12NBA, 0);
    wr8(CGWSEL, 0x01);
    wr8(TM, 0x11);
    wr8(VMAIN, 0x80);

    wr8(A1B7, 0);
    wr16(scratch_a, 0);
    wr16(VMADDL, 0);
    wr16(A1T7L, 0);
    wr16(DMAP7, 0x1809);
    wr16(DAS7L, 0xF000);
    wr8(MDMAEN, 0x80);

    wr16(VMADDL, 0x7800);
    for (u16 tile = 0; tile < TILES; tile++) {
        wr16(VMDATAL, tile);
    }
    for (u16 tile = 0; tile < AGAIN; tile++) {
        wr16(VMDATAL, tile);
    }

    for (u32 kind = 0; kind < KINDS; kind++) {
        u8 colour = rd8(field_colours + kind);
        wr8(field_red + kind, colour & 0x07);
        wr8(field_green + kind, colour & 0x38);
        wr8(field_blue + kind, (colour & 0xC0) >> 2);
    }
    wr8(field_red + KINDS, 0);
    wr8(field_green + KINDS, 0);
    wr8(field_blue + KINDS, 0);

    wr8(CGADD, 0xF1);
    wr8(CGDATA, 0xFF);
    wr8(CGDATA, 0xFF);
    wr8(CGDATA, 0x1F);
    wr8(CGDATA, 0);
    wr8(CGADD, 0);
    wr8(CGDATA, 0);
    wr8(CGDATA, 0);
}

/*
 * @routine C0:ADE3 MapFlatShowLower
 * WHAT IT DOES: Brings the lower piece of the flat map on the screen.
 * HOW: Notes 1 at $15 and has the kept rows at $7F:2000 sent.
 * WAITS: for a vertical blank.
 * Entry: nothing. Exit: a the scrolling that was set.
 */
u8 MapFlatShowLower(void)
{
    wr8(work_f, 1);
    return MapFlatSwapRows(BOTTOM_KEPT);
}

/*
 * @routine C0:ADF0 MapFlatShowUpper
 * WHAT IT DOES: Brings the upper piece of the flat map on the screen.
 * HOW: Notes 0 at $15 and has the kept rows at $7F:1000 sent.
 * WAITS: for a vertical blank.
 * Entry: nothing. Exit: a the scrolling that was set.
 */
u8 MapFlatShowUpper(void)
{
    wr8(work_f, 0);
    return MapFlatSwapRows(TOP_KEPT);
}

/*
 * @routine C0:ADF9 MapFlatSwapRows
 * WHAT IT DOES: Puts the rows that belong to the other piece of the map in their place and
 * scrolls to that piece.
 * HOW: The first two rows of tiles, $1000 bytes, serve both ends of the map: its top, and
 * after the scroll by 32 lines its bottom. They are sent in the vertical blank.
 * WAITS: until the vertical blank empties $0E.
 * Entry: a where the rows are kept in bank 7F. Exit: a the scrolling, 0 or 32.
 */
u8 MapFlatSwapRows(u16 a)
{
    wr16(A1T7L, a);
    wr16(DMAP7, 0x1801);
    wr16(DAS7L, 0x1000);
    wr8(A1B7, 0x7F);
    ask_blank(NEXT_BLANK);
    wr8(VMAIN, 0x80);
    wr8(VMADDL, 0);
    wr8(VMADDH, 0);
    wr8(MDMAEN, 0x80);
    u8 scroll = (u8)(rd8(work_f) << 5);
    wr8(BG1VOFS, scroll);
    wr8(BG1VOFS, 0);
    return scroll;
}

/*
 * @routine C0:AE35 MapFlatDrawMost
 * WHAT IT DOES: Draws the flat map from its top edge on, 30 rows of tiles.
 * HOW: Starts at row 0 of the world, to the start of video memory.
 * WAITS: for eight vertical blanks a row of tiles.
 * Entry: nothing. Exit: nothing.
 */
void MapFlatDrawMost(void)
{
    wr16(work_c, 30);
    wr16(object_now, 0x0010);
    wr16(work_a, 0);
    MapFlatDrawRows();
}

/*
 * @routine C0:AE43 MapFlatDrawRows
 * WHAT IT DOES: Draws rows of tiles of the flat map.
 * HOW: 16 rows of the world, 512 fields each, are unpacked to $7F:E000 and make one row of
 * 32 tiles, as a dot of the map is four fields. The channel that sends the tiles is
 * set up once; its start is set again for each piece sent.
 * WAITS: for eight vertical blanks a row of tiles.
 * Entry: $10 the first row of the world, $12 the number of rows of tiles, $14 the row of
 * the world after the first 16 that go to the start of video memory. Exit: nothing.
 */
void MapFlatDrawRows(void)
{
    enum { ROWS = 0x0F, UNPACKED = 0xE000 };

    wr8(VMAIN, 0x80);
    wr8(A1B7, 0x7F);
    wr16(DMAP7, 0x1801);
    wr16(A1T7L, 0x0040);
    do {
        do {
            wr8(WMADDH, 1);
            u16 row = rd16(work_a);
            wr16(WMADDL, (u16)(UNPACKED + ((row & ROWS) << 9)));
            MapWorldUnpackRowTo(row);
        } while (inc16(work_a) & ROWS);
        MapFlatDrawTiles();
    } while (dec8(work_c) != 0);
}

/* Adds a field's red, green and blue to the sums at $00, $01 and $02. */
static void add_colour(u32 kind)
{
    u8 part = rd8(field_red + kind);
    wr8(scratch_a, (u8)(part + rd8(scratch_a)));
    part = rd8(field_green + kind);
    wr8(scratch_b, (u8)(part + rd8(scratch_b)));
    part = rd8(field_blue + kind);
    wr8(scratch_c, (u8)(part + rd8(scratch_c)));
}

/* The mean colour of a square of four fields, left at $00 as a dot's byte. */
static void mix_dot(u16 at)
{
    u32 kind = rd8(world_rows + at);
    wr8(scratch_a, rd8(field_red + kind));
    wr8(scratch_b, rd8(field_green + kind));
    wr8(scratch_c, rd8(field_blue + kind));
    add_colour(rd8(world_rows + 1 + at));
    add_colour(rd8(world_rows + 512 + at));

    kind = rd8(world_rows + 513 + at);
    u8 sum = rd8(field_red + kind);
    sum += rd8(scratch_a);
    wr8(scratch_a, sum >> 2);
    sum = rd8(field_green + kind);
    sum += rd8(scratch_b);
    wr8(scratch_a, ((sum >> 2) & 0x38) | rd8(scratch_a));
    sum = rd8(field_blue + kind);
    sum += rd8(scratch_c);
    wr8(scratch_a, (sum & 0xC0) | rd8(scratch_a));
}

/* Moves a bit into a byte from the right. */
static void shift_in(u32 at, u8 bit)
{
    u8 value = rd8(at);
    wr8(at, (u8)(value << 1 | bit));
}

/*
 * @routine C0:AE96 MapFlatDrawTiles
 * WHAT IT DOES: Makes and sends one row of 32 tiles of the flat map.
 * HOW: Goes down the 8 lines of a column of dots, then on to the next column. A dot is
 * the mean of four fields, worked out for each colour by itself. Its eight bits are shifted
 * into the eight planes of the tile at $7F:0000, so that a tile is whole after 8 columns.
 * After four tiles, $100 bytes, they are sent in the vertical blank.
 * WAITS: for eight vertical blanks, one for every four tiles.
 * Entry: 16 rows of the world at $7F:E000; the place in video memory is 64 times $10 less
 * $14. Exit: nothing.
 */
void MapFlatDrawTiles(void)
{
    enum { COLUMNS = 0x200, LINES = 0x2000, LINE = 0x400, FOUR_TILES = 0x3F };

    u16 row = rd16(work_a);
    wr16(VMADDL, (u16)((u16)(row - rd16(object_now)) << 6));

    for (u16 column = 0; column < COLUMNS; ) {
        for (u16 at = column; at < LINES; at += LINE) {
            mix_dot(at);
            wr16(scratch_c, (u16)((at & 0x30) << 2));
            u16 to = (HI(at) >> 1) & 0x0E;
            to |= rd16(scratch_c);
            u8 dot = rd8(scratch_a);
            shift_in(map_fields + to, dot & 1);
            shift_in(map_fields + 1 + to, dot >> 1 & 1);
            shift_in(map_fields + 16 + to, dot >> 2 & 1);
            shift_in(map_fields + 17 + to, dot >> 3 & 1);
            shift_in(map_fields + 32 + to, dot >> 4 & 1);
            shift_in(map_fields + 33 + to, dot >> 5 & 1);
            shift_in(map_fields + 48 + to, dot >> 6 & 1);
            shift_in(map_fields + 49 + to, dot >> 7);
        }
        column += 2;
        if ((column & FOUR_TILES) == 0) {
            MapFlatWaitFrame();
            wr16(DAS7L, 0x0100);
            wr16(A1T7L, 0x0000);
            wr8(MDMAEN, 0x80);
        }
    }
}

/*
 * @routine C0:AFA3 MapFlatWaitFrame
 * WHAT IT DOES: Waits for the next vertical blank, which may change the brightness.
 * HOW: Sets $0E to 1; the interrupt empties it.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MapFlatWaitFrame(void)
{
    ask_blank(NEXT_FRAME);
}

/*
 * @routine C0:AFAE MapFlatDraw
 * WHAT IT DOES: Draws the whole flat map and keeps the rows that serve both of its ends.
 * HOW: Video memory has room for 30 of the 32 rows of tiles. The last two are made first,
 * at the start of video memory, read back to $7F:2000 and cleared; then the first 30
 * are made and the first two of them read back to $7F:1000.
 * WAITS: for a good many vertical blanks, eight for each row of tiles.
 * Entry: nothing. Exit: nothing.
 */
void MapFlatDraw(void)
{
    MapFlatDrawLast();
    MapFlatKeepRows(BOTTOM_KEPT);
    MapFlatClearRows();
    MapFlatDrawMost();
    MapFlatKeepRows(TOP_KEPT);
}

/*
 * @routine C0:AFC4 MapFlatKeepRows
 * WHAT IT DOES: Reads the first two rows of tiles back from video memory.
 * HOW: A transfer of $1000 bytes the other way round, in the vertical blank. Two ports are
 * read once before it: the high byte of video memory, which moves its place on, and the one for
 * colours.
 * WAITS: until the vertical blank empties $0E.
 * Entry: a where to keep them in bank 7F. Exit: nothing.
 */
void MapFlatKeepRows(u16 a)
{
    wr16(A1T7L, a);
    wr16(DMAP7, 0x3981);
    wr16(DAS7L, 0x1000);
    wr8(A1B7, 0x7F);
    ask_blank(NEXT_BLANK);
    wr8(VMADDL, 0);
    wr8(VMADDH, 0);
    wr8(VMAIN, 0x80);
    (void)rd8(RDVRAMH);
    (void)rd8(RDCGRAM);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine C0:AFF9 MapFlatDrawLast
 * WHAT IT DOES: Draws the last two rows of tiles of the flat map to the start of video memory.
 * HOW: Starts at row $1E0 of the world.
 * WAITS: for eight vertical blanks a row of tiles.
 * Entry: nothing. Exit: nothing.
 */
void MapFlatDrawLast(void)
{
    wr16(work_c, 2);
    wr16(object_now, 0x01F0);
    wr16(work_a, 0x01E0);
    MapFlatDrawRows();
}

/*
 * @routine C0:B00D MapFlatClearRows
 * WHAT IT DOES: Clears the first two rows of tiles and lets the screen be lit from now on.
 * HOW: $1000 bytes from the zero word at $00; $FF at $0F lets the interrupt change the
 * brightness.
 * WAITS: until the vertical blank empties $0E.
 * Entry: nothing. Exit: nothing.
 */
void MapFlatClearRows(void)
{
    wr8(scratch_o, NEXT_BLANK);
    wr8(VMAIN, 0x80);
    while (rd8(scratch_o) & NEXT_BLANK) {
    }
    wr16(scratch_a, 0);
    wr16(VMADDL, 0);
    wr16(A1T7L, 0);
    wr16(DMAP7, 0x1809);
    wr16(DAS7L, 0x1000);
    wr8(A1B7, 0);
    wr8(MDMAEN, 0x80);
    wr8(scratch_p, 0xFF);
}
