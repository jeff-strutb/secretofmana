/* An actor's picture put into the sprite table, piece by piece.
 * A piece is four bytes: signed shift across, signed shift down, tile, attributes. The attributes'
 * bit 13 is no part of the tile word: it asks for the large sprite size.
 */
#include "som.h"

enum {
    WORK_RAM = 0x7E,
    MARGIN = 0x20,            /* how far left of the screen or above it a piece may start */
    SCREEN_WIDTH = 0x100, SCREEN_HEIGHT = 0xE0,
    LINE_BELOW_SCREEN = 0xE0,
    PRIORITY_BIT = 0x2000,
    LARGE_PIECE = 0x20        /* in the high byte of a piece's tile word */
};

/* Switches one bit pair or bit of the sprite's place in the high table on. */
static void high_table_add(u32 bits_table)
{
    u8 bits = rd8(bits_table + (rd8(actor_scratch_1) & 3));
    u8 place = rd8(actor_scratch_1) >> 2;

    wr8(sprite_high_table + place, bits | rd8(sprite_high_table + place));
}

/* The sprite's two bits in the high table: ninth bit of its place across, and its size. */
static void write_high_table(void)
{
    u8 keep = rd8(sprite_high_keep + (rd8(actor_scratch_1) & 3));
    u8 place = rd8(actor_scratch_1) >> 2;

    wr8(sprite_high_table + place, keep & rd8(sprite_high_table + place));
    if (rd8(actor_scratch_3 + 1) & 0x80) {
        high_table_add(sprite_x_bits);
    }
    if (rd8(actor_scratch_4 + 1) & LARGE_PIECE) {
        high_table_add(sprite_size_bits);
    }
}

/* The piece's tile word, kept as it is read: its high byte still holds the size. */
static u16 read_tile_word(void)
{
    u16 word = rd16(AT(WORK_RAM, rd16(actor_source)) + 2);

    wr16(actor_scratch_4, word);
    return word;
}

/*
 * @routine C2:206D ActorPieceInFront
 * WHAT IT DOES: Puts one piece of an actor's picture into the sprite table, with the usual priority.
 * HOW: Place across, place down, then tile and high table; a piece outside the screen is left out.
 * WAITS: no.
 * Entry: nothing in registers; the sprite's number in $0295, the piece's address in $0279.
 * Exit: true when the piece was left out and the sprite is still free.
 */
bool ActorPieceInFront(void)
{
    u16 sprite = (u16)(rd16(actor_scratch_1) << 2);

    if (ActorPieceAcross(sprite)) {
        return true;
    }
    if (ActorPieceDown(sprite)) {
        return true;
    }
    ActorPieceTileInFront(sprite);
    return false;
}

/*
 * @routine C2:2081 ActorPieceBehind
 * WHAT IT DOES: Puts one piece of an actor's picture into the sprite table, one priority step lower.
 * HOW: As ActorPieceInFront, with the other routine for the tile word.
 * WAITS: no.
 * Entry: nothing in registers; the sprite's number in $0295, the piece's address in $0279.
 * Exit: true when the piece was left out and the sprite is still free.
 */
bool ActorPieceBehind(void)
{
    u16 sprite = (u16)(rd16(actor_scratch_1) << 2);

    if (ActorPieceAcross(sprite)) {
        return true;
    }
    if (ActorPieceDown(sprite)) {
        return true;
    }
    ActorPieceTileBehind(sprite);
    return false;
}

/*
 * @routine C2:2095 ActorPieceAcross
 * WHAT IT DOES: Works out where a piece stands across the screen and writes it, if any of it can be seen.
 * HOW: The piece's signed shift plus the actor's place. From 32 dots left of the screen to its right
 * edge counts as seen. The 16-bit store also touches the sprite's second byte, written next. The place
 * is kept in $0299, whose high byte gives the ninth bit later.
 * WAITS: no.
 * Entry: sprite, the sprite's offset in the table. Exit: true when it is out of sight; the count of
 * pieces in $0285 is then one less.
 */
bool ActorPieceAcross(u16 sprite)
{
    u16 place = rd16(AT(WORK_RAM, rd16(actor_source))) & 0x00FF;

    if (place & 0x0080) {
        place |= 0xFF00;
    }
    place = (u16)(place + rd16(actor_now_screen_x));
    wr16(actor_scratch_2, place);
    place = (u16)(place + MARGIN);
    if (place & 0x8000 || !((u16)(place - (SCREEN_WIDTH + MARGIN)) & 0x8000)) {
        dec16(sprite_pieces_left);
        return true;
    }
    place = rd16(actor_scratch_2);
    wr16(sprite_table + sprite, place);
    wr16(actor_scratch_3, place);
    return false;
}

/*
 * @routine C2:20C0 ActorPieceDown
 * WHAT IT DOES: Works out where a piece stands down the screen and writes it, if any of it can be seen.
 * HOW: The piece's signed shift plus the actor's place; 32 dots above the screen to its lower edge
 * counts as seen. A piece out of sight is put on line 224, below the picture. The 16-bit store also
 * touches the tile number, written next.
 * WAITS: no.
 * Entry: sprite, the sprite's offset in the table. Exit: true when it is out of sight; the count of
 * pieces in $0285 is then one less.
 */
bool ActorPieceDown(u16 sprite)
{
    u16 shift = rd16(AT(WORK_RAM, rd16(actor_source))) & 0xFF00;
    u16 place;

    if (shift & 0x8000) {
        shift |= 0x00FF;
    }
    place = (u16)(shift << 8 | shift >> 8);
    place = (u16)(place + rd16(actor_now_screen_y));
    wr16(actor_scratch_2, place);
    place = (u16)(place + MARGIN);
    if (place & 0x8000 || !((u16)(place - (SCREEN_HEIGHT + MARGIN)) & 0x8000)) {
        wr16(sprite_table + 1 + sprite, LINE_BELOW_SCREEN);
        dec16(sprite_pieces_left);
        return true;
    }
    wr16(sprite_table + 1 + sprite, rd16(actor_scratch_2));
    return false;
}

/*
 * @routine C2:20ED ActorPieceTileInFront
 * WHAT IT DOES: Writes a piece's tile and attributes, with the usual priority, and its bits in the
 * high table.
 * HOW: The priority bit is put in; the size bit that stood in its place goes to the high table.
 * WAITS: no.
 * Entry: sprite, the sprite's offset in the table. Exit: nothing.
 */
void ActorPieceTileInFront(u16 sprite)
{
    wr16(actor_scratch_2, read_tile_word() | PRIORITY_BIT);
    wr16(sprite_table + 2 + sprite, rd16(actor_scratch_2));
    write_high_table();
}

/*
 * @routine C2:2150 ActorPieceTileBehind
 * WHAT IT DOES: Writes a piece's tile and attributes, one priority step lower, and its bits in the
 * high table.
 * HOW: As ActorPieceTileInFront, but the priority bit is taken out.
 * WAITS: no.
 * Entry: sprite, the sprite's offset in the table. Exit: nothing.
 */
void ActorPieceTileBehind(u16 sprite)
{
    wr16(actor_scratch_2, (u16)(read_tile_word() & ~PRIORITY_BIT));
    wr16(sprite_table + 2 + sprite, rd16(actor_scratch_2));
    write_high_table();
}
