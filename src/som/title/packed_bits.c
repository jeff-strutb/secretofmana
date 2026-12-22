/* Reading the packed picture: codes of different lengths, looked up in a tree bit by bit. */
#include "som.h"

/* The tree: up to 255 forks of two words, then a word for each value. A word of a fork is the address of
   the next fork or of a value; values are below 256 and addresses never are. */
enum { TREE_ROOM = 0x0600, VALUES_AT = 0x03FC, FORK_BYTES = 4 };

/* A reader, eight bytes in bank 7F. */
#define READER_FROM title_record_head /* address of the packed bits */
#define READER_BANK (title_record_head + 2)
#define READER_BITS (title_record_head + 4) /* the bits at hand, the next one highest */
#define READER_LEFT (title_record_head + 6) /* how many of them are left */
#define READER_RUN  (title_record_head + 7) /* bit 7: zeros to come, their number less 1 in the other bits */
enum { BITS_A_WORD = 16, RUN = 0x80, NEGATIVE = 0x40 };

/*
 * @routine E0:A061 TitleBitsInit
 * WHAT IT DOES: Gets the memory for the tree of the codes.
 * HOW: 1536 bytes of 0.
 * WAITS: no.
 * Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
 */
void TitleBitsInit(u16 a)
{
    wr16(title_code_tree, TitleMemoryTakeFilled(W(HI(a), 0), TREE_ROOM));
}

/*
 * @routine E0:A07B TitleBitsFree
 * WHAT IT DOES: Gives the memory of the tree back.
 * HOW: Hands its address to the memory routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleBitsFree(void)
{
    TitleMemoryGive(rd16(title_code_tree));
}

/* The address a branch of the packed tree leads to. Forks are counted on from the one it belongs to; what
   goes past the forks' end is a value, a word instead of two. */
static u16 branch_address(u16 fork, u16 values, u8 distance)
{
    u16 to = (u16)(fork + (distance + 1) * FORK_BYTES);

    if (to >= values) {
        to = (u16)(((u16)(to - values) >> 1) + values);
    }
    return to;
}

/*
 * @routine E0:A090 TitleBitsMakeTree
 * WHAT IT DOES: Builds the tree of the codes from the table at the start of the packed picture.
 * HOW: The table's second byte is the number of forks. Each fork has two bytes, how many forks on its two
 * branches lead. Then come the values, one more than the forks, a byte each.
 * WAITS: no.
 * Entry: the table's bank in the low byte, its address. Exit: the table's first word: the first light of
 * the picture, and the number of forks in the high byte.
 */
u16 TitleBitsMakeTree(u16 bank, u16 address)
{
    u32 table = AT(LO(bank), address);
    u16 forks = HI(rd16(table));
    u16 left = forks;
    u16 from = 2;
    u16 fork = rd16(title_code_tree);
    u16 values = (u16)(fork + VALUES_AT);
    u16 value = values;

    do {
        u16 distances = rd16(table + from);

        from = (u16)(from + 2);
        wr16(title_record_head + fork, branch_address(fork, values, LO(distances)));
        wr16(title_record_head + 2 + fork, branch_address(fork, values, HI(distances)));
        fork = (u16)(fork + FORK_BYTES);
        left--;
    } while (left != 0);

    left = (u16)(forks + 1);
    do {
        wr16(title_record_head + value, rd16(table + from) & 0x00FF);
        from = (u16)(from + 1);
        value = (u16)(value + 2);
        left--;
    } while (left != 0);
    return rd16(table);
}

/*
 * @routine E0:A12E TitleBitsOpen
 * WHAT IT DOES: Sets a reader to the start of packed bits.
 * HOW: Writes down the address; no bits are at hand and no zeros to come.
 * WAITS: no.
 * Entry: the bits' bank, the reader's place in bank 7F, the bits' address. Exit: nothing.
 */
void TitleBitsOpen(u8 bank, u16 reader, u16 from)
{
    wr8(READER_BANK + reader, bank);
    wr16(READER_FROM + reader, from);
    wr16(READER_BITS + reader, 0);
    wr16(READER_LEFT + reader, 0);
}

/*
 * @routine E0:A14E TitleBitsReadCode
 * WHAT IT DOES: Reads one code and gives the value it stands for.
 * HOW: Starts at the tree's first fork; a 0 bit takes the first branch, a 1 bit the second, until the word
 * found is a value. New bits come 16 at a time, the first byte's highest bit first.
 * WAITS: no.
 * Entry: the reader's place in bank 7F. Exit: the value.
 */
u8 TitleBitsReadCode(u16 reader)
{
    u16 from = rd16(READER_FROM + reader);
    u8 bank = LO(rd16(READER_BANK + reader));
    u16 place = rd16(title_code_tree);
    u16 found;

    do {
        u16 left = rd16(READER_LEFT + reader);
        u16 bits;

        if (LO(left) == 0) {
            wr16(READER_LEFT + reader, (u16)(left + BITS_A_WORD));
            bits = rd16(AT(bank, from));
            wr16(READER_BITS + reader, W(LO(bits), HI(bits)));
            from = (u16)(from + 2);
        }
        (void)dec16(READER_LEFT + reader);
        bits = rd16(READER_BITS + reader);
        wr16(READER_BITS + reader, (u16)(bits << 1));
        if ((bits & 0x8000) != 0) {
            place = (u16)(place + 2);
        }
        place = rd16(title_record_head + place);
        found = rd16(title_record_head + place);
    } while ((found & 0xFF00) != 0);

    wr16(READER_FROM + reader, from);
    return LO(found);
}

/*
 * @routine E0:A1A7 TitleBitsReadNumber
 * WHAT IT DOES: Reads the next number, from -64 to 63.
 * HOW: A value with bit 7 stands for a run of zeros, one more than its other bits say; the rest of the run
 * is kept in the reader. Otherwise bit 6 is the number's sign.
 * WAITS: no.
 * Entry: the reader's place in bank 7F. Exit: the number.
 */
u16 TitleBitsReadNumber(u16 reader)
{
    u8 value = rd8(READER_RUN + reader);

    if ((value & RUN) == 0) {
        value = TitleBitsReadCode(reader);
        wr8(READER_RUN + reader, value);
    }
    if ((value & RUN) != 0) {
        wr8(READER_RUN + reader, (u8)(value - 1));
        return 0;
    }
    if ((value & NEGATIVE) != 0) {
        return W(0xFF, value | 0x80);
    }
    return value;
}
