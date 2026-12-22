/* save_screens.c: the messages of a fight, the names of the places a game is saved at, and where the save screens' texts go. */
#include "convert.h"

#include <string.h>

/* The pieces the code names by itself, in the order of BattleText (menu/battle_messages.h). In the Japanese version a spell's
   level and "reaches level" begin with the same text. */
static const Place text_pieces[][2] = {
    { 0xC06251, 0xC06308 },     /* LEVEL_OF_SPELL */
    { 0xC06256, 0xC06308 },     /* REACHES_LEVEL */
    { 0xC06263, 0xC0630D },     /* LEVEL_END */
    { 0xC06265, 0xC06312 },     /* WEAPON_SKILL_UP */
    { 0xC06279, 0xC06320 },     /* MAGIC_SKILL_UP */
    { 0xC0628C, 0xC0632D },     /* HP */
    { 0xC06290, 0xC06331 },     /* MP */
    { 0xC06294, 0xC06335 },     /* MONEY_INSIDE */
    { 0xC062A0, 0xC0633E },     /* THING_FOUND */
    { 0xC062A3, 0xC06348 },     /* MAGIC_REPELLED */
    { 0xC062B7, 0xC06354 },     /* GETS_WHACKED */
    { 0xC062C6, 0xC0635E },     /* THING_NO_ROOM */
    { 0xC062D2, 0xC06366 },     /* EXPERIENCE */
    { 0xC062D7, 0xC0636B },     /* MONEY_TOTAL */
    { 0xC062E2, 0xC06374 },     /* RECOVERY_FAILED */
    { 0xC062F3, 0xC0637F },     /* MAGIC_FADED */
    { 0xC06303, 0xC06389 },     /* STILL_ALIVE */
    { 0xC06310, 0xC06394 },     /* NO_WALL_UNDO */
    { 0xC0637D, 0xC063FA },     /* WINDOW_OPEN */
    { 0xC0637F, 0xC063FC },     /* WINDOW_CLOSE */
};
static const char *const text_tables[] = { "ailment_texts", "weak_element_texts", "trap_texts", "weapon_kind_texts", "enemy_attack_texts",
                                           "strength_texts", "random_effect_texts" };

enum { MENU_TILES = 0x6000, TILE_WORDS = 8, TILE_BYTES = 16 };  /* where the menu's tiles begin in video memory, in words */

/* The big enemies' tiles: eight bytes an entry, bank of the packed tiles, bank they go to, their place there, where they go,
   how many bytes. Those of `twice` are packed twice: what the first unpacking gives lies at 7F6000 until it is sent. */
#define TILE_LOADS ((Place)0xD0BC52)
static const uint8_t twice[] = { 0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 18, 20, 23, 26, 28, 29, 36, 38, 44 };
enum {
    TWICE_AT = 0x6000, SHEET_BANK = 0x7F,
    SHEET_GAP = 0x4000, SHEET_GAP_END = 0x6000, /* tiles that come to the first of these places go on at the second */
    FIELDS_AT = 0x6720                          /* two fields of the map's second layer: row 78, columns 32 and 33 */
};

static void links(const Source *rom, Part *table, const char *set)
{
    for (int i = 0; i < table_count(table); i++)
        link_to(table, table_at(table, i), near_to(table_at(table, i), u16_at(rom, table_at(table, i))), set, 2);
}

/* 64 names, one behind the other, each with a 0 at its end. */
static void place_names(const Source *rom)
{
    const Place first = VER(0xCAB3AC, 0xCA6EC1);
    Part *table = out_table("place_name_pointers", 0);
    Place end = first;

    for (int i = 0; i < table_count(table); i++) {
        Place at = near_to(table_at(table, i), u16_at(rom, table_at(table, i)));

        if (at < first)
            stop("%06llX: the name of a place before the first one", (unsigned long long)table_at(table, i));
        while (u8_at(rom, at) != 0)
            at++;
        if (at + 1 > end)
            end = at + 1;
    }
    set_stretch(out_set("PLACE_NAMES", NULL), first, end);
    links(rom, table, "PLACE_NAMES");
}

/* Places in video memory become tiles of TILES_MENU, lengths in bytes become tiles. */
static void in_tiles(const char *name, int first, int tile)
{
    Part *table = out_table(name, 0);

    for (int i = 0; i < table_count(table); i++) {
        int amount = (int)u16_at(table_source(table), table_at(table, i)) - first;

        if (amount < 0 || amount % tile)
            stop("%06llX: no whole tile", (unsigned long long)table_at(table, i));
        amount /= tile;
        put(table, table_at(table, i), (uint8_t[]){ (uint8_t)amount, (uint8_t)(amount >> 8) }, 2, 2);
    }
}

/* The big enemies' packing: a control byte before every eight, highest bit first; 1 a new byte, 0 the one before the last. */
static Bytes sheet_bytes(const Source *rom, Place at, unsigned to, unsigned size)
{
    Bytes found = { 0 };
    unsigned last = 0, before = 0;

    for (unsigned left = (size + 7) / 8; left > 0; left--) {
        unsigned control = u8_at(rom, at++);

        for (int bit = 7; bit >= 0; bit--, to++) {
            unsigned byte = control >> bit & 1 ? u8_at(rom, at++) : before;

            before = last;
            last = byte;
            if (to == FIELDS_AT || to == FIELDS_AT + 1)
                put8(&found, byte);
        }
        if (to == SHEET_GAP)
            to = SHEET_GAP_END;
    }
    return found;
}

/* What unpacking the tiles of one entry leaves in the two fields: 1 and their two bytes, or three times 0. */
static void tile_load_rest(const Source *rom, Part *rests, int number)
{
    const Place entry = TILE_LOADS + 8 * number, packed = (Place)u8_at(rom, entry) << 16 | u16_at(rom, entry + 2);
    Bytes rest = { 0 }, made = { 0 };

    if (memchr(twice, number, sizeof twice) != NULL) {
        Bytes data = unpack(packed);

        for (size_t at = FIELDS_AT - TWICE_AT; at < FIELDS_AT - TWICE_AT + 2 && at < data.count; at++)
            put8(&rest, data.data[at]);
    } else if (u8_at(rom, entry + 1) == SHEET_BANK) {
        rest = sheet_bytes(rom, packed, u16_at(rom, entry + 4), u16_at(rom, entry + 6));
    }
    if (rest.count == 1)
        stop("%06llX: the tiles end between the two fields", (unsigned long long)entry);
    put8(&made, rest.count != 0);
    put_bytes(&made, rest.data, rest.count);
    if (rest.count == 0)
        put_zeros(&made, 2);
    table_add(rests, made.data, made.count);
}

void walk_save_screens(const Source *rom)
{
    /* From the first text to behind the last 0. The texts lie one behind the other; the two scripts for the window end them. */
    set_stretch(out_set("BATTLE_TEXTS", NULL), VER(0xC05E6B, 0xC06031), VER(0xC06381, 0xC063FE));
    Part *pieces = out_table("battle_texts", 0);
    for (int i = 0; i < COUNT(text_pieces); i++)
        add_link(pieces, text_pieces[i][converting_jp], "BATTLE_TEXTS");
    for (int i = 0; i < COUNT(text_tables); i++)
        links(rom, out_table(text_tables[i], 0), "BATTLE_TEXTS");

    place_names(rom);
    in_tiles("save_list_tiles", MENU_TILES, TILE_WORDS);
    in_tiles("save_side_text_tiles", MENU_TILES, TILE_WORDS);
    in_tiles("save_side_text_lengths", 0, TILE_BYTES);
    Part *rests = out_table("tile_load_rests", 3);
    for (int number = 0; number < table_count(rests); number++)
        tile_load_rest(rom, rests, number);
}
