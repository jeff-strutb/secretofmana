/* Entering a map: what each of its tiles is like underfoot, and the four small tiles each is drawn with. */
#include "engine/map_parts.h"

/*
 * A map uses 192 tiles of 16 dots for each layer. The header's byte `blocks` says which: a set in the low six bits. A set has two
 * halves of 192 tiles; bit 6 gives the first layer the second half, bit 7 the second layer.
 */
enum { SET_NUMBER = 0x3F, HALF_TILES = 192, WORDS_A_TILE = 4 };

/* The packed tile words: codes of two bits and numbers of more, the highest bit of each byte first. */
typedef struct Bits {
    const u8 *from;
    int at;                             /* the next bit */
} Bits;

static int take_bits(Bits *bits, int count)
{
    int number = 0;
    for (; count != 0; count--, bits->at++)
        number = number << 1 | (bits->from[bits->at / 8] >> (7 - bits->at % 8) & 1);
    return number;
}

/*
 * @routine C2:A043 MapLoadTileKinds
 * WHAT IT DOES: Notes what 192 tiles are to those who walk on them, by the number of a kind for each.
 */
static void load_kinds(TileGround *grounds, const u8 *kinds)
{
    for (int i = 0; i < HALF_TILES; i++)
        grounds[i] = data.tile_kinds[kinds[i]];
}

/*
 * @routine C2:A282 MapTileNewLook
 * WHAT IT DOES: Gives a tile word new colours, or a new priority and new flips.
 * HOW: Takes four bits. Below 8 they are the palette; else the lower three are the priority and the two flips.
 */
static u16 new_look(Bits *bits, u16 word)
{
    enum { PALETTE = 0x1C00, PALETTE_AT = 10, PRIORITY_AND_FLIPS = 0xE000, PRIORITY_AT = 13 };
    int look = take_bits(bits, 4);

    if (look < 8)
        return (u16)((word & ~PALETTE) | look << PALETTE_AT);
    return (u16)((word & ~PRIORITY_AND_FLIPS) | (look & 7) << PRIORITY_AT);
}

/*
 * @routine C2:A227 MapTakeSixBits
 * @routine C2:A19D MapTileWordWhole
 * @routine C2:A15B MapTileWordChange
 * @routine C2:A17C MapTileWordChangeSigned
 * WHAT IT DOES: The next tile word, told by its difference from the last.
 * HOW: Codes of two bits: the same, one more, one less, or a long code, which a second one follows. That adds six bits, or takes away
 * what they lack to 64; or gives a new look and then adds six bits as a number with a sign; or is a whole new word. One more and one less
 * change the low byte alone, without a carry.
 */
static u16 next_word(Bits *bits, u16 word)
{
    enum { SAME, ONE_MORE, ONE_LESS };
    enum { ADD, SUBTRACT, NEW_LOOK };

    switch (take_bits(bits, 2)) {
    case SAME:
        return word;
    case ONE_MORE:
        return (u16)((word & 0xFF00) | ((word + 1) & 0xFF));
    case ONE_LESS:
        return (u16)((word & 0xFF00) | ((word - 1) & 0xFF));
    }
    switch (take_bits(bits, 2)) {
    case ADD:
        return (u16)(word + take_bits(bits, 6));
    case SUBTRACT:
        return (u16)(word + take_bits(bits, 6) - 64);
    case NEW_LOOK: {
        word = new_look(bits, word);
        int by = take_bits(bits, 6);
        return (u16)(word + (by < 32 ? by : by - 64));
    }
    }
    return (u16)take_bits(bits, 16);
}

/*
 * @routine C2:A069 MapUnpackTiles
 * WHAT IT DOES: Unpacks how the tiles of a map are drawn, four words for each tile.
 */
static void unpack_words(int set, int first_half, int second_half)
{
    int halves = first_half > second_half ? first_half + 1 : second_half + 1;
    Bits bits = { data_at(SET_MAP_TILE_WORDS, data.tile_word_sets[set]), 0 };
    u16 word = 0;

    for (int i = 0; i < halves * HALF_TILES; i++) {
        u16 words[WORDS_A_TILE];
        for (int j = 0; j < WORDS_A_TILE; j++)
            words[j] = word = next_word(&bits, word);
        TilePicture picture = { words[0], words[1], words[2], words[3] };
        if (i / HALF_TILES == first_half)
            g.map_tile_pictures[i % HALF_TILES] = picture;
        if (i / HALF_TILES == second_half)
            g.map_second_tile_pictures[i % HALF_TILES] = picture;
    }
}

/*
 * @routine C2:A000 MapLoadTiles
 * WHAT IT DOES: Fetches a map's tiles: how each can be walked on and how each is drawn.
 */
void MapLoadTiles(u8 blocks)
{
    int set = blocks & SET_NUMBER;
    int first_half = blocks >> 6 & 1;
    int second_half = blocks >> 7;

    load_kinds(g.map_tile_grounds, data.tile_kind_lists[set][first_half]);
    load_kinds(g.map_second_tile_grounds, data.tile_kind_lists[set][second_half]);
    unpack_words(set, first_half, second_half);
}
