/* object_draw.c: the packed tiles of three planes, 24 bytes each: SET_HELD_TILES, SET_CASTING_TILES and SET_DIGIT_TILES. All of it lies
   at the same places in both versions, and nothing in it is a link. */
#include "convert.h"

enum { TILE = 24, HELD_BEHIND = 8, SPIRITS = 8, CASTING_TILES = 64, TILES_A_NUMBER = 2, DIGIT_TILES = 50 };
#define HELD ((Place)0xD40000)
#define HELD_END ((Place)0xD4C000)
#define LISTS ((Place)0xD43000)                 /* in the middle of them: the lists of SET_HELD_FRAMES (object_move.c) */
#define LISTS_END ((Place)0xD44B92)
#define CASTING ((Place)0xD0DF00)
#define CASTING_END ((Place)0xD0FFD0)
#define CASTING_BANK ((Place)0xD00000)
#define CASTING_BANK_END ((Place)0xD10000)
#define CASTING_LOOKS ((Place)0xD02A80)         /* four bytes each; the second is the number of the picture */
#define DIGITS ((Place)0xD1F100)

static void add_bytes(const Source *rom, Part *s, Place first, Place end)
{
    set_add(s, bytes_at(rom, first, end - first), (size_t)(end - first), NOWHERE);
}

/* A picture is unpacked as 127 tiles, and that of one spell begins 119 before the end: the original unpacks 8 tiles behind the last one,
   and what lies there is the table shape_held_table. They are added as bytes, so that the picture has all it reads; so are the lists in
   the middle, into which four pictures run. */
static void held_tiles(const Source *rom, Part *s)
{
    set_stretch(s, HELD, LISTS);
    add_bytes(rom, s, LISTS, LISTS_END);
    set_stretch(s, LISTS_END, HELD_END);
    add_bytes(rom, s, HELD_END, HELD_END + HELD_BEHIND * TILE);
}

/* 64 tiles for each spirit from tile 2n on, n being the number of its picture. The last picture runs over the end of the
   tiles, first into the table shape_frame_lists and then, as the address starts again at 0, into the first bytes of the bank.
   These are added as bytes too. */
static void casting_tiles(const Source *rom, Part *s)
{
    unsigned last = 0;

    for (int i = 0; i < SPIRITS; i++)
        if (u8_at(rom, CASTING_LOOKS + 4 * i + 1) > last)
            last = u8_at(rom, CASTING_LOOKS + 4 * i + 1);

    Place behind = (Place)(last * TILES_A_NUMBER + CASTING_TILES) * TILE - (CASTING_BANK_END - CASTING);
    if (behind < 0)
        stop("%06llX: no picture reaches the end of the tiles at %06llX", (unsigned long long)CASTING_LOOKS, (unsigned long long)CASTING_END);
    set_stretch(s, CASTING, CASTING_END);
    add_bytes(rom, s, CASTING_END, CASTING_BANK_END);
    add_bytes(rom, s, CASTING_BANK, CASTING_BANK + behind);
}

void walk_object_draw(const Source *rom)
{
    held_tiles(rom, out_set("HELD_TILES", NULL));
    casting_tiles(rom, out_set("CASTING_TILES", NULL));
    set_stretch(out_set("DIGIT_TILES", NULL), DIGITS, DIGITS + DIGIT_TILES * TILE);
}
