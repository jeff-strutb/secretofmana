/* Sending the enemies' pictures to video memory, in the vertical blank. */
#include "som.h"

/*
 * A picture is made of pieces of 16 x 16 dots, four tiles each. They go out in
 * pairs: eight tiles, four of the upper row and, $100 words further on in video
 * memory, four of the lower row. DMA channels 4 to 7 take one tile each and all
 * four are started together. The caller has set their direction and the high
 * bytes of their sizes.
 *
 * A list in work RAM holds the addresses of the tiles, 16 bytes for a pair: for
 * each piece two words for its upper tiles and two for its lower ones.
 */
enum {
    TILE_BYTES = 0x20,
    CHANNELS_4_TO_7 = 0xF0,
    LOWER_ROW = 0x100,          /* words of video memory */
    PAIR_WORDS = 0x40,
    PAIR_ADDRESSES = 0x10,      /* bytes of the list */
    WORK_RAM = 0x7E,
    BIG_PAIRS = 6, HELD_PAIRS = 5, SMALL_PAIRS = 2
};

/* Where the next four tiles go and where they come from. */
static void aim_channels(u16 place, u32 list)
{
    wr16(VMADDL, place);
    wr16(A1T4L, rd16(list));
    wr16(A1T5L, rd16(list + 2));
    wr16(A1T6L, rd16(list + 8));
    wr16(A1T7L, rd16(list + 10));
}

/* The bank of the tiles; the same store writes the low byte of the size behind it. */
static void set_banks_and_sizes(u8 bank)
{
    u16 bank_and_size = W(TILE_BYTES, bank);
    wr16(A1B4, bank_and_size);
    wr16(A1B5, bank_and_size);
    wr16(A1B6, bank_and_size);
    wr16(A1B7, bank_and_size);
}

/* Four tiles from the bank set before. The sizes have run down to 0 and are set again. */
static void send_row(u16 place, u32 list)
{
    aim_channels(place, list);
    wr8(DAS4L, TILE_BYTES);
    wr8(DAS5L, TILE_BYTES);
    wr8(DAS6L, TILE_BYTES);
    wr8(DAS7L, TILE_BYTES);
    wr8(MDMAEN, CHANNELS_4_TO_7);
}

static void send_pair(u16 place, u32 list)
{
    send_row(place, list);
    send_row((u16)(place + LOWER_ROW), list + 4);
}

/* Four pairs fill the two rows of tiles; then come the two rows below them. */
static u16 next_place(u16 place)
{
    place = (u16)(place + PAIR_WORDS);
    return LO(place) == 0 ? (u16)(place + LOWER_ROW) : place;
}

/* The channels are ready for the first four tiles: sends those and the rest of
   the picture, `most` pairs at the utmost. An odd piece goes out as a pair too. */
static void send_ready_picture(u8 pieces, u16 place, u32 list, u8 most)
{
    wr8(MDMAEN, CHANNELS_4_TO_7);
    send_row((u16)(place + LOWER_ROW), list + 4);
    for (u8 pairs = 1; pairs < most && pieces > 2; pairs++) {
        pieces = (u8)(pieces - 2);
        place = next_place(place);
        list += PAIR_ADDRESSES;
        send_pair(place, list);
    }
}

/* An enemy's body, if it has a new picture. */
static void send_body(u32 pieces_at, u32 bank_at, u16 place, u32 list, u8 most)
{
    u8 pieces = LO(rd16(pieces_at));
    if (pieces == 0) {
        return;
    }
    aim_channels(place, list);
    set_banks_and_sizes(LO(rd16(bank_at)));
    send_ready_picture(pieces, place, list, most);
}

/* What an enemy holds or has over it; those tiles are in work RAM. */
static void send_held(u32 pieces_at, u16 place, u32 list)
{
    u8 pieces = LO(rd16(pieces_at));
    if (pieces == 0) {
        return;
    }
    aim_channels(place, list);
    set_banks_and_sizes(WORK_RAM);
    send_ready_picture(pieces, place, list, HELD_PAIRS);
}

/* The fifth pair by itself, as long as the record asks for it. */
static void send_asked_pair(u32 asked_at, u16 place, u32 list)
{
    u16 asked = rd16(asked_at);
    while (LO(asked) != 0) {
        wr16(asked_at, asked & 0xFF00);
        send_pair(place, list);
        asked = rd16(asked_at);
    }
}

/*
 * @routine C1:A185 EnemyTilesSendSecondBig
 * WHAT IT DOES: Sends the new picture of the second enemy to video memory, with
 * all its pieces up to twelve, and then what that enemy holds.
 * HOW: The number of pieces is at $E883 and the bank of the tiles at $E882. They
 * go to $6680 on in video memory, two pieces at a time; the addresses are in the
 * list at $0EC0. Then on into EnemyTilesSendSecondHeld.
 * WAITS: no.
 * Entry: channels 4 to 7 set up. Exit: nothing.
 */
void EnemyTilesSendSecondBig(void)
{
    send_body(second_enemy_body_pieces, second_enemy_body_tile_bank, 0x6680, enemy_tiles_4, BIG_PAIRS);
    EnemyTilesSendSecondHeld();
}

/*
 * @routine C1:A3B0 EnemyTilesSendSecondHeld
 * WHAT IT DOES: Sends the tiles of what the second enemy holds, or of the effect
 * it is under, to video memory.
 * HOW: The number of pieces is at $E884, ten at the most; the tiles are in work
 * RAM, their addresses in the list at $0DB0, their place $6EC0. When $E88D is not
 * 0 it is cleared and the fifth pair is sent, whatever the number of pieces. That
 * does not set the banks: with no piece at $E884 they are still those of the
 * picture sent before.
 * WAITS: no.
 * Entry: channels 4 to 7 set up. Exit: nothing.
 */
void EnemyTilesSendSecondHeld(void)
{
    send_held(second_enemy_held_pieces, 0x6EC0, enemy_held_tiles_2);
    send_asked_pair(second_enemy_held_last_block, 0x70C0, ground_rows_low_second + 48);
}

/*
 * @routine C1:A58B EnemyTilesSendThirdBig
 * WHAT IT DOES: Sends the new picture of the third enemy to video memory, with
 * all its pieces up to twelve, and then what that enemy holds.
 * HOW: As EnemyTilesSendSecondBig: pieces at $EA83, bank at $EA82, addresses at
 * $0F20, place $6A00. Then on into EnemyTilesSendThirdHeld.
 * WAITS: no.
 * Entry: channels 4 to 7 set up. Exit: nothing.
 */
void EnemyTilesSendThirdBig(void)
{
    send_body(third_enemy_body_pieces, third_enemy_body_tile_bank, 0x6A00, enemy_tiles_7, BIG_PAIRS);
    EnemyTilesSendThirdHeld();
}

/*
 * @routine C1:A7B6 EnemyTilesSendThirdHeld
 * WHAT IT DOES: Sends the tiles of what the third enemy holds, or of the effect
 * it is under, to video memory.
 * HOW: As EnemyTilesSendSecondHeld: pieces at $EA84, addresses at $0E00, place
 * $7200; the fifth pair is asked for at $EA8D.
 * WAITS: no.
 * Entry: channels 4 to 7 set up. Exit: nothing.
 */
void EnemyTilesSendThirdHeld(void)
{
    send_held(third_enemy_held_pieces, 0x7200, enemy_held_tiles_3);
    send_asked_pair(third_enemy_held_last_block, 0x7400, enemy_held_tiles_3 + 64);
}

/*
 * @routine C1:A991 EnemyTilesSendSmallFirst
 * WHAT IT DOES: Sends the new pictures of the first three enemies to video memory
 * when the enemies are small, up to four pieces each.
 * HOW: Their records are at $E600, $E800 and $EA00. Each enemy has eight tiles in
 * each of two rows, from $6400, $6480 and $6600 on.
 * WAITS: no.
 * Entry: channels 4 to 7 set up. Exit: nothing.
 */
void EnemyTilesSendSmallFirst(void)
{
    send_body(first_enemy_body_pieces, first_enemy_body_tile_bank, 0x6400, enemy_tiles_1, SMALL_PAIRS);
    send_body(second_enemy_body_pieces, second_enemy_body_tile_bank, 0x6480, enemy_tiles_2, SMALL_PAIRS);
    send_body(third_enemy_body_pieces, third_enemy_body_tile_bank, 0x6600, enemy_tiles_3, SMALL_PAIRS);
}

/*
 * @routine C1:ABC7 EnemyTilesSendSmallMiddle
 * WHAT IT DOES: Sends the new pictures of the fourth to the sixth enemy to video
 * memory when the enemies are small, up to four pieces each.
 * HOW: As EnemyTilesSendSmallFirst, with the records at $EC00, $EE00 and $F000 and
 * the places $6680, $6800 and $6880.
 * WAITS: no.
 * Entry: channels 4 to 7 set up. Exit: nothing.
 */
void EnemyTilesSendSmallMiddle(void)
{
    send_body(fourth_enemy_body_pieces, fourth_enemy_body_tile_bank, 0x6680, enemy_tiles_4, SMALL_PAIRS);
    send_body(fifth_enemy_body_pieces, fifth_enemy_body_tile_bank, 0x6800, enemy_tiles_5, SMALL_PAIRS);
    send_body(sixth_enemy_body_pieces, sixth_enemy_body_tile_bank, 0x6880, enemy_tiles_6_or_haze_head, SMALL_PAIRS);
}

/*
 * @routine C1:ADFD EnemyTilesSendSmallLast
 * WHAT IT DOES: Sends the new pictures of the seventh to the ninth enemy to video
 * memory when the enemies are small, up to four pieces each.
 * HOW: As EnemyTilesSendSmallFirst, with the records at $F200, $F400 and $F600 and
 * the places $6A00, $6A80 and $6C00.
 * WAITS: no.
 * Entry: channels 4 to 7 set up. Exit: nothing.
 */
void EnemyTilesSendSmallLast(void)
{
    send_body(seventh_enemy_body_pieces, seventh_enemy_body_tile_bank, 0x6A00, enemy_tiles_7, SMALL_PAIRS);
    send_body(eighth_enemy_body_pieces, eighth_enemy_body_tile_bank, 0x6A80, enemy_tiles_8, SMALL_PAIRS);
    send_body(ninth_enemy_body_pieces, ninth_enemy_body_tile_bank, 0x6C00, enemy_tiles_9, SMALL_PAIRS);
}
