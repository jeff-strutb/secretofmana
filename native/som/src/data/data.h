/*
 * data.h: the game's data, from assets/game.dat, which tools/convert.py makes from your own ROMs.
 *
 * It comes in two forms, both free of where anything lay in the cartridge:
 *   tables: the fields of `data` (tables.h), typed, each with its own entries and nothing behind them;
 *   sets:   what has no fixed shape (scripts, texts, packed maps, pictures), one block for each family.
 * The converter has turned every link inside the data into a native one:
 *   to a place in a set:    its offset from the start of that set (0xFFFF: none), or a DataLink when the set varies;
 *   to a routine:           its number in the converter's list of names (0: none);
 *   to a place on the screen: a ScreenPlace (video.h), a tile set or tile map and a place in it.
 */
#ifndef SOM_DATA_H
#define SOM_DATA_H

#include "data/tables.h"

/* The sets, one line each in data/sets.inc: DATA_SET(NAME), with what it holds. The owner of the format adds its line. */
typedef enum DataSet {
#define DATA_SET(name) SET_##name,
#include "data/sets.inc"
#undef DATA_SET
    DATA_SETS
} DataSet;

enum { NO_LINK = 0xFFFF };

/* a link to a place in any set */
typedef struct DataLink { u16le offset; u8 set; } DataLink;
/* the same where the set can be larger than 64 KB; no set (0xFF): none */
typedef struct DataWideLink { u24le offset; u8 set; } DataWideLink;

void data_load(void);                               /* once, before anything else; ends the run with a message when it cannot */

/* The parts of data/languages.inc are the American version's until told otherwise. Pointers to the other language's stay good. */
bool data_has_japanese(void);
void data_use_japanese(bool japanese_texts);        /* system/language.c alone */
const u8 *data_of_version(bool the_japanese, DataSet set, u16 offset);  /* a place in a set of one of the two, whatever the language */
const u8 *data_event(bool the_japanese, int number);        /* the first order of an event, the same way */
/* the title's picture is the Japanese one, which the American cartridge has cut at top and bottom */
bool data_full_title(void);
const u8 *data_art(u32 *packs);                     /* the pictures of a "New Game +", and how many packs (plus/art.c) */

/* ---- the copies of both versions, for a "New Game +": plus/plus_data.c alone ---- */
enum { DATA_TABLES = sizeof(DataTables) / sizeof(const void *) };
#define DATA_TABLE_PART(name) ((int)(offsetof(DataTables, name) / sizeof(const void *)))        /* the parts: the tables, then the sets */
#define DATA_SET_PART(name) (DATA_TABLES + SET_##name)
void data_copy_anew(void);                          /* they are as the versions again */
enum { DATA_TABLE_ROOM = 2048, DATA_SET_ROOM = 12288, DATA_EVENT_ROOM = 24576 };        /* the last for the events told anew */
static inline u32 data_room(int part)
{
    return part < DATA_TABLES ? DATA_TABLE_ROOM : part == DATA_SET_PART(EVENTS_SECOND) ? DATA_EVENT_ROOM : DATA_SET_ROOM;
}
/* One of a copy's parts, and how long it was before anything was added; behind that there is so much room for more.
   NULL: there is no such version. */
u8 *data_copy(bool the_japanese, int part, u32 *size);
void data_use_copies(bool copies);                  /* what is read from now on. The pointers into either stay good */

const u8 *data_at(DataSet set, u16 offset);         /* a place in a set; NULL for NO_LINK. It stays good for the whole run */
const u8 *data_linked(DataLink link);               /* the same for a DataLink */
const u8 *data_wide(DataWideLink link);             /* the same for a DataWideLink */
const u8 *data_item(DataSet set, u32 number, u32 bytes);    /* in a set of any size whose entries are all `bytes` long: tiles, pictures */
const char *data_routine_name(u16 number);          /* "EnemyWalkOn"; NULL for 0. actor/routines.h turns it into the function */

/* ---- places in game.dat as numbers, for the quick save ---- */
u32 data_size(void);
bool data_holds(const u8 *at, u32 *place);          /* `at` lies in it: how far from its start */
const u8 *data_from_start(u32 place);
u32 data_print(void);                               /* a number that tells this game.dat from others */

static inline u16 data_u16(const u8 *at) { return *(const u16le *)at; }

#endif
