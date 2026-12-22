/* Entering a map: what each of its tiles is like underfoot, and the four small tiles each is drawn with. */
#include "som.h"

/*
 * A map uses 192 tiles of 16 dots for each layer. $1C says which: a set number in
 * the low six bits. A set has two halves of 192 tiles; bit 6 gives the first layer
 * the second half, bit 7 the second layer.
 *
 * While the drawing is unpacked the direct page holds:
 *   $00      the byte the code bits are taken from, the next ones at the top
 *   $01 $02  parts of numbers
 *   $04      the last tile word; the next is told by how it differs
 *   $10      where the packed bytes are read, 24 bits
 *   $14 $16  where the words for the first and the second layer go, bank $7F
 *   $18      words left of the set's first half
 */
enum {
    SET_NUMBER = 0x3F,
    SECOND_HALF_FIRST_LAYER = 0x4000,       /* $1C as the high byte of a word */
    SECOND_HALF_SECOND_LAYER = 0x8000,
    HALF_TILES = 0xC0,
    KINDS_FIRST_LAYER = 0xB800, KINDS_SECOND_LAYER = 0xBC00, KINDS_SIZE = 0x300,
    WORDS_FIRST_LAYER = 0xC000, WORDS_FIRST_LAYER_END = 0xC600,
    WORDS_SECOND_LAYER = 0xC800, WORDS_SECOND_LAYER_END = 0xCE00,
    HALF_WORDS = 0x300,
    PAIRS_IN_BYTE = 4
};

/* The codes, two bits each. Code 3 is followed by a second one. */
enum { CODE_SAME, CODE_ONE_MORE, CODE_ONE_LESS, CODE_LONG };
enum { LONG_ADD, LONG_SUBTRACT, LONG_NEW_LOOK, LONG_WHOLE_WORD };

/*
 * @routine C2:A000 MapLoadTiles
 * WHAT IT DOES: Fetches a map's tiles: how each can be walked on and how each is drawn.
 * HOW: The kinds of the first layer go to $7F:B800, those of the second to $7F:BC00;
 * then the drawing is unpacked. A set's list of kinds is $180 bytes long, and bits 6
 * and 7 of $1C choose its half for each layer.
 * WAITS: no.
 * Entry: the set and the halves in $1C. Exit: nothing.
 */
void MapLoadTiles(u16 a)
{
    (void)a;
    u16 set = (u16)((rd8(work_m) & SET_NUMBER) << 8);
    wr16(work_a, set);
    u16 list = (u16)((set >> 1) + rd16(work_a));
    wr16(work_a, list);
    wr16(work_c, (u16)(list + HALF_TILES));

    wr16(object_now, KINDS_FIRST_LAYER);
    if (rd16(work_l) & SECOND_HALF_FIRST_LAYER) {
        list = rd16(work_c);
    }
    MapLoadTileKinds(list);

    wr16(object_now, KINDS_SECOND_LAYER);
    list = rd16(work_c);
    if (!(rd16(work_l) & SECOND_HALF_SECOND_LAYER)) {
        list = rd16(work_a);
    }
    MapLoadTileKinds(list);
    MapUnpackTiles();
}

/*
 * @routine C2:A043 MapLoadTileKinds
 * WHAT IT DOES: Writes the four bytes that tell what a tile is like for 192 tiles.
 * HOW: The list names a kind for each tile; a table holds the four bytes of each kind.
 * WAITS: no.
 * Entry: the place in the lists; the address in bank $7F in $14. Exit: nothing.
 */
void MapLoadTileKinds(u16 x)
{
    for (u16 to = 0; to < KINDS_SIZE; to = (u16)(to + 4)) {
        u16 kind = (u16)((rd16(tile_kind_lists + x) & 0xFF) << 2);
        x = (u16)(x + 1);
        u16 word = rd16(tile_kinds + kind);
        wr16(AT(0x7F, rd16(object_now)) + to, word);
        word = rd16(tile_kinds + 2 + kind);
        wr16(AT(0x7F, rd16(object_now)) + to + 2, word);
    }
}

/* The packed bytes are read one further on. */
static void step_source(void)
{
    if (inc8(work_a) == 0 && inc8(work_b) == 0) {
        inc8(work_c);
    }
}

/* The next packed byte becomes the one the codes are taken from. */
static void next_code_byte(void)
{
    step_source();
    wr8(scratch_a, rd8(rd24(work_a)));
}

/* Moves the two top bits of $00 to the low end of a number. */
static u8 shift_in_two(u8 number)
{
    for (int i = 0; i < 2; i++) {
        u8 bits = rd8(scratch_a);
        wr8(scratch_a, (u8)(bits << 1));
        number = (u8)(number << 1 | bits >> 7);
    }
    return number;
}

/* The next code. `pairs` is how many codes are left in $00, never 0. */
static u8 take_code(u8 *pairs)
{
    u8 code = shift_in_two(0);
    *pairs = (u8)(*pairs - 1);
    if (*pairs == 0) {
        *pairs = PAIRS_IN_BYTE;
        next_code_byte();
    }
    return code;
}

/* Writes a word for a layer and steps on. */
static void put_word(u32 place, u16 word)
{
    wr16(AT(0x7F, rd16(place)), word);
    inc16(place);
    inc16(place);
}

/* The same; true once the layer is full. */
static bool put_word_till(u32 place, u16 word, u16 end)
{
    wr16(AT(0x7F, rd16(place)), word);
    u16 next = (u16)(rd16(place) + 2);
    wr16(place, next);
    return next >= end;
}

/* Gives an unpacked word to the layers that use this half of the set. True at the end. */
static bool deal_word(u16 word)
{
    u16 halves = rd16(work_l);
    bool first_uses_second = halves & SECOND_HALF_FIRST_LAYER;
    bool second_uses_second = halves & SECOND_HALF_SECOND_LAYER;

    if (first_uses_second || second_uses_second) {
        bool in_first_half = !(dec16(work_i) & 0x8000);
        if (first_uses_second && second_uses_second) {
            if (in_first_half) {
                return false;
            }
        } else if (in_first_half) {
            put_word(second_uses_second ? object_now : work_g, word);
            return false;
        } else if (second_uses_second) {
            return put_word_till(work_g, word, WORDS_SECOND_LAYER_END);
        } else {
            return put_word_till(object_now, word, WORDS_FIRST_LAYER_END);
        }
    }
    put_word(object_now, word);
    return put_word_till(work_g, word, WORDS_SECOND_LAYER_END);
}

/*
 * @routine C2:A069 MapUnpackTiles
 * WHAT IT DOES: Unpacks how the tiles of a map are drawn, four words for each tile.
 * HOW: Each word is told by its difference from the last, with codes of two bits: the
 * same, one more, one less, or a long code. A long one adds or subtracts six bits, or
 * gives new colours or flips and then a difference of six bits, or a whole new word.
 * The words of a half that no layer uses are unpacked and thrown away.
 * WAITS: no.
 * Entry: the set and the halves in $1C. Exit: nothing.
 */
void MapUnpackTiles(void)
{
    u8 set = rd8(work_m) & SET_NUMBER;
    wr8(scratch_a, set);
    u8 entry = (u8)((set << 1) + rd8(scratch_a));
    wr16(work_a, rd16(tile_word_sets + entry));
    wr16(work_c, rd16(tile_word_sets + 2 + entry) | 0xC0);
    wr16(object_now, WORDS_FIRST_LAYER);
    wr16(work_g, WORDS_SECOND_LAYER);
    wr16(work_i, HALF_WORDS);
    wr16(scratch_e, 0);
    wr8(scratch_a, rd8(rd24(work_a)));

    u8 pairs = PAIRS_IN_BYTE;
    do {
        u8 code = take_code(&pairs);
        if (code == CODE_ONE_MORE) {
            inc8(scratch_e);
        } else if (code == CODE_ONE_LESS) {
            dec8(scratch_e);
        } else if (code == CODE_LONG) {
            code = take_code(&pairs);
            if (code == LONG_WHOLE_WORD) {
                (void)MapTileWordWhole(pairs, 0);
            } else {
                if (code == LONG_NEW_LOOK) {
                    pairs = MapTileNewLook(pairs, 0);
                } else {
                    wr8(scratch_b, code);
                }
                struct r_a8_x8 six = MapTakeSixBits(pairs, 0);
                pairs = six.x;
                if (code == LONG_NEW_LOOK) {
                    MapTileWordChangeSigned(six.a);
                } else {
                    MapTileWordChange(six.a);
                }
            }
        }
    } while (!deal_word(rd16(scratch_e)));
}

/* The tile word goes up by a number, */
static void raise_word(u8 by)
{
    u16 sum = (u16)(by + rd8(scratch_e));
    wr8(scratch_e, (u8)sum);
    if (sum > 0xFF) {
        inc8(scratch_f);
    }
}

/* or down by what the six bits lack to 64. */
static void lower_word(u8 six)
{
    wr8(scratch_b, (u8)((six ^ 0x3F) + 1));
    u8 low = rd8(scratch_e);
    u8 by = rd8(scratch_b);
    wr8(scratch_e, (u8)(low - by));
    if (low < by) {
        dec8(scratch_f);
    }
}

/*
 * @routine C2:A15B MapTileWordChange
 * WHAT IT DOES: Changes the tile word by up to 63 up or 64 down.
 * HOW: The low bit of $01 is the direction. Downwards the number is what six bits lack
 * to 64.
 * WAITS: no.
 * Entry: the six bits; the direction in $01. Exit: the word in $04.
 */
void MapTileWordChange(u8 a)
{
    u8 direction = rd8(scratch_b);
    wr8(scratch_b, direction >> 1);
    if (direction & 1) {
        lower_word(a);
    } else {
        raise_word(a);
    }
}

/*
 * @routine C2:A17C MapTileWordChangeSigned
 * WHAT IT DOES: Changes the tile word by up to 31 up or 32 down.
 * HOW: The six bits are a number with a sign.
 * WAITS: no.
 * Entry: the six bits. Exit: the word in $04.
 */
void MapTileWordChangeSigned(u8 a)
{
    if (a >= 0x20) {
        lower_word(a);
    } else {
        raise_word(a);
    }
}

/*
 * @routine C2:A19D MapTileWordWhole
 * WHAT IT DOES: Takes a whole new tile word out of the packed bits.
 * HOW: The word starts somewhere in the byte at $00, so it is put together from that
 * byte and the next two, one way for each number of codes left. As many codes stay
 * left in $00 as there were.
 * WAITS: no.
 * Entry: the codes left in $00, an index of 0. Exit: that index; the word in $04.
 */
u8 MapTileWordWhole(u8 x, u8 y)
{
    wr8(scratch_c, rd8(scratch_a));
    u16 next = rd16(rd24(work_a) + (u8)(y + 1));
    wr16(scratch_a, W(LO(next), HI(next)));
    u16 at = (u16)(rd16(work_a) + 2);
    wr16(work_a, at);
    if (at < 2) {
        inc16(work_c);
    }

    u16 word = rd16(scratch_b);      /* the old byte, then the next one */
    wr16(scratch_e, word);
    if (x == 4) {
        return y;
    }
    if (x == 3) {
        word = (u16)(W(HI(word) >> 2, LO(word)) << 2);
        wr16(scratch_e, word);
        u8 low = shift_in_two(LO(word)) & 0x03;
        low |= rd8(scratch_e);
        wr8(scratch_e, low);
    } else if (x == 2) {
        wr16(scratch_e, (u16)(W(HI(word) >> 4, LO(word)) << 4));
        u8 last = rd8(scratch_a);
        wr8(scratch_a, (u8)(last << 4 | last >> 5));
        wr8(scratch_e, (last >> 4) | rd8(scratch_e));
    } else {
        wr16(scratch_e, (u16)(HI(word) >> 6 << 14 | LO(word) << 6));
        u8 last = rd8(scratch_a);
        wr8(scratch_a, (u8)(last << 6 | last >> 3));
        wr8(scratch_e, (last >> 2) | rd8(scratch_e));
    }
    return y;
}

/*
 * @routine C2:A227 MapTakeSixBits
 * WHAT IT DOES: Takes a number of six bits out of the packed bits.
 * HOW: With three or four codes left they are the top of $00; else the rest of $00 is
 * joined with the top of the next byte.
 * WAITS: no.
 * Entry: the codes left in $00, an index of 0. Exit: the number, the codes now left.
 */
struct r_a8_x8 MapTakeSixBits(u8 x, u8 y)
{
    u8 bits = rd8(scratch_a);
    if (x >= 3) {
        wr8(scratch_a, (u8)(bits << 6 | bits >> 3));
        x = (u8)(x - 3);
        if (x == 0) {
            x = PAIRS_IN_BYTE;
            step_source();
            wr8(scratch_a, rd8(rd24(work_a) + y));
        }
        return (struct r_a8_x8){ bits >> 2, x };
    }

    u8 high = (bits >> 2) & 0x3C;
    if (x != 2) {
        high &= 0x30;
    }
    wr8(scratch_c, high);
    step_source();
    bits = rd8(rd24(work_a) + y);
    wr8(scratch_a, (u8)(bits << 2 | bits >> 7));
    u8 low = (u8)(bits << 3 | bits >> 6);
    if (x == 2) {
        low &= 0x03;
        x = 3;
    } else {
        low = shift_in_two(low) & 0x0F;
        x = 2;
    }
    return (struct r_a8_x8){ low | rd8(scratch_c), x };
}

/*
 * @routine C2:A282 MapTileNewLook
 * WHAT IT DOES: Gives the tile word new colours, or a new priority and new flips.
 * HOW: Takes four bits. Below 8 they are the palette; else the lower three are the
 * priority and the two flips.
 * WAITS: no.
 * Entry: the codes left in $00, an index of 0. Exit: the codes now left; the high byte
 * of the word in $05.
 */
u8 MapTileNewLook(u8 x, u8 y)
{
    enum { PALETTE = 0x1C, PRIORITY_AND_FLIPS = 0xE0 };
    u8 look;
    u8 bits = rd8(scratch_a);

    if (x >= 2) {
        wr8(scratch_a, (u8)(bits << 4 | bits >> 5));
        look = bits >> 4;
        x = (u8)(x - 2);
        if (x == 0) {
            x = PAIRS_IN_BYTE;
            step_source();
            wr8(scratch_a, rd8(rd24(work_a) + y));
        }
    } else {
        wr8(scratch_b, (u8)((bits << 3 | bits >> 6) << 2));
        step_source();
        bits = rd8(rd24(work_a) + y);
        wr8(scratch_a, (u8)(bits << 2 | bits >> 7));
        look = (bits >> 6) | rd8(scratch_b);
        x = 3;
    }

    look = (u8)((look & 0x0F) << 2);
    if (look < 0x20) {
        wr8(scratch_b, look);
        look = rd8(scratch_f) & (u8)~PALETTE;
    } else {
        wr8(scratch_b, (u8)(look << 3));
        look = rd8(scratch_f) & (u8)~PRIORITY_AND_FLIPS;
    }
    look |= rd8(scratch_b);
    wr8(scratch_f, look);
    return x;
}
