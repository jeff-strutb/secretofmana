/*
 * data.c: game.dat, read once when the game starts, whole, and kept for the run.
 *
 * It is the American version's data, and behind that, if the player has the cartridge, the Japanese one's in the same form; and last
 * the pictures of a "New Game +", which the converter has made of the two (plus/art.c).
 * tools/convert.py writes each: a head, a directory (place and size of each table in the order of DataTables, of each set in the
 * order of sets.inc, then the place of each routine's name), the names and the contents. All places are counted from its own
 * start. Its numbers have the low byte first, as those of the game's data.
 */
#include "data/data.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nshvc/nshvc.h"
#include "system/print.h"

DataTables data;

enum { FORMAT = 1, NO_SET = 0xFF };

typedef struct Head {
    char magic[8];
    u32le format, version;              /* 0 American, 1 Japanese */
    u32le size;                         /* with all that belongs to it */
    u32le tables, sets, routines;       /* how many of each */
} Head;
static const char MAGIC[8] = { 'S', 'O', 'M', 'G', 'D', 'A', 'T', 'A' };

typedef struct Part {
    u32le at, size;
} Part;

enum { TABLES = DATA_TABLES };
_Static_assert(sizeof(DataTables) % sizeof(const void *) == 0, "DataTables holds pointers and nothing else");

/* One version's data. */
typedef struct Version {
    const u8 *start;                    /* NULL: it is not there */
    const Part *sets;
    DataTables tables;
} Version;
static Version versions[4];             /* American, Japanese; and copies of both that a "New Game +" changes */
enum { COPIES = 2 };
static Part copied[2][TABLES + DATA_SETS];      /* the copies' tables and sets, each with room behind what was copied */
static bool using_japanese, using_copies;

/* Where each set is taken from now. */
static const u8 *set_from[DATA_SETS];
static u32 set_size[DATA_SETS];

static u8 *file;                        /* both, one behind the other, and the copies */
static u32 file_size, file_print;
static u32 art_at;                      /* where the pictures of a "New Game +" are in it */
static const u32le *routine_names;
static u32 routine_count;

/* What those begin with. */
typedef struct ArtHead {
    char magic[8];
    u32le size, packs;                  /* bytes, with this; and what they are parted into */
} ArtHead;
static const char ART_MAGIC[8] = { 'S', 'O', 'M', 'G', 'A', 'R', 'T', '2' };

static void fail(const char *what)
{
    fprintf(stderr, "game.dat: %s\n", what);
    exit(1);
}

/* As many bytes as there are, up to `size`. */
static u32 read_some(nshvc_asset asset, u8 *to, u32 size)
{
    u32 got = 0, more;

    while (got < size && (more = nshvc_asset_read(asset, to + got, size - got)) != 0)
        got += more;
    return got;
}

static void check_head(const Head *head, u32 version)
{
    if (memcmp(head->magic, MAGIC, sizeof MAGIC) != 0 || head->format != FORMAT || head->tables != TABLES || head->sets != DATA_SETS)
        fail("it does not belong to this program; make it anew with tools/convert.py");
    if (head->version != version)
        fail("the American version's data must come first, and the Japanese one's behind it");
}

static size_t directory_size(const Head *head)
{
    return sizeof *head + (head->tables + head->sets) * sizeof(Part) + head->routines * sizeof(u32le);
}

/* Puts the next version of the file, or the pictures, behind what has been read of it, if there is more; returns where all of it lies
   now. */
static u8 *read_version(nshvc_asset asset, u8 *bytes)
{
    enum { MOST = 1 << 23 };
    Head head;
    u32 got = read_some(asset, (u8 *)&head, sizeof head), size;

    if (got == 0 && bytes != NULL)
        return bytes;
    if (got < sizeof head)
        fail("it is cut short; make it anew with tools/convert.py");
    if (bytes != NULL && memcmp(head.magic, ART_MAGIC, sizeof ART_MAGIC) == 0) {
        art_at = file_size;
        size = ((const ArtHead *)(const void *)&head)->size;
    } else {
        check_head(&head, bytes != NULL);
        size = head.size;
    }
    if (size < sizeof head || size > MOST)
        fail("its directory is damaged");
    bytes = realloc(bytes, file_size + size);
    if (bytes == NULL)
        fail("there is no memory for it");
    memcpy(bytes + file_size, &head, sizeof head);
    if (read_some(asset, bytes + file_size + sizeof head, size - sizeof head) != size - sizeof head)
        fail("it is cut short; make it anew with tools/convert.py");
    file_size += size;
    return bytes;
}

/* Finds the parts of the version that begins at `start` and has `room` bytes there. */
static void open_version(u32 version, const u8 *start, u32 room)
{
    const Head *head = (const Head *)(const void *)start;
    const Part *parts = (const Part *)(const void *)(start + sizeof *head);
    const void *tables[TABLES];

    if (room < sizeof *head)
        fail("it is cut short; make it anew with tools/convert.py");
    check_head(head, version);
    if (head->size > room || head->size < directory_size(head))
        fail("its directory is damaged");
    for (u32 i = 0; i < TABLES + DATA_SETS; i++)
        if (parts[i].at > head->size || parts[i].size > head->size - parts[i].at)
            fail("a part of it lies outside");
    for (int i = 0; i < TABLES; i++)
        tables[i] = start + parts[i].at;
    versions[version] = (Version){ .start = start, .sets = parts + TABLES };
    memcpy(&versions[version].tables, tables, sizeof tables);
}

/* ---- a sign of our own ---- */

/* The game has no plus. In each font it takes the place of a sign that nothing says. */
static void add_plus_sign(void)
{
    enum { ENGLISH_PLACE = 78, ENGLISH_BYTES = 12, JAPANESE_PLACE = 325, JAPANESE_BYTES = 18 };
    static const u8 english[ENGLISH_BYTES] = { 0, 0, 0, 0x18, 0x18, 0x7E, 0x7E, 0x18, 0x18 };
    static const u8 in_japanese[JAPANESE_BYTES] = {
        0, 0, 0, 0x06, 0x00, 0x60, 0x06, 0x07, 0xFE, 0x7F, 0xE0, 0x60, 0x06, 0x00, 0x60, 0, 0, 0
    };

    memcpy(file + versions[0].sets[SET_FONT].at + ENGLISH_PLACE * ENGLISH_BYTES, english, sizeof english);
    if (versions[1].start != NULL)
        memcpy(file + (versions[1].start - versions[0].start) + versions[1].sets[SET_FONT].at + JAPANESE_PLACE * JAPANESE_BYTES, in_japanese,
               sizeof in_japanese);
}

/* ---- the copies that a "New Game +" changes ---- */

/* Behind each table and each set, for what is added to it, and up to the next one's start. */
enum { ALIGNED = 16, ROOMS = TABLES * (DATA_TABLE_ROOM + ALIGNED) + DATA_SETS * (DATA_SET_ROOM + ALIGNED) + DATA_EVENT_ROOM - DATA_SET_ROOM };

static const Part *parts_of(int version) { return versions[version].sets - TABLES; }

/* Where each part of the copies lies, from `at` on. Their contents are not there yet. */
static void lay_out_copies(u32 at)
{
    for (int version = 0; version < 2 && versions[version].start != NULL; version++) {
        const Part *parts = parts_of(version);
        Version *copy = &versions[COPIES + version];
        const void *tables[TABLES];

        for (int i = 0; i < TABLES + DATA_SETS; i++) {
            at = (at + ALIGNED - 1) / ALIGNED * ALIGNED;
            copied[version][i] = (Part){ at, parts[i].size + data_room(i) };
            if (i < TABLES)
                tables[i] = file + at;
            at += copied[version][i].size;
        }
        *copy = (Version){ .start = file, .sets = &copied[version][TABLES] };
        memcpy(&copy->tables, tables, sizeof tables);
    }
}

void data_copy_anew(void)
{
    for (int version = 0; version < 2 && versions[version].start != NULL; version++) {
        const Part *parts = parts_of(version);

        for (int i = 0; i < TABLES + DATA_SETS; i++) {
            u8 *to = file + copied[version][i].at;

            memcpy(to, versions[version].start + parts[i].at, parts[i].size);
            memset(to + parts[i].size, 0, copied[version][i].size - parts[i].size);
        }
    }
}

u8 *data_copy(bool the_japanese, int part, u32 *size)
{
    if (versions[the_japanese].start == NULL)
        return NULL;
    *size = parts_of(the_japanese)[part].size;
    return file + copied[the_japanese][part].at;
}

/* ---- which of the versions is read ---- */

bool data_has_japanese(void) { return versions[1].start != NULL; }
bool data_full_title(void) { return data_has_japanese(); }

const u8 *data_art(u32 *packs)
{
    const ArtHead *head = (const ArtHead *)(const void *)(file + art_at);

    *packs = head->packs;
    return (const u8 *)(head + 1);
}

static const Version *version_now(bool the_japanese) { return &versions[(using_copies ? COPIES : 0) + the_japanese]; }

static void take_set(const Version *from, DataSet set)
{
    set_from[set] = from->start + from->sets[set].at;
    set_size[set] = from->sets[set].size;
}

static void choose_versions(void)
{
    const Version *american = version_now(false), *from = version_now(using_japanese);

    data = american->tables;
    for (int set = 0; set < DATA_SETS; set++)
        take_set(american, set);
#define LANGUAGE_TABLE(name) data.name = from->tables.name;
#define LANGUAGE_SET(name) take_set(from, SET_##name);
#include "data/languages.inc"
#undef LANGUAGE_TABLE
#undef LANGUAGE_SET
    if (data_full_title())
        take_set(version_now(true), SET_TITLE_SCENERY);
}

void data_use_japanese(bool japanese_texts)
{
    using_japanese = japanese_texts && data_has_japanese();
    choose_versions();
}

void data_use_copies(bool copies)
{
    using_copies = copies;
    choose_versions();
}

const u8 *data_of_version(bool the_japanese, DataSet set, u16 offset)
{
    const Version *v = version_now(the_japanese);

    if (offset > v->sets[set].size)
        fail("a place lies behind the end of its set");
    return v->start + v->sets[set].at + offset;
}

const u8 *data_event(bool the_japanese, int number)
{
    enum { IN_FIRST = 0x400 };
    const DataTables *tables = &version_now(the_japanese)->tables;

    if (number < IN_FIRST)
        return data_of_version(the_japanese, SET_EVENTS_FIRST, tables->event_starts_low[number]);
    return data_of_version(the_japanese, SET_EVENTS_SECOND, tables->event_starts_high[number - IN_FIRST]);
}

/* ---- all of it ---- */

void data_load(void)
{
    nshvc_asset asset = nshvc_asset_open("game.dat");
    Head head;

    if (asset.id == 0)
        fail("it is missing; tools/convert.py makes it from your own cartridge's ROM");

    u8 *bytes = read_version(asset, NULL);
    u32 american = file_size;
    bytes = read_version(asset, bytes);
    if (art_at == 0)
        bytes = read_version(asset, bytes);
    nshvc_asset_close(asset);
    if (art_at == 0)
        fail("the pictures of the New Game + are missing; make it anew with tools/convert.py");

    u32 read = file_size, both = art_at;

    file = realloc(bytes, read + both + 2 * ROOMS);
    if (file == NULL)
        fail("there is no memory for it");
    open_version(0, file, american);
    memcpy(&head, file, sizeof head);
    if (both > american)
        open_version(1, file + american, both - american);
    lay_out_copies(read);
    file_size = read + both + 2 * ROOMS;
    routine_names = (const u32le *)(const void *)(versions[0].sets + DATA_SETS);
    routine_count = head.routines;
    file_print = print_of(file, read);
    add_plus_sign();
    data_copy_anew();
    choose_versions();
}

/* ---- which of the versions is read ---- */

/* A place in a set; one outside it would be a mistake of the converter or of the caller. */
static const u8 *place_in(u32 set, u32 offset, u32 size)
{
    if (set >= DATA_SETS || offset > set_size[set] || size > set_size[set] - offset) {
        fprintf(stderr, "game.dat: set %u has no byte %u\n", (unsigned)set, (unsigned)offset);
        exit(1);
    }
    return set_from[set] + offset;
}

const u8 *data_at(DataSet set, u16 offset) { return offset == NO_LINK ? NULL : place_in(set, offset, 1); }

const u8 *data_linked(DataLink link) { return link.offset == NO_LINK ? NULL : place_in(link.set, link.offset, 1); }

const u8 *data_wide(DataWideLink link) { return link.set == NO_SET ? NULL : place_in(link.set, u24_value(link.offset), 1); }

const u8 *data_item(DataSet set, u32 number, u32 bytes) { return place_in(set, number * bytes, bytes); }

const char *data_routine_name(u16 number)
{
    if (number == 0)
        return NULL;
    if (number > routine_count)
        fail("a routine's number is too high");
    return (const char *)file + routine_names[number - 1];
}

/* ---- as numbers ---- */

u32 data_size(void) { return file_size; }

bool data_holds(const u8 *at, u32 *place)
{
    *place = (u32)((uintptr_t)at - (uintptr_t)file);
    return (uintptr_t)at >= (uintptr_t)file && (uintptr_t)at - (uintptr_t)file < data_size();
}

const u8 *data_from_start(u32 place) { return file + place; }

u32 data_print(void) { return file_print; }
