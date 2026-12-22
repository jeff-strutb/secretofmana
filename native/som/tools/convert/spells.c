/* spells.c: spells and items: their records, the scripts of their pictures (SPELL_SCRIPTS), and the pictures of the scripts' steps
   (SPELL_FRAMES, CASTING_FRAMES). All of it lies at the same places in both versions. */
#include "convert.h"

enum {
    SPELL_SIZE = 64, ITEM_SIZE = 16, LOOK_SIZE = 8, SPELL_LOOKS = 6, CASTING_LOOK_SIZE = 4,
    SPELL_CHAIN = 5, LAST_FLIGHT = 4,           /* kinds of flight: 1 to 4 have shots */
    ORDER = 0x80, ELSEWHERE = 0xF1, SOUND = 0xF9, END = 0xFF, NO_PICTURE = 0xFF,
    MOST_PIECES = 10, MOVES = 0x20, RECORD = 0x200
};
#define SCRIPTS ((Place)0xD185C6)
#define SCRIPTS_END ((Place)0xD19766)
#define SPELL_FRAMES ((Place)0xD36680)
#define SPELL_FRAMES_END ((Place)0xD3E906)
#define CASTING_FRAMES ((Place)0xD0C0E6)
#define CASTING_FRAMES_END ((Place)0xD0C800)

static bool flies(unsigned kind) { return kind >= 1 && kind <= LAST_FLIGHT; }

/* ---- the scripts ---- */

static int order_length(unsigned order)
{
    if (order == END || order < 0xB0)
        return 1;
    if (order < 0xF0)
        return 2;
    return order < 0xF8 || order == SOUND ? 3 : 4;
}

/* Steps of two bytes and orders, up to 0xFF. Order 0xF1 goes through steps somewhere else and comes back. */
static void script(const Source *rom, Part *s, Place at)
{
    for (;;) {
        const unsigned byte = u8_at(rom, at);
        const int length = byte < ORDER ? 2 : order_length(byte);

        if (byte == ELSEWHERE) {
            plain(s, at, 1);
            any_link(s, at + 1, near_to(at, u16_at(rom, at + 1)), 2);
        } else {
            plain(s, at, length);
        }
        if (byte == END)
            return;
        at += length;
    }
}

/* The numbers of the pictures that a script shows. */
static void steps(const Source *rom, Place at, bool away, bool numbers[256])
{
    for (;;) {
        const unsigned byte = u8_at(rom, at);

        if (byte < ORDER) {
            if (u8_at(rom, at + 1) != NO_PICTURE)
                numbers[u8_at(rom, at + 1)] = true;
            at += 2;
            continue;
        }
        if (byte == END)
            return;
        if (byte == ELSEWHERE) {
            if (away)
                stop("%06llX: steps somewhere else from steps somewhere else", (unsigned long long)at);
            steps(rom, near_to(at, u16_at(rom, at + 1)), true, numbers);
        }
        at += order_length(byte);
    }
}

/* ---- the pictures ---- */

/* The lists of links to pictures: which of their entries the scripts that go with them show. The lists partly lie over each
   other; an entry that no script shows only keeps its place and becomes an empty link. All by the lower 16 bits, as each set lies
   in one bank. */
typedef struct Frames {
    const char *name;
    Place last[0x10000];                        /* of a list its last entry, else 0 */
    bool shown[0x10000], picture[0x10000], chain[0x10000];
} Frames;
static Frames *spell_frames, *casting_frames;

/* Notes the list at `at` as one for the script. */
static void use(const Source *rom, Frames *frames, Place at, Place script_at, bool chain)
{
    bool numbers[256] = { false };
    Place *last = &frames->last[at & 0xFFFF];

    steps(rom, script_at, false, numbers);
    if (*last == 0)
        *last = at;
    for (int number = 0; number < 256; number++) {
        const Place place = at + 2 * number;

        if (!numbers[number])
            continue;
        const unsigned picture = u16_at(rom, place);
        if (place > *last)
            *last = place;
        frames->shown[place & 0xFFFF] = true;
        frames->picture[picture] = true;
        frames->chain[picture] |= chain;
    }
}

/* The form, with the number of pieces; codes for four tiles a piece; two bytes a piece, down and across. A form with more
   than ten pieces is not shown, and nothing behind it is read. A chain has a longer list of places, with its own number. */
static void frame(const Source *rom, Part *s, Place at, bool chain)
{
    const Place start = at;
    const unsigned form = u8_at(rom, at++);
    const int pieces = form & 0x0F;

    if (pieces > MOST_PIECES || pieces == 0) {
        plain(s, start, 1);
        return;
    }
    for (int left = 4 * pieces; left > 0;) {
        const unsigned code = u8_at(rom, at);

        at += code < 0x80 ? 1 : 2;              /* a tile, or a run of them */
        left -= code < 0x80 ? 1 : (int)(code & 0x3F) + 1;
    }
    if (chain && form & MOVES)
        at += 1 + 2 * (u8_at(rom, at) & 0x3F);
    else
        at += 2 * pieces;
    plain(s, start, at - start);
}

static void list_or_frame(const Source *rom, Part *s, Place at, const Frames *frames)
{
    const Place last = frames->last[at & 0xFFFF];

    if (last != 0) {
        for (Place place = at; place <= last; place += 2)
            link_to(s, place, frames->shown[place & 0xFFFF] ? near_to(place, u16_at(rom, place)) : NOWHERE, frames->name, 2);
    } else if (frames->picture[at & 0xFFFF]) {
        frame(rom, s, at, frames->chain[at & 0xFFFF]);
    } else {
        stop("%06llX: neither a list nor a picture of a script", (unsigned long long)at);
    }
}

static void spell_frame(const Source *rom, Part *s, Place at) { list_or_frame(rom, s, at, spell_frames); }
static void casting_frame(const Source *rom, Part *s, Place at) { list_or_frame(rom, s, at, casting_frames); }

/* ---- the records ---- */

/* A word: the first tile in 11 bits, and one bit for the tiles that all gathering of power has. */
static void picture(const Source *rom, Part *table, Place at)
{
    const unsigned word = u16_at(rom, at);

    if (word & 0xF000)
        stop("%06llX: picture %04X has more bits than are known", (unsigned long long)at, word);
    put(table, at, (uint8_t[]){ (uint8_t)word, word >> 8 & 7, word >> 11 & 1 }, 3, 2);
}

static void spell(const Source *rom, Part *table, Place at)
{
    link_to(table, at, near_to(SCRIPTS, u16_at(rom, at)), "SPELL_SCRIPTS", 2);
    for (int k = 0; k < 3; k++)
        picture(rom, table, at + 2 + 2 * k);
    for (int k = 0; k < SPELL_LOOKS; k++) {
        const Place look = at + 8 + LOOK_SIZE * k;

        plain(table, look, 2);
        link_to(table, look + 2, near_to(SPELL_FRAMES, u16_at(rom, look + 2)), "SPELL_FRAMES", 2);
        link_to(table, look + 4, flies(u8_at(rom, look + 1)) ? near_to(SCRIPTS, u16_at(rom, look + 4)) : NOWHERE, "SPELL_SCRIPTS", 2);
        link_to(table, look + 6, near_to(SCRIPTS, u16_at(rom, look + 6)), "SPELL_SCRIPTS", 2);
    }
    plain(table, at + 0x38, 1);
    drop(table, at + 0x39, 1);                  /* 0 in all, and nothing reads it */
    plain(table, at + 0x3A, 6);
}

/* The first seven bytes belong to the menu: what the item does (item_points and others). */
static void item(const Source *rom, Part *table, Place at)
{
    drop(table, at, 7);
    plain(table, at + 7, 1);
    picture(rom, table, at + 8);
    link_to(table, at + 10, near_to(SPELL_FRAMES, u16_at(rom, at + 10)), "SPELL_FRAMES", 2);
    link_to(table, at + 12, near_to(SCRIPTS, u16_at(rom, at + 12)), "SPELL_SCRIPTS", 2);
    drop(table, at + 14, 2);
}

/* The first byte has two rows of colours, one in each digit, of the last sixteen rows. */
static void casting_look(const Source *rom, Part *table, Place at)
{
    const unsigned rows = u8_at(rom, at);

    put(table, at, (uint8_t[]){ (uint8_t)(0xF0 | (rows & 0x0F)), (uint8_t)(0xF0 | rows >> 4) }, 2, 1);
    plain(table, at + 1, 1);
    link_to(table, at + 2, near_to(CASTING_FRAMES, u16_at(rom, at + 2)), "CASTING_FRAMES", 2);
}

/* Offsets of records of 512 bytes become the numbers of the actors. */
static void wall_orders(const Source *rom, Part *table)
{
    for (Place at = table_at(table, 0); at < table_end(table); at += 2) {
        const unsigned offset = u16_at(rom, at);

        if (offset % RECORD || offset > 2 * RECORD)
            stop("%06llX: %04X is no record of three", (unsigned long long)at, offset);
        put(table, at, (uint8_t[]){ (uint8_t)(offset / RECORD) }, 1, 2);
    }
}

/* How many records; the table's count counts bytes. */
static int records(const Part *table, int size)
{
    if (table_count(table) % size)
        stop("%06llX: %d bytes are no whole number of records of %d", (unsigned long long)table_at(table, 0), table_count(table), size);
    return table_count(table) / size;
}

/* Six spells for each spirit, but the last two have three each. */
static int spirit(int number) { return number < 36 ? number / 6 : 6 + (number - 36) / 3; }

void walk_spells(const Source *rom)
{
    set_stretch(out_set("SPELL_SCRIPTS", script), SCRIPTS, SCRIPTS_END);
    Part *spells = out_table("spells", 66), *items = out_table("item_effects", 8), *looks = out_table("casting_looks", 5);

    spell_frames = keep(sizeof *spell_frames);
    spell_frames->name = "SPELL_FRAMES";
    casting_frames = keep(sizeof *casting_frames);
    casting_frames->name = "CASTING_FRAMES";
    for (int number = 0; number < records(spells, SPELL_SIZE); number++) {
        const Place at = table_at(spells, number * SPELL_SIZE), casting = table_at(looks, CASTING_LOOK_SIZE * spirit(number));

        spell(rom, spells, at);
        use(rom, casting_frames, near_to(casting, u16_at(rom, casting + 2)), near_to(SCRIPTS, u16_at(rom, at)), false);
        for (int k = 0; k < SPELL_LOOKS; k++) {
            const Place look = at + 8 + LOOK_SIZE * k, frames = near_to(SPELL_FRAMES, u16_at(rom, look + 2));
            const unsigned kind = u8_at(rom, look + 1);

            use(rom, spell_frames, frames, near_to(SCRIPTS, u16_at(rom, look + 6)), kind == SPELL_CHAIN);
            if (flies(kind))
                use(rom, spell_frames, frames, near_to(SCRIPTS, u16_at(rom, look + 4)), false);
        }
    }
    for (int number = 0; number < records(items, ITEM_SIZE); number++) {
        const Place at = table_at(items, number * ITEM_SIZE);

        item(rom, items, at);
        use(rom, spell_frames, near_to(SPELL_FRAMES, u16_at(rom, at + 10)), near_to(SCRIPTS, u16_at(rom, at + 12)), false);
    }
    for (int number = 0; number < records(looks, CASTING_LOOK_SIZE); number++)
        casting_look(rom, looks, table_at(looks, number * CASTING_LOOK_SIZE));

    set_stretch(out_set("SPELL_FRAMES", spell_frame), SPELL_FRAMES, SPELL_FRAMES_END);
    set_stretch(out_set("CASTING_FRAMES", casting_frame), CASTING_FRAMES, CASTING_FRAMES_END);
    wall_orders(rom, out_table("wall_target_orders", 4));
}
