/* actor_core.c: what the big enemies look like: their animations, pictures and tiles, and what the shared store of tiles begins with. */
#include "convert.h"

#include <stdlib.h>
#include <string.h>

#define ANIMATION_BANK ((Place)0xC10000)        /* the animations and the squares of the pictures that are pieces of map */
#define EFFECT_PIECE_PLACES ((Place)0xD0BB0C)   /* the address of each piece of the effects' pictures, in bank DB */
enum {
    FIRST_PICTURE_BANK = 0xCA,                  /* an animation's pictures are read from here until a command names another bank */
    SLOTS = 77,                                 /* of the shared store */
    EFFECT_PIECES = 12, EFFECT_PIECE_BYTES = 0x400,
    TILE_BYTES = 32, GROUND_TILE_BYTES = 64, SHEET_TILES = 512
};

/* How many bytes belong to each command of an animation (src/actor/animation_commands.h): the odd numbers from 1 on. */
static const uint8_t operands[] = { 0, 0, 0, 0, 0, 0, 2, 0, 2, 4, 2, 2, 1, 0, 1, 2, 2, 3, 4, 0, 0, 0, 2, 2, 2, 6 };
enum { GO_TO = 0x11, SET_NUMBER = 0x13, CHANGE = 0x15, PICTURE_BANK = 0x19, REPEAT = 0x1B };

/* Secret of Mana's animation 0x119 names its picture without the bank. Nothing plays it. What stands there in bank C7 is no
   picture; in Seiken Densetsu 2 it has the empty one. */
#define PICTURE_WITHOUT_BANK ((Place)0xC7BE58)
#define EMPTY_PICTURE ((Place)0xCABE58)

/* The animations of actors that are drawn on the turning layer: their pieces of map have a byte a square, all others two. */
static bool turns(int animation) { return (animation >= 0x10F && animation < 0x118) || animation == 0x17B; }

/* The entries of actor_tile_loads that are packed a second time, in the game's common way: those for the setup scripts' commands
   29 and 30, and two that no script uses, 0x0B and 0x2C. */
static const uint8_t twice_packed[] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x09, 0x0A,
                                        0x0B, 0x12, 0x14, 0x17, 0x1A, 0x1C, 0x1D, 0x24, 0x26, 0x2C };

/* ---- animations ---- */

/* Where an animation's pictures lie depends on the bank named before them, so all_animations has read them all. */
static void read_already(const Source *rom, Part *s, Place at) { (void)rom, (void)s, (void)at; }

/* The commands that name a bank are left out, so a link to one goes to what follows. */
static Place past_bank(const Source *rom, Place at)
{
    while (u8_at(rom, at) == PICTURE_BANK)
        at += 2;
    return at;
}

/* The pictures in the order in which they are found. */
typedef struct Pictures {
    Place *at;
    int count;
    uint8_t *layer;                             /* for each address: 0, or 1 and whether it is for the turning layer */
} Pictures;

static void note_picture(Pictures *pictures, Place at, bool turning)
{
    uint8_t *layer = &pictures->layer[in_cartridge(at)];

    if (*layer == 0) {
        *layer = (uint8_t)(1 + turning);
        pictures->at[pictures->count++] = at;
    } else if (*layer != 1 + turning) {
        stop("%06llX: a picture for the turning layer and for another", (unsigned long long)at);
    }
}

#define COPIES ((Place)0x4000000)               /* the addresses of the copies: this and 256 for each byte of the original */
static Place copy_place(Place at) { return COPIES + (at << 8); }

enum { MOST_STEPS = 4096 };
typedef struct Reading { int number, bank; } Reading;
typedef struct ToRead {
    Reading left[MOST_STEPS];
    int count;
} ToRead;

static void read_later(ToRead *to_read, int number, int bank)
{
    if (to_read->count == MOST_STEPS)
        stop("too many animations go over to others");
    to_read->left[to_read->count++] = (Reading){ number, bank };
}

/* Reads one animation. `s` NULL: nothing is reported, for a first reading. */
static void animation(const Source *rom, Part *s, Reading which, Place start, const uint8_t *copied, Pictures *pictures, ToRead *to_read)
{
    struct { Place at; int bank; } seen[MOST_STEPS];
    int seen_count = 0, bank = which.bank;
    Place at = start;

    for (;;) {
        for (int i = 0; i < seen_count; i++)
            if (seen[i].at == at && seen[i].bank == bank)
                return;
        if (seen_count == MOST_STEPS)
            stop("%06llX: an animation without an end", (unsigned long long)start);
        seen[seen_count].at = at;
        seen[seen_count++].bank = bank;

        unsigned command = u8_at(rom, at);
        if (!(command & 1)) {
            Place to = (Place)bank << 16 | u16_at(rom, at);

            if (to == PICTURE_WITHOUT_BANK && !converting_jp)
                to = EMPTY_PICTURE;
            if (s != NULL) {
                link_to(s, at, copied[in_cartridge(to)] ? copy_place(to) : to, "ACTOR_PICTURES", 2);
                plain(s, at + 2, 1);
            }
            note_picture(pictures, to, turns(which.number));
            if (u8_at(rom, at + 2) == 0)
                return;
            at += 3;
            continue;
        }
        if (command / 2 >= (unsigned)COUNT(operands))
            stop("%06llX: an animation has a command %02X", (unsigned long long)at, command);
        if (command == SET_NUMBER)
            stop("%06llX: an animation sets a field of its actor, which none did; its number has to be made here", (unsigned long long)at);
        if (command == PICTURE_BANK) {
            bank = (int)u8_at(rom, at + 1);
            if (s != NULL)
                drop(s, at, 2);
            at += 2;
            continue;
        }
        if (s != NULL)
            plain(s, at, 1);
        if (command == GO_TO) {
            Place to = start + u16_at(rom, at + 1);

            if (s != NULL)
                link_to(s, at + 1, past_bank(rom, to), "ACTOR_ANIMATIONS", 2);
            at = to;
            continue;
        }
        if (s != NULL)
            plain(s, at + 1, operands[command / 2]);
        if (command == CHANGE) {
            read_later(to_read, (int)u16_at(rom, at + 1), bank);
            return;
        }
        if (command == REPEAT) {                /* goes over to itself */
            read_later(to_read, which.number, bank);
            return;
        }
        at += 1 + operands[command / 2];
    }
}

/* Reads all animations: the addresses of their pictures. */
static Pictures all_animations(const Source *rom, Part *s, Part *table, const uint8_t *copied)
{
    const int count = table_count(table);
    Pictures pictures = { .at = keep(0x10000 * sizeof(Place)), .layer = keep(CARTRIDGE_BYTES) };
    ToRead *to_read = keep(sizeof *to_read);
    uint8_t *seen = keep((size_t)count * 256);

    for (int i = 0; i < count; i++) {
        unsigned start = u16_at(rom, table_at(table, i));

        if (s != NULL)
            link_to(table, table_at(table, i), start ? past_bank(rom, ANIMATION_BANK | start) : NOWHERE, "ACTOR_ANIMATIONS", 2);
        if (start)
            read_later(to_read, i, FIRST_PICTURE_BANK);
    }
    while (to_read->count > 0) {
        Reading next = to_read->left[--to_read->count];
        unsigned start = next.number < count ? u16_at(rom, table_at(table, next.number)) : 0;

        if (start == 0)
            stop("an animation goes over to animation %X, which there is not", next.number);
        if (seen[next.number * 256 + next.bank])
            continue;
        seen[next.number * 256 + next.bank] = 1;
        animation(rom, s, next, ANIMATION_BANK | start, copied, &pictures, to_read);
        if (pictures.count > 0xF000)
            stop("too many pictures");
    }
    return pictures;
}

/* ---- pictures ---- */

static Place picture_end(const Source *rom, Place at)
{
    unsigned head = u16_at(rom, at), count = head & 0xFF;

    at += head & 0x8000 ? 6 + 6 * count : count ? 2 + 4 * count : 0;
    for (int box = 0; box < 3; box++)
        at += u16_at(rom, at) ? 4 : 2;
    return at;
}

/* Pictures of pieces of map that have no boxes. The original reads them all the same, out of the pictures that follow, and even out
   of the addresses there. Such a picture gets a copy of its own with these bytes. */
static uint8_t *into_the_next(const Source *rom, const Pictures *pictures)
{
    uint8_t *addresses = keep(CARTRIDGE_BYTES), *copied = keep(CARTRIDGE_BYTES);    /* addresses: the bytes that hold those of squares */

    for (int i = 0; i < pictures->count; i++) {
        Place at = pictures->at[i];

        if (u16_at(rom, at) & 0x8000)
            for (unsigned piece = 0; piece < u8_at(rom, at); piece++)
                addresses[in_cartridge(at + 10 + 6 * piece)] = addresses[in_cartridge(at + 11 + 6 * piece)] = 1;
    }
    for (int i = 0; i < pictures->count; i++) {
        Place at = pictures->at[i];

        if (!(u16_at(rom, at) & 0x8000))
            continue;
        for (Place byte = at + 6 + 6 * u8_at(rom, at); byte < picture_end(rom, at); byte++)
            copied[in_cartridge(at)] |= addresses[in_cartridge(byte)];
    }
    return copied;
}

/* Unpacked the squares take more room than there is between them in the cartridge, so each gets addresses of its own. */
static Place squares_place(Place at) { return 0x200000000 + ((at & 0xFFFF) << 16); }

/* Its head, its sprites or pieces of map, and three boxes, which have a place only when they have a size. When it has no
   sprites the boxes begin with its head. */
static void picture(const Source *rom, Part *s, Place at)
{
    unsigned head = u16_at(rom, at);
    Place end = picture_end(rom, at);

    if (head & 0x8000) {
        plain(s, at, 6);
        at += 6;
        for (unsigned left = head & 0xFF; left > 0; left--) {
            plain(s, at, 4);
            link_to(s, at + 4, squares_place(ANIMATION_BANK | u16_at(rom, at + 4)), "ACTOR_MAP_SQUARES", 2);
            at += 6;
        }
    }
    plain(s, at, end - at);
}

/* The packing of the big enemies: a control byte before every eight, its highest bit first; 1 is the next byte, 0 the byte
   two before, which is the row above of the same plane. With an `end` it stops there even when `count` is not reached. */
static Bytes unpack_planes(const Source *rom, Place at, size_t count, Place end)
{
    Bytes made = { 0 };

    while (made.count < count && at != end) {
        unsigned control = u8_at(rom, at++);

        for (int bit = 0; bit < 8 && made.count < count; bit++) {
            if (control & 0x80 >> bit)
                put8(&made, u8_at(rom, at++));
            else
                put8(&made, made.count >= 2 ? made.data[made.count - 2] : 0);
        }
    }
    return made;
}

static Bytes unpack_squares(const Source *rom, Place at, size_t count)
{
    Bytes made = { 0 };
    unsigned kind = u8_at(rom, at);

    if (kind == 1)
        return unpack_planes(rom, at + 1, count, NOWHERE);
    if (kind != 0)
        stop("%06llX: a piece of map packed in the unknown way %02X", (unsigned long long)at, kind);
    put_bytes(&made, bytes_at(rom, at + 1, (int64_t)count), count);
    return made;
}

/* The pieces of map of all pictures, by their addresses in the animations' bank. */
static void map_squares(const Source *rom, Part *layers, const Pictures *pictures)
{
    struct { unsigned width, height; bool there, turning; } *forms = keep(0x10000 * sizeof *forms);

    for (int i = 0; i < pictures->count; i++) {
        Place at = pictures->at[i];
        unsigned head = u16_at(rom, at);
        bool turning = pictures->layer[in_cartridge(at)] == 2;

        for (unsigned n = 0; head & 0x8000 && n < (head & 0xFF); n++) {
            Place piece = at + 6 + 6 * n;
            unsigned width = u8_at(rom, piece + 2), height = u8_at(rom, piece + 3), to = u16_at(rom, piece + 4);

            if (forms[to].there && (forms[to].width != width || forms[to].height != height || forms[to].turning != turning))
                stop("%06llX: a piece of map in two sizes", (unsigned long long)piece);
            forms[to].width = width;
            forms[to].height = height;
            forms[to].turning = turning;
            forms[to].there = true;
        }
    }
    for (int to = 0; to < 0x10000; to++) {
        if (!forms[to].there)
            continue;
        Bytes made = unpack_squares(rom, ANIMATION_BANK | to, (size_t)forms[to].width * forms[to].height * (forms[to].turning ? 1 : 2));
        set_add(layers, made.data, made.count, squares_place(to));
    }
}

/* ---- tiles ---- */

/* The tiles of an entry. Two that are packed twice end before the size they are said to have: the original goes on with what
   happens to lie in its work RAM. */
static Bytes load(const Source *rom, Place at, bool twice, size_t size)
{
    if (!twice)
        return unpack_planes(rom, at, size, NOWHERE);

    Bytes packed = unpack(at);
    Source source = { .data = packed.data, .count = packed.count };

    return unpack_planes(&source, 0, size, (Place)packed.count);
}

typedef struct Target {
    bool to_sheet;
    const char *tiles;                          /* means nothing for the sheet */
    unsigned tile, tile_bytes;
} Target;

/* `bank` and `to`: where the original sends an entry's tiles, work RAM or (bank 0) the screen's memory. */
static Target tile_target(Place at, unsigned bank, unsigned to)
{
    Target target = { .tile_bytes = TILE_BYTES };
    unsigned place = 0;

    if ((bank == 0x7F && to == 0x4000)          /* the flyer's, from where the original sends them to the turning layer in parts */
            || (bank == 0 && to == 0))          /* the high bytes of the words there: the dots of the turning layer */
        return (Target){ .tiles = "TILES_GROUND", .tile_bytes = GROUND_TILE_BYTES };
    if (bank == 0x7F) {
        target.to_sheet = true;
        target.tiles = "TILES_SPRITES";
        if (to >= 0x2000 && to < 0x4000)
            place = to - 0x2000;
        else if (to >= 0x6000 && to < 0x8000)   /* the store's second half */
            place = to - 0x4000;
        else
            stop("%06llX: tiles for %04X in work RAM", (unsigned long long)at, to);
    } else if (bank == 0) {
        if (to >= 0x2000 && to < 0x3800) {
            target.tiles = "TILES_MAP";
            place = to * 2;
        } else if (to >= 0x6000 && to < 0x8000) {
            target.tiles = "TILES_SPRITES";
            place = (to - 0x6000) * 2;
        } else {
            stop("%06llX: tiles for %04X in video memory", (unsigned long long)at, to);
        }
    } else {
        stop("%06llX: tiles for bank %02X", (unsigned long long)at, bank);
    }
    if (place % TILE_BYTES)
        stop("%06llX: tiles that do not begin at a tile", (unsigned long long)at);
    target.tile = place / TILE_BYTES;
    return target;
}

/* An entry of the original: the bank of the packed tiles, the bank they go to (0: the screen's memory), their address, the
   one they go to, their size. Entries can take the same tiles, some of them fewer: these are kept once, as many as any takes. */
static void tile_loads(const Source *rom)
{
    typedef struct Tiles { Place at; Bytes made; size_t first; } Tiles;
    Part *table = out_table("actor_tile_loads", 9), *set = out_set("ACTOR_TILES", NULL);
    const int count = table_count(table) / 8;
    Tiles *all = keep((size_t)count * sizeof *all);
    int *of_entry = keep((size_t)count * sizeof *of_entry), all_count = 0;
    size_t *sizes = keep((size_t)count * sizeof *sizes), pieces = 0;

    for (int number = 0; number < count; number++) {
        Place at = table_at(table, 8 * number), packed = (Place)u8_at(rom, at) << 16 | u16_at(rom, at + 2);
        bool twice = memchr(twice_packed, number, sizeof twice_packed) != NULL;
        Bytes made = load(rom, packed, twice, u16_at(rom, at + 6));
        int n = 0;

        packed = packed * 2 + twice;
        while (n < all_count && all[n].at != packed)
            n++;
        if (n == all_count)
            all[all_count++].at = packed;
        if (made.count > all[n].made.count)
            all[n].made = made;
        of_entry[number] = n;
        sizes[number] = made.count;
    }
    for (int n = 0; n < all_count; n++) {
        if (all[n].made.count % TILE_BYTES)
            stop("%06llX: not whole tiles", (unsigned long long)all[n].at / 2);
        all[n].first = pieces;                  /* in pieces of 32 bytes */
        pieces += all[n].made.count / TILE_BYTES;
        set_add(set, all[n].made.data, all[n].made.count, NOWHERE);
    }
    for (int number = 0; number < count; number++) {
        Place at = table_at(table, 8 * number);
        Target target = tile_target(at, u8_at(rom, at + 1), u16_at(rom, at + 4));
        size_t first = all[of_entry[number]].first, tiles = sizes[number] / target.tile_bytes;

        if (sizes[number] % target.tile_bytes || (target.to_sheet && target.tile + tiles > SHEET_TILES))
            stop("%06llX: %zu bytes of tiles do not fit", (unsigned long long)at, sizes[number]);
        put(table, at, (uint8_t[]){ target.to_sheet }, 1, 1);
        tile_place(table, at + 1, target.tiles, (int)target.tile, 2);
        put(table, at + 3, (uint8_t[]){ (uint8_t)first, (uint8_t)(first >> 8) }, 2, 2);
        put(table, at + 5, (uint8_t[]){ (uint8_t)tiles, (uint8_t)(tiles >> 8) }, 2, 3);
    }
}

void walk_actor_core(const Source *rom)
{
    static const Span pictures_us[] = { { 0xCABE58, 0xCAFF68 }, { 0xC7C500, 0xC7FA22 }, { 0xDBFCA0, 0xDBFF8A } };
    static const Span pictures_jp[] = { { 0xCA8058, 0xCAFEA4 }, { 0xDBFCA0, 0xDBFF8A } };
    const Span *lying = VER(pictures_us, pictures_jp);
    /* two pictures of the vampire as a small bat, which none of its animations shows; a "New Game +" does */
    enum { BAT_BYTES = 72 };
    Part *animations = out_set("ACTOR_ANIMATIONS", read_already), *pictures = out_set("ACTOR_PICTURES", picture);

    set_stretch(animations, VER(0xC1664E, 0xC168CE), VER(0xC17DEB, 0xC17FB0));
    for (int i = 0; i < VER(COUNT(pictures_us), COUNT(pictures_jp)); i++)
        set_stretch(pictures, lying[i].first, lying[i].end);

    Part *scripts = out_table("animation_scripts", 0);
    Pictures found = all_animations(rom, NULL, scripts, keep(CARTRIDGE_BYTES));
    uint8_t *copied = into_the_next(rom, &found);
    for (int i = 0; i < found.count; i++) {
        Place at = found.at[i], end = picture_end(rom, at);

        if (copied[in_cartridge(at)])
            set_add(pictures, bytes_at(rom, at, end - at), (size_t)(end - at), copy_place(at));
    }
    set_add(pictures, bytes_at(rom, VER(0xCACF6E, 0xCACB70), BAT_BYTES), BAT_BYTES, NOWHERE);
    found = all_animations(rom, animations, scripts, copied);
    map_squares(rom, out_set("ACTOR_MAP_SQUARES", NULL), &found);

    set_stretch(out_set("TILE_SLOT_STARTS", NULL), VER(0xC1651A, 0xC1679A), VER(0xC1651A, 0xC1679A) + 4 * SLOTS);
    tile_loads(rom);

    Part *pieces = out_set("EFFECT_PIECES", NULL);
    for (int i = 0; i < EFFECT_PIECES; i++) {
        Bytes made = unpack_planes(rom, 0xDB0000 | u16_at(rom, EFFECT_PIECE_PLACES + 2 * i), EFFECT_PIECE_BYTES, NOWHERE);

        set_item(pieces, i);
        set_add(pieces, made.data, made.count, NOWHERE);
    }
}
