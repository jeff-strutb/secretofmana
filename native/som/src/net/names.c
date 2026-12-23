/* names.c: see names.h. */
#include "net/names.h"

#include <stdlib.h>

#include "system/kept.h"
#include "system/print.h"

enum { NAMES_MOST = 9000 };

/* tools/net_names.py finds it by its mark, and writes the rest. Not constant, or the compiler would take it as it stands here. */
static volatile struct NamesTable {
    char mark[16];
    u32 room, count;
    u64 game;
    Name names[NAMES_MOST];
} names_table __attribute__((used, aligned(16))) = { "SOM: names here", NAMES_MOST, 0, 0, { { 0, 0, 1 } } };

static Name names[NAMES_MOST];                  /* by their places */
static const Name *by_number[NAMES_MOST];
static const Name *kept[NAMES_MOST];
static int count, kept_count;
static u64 game;

static int compare_numbers(const void *one, const void *other)
{
    const u64 a = (*(const Name *const *)one)->number, b = (*(const Name *const *)other)->number;

    return a < b ? -1 : a > b;
}

void names_open(u32 data)
{
    count = names_table.count < NAMES_MOST ? (int)names_table.count : 0;
    game = count != 0 ? names_table.game : program_print();
    game ^= (u64)data << 16;
    for (int i = 0; i < count; i++) {
        names[i] = (Name){ names_table.names[i].number, names_table.names[i].at, names_table.names[i].bytes };
        by_number[i] = &names[i];
    }
    qsort(by_number, (size_t)count, sizeof by_number[0], compare_numbers);
    for (int i = 0; i < count; i++)
        if (kept_holds(name_place(by_number[i])))
            kept[kept_count++] = by_number[i];
}

u64 names_game(void) { return game; }
bool names_there(void) { return count != 0; }
int names_kept(void) { return kept_count; }
const Name *name_kept(int i) { return kept[i]; }

void *name_place(const Name *name) { return (u8 *)(uintptr_t)&names_table + name->at; }

const Name *name_at(const void *place, u32 *behind)
{
    const intptr_t at = (intptr_t)((uintptr_t)place - (uintptr_t)&names_table);
    int first = 0, last = count;                /* it is the one before `last`, if any */

    while (first < last) {
        int middle = (first + last) / 2;

        if (names[middle].at <= at)
            first = middle + 1;
        else
            last = middle;
    }
    if (last == 0 || at - names[last - 1].at > (intptr_t)names[last - 1].bytes)
        return NULL;                            /* one behind the last byte is still a place in it: the end of a table */
    *behind = (u32)(at - names[last - 1].at);
    return &names[last - 1];
}

const Name *name_of(u64 number)
{
    const Name wanted = { .number = number }, *key = &wanted;
    const Name **found = bsearch(&key, by_number, (size_t)count, sizeof by_number[0], compare_numbers);

    return found != NULL ? *found : NULL;
}
