/*
 * data.h: the game's data, from assets/game.dat, which tools/convert.py makes from your own ROM.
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
