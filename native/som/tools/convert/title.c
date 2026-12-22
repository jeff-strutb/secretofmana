/* title.c: the opening: its tables as one TitleTables (src/title/title_data.h), its texts, tiles and the packed scenery.
 *
 * Most of it lies in one packed block, which the original unpacks to 7E5000. The numbers below are places in that block. In the
 * Japanese version all that follows the texts lies 11 bytes (hexadecimal) further on. */
#include "convert.h"

enum { TILE = 32 /* bytes of a tile of 16 colours */, SCREEN = 29 * 32 /* tile numbers of a screen */, TEXTS = 0x09F8, LINE = 32 };

static Source block;                            /* its places count from 0 */

static void part(Bytes *to, Place at, int count) { put_bytes(to, bytes_at(&block, at, count), (size_t)count); }
static void colours(Bytes *to, Place at, int count) { part(to, at, 2 * count); }

static void flips(Bytes *to, unsigned bits)
{
    put8(to, bits >> 6 & 1);
    put8(to, bits >> 7 & 1);
}

/* Ten places of shapes, counted from the table's begin; a shape is nine pairs, down and right in six bits each. The
   upper two bits of the pair, one byte against the other, turn the sprite over: 40 across, 80 down. */
static void flyer_shapes(Bytes *to, Place at)
{
    for (int frame = 0; frame < 10; frame++) {
        const uint8_t *pair = bytes_at(&block, at + u16_at(&block, at + 2 * frame), 2 * 9);

        for (int i = 0; i < 9; i++, pair += 2) {
            put8(to, pair[0] & 0x3F);
            put8(to, pair[1] & 0x3F);
            flips(to, pair[0] ^ pair[1]);
        }
    }
}

/* Three figures of four sprites: down, right, and the tile with the same two bits for its flips. */
static void figures(Bytes *to, Place at)
{
    const uint8_t *sprite = bytes_at(&block, at, 3 * 3 * 4);

    for (int i = 0; i < 3 * 4; i++, sprite += 3) {
        put_bytes(to, sprite, 2);
        flips(to, sprite[2]);
        put8(to, sprite[2] & 0x3F);
    }
}

/* A colour line by line, as pairs of a number of lines and the colour. After four of these comes a stretch of
   eight lines with a colour each: these. */
static void ramp(Bytes *to, Place at)
{
    static const uint8_t lines[] = { 0x0F, 0x08, 0x61, 0x1F, 0x88 };

    for (int i = 0; i < COUNT(lines); i++)
        if (u8_at(&block, at + 3 * i) != lines[i])
            stop("byte %llX of the opening: no table of a text colour", (unsigned long long)at);
    part(to, at + 13, 8 * 2);
}

/* Sixteen pairs: how many lines, and the number of the colour to be set, always 0. Then a 0. */
static void band_lines(Bytes *to, Place at)
{
    const uint8_t *pairs = bytes_at(&block, at, 16 * 2 + 1);

    for (int i = 0; i < 16; i++) {
        if (pairs[2 * i] == 0 || pairs[2 * i + 1] != 0 || pairs[32] != 0)
            stop("byte %llX of the opening: no table of the bands of the sky", (unsigned long long)at);
        put8(to, pairs[2 * i]);
    }
}

/* One TitleTables, field by field in the order of the struct. */
static Bytes make_tables(int moved)
{
    static const uint16_t fades[] = { 0x0DA0, 0x0DE0, 0x0E20 }, ramps[] = { 0x0C93, 0x0CC7, 0x0CFB };
    Bytes made = { 0 };

    part(&made, 0x14A6 + moved, 2 * SCREEN);    /* screens */
    colours(&made, 0x0120, 14);                 /* text_colours */
    colours(&made, 0x0140, 8);                  /* flyer_colours */
    flyer_shapes(&made, 0x0F26 + moved);
    for (int i = 0; i < COUNT(fades); i++)
        colours(&made, fades[i] + moved, 32);   /* fade */
    for (int i = 0; i < COUNT(ramps); i++)
        ramp(&made, ramps[i] + moved);
    part(&made, 0x0FCA + moved, 64);            /* block_steps */
    part(&made, 0x09E0, 8 * 3);                 /* colour_distances */
    part(&made, 0x10C8 + moved, SCREEN);        /* picture */
    colours(&made, 0x01A0, 15);                 /* picture_colours */
    colours(&made, 0x0160, 15);                 /* star_colours */
    colours(&made, 0x0180, 15);                 /* panel_sprite_colours */
    colours(&made, 0x0150, 3);                  /* panel_colours */
    colours(&made, 0x01C0, 16);                 /* band_colours */
    band_lines(&made, 0x0ECD + moved);
    figures(&made, 0x0EEE + moved);
    part(&made, 0x1028 + moved, 9 * 2);         /* panel_places */
    part(&made, 0x103A + moved, 4);             /* panel_frame_tiles */
    return made;
}

/* Lines of text: the number of blanks before it, never 0, the letters, a 0. A 0 in place of the number ends them. */
static void text_lines(const char *set, Place at)
{
    const Place first = at;

    while (u8_at(&block, at) != 0) {
        const Place line = at;

        do
            at++;
        while (u8_at(&block, at) != 0);
        if ((Place)u8_at(&block, line) + at - line - 1 > LINE)
            stop("byte %llX of the opening: a line of text is too long", (unsigned long long)line);
        at++;
    }
    set_add(out_set(set, NULL), bytes_at(&block, first, at + 1 - first), (size_t)(at + 1 - first), NOWHERE);
}

static void add_made(const char *set, Bytes made, size_t count)
{
    if (count && made.count != count)
        stop("%s: %zX bytes, not %zX", set, made.count, count);
    set_add(out_set(set, NULL), made.data, made.count, NOWHERE);
}

void walk_title(const Source *rom)
{
    const Bytes unpacked = unpack(VER(0xC7B480, 0xC7B4C0)), second = unpack(0xC7C1C0);
    Bytes letters = unpack(0xDCE800), flyers = { 0 }, sky = { 0 }, picture = { 0 };

    (void)rom;
    if (unpacked.count != (size_t)VER(0x1BE6, 0x1BF7))
        stop("C7B480: the block of the opening has %zX bytes", unpacked.count);
    block = (Source){ .data = unpacked.data, .count = unpacked.count };

    add_made("TITLE_TABLES", make_tables(VER(0, 0x11)), 0);
    text_lines("TITLE_PROLOGUE", TEXTS);
    text_lines("TITLE_MAKERS", TEXTS + VER(0x01BE, 0x01B1));

    put_bytes(&letters, second.data, second.count);
    add_made("TITLE_LETTERS", letters, 128 * TILE);
    /* the last lines of the two tile maps, which the original uses for the tiles of the flyers: 6 and 3 */
    part(&flyers, 0x0000, 6 * TILE);
    part(&flyers, 0x00C0, 3 * TILE);
    add_made("TITLE_FLYER_TILES", flyers, 0);
    part(&sky, 0x0200, 46 * TILE);
    add_made("TITLE_SKY_TILES", sky, 0);
    part(&picture, 0x07C0, 17 * TILE);
    add_made("TITLE_PICTURE_TILES", picture, 0);
    add_made("TITLE_PANEL_TILES", unpack(0xDCF240), 512 * 16);

    /* read bit by bit; the end is where the last of the picture's numbers was found to end */
    set_stretch(out_set("TITLE_SCENERY", NULL), VER(0xD2E536, 0xC7C500), VER(0xD2FDFE, 0xC7FAE3));
}
