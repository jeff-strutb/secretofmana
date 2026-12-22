/* lists.h: what tools/lists.py takes from the game's sources and the tables beside it, for each version: lists.c, made for every build
   and never committed. */
#ifndef SOM_LISTS_H
#define SOM_LISTS_H

#include <stdint.h>

typedef struct ListField {          /* a field of DataTables, in its order */
    const char *name;
    int entry;                      /* the bytes of what it points to */
    int needs_walker;               /* its type is a link or a place on the screen */
} ListField;

typedef struct ListTable {          /* a line of tables.csv */
    const char *name;
    int size, count;                /* bytes of an entry, 0: made; entries */
    int64_t block, at;              /* block: that of the packed block it lies in, else -1; its address, or its place in the block */
} ListTable;

typedef struct ListLink {           /* a line of links.csv */
    const char *table, *set;
    int64_t to;                     /* -1: this version has none */
} ListLink;

typedef struct ListRoutine {        /* a line of routines.csv, by address */
    uint32_t at, bytes;
    int number;                     /* its place among the names and one; 0: empty; -1: in no src/actor/routines_*.inc */
    const char *name;
} ListRoutine;

typedef struct Lists {
    const ListField *fields;
    const ListTable *tables;
    const ListLink *links;
    const ListRoutine *routines;
    const char *const *sets, *const *tile_sets, *const *routine_names;
    int field_count, table_count, link_count, routine_count, set_count, tile_set_count, routine_name_count;
} Lists;

extern const Lists som_lists[2];    /* us, jp */

#endif
