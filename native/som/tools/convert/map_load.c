/* map_load.c: what the maps are made of: their headers, the pieces they are put together from, their tiles, the lists of their events,
   and the logo. All of it lies at the same places in both versions. */
#include "convert.h"

#include <string.h>

#define HEADERS ((Place)0xC80000)               /* the bank of the headers; the list of a map's objects follows its header */
#define HEADER_PLACES ((Place)0xC87000)
enum {
    HEADER = 8, NO_SUCH_MAP = 0xFF,
    MAPS = 511                                  /* the numbers a map can have; the entry behind them is only where the last one ends */
};

enum {
    PIECE_ENTRY = 5, FIRST_LAYER = 0xFE,        /* the byte before an entry that begins a layer, or one more for the second */
    GOES_ON = 0, BEGINS_FIRST = 1, BEGINS_SECOND = 2, LIST_END = 0xFF,
    LAYER_FIELDS = 128                          /* a layer's store is so many fields wide and high */
};
#define PIECE_BANKS ((Place)0xCD0000)           /* the first numbers in the second, the third and the last bank */

enum { TWO, THREE, WHOLE, KINDS };              /* TILES_TWO_PLANES and so on */
enum {
    RUN = 3,
    TILE_NUMBERS = 0x2100,                      /* more than any run or picture reaches */
    WHOLE_LAST = 8192,                          /* behind these the last bank ends */
    SET_TILES = 864, MAP_TILES = 896, PICTURE_TILES = 4, FRAMES = 4, PICTURES = 8,
    PICTURE_FIRST = 1024, PICTURES_END = 2048, REAL_PICTURES = 48,
    KIND_ENDLESS = 11,                          /* its frames run over those of the tiles behind it (engine/map_tile_frames.c) */
    MOST_MOVING = 16
};

/* Lists that are written anew are longer than they were. For the links to them each gets an address no cartridge has. */
static Place made_place(int number) { return 0x1000000 + (Place)number * 0x1000; }

/* The header of each map there is, NULL for others: a number whose place has less room than a header has none. */
static const uint8_t *headers[MAPS];

static void read_headers(const Source *rom)
{
    for (int number = 0; number < MAPS; number++) {
        unsigned at = u16_at(rom, HEADER_PLACES + 2 * number), end = u16_at(rom, HEADER_PLACES + 2 * number + 2);

        headers[number] = (int)(end - at) >= HEADER ? bytes_at(rom, HEADERS + at, HEADER) : NULL;
        if (headers[number] != NULL && headers[number][0] == NO_SUCH_MAP)
            stop("%06llX: the header of map %d begins like none", (unsigned long long)HEADERS + at, number);
    }
}

/* The table itself holds the headers here, in the place of the links to them. What a door that leads to no map would find is
   a header that says so; nothing in the events or the maps goes through such a door. */
static void write_headers(Part *table)
{
    static const uint8_t none[HEADER] = { NO_SUCH_MAP };
    const int last = table_count(table) - 1;

    for (int number = 0; number < last; number++)
        put(table, table_at(table, number), number < MAPS && headers[number] != NULL ? headers[number] : none, HEADER, 2);
    drop(table, table_at(table, last), 2);
}

/* The events' lists lie in two stretches, before and behind the lists of pieces. */
static void map_events(const Source *rom)
{
    Part *events = out_set("MAP_EVENTS", NULL), *table = out_table("map_event_lists", 0);

    set_stretch(events, 0xC84400, 0xC85000);
    set_stretch(events, 0xC88A00, 0xC89000);
    for (int number = 0; number < table_count(table); number++)
        link_to(table, table_at(table, number), near_to(HEADERS, u16_at(rom, table_at(table, number))), "MAP_EVENTS", 2);
}

/* ---- the pieces ---- */

typedef struct Size { int width, height; } Size;        /* 0: no piece */

/* The small parts that the codes of width * height fields name, a bit for each. */
static unsigned read_codes(const Source *rom, Place at, int width, int height)
{
    unsigned named = 0;

    for (int left = width * height; left > 0;) {
        unsigned code = u8_at(rom, at++);

        if (code >= 0xF8) {
            named |= 1u << (code & 7);
            left--;
        } else if (code < 0xC0) {
            left--;
        } else if (code == 0xE0 || (code >= 0xE8 && code <= 0xF0)) {
            left -= (int)(u8_at(rom, at++) & 0x7F) + 1;
        } else {
            left -= (int)(code & 7) + 1;
        }
    }
    return named;
}

/* Reads a piece over, so that one that is none is found here and not in the game. */
static Size piece_size(const Source *rom, int number, Place at)
{
    const Place start = at;
    Size size = { (int)(u8_at(rom, at) >> 1) + 1, (int)(u8_at(rom, at + 1) >> 1) + 1 };
    bool more = (u8_at(rom, at) | u8_at(rom, at + 1)) & 1;
    unsigned named = 0;
    int parts = 0;

    if (size.width > LAYER_FIELDS || size.height > LAYER_FIELDS)
        stop("%06llX: piece %d is %d by %d fields", (unsigned long long)at, number, size.width, size.height);
    at += 2;
    for (; more; parts++) {
        unsigned part = u8_at(rom, at++);

        named |= read_codes(rom, at, (int)(part & 0x0F) + 1, (int)(part >> 4) + 1);
        while (u8_at(rom, at) < 0xF8)
            at++;
        more = u8_at(rom, at++) != 0xFF;
    }
    named |= read_codes(rom, at, size.width, size.height);
    if (parts > 8 || named >> parts != 0)
        stop("%06llX: piece %d has %d small parts and names others", (unsigned long long)start, number, parts);
    return size;
}

/* The pieces go through three banks without a gap, two of them over the end of one; the last ones have a bank of their own, with
   the colours of the maps between them. Gives the size of every piece, by its number. */
static Size *map_pieces(const Source *rom)
{
    Part *store = out_set("MAP_PIECES", NULL), *table = out_table("map_piece_places", 0);
    const int count = table_count(table);
    Place *places = keep((size_t)count * sizeof *places);
    Size *sizes = keep((size_t)count * sizeof *sizes);
    unsigned second = u16_at(rom, PIECE_BANKS), third = u16_at(rom, PIECE_BANKS + 2), last = u16_at(rom, PIECE_BANKS + 4);

    set_stretch(store, 0xCD0804, 0xCFFCFE);
    set_stretch(store, 0xCC0C00, 0xCC92F1);
    set_stretch(store, 0xCCF000, 0xCCFBA2);
    for (unsigned number = 0; number < (unsigned)count; number++) {
        Place bank = number < second ? 0xCD : number < third ? 0xCE : number < last ? 0xCF : 0xCC;

        places[number] = bank << 16 | u16_at(rom, table_at(table, (int)number));
    }
    for (int number = 0; number < count; number++) {
        /* Numbers without a piece have the place of the next one, or one where no pieces lie. */
        bool there = set_known(store, places[number]) && (number + 1 == count || places[number + 1] != places[number]);

        wide_link(table, table_at(table, number), there ? places[number] : NOWHERE, "MAP_PIECES", 2);
        if (there)
            sizes[number] = piece_size(rom, number, places[number]);
    }
    return sizes;
}

/* An entry is a flag, its limits in the two halves of a byte, then the piece's number in the first of three bytes and the low
   bits of the others, which are column and row above that. It becomes a MapPieceEntry. */
static void piece_lists(const Source *rom, const Size *sizes)
{
    Part *lists = out_set("MAP_PIECE_LISTS", NULL), *table = out_table("map_piece_lists", 0);

    for (int number = 0; number < table_count(table); number++) {
        if (number >= MAPS || headers[number] == NULL) {
            link_to(table, table_at(table, number), NOWHERE, "MAP_PIECE_LISTS", 2);
            continue;
        }
        Place at = near_to(HEADERS, u16_at(rom, table_at(table, number)));
        Place end = near_to(HEADERS, u16_at(rom, table_at(table, number + 1)));
        Bytes entries = { 0 };
        while (at < end) {
            unsigned begins = GOES_ON;

            if (u8_at(rom, at) >= FIRST_LAYER)
                begins = u8_at(rom, at++) == FIRST_LAYER ? BEGINS_FIRST : BEGINS_SECOND;
            const uint8_t *e = bytes_at(rom, at, PIECE_ENTRY);
            int piece = e[2] | (e[3] & 1) << 8 | (e[4] & 1) << 9, column = e[3] >> 1, row = e[4] >> 1;
            if (sizes[piece].width == 0)
                stop("%06llX: map %d has the piece %d, which is none", (unsigned long long)at, number, piece);
            if (column + sizes[piece].width > LAYER_FIELDS || row + sizes[piece].height > LAYER_FIELDS)
                stop("%06llX: piece %d of map %d goes over the edge", (unsigned long long)at, piece, number);
            put_bytes(&entries, (uint8_t[]){ (uint8_t)begins, e[0], e[1] >> 4, e[1] & 0x0F, (uint8_t)piece, (uint8_t)(piece >> 8),
                                             (uint8_t)column, (uint8_t)row }, 8);
            at += PIECE_ENTRY;
        }
        if (at != end || entries.count == 0)
            stop("%06llX: the pieces of map %d do not end there", (unsigned long long)end, number);
        put_bytes(&entries, (uint8_t[8]){ LIST_END }, 8);
        set_add(lists, entries.data, entries.count, made_place(number));
        link_to(table, table_at(table, number), made_place(number), "MAP_PIECE_LISTS", 2);
    }
}

/* ---- the tiles ---- */

/* Whether a map has this in the lower six bits of a byte of its header. */
static bool in_a_header(int byte, int number)
{
    for (int map = 0; map < MAPS; map++)
        if (headers[map] != NULL && (headers[map][byte] & 0x3F) == number)
            return true;
    return false;
}

/* The packed words stay as they are. Sets that no map has are left out: the numbers behind the last one, and those of a set of
   which only a beginning is there. */
static void tile_words(const Source *rom)
{
    Part *words = out_set("MAP_TILE_WORDS", NULL), *table = out_table("tile_word_sets", 0);

    set_stretch(words, 0xCB4080, 0xCC08E3);
    set_stretch(words, 0xC8F000, 0xC8FED6);
    for (int number = 0; number < table_count(table); number++)
        link_to(table, table_at(table, number), in_a_header(2, number) ? (Place)(0xC00000 | u24_at(rom, table_at(table, number))) : NOWHERE,
                "MAP_TILE_WORDS", 3);
}

static uint8_t *used[KINDS];                    /* for each number of a tile whether it is */

static void use(int kind, unsigned first, unsigned count)
{
    if (first + count > TILE_NUMBERS)
        stop("a tile %X, which there is not", first + count - 1);
    memset(used[kind] + first, 1, count);
}

/* The tiles of the turning pictures: four frames of each there is. A map is first loaded with those the list has at the number of
   its whole byte, and for one with turning pictures that is another place of the list. It names a number there that is no picture;
   what the original shows of it, one frame until the picture has its first turn while the screen is still getting light, is kept. */
static void use_turning_pictures(const Source *rom)
{
    const Place sets = 0xC80400, pictures = 0xC80441;

    use(WHOLE, PICTURE_FIRST, REAL_PICTURES * FRAMES * PICTURE_TILES);
    for (int map = 0; map < MAPS; map++) {
        if (headers[map] == NULL)
            continue;
        const uint8_t *listed = bytes_at(rom, pictures + 2 * u8_at(rom, sets + headers[map][0]), PICTURES);
        for (int i = 0; i < PICTURES; i++)
            use(WHOLE, PICTURE_FIRST + (listed[i] & 0x3Fu) * FRAMES * PICTURE_TILES, PICTURE_TILES);
        if (!(headers[map][0] & 0x80))
            continue;

        Place of_set = sets + (headers[map][0] & 0x3F);
        int count = 2 * ((int)u8_at(rom, of_set + 1) - (int)u8_at(rom, of_set));
        if (count == 0)
            count = 2;
        listed = bytes_at(rom, pictures + 2 * u8_at(rom, of_set), count);
        for (int i = 0; i < count; i++)
            if ((listed[i] & 0x3F) >= REAL_PICTURES)
                stop("%06llX: a turning picture %d", (unsigned long long)of_set, listed[i] & 0x3F);
    }
}

/* The tiles in use, each at its number, the others empty. Those from `copied` to before `copied_end` are copies: other sets have
   the same bytes. None are there from `last` on. */
static void store(const Source *rom, Part *s, Place first, int size, const uint8_t *in_use, int copied, int copied_end, int last)
{
    enum { EMPTY, COPY, OWN };
    int end = TILE_NUMBERS;

    while (end > 0 && !in_use[end - 1])
        end--;
#define FORM(tile) (!in_use[tile] || (tile) >= last ? EMPTY : (tile) >= copied && (tile) < copied_end ? COPY : OWN)
    for (int tile = 0; tile < end;) {
        const int begin = tile, form = FORM(begin);

        while (tile < end && FORM(tile) == form)
            tile++;
        Place at = first + (Place)begin * size, count = (Place)(tile - begin) * size;
        if (form == EMPTY)
            set_add(s, keep((size_t)count), (size_t)count, NOWHERE);
        else if (form == COPY)
            set_add(s, bytes_at(rom, at, count), (size_t)count, NOWHERE);
        else
            set_stretch(s, at, at + count);
    }
#undef FORM
}

/* The runs each set of tiles is put together from become TileRuns, and the three stores keep the tiles that these or the turning
   pictures use, at their numbers. Between them, and where a run goes on behind the end of the last bank, the tiles are empty: of
   those no map shows one. */
static void map_tiles(const Source *rom)
{
    Part *lists = out_set("TILE_RUNS", NULL), *table = out_table("tile_sets", 0);
    const int last = table_count(table) - 1;

    for (int kind = 0; kind < KINDS; kind++)
        used[kind] = keep(TILE_NUMBERS);
    for (int number = 0; number < last; number++) {
        if (!in_a_header(0, number)) {
            link_to(table, table_at(table, number), NOWHERE, "TILE_RUNS", 2);
            continue;
        }
        Place at = near_to(table_at(table, 0), u16_at(rom, table_at(table, number)));
        Place end = near_to(table_at(table, 0), u16_at(rom, table_at(table, number + 1)));
        Bytes runs = { 0 };
        unsigned tiles = 0;
        for (; at < end; at += RUN) {
            unsigned word = u16_at(rom, at), count = u8_at(rom, at + 2) + 1, first = word & 0x1FFF;
            /* the top three bits: the kind of its tiles, and what fills the planes that are not kept */
            unsigned bits = word >> 13, kind = bits < 4 ? TWO : bits < 6 ? THREE : WHOLE;

            if (bits == 7)
                stop("%06llX: a run of tiles in pairs, which no set has", (unsigned long long)at);
            use((int)kind, first, count);
            put8(&runs, kind);
            put8(&runs, kind == TWO && bits & 2 ? 0xFF : 0);
            put8(&runs, kind != WHOLE && bits & 1 ? 0xFF : 0);
            put16(&runs, first);
            put16(&runs, count);
            tiles += count;
        }
        if (at != end || tiles != SET_TILES)
            stop("%06llX: the set of tiles %d has %u of them", (unsigned long long)end, number, tiles);
        put_zeros(&runs, 7);
        set_add(lists, runs.data, runs.count, made_place(number));
        link_to(table, table_at(table, number), made_place(number), "TILE_RUNS", 2);
    }
    drop(table, table_at(table, last), 2);

    /* Some bytes are read both as whole tiles and as tiles of three planes, and those of the number that is no picture belong to
       others too: these are copies. */
    use_turning_pictures(rom);
    store(rom, out_set("MAP_TILES_TWO", NULL), 0xDFE7E0, 16, used[TWO], 0, 0, TILE_NUMBERS);
    store(rom, out_set("MAP_TILES_THREE", NULL), 0xDF6000, 24, used[THREE], 0, TILE_NUMBERS, TILE_NUMBERS);
    store(rom, out_set("MAP_TILES_WHOLE", NULL), 0xDC0000, 32, used[WHOLE], PICTURE_FIRST + REAL_PICTURES * FRAMES * PICTURE_TILES,
          PICTURES_END, WHOLE_LAST);
}

/* A word for each moving tile, up to where the next list begins: the tile, the pace and the kind. It becomes a MovingTileEntry. */
static void moving_tiles(const Source *rom)
{
    Part *lists = out_set("MOVING_TILE_LISTS", NULL), *table = out_table("moving_tile_sets", 0);
    const int last = table_count(table) - 1;

    for (int number = 0; number < last; number++) {
        Place at = near_to(HEADERS, u16_at(rom, table_at(table, number)));
        Place end = near_to(HEADERS, u16_at(rom, table_at(table, number + 1)));
        Bytes entries = { 0 };

        if (end - at > 2 * MOST_MOVING)
            stop("%06llX: %lld moving tiles", (unsigned long long)at, (long long)(end - at) / 2);
        for (; at < end; at += 2) {
            unsigned word = u16_at(rom, at), tile = word & 0x03FF, pace = word >> 10 & 3, kind = word >> 12;

            if (tile + 1 >= MAP_TILES)
                stop("%06llX: tile %u moves, which no map has", (unsigned long long)at, tile);
            if (kind == KIND_ENDLESS && at + 2 < end)
                stop("%06llX: a tile of kind %u moves before others", (unsigned long long)at, kind);
            put16(&entries, tile);
            put8(&entries, pace);
            put8(&entries, kind);
        }
        put_bytes(&entries, (uint8_t[]){ 0, 0, 0, LIST_END }, 4);
        set_add(lists, entries.data, entries.count, made_place(number));
        link_to(table, table_at(table, number), made_place(number), "MOVING_TILE_LISTS", 2);
    }
    drop(table, table_at(table, last), 2);
}

void walk_map_load(const Source *rom)
{
    read_headers(rom);
    write_headers(out_table("map_headers", HEADER));
    map_events(rom);
    piece_lists(rom, map_pieces(rom));
    tile_words(rom);
    map_tiles(rom);
    moving_tiles(rom);
    set_stretch(out_set("LOGO_TILES", NULL), 0xC66C00, 0xC66C00 + 128 * 16);
    set_stretch(out_set("LINE_TILES", NULL), 0xD27F00, 0xD27F00 + 48 * 16);
}
