/*
 * data.c: game.dat, read once when the game starts, whole, and kept for the run.
 *
 * tools/convert.py writes it: a head, a directory (place and size of each table in the order of DataTables, of each set in the
 * order of sets.inc, then the place of each routine's name), the names and the contents. All places are counted from the start
 * of the file. Its numbers have the low byte first, as those of the game's data.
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
    u32le format, version;              /* the version: JP */
    u32le size;                         /* of the whole file */
    u32le tables, sets, routines;       /* how many of each */
} Head;
static const char MAGIC[8] = { 'S', 'O', 'M', 'G', 'D', 'A', 'T', 'A' };

typedef struct Part {
    u32le at, size;
} Part;

enum { TABLES = sizeof(DataTables) / sizeof(const void *) };
_Static_assert(sizeof(DataTables) % sizeof(const void *) == 0, "DataTables holds pointers and nothing else");

static const u8 *file;
static const Part *sets;
static const u32le *routine_names;
static u32 routine_count;

static void fail(const char *what)
{
    fprintf(stderr, "game.dat: %s\n", what);
    exit(1);
}

static void read_whole(nshvc_asset asset, void *to, u32 size)
{
    u32 got = 0;

    while (got < size) {
        u32 more = nshvc_asset_read(asset, (u8 *)to + got, size - got);

        if (more == 0)
            fail("it is cut short; make it anew with tools/convert.py");
        got += more;
    }
}

static void check_head(const Head *head)
{
    if (memcmp(head->magic, MAGIC, sizeof MAGIC) != 0 || head->format != FORMAT || head->tables != TABLES || head->sets != DATA_SETS)
        fail("it does not belong to this program; make it anew with tools/convert.py");
    if (head->version != JP)
        fail(JP ? "it is that of Secret of Mana; tools/convert.py jp makes the one for this game"
                : "it is that of Seiken Densetsu 2; tools/convert.py us makes the one for this game");
}

void data_load(void)
{
    nshvc_asset asset = nshvc_asset_open("game.dat");
    Head head;

    if (asset.id == 0)
        fail("it is missing; tools/convert.py makes it from your own cartridge's ROM");
    read_whole(asset, &head, sizeof head);
    check_head(&head);

    size_t directory = sizeof head + (head.tables + head.sets) * sizeof(Part) + head.routines * sizeof(u32le);
    if (head.size < directory)
        fail("its directory is damaged");
    u8 *bytes = malloc(head.size);
    if (bytes == NULL)
        fail("there is no memory for it");
    memcpy(bytes, &head, sizeof head);
    read_whole(asset, bytes + sizeof head, (u32)(head.size - sizeof head));
    nshvc_asset_close(asset);

    file = bytes;
    const Part *parts = (const Part *)(bytes + sizeof head);
    for (u32 i = 0; i < head.tables + head.sets; i++)
        if (parts[i].at > head.size || parts[i].size > head.size - parts[i].at)
            fail("a part of it lies outside");

    const void *tables[TABLES];
    for (int i = 0; i < TABLES; i++)
        tables[i] = bytes + parts[i].at;
    memcpy(&data, tables, sizeof data);
    sets = parts + TABLES;
    routine_names = (const u32le *)(sets + DATA_SETS);
    routine_count = head.routines;
}

/* A place in a set; one outside it would be a mistake of the converter or of the caller. */
static const u8 *place_in(u32 set, u32 offset, u32 size)
{
    if (set >= DATA_SETS || offset > sets[set].size || size > sets[set].size - offset) {
        fprintf(stderr, "game.dat: set %u has no byte %u\n", (unsigned)set, (unsigned)offset);
        exit(1);
    }
    return file + sets[set].at + offset;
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

static const Head *head_of_file(void) { return (const Head *)(const void *)file; }

u32 data_size(void) { return head_of_file()->size; }

bool data_holds(const u8 *at, u32 *place)
{
    *place = (u32)((uintptr_t)at - (uintptr_t)file);
    return (uintptr_t)at >= (uintptr_t)file && (uintptr_t)at - (uintptr_t)file < data_size();
}

const u8 *data_from_start(u32 place) { return file + place; }

u32 data_print(void) { return print_of(file, data_size()); }
