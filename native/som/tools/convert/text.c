/* text.c: the texts of the menus, the names, the font, the windows' tables and the lists the menu screens are drawn from. */
#include "convert.h"

#include <string.h>

/* ---- the texts: the codes that stand in them. Below FIRST_LETTERS a byte is a code; 0 ends the text, LINE_END is a letter's place ---- */
enum {
    END = 0x00, PERSON_NAME = 0x57, COLUMN = 0x5C, FIRST_LETTERS = 0x5F,
    FIRST_LATER_PAGE = 0x68,        /* Japanese: from here on up to four letters of the pages 2 to 7, before it up to eight of page 1 */
    LAST_RUN = 0x7E
};
static const Span menu_texts_us[] = { { 0xC033F0, 0xC036A2 }, { 0xC77313, 0xC774EB }, { 0xC7784C, 0xC77BB7 } };
static const Span menu_texts_jp[] = { { 0xC7732E, 0xC77357 }, { 0xC77358, 0xC77431 }, { 0xC7778B, 0xC777F8 }, { 0xC7783A, 0xC77BFA } };
static const char *const name_tables[] = { "spell_names", "thing_names", "enemy_names", "weapon_description_pointers",
                                           "spell_description_pointers" };
#define MENU_BANK ((Place)0xC70000)             /* of all the menus' texts and lists that a table names */

/* ---- the tables of one version ---- */
#define LETTER_PAIRS ((Place)0xC77299)          /* American */
#define KANA_COLUMN_TILES ((Place)0xC01F0B)     /* Japanese */
enum { FIRST_LETTER = 0x80, LETTERS_END = 0xD3, NOT_THERE = 0xFF /* fills such a table for the version that does not have it */ };

/* ---- the lists of the menu screens ---- */
enum { SCREEN = 6 /* bytes: texts, windows, labels */, WINDOW = 1, TINTED = 2, BOARD = 9, KIND = 0x1F, MAP_CELLS = 32 * 32 };
static const Place pieces[][2] = {
    { 0xC777C7, 0xC77706 }, { 0xC77703, 0xC77642 }, { 0xC77765, 0xC776A4 }, { 0xC776AF, 0xC775EE },
    { 0xC776E3, 0xC77622 }, { 0xC776D1, 0xC77610 }, { 0xC776F5, 0xC77634 }, { 0xC777D1, 0xC77710 },
};

enum {
    SPRITE_TILES = 0x6000,                      /* where the sprites' tiles begin in video memory, in words */
    TILE_WORDS = 16, TILE_BYTES = 32, MAP_ROW_BYTES = 64
};

/* Reads one text from `at` to its end. */
static void text(const Source *rom, Part *s, Place at)
{
    for (;;) {
        const unsigned code = u8_at(rom, at);
        int length = 1;

        if (code == PERSON_NAME || code == COLUMN)
            length = 2;
        else if (code != END && code < FIRST_LETTERS)
            stop("%06llX: the code %02X in a text of a menu", (unsigned long long)at, code);
        else if (converting_jp && code >= FIRST_LETTERS && code <= LAST_RUN)
            length = 2 + (int)(code & (code < FIRST_LATER_PAGE ? 7 : 3));
        plain(s, at, length);
        if (code == END)
            return;
        at += length;
    }
}

/* A table of links to texts; `bank` where the program gives it and it is not the table's own. */
static void links(const char *name, const char *set, Place bank)
{
    Part *table = out_table(name, 0);

    for (int i = 0; i < table_count(table); i++) {
        const Place at = table_at(table, i);

        link_to(table, at, near_to(bank == NOWHERE ? at : bank, u16_at(table_source(table), at)), set, 2);
    }
}

static void add_filled(Part *table, size_t count)
{
    uint8_t *fill = keep(count);

    memset(fill, NOT_THERE, count);
    table_add(table, fill, count);
}

/* What the codes for two letters stand for: only the American texts have such. */
static void letter_pairs(const Source *rom, Part *table)
{
    const int count = 2 * table_count(table);

    if (converting_jp) {
        add_filled(table, (size_t)count);
        return;
    }
    const uint8_t *pairs = bytes_at(rom, LETTER_PAIRS, count);
    for (int i = 0; i < count; i++)
        if (pairs[i] < FIRST_LETTER || pairs[i] >= LETTERS_END)
            stop("%06llX: %02X is no letter", (unsigned long long)LETTER_PAIRS + i, pairs[i]);
    table_add(table, pairs, (size_t)count);
}

/* Where the columns of letters begin on the screen: only the Japanese letters are not as wide as a tile. */
static void kana_columns(const Source *rom, Part *table)
{
    const int count = table_count(table);

    if (converting_jp)
        table_add(table, bytes_at(rom, KANA_COLUMN_TILES, count), (size_t)count);
    else
        add_filled(table, (size_t)count);
}

/* A place in the map, of which the cartridge has the byte and the game the cell. */
static void cell(const Source *rom, Part *s, Place at)
{
    const unsigned place = u16_at(rom, at), number = place / 2;

    if (place % 2 || number >= MAP_CELLS)
        stop("%06llX: %04X is no place in the map of a menu", (unsigned long long)at, place);
    put(s, at, (uint8_t[]){ (uint8_t)number, (uint8_t)(number >> 8) }, 2, 2);
}

/* Windows and pictures up to a 0: the entry's byte, its place, and what else its kind has. */
static void window_list(const Source *rom, Part *s, Place at)
{
    while (u8_at(rom, at) != 0) {
        const unsigned kind = u8_at(rom, at) & KIND;

        if (kind < WINDOW || kind > BOARD)
            stop("%06llX: %02X is no kind of an entry", (unsigned long long)at, kind);
        cell(rom, s, at + 1);
        at += 3 + (kind == WINDOW ? 2 : kind == TINTED ? 1 : 0);
    }
}

/* Single letters up to a 0, a tile and a place each; then runs up to a 0, their length, the first tile and a place. */
static void label_list(const Source *rom, Part *s, Place at)
{
    for (int before = 1; before <= 2; before++) {
        while (u8_at(rom, at) != 0) {
            cell(rom, s, at + before);
            at += before + 2;
        }
        at++;
    }
}

/* The records of the menu screens, and the lists they lead to. */
static void screens(const Source *rom, Part *table, Part *layouts)
{
    for (Place at = table_at(table, 0); at < table_end(table); at += SCREEN) {
        const Place windows = near_to(MENU_BANK, u16_at(rom, at + 2)), labels = near_to(MENU_BANK, u16_at(rom, at + 4));

        link_to(table, at, near_to(MENU_BANK, u16_at(rom, at)), "MENU_TEXTS", 2);
        link_to(table, at + 2, windows, "MENU_LAYOUTS", 2);
        link_to(table, at + 4, labels, "MENU_LAYOUTS", 2);
        window_list(rom, layouts, windows);
        label_list(rom, layouts, labels);
    }
}

/* Places in video memory where tiles of the sprites go. */
static void sprite_places(const char *name)
{
    Part *table = out_table(name, 0);

    for (int i = 0; i < table_count(table); i++) {
        const Place at = table_at(table, i);
        const int words = (int)u16_at(table_source(table), at) - SPRITE_TILES;

        if (words < 0 || words % TILE_WORDS)
            stop("%06llX: no tile of the sprites begins at %04X", (unsigned long long)at, (unsigned)(words + SPRITE_TILES));
        tile_place(table, at, "TILES_SPRITES", words / TILE_WORDS, 2);
    }
}

/* Sizes that the cartridge has in bytes, and the game in `unit`s. */
static void in_units(const char *name, unsigned unit)
{
    Part *table = out_table(name, 1);

    for (int i = 0; i < table_count(table); i++) {
        const Place at = table_at(table, i);
        const unsigned size = u16_at(table_source(table), at);

        if (size == 0 || size % unit || size / unit > 0xFF)
            stop("%06llX: %04X is no number of pieces of %u bytes", (unsigned long long)at, size, unit);
        put(table, at, (uint8_t[]){ (uint8_t)(size / unit) }, 1, 2);
    }
}

void walk_text(const Source *rom)
{
    const Span *stretches = VER(menu_texts_us, menu_texts_jp);
    const Place no_labels = VER(0xC774EA, 0xC77356);    /* two bytes of 0; the first of them is an empty text as well */
    Part *texts = out_set("MENU_TEXTS", text);

    for (int i = 0; i < VER(COUNT(menu_texts_us), COUNT(menu_texts_jp)); i++)
        set_stretch(texts, stretches[i].first, stretches[i].end);
    set_stretch(out_set("NAMES", text), VER(0xCA98E1, 0xCA57AC), VER(0xCAB3AC, 0xCA6EC1));
    for (int i = 0; i < COUNT(name_tables); i++)
        links(name_tables[i], "NAMES", NOWHERE);
    links("weapon_kind_names", "MENU_TEXTS", MENU_BANK);
    links("ailment_name_pointers", "MENU_TEXTS", MENU_BANK);

    /* 83 letters of 12 bytes; 512 letters of 18 bytes */
    set_stretch(out_set("FONT", NULL), 0xD2DC00, VER(0xD2DFE4, 0xD30000));
    letter_pairs(rom, out_table("letter_pairs", 2));
    kana_columns(rom, out_table("kana_column_tiles", 1));

    Part *layouts = out_set("MENU_LAYOUTS", NULL);
    set_add(layouts, bytes_at(rom, no_labels, 2), 2, no_labels);
    set_stretch(layouts, VER(0xC774EC, 0xC77431), VER(0xC777E5, 0xC77724));
    for (int i = 0; i < COUNT(pieces); i++) {           /* a picture: columns, rows, and a word for each tile */
        const Place at = pieces[i][converting_jp];

        plain(layouts, at, 2 + u8_at(rom, at) * u8_at(rom, at + 1) * 2);
    }
    screens(rom, out_table("menu_screens", SCREEN), layouts);

    sprite_places("flight_strip_places");
    sprite_places("flight_clear_places");
    sprite_places("text_sprite_places");
    in_units("text_sprite_tiles", TILE_BYTES);
    in_units("window_map_rows", MAP_ROW_BYTES);
}
