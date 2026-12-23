/* data_work.h: what the files share that put a "New Game +" into its copies of the data: plus_data.c, spell_data.c, item_data.c and
   object_data.c. */
#ifndef SOM_PLUS_DATA_WORK_H
#define SOM_PLUS_DATA_WORK_H

#include "data/data.h"
#include "plus/plus.h"

/* A table of one version's copy, behind which there is room for more rows. */
#define PLUS_TABLE(type, language, name) ((type *)(void *)data_copy(language, DATA_TABLE_PART(name), &(u32){ 0 }))

/* A place for so many bytes behind a set, which begins at `*offset` of it. */
u8 *plus_take_room(bool in_japanese, DataSet set, u32 bytes, u32 *offset);

/* ---- spells: before and after the numbers, and the names before and after the words ---- */
void plus_leave_spells(void);
void plus_put_spells(void);
void plus_leave_spell_names(int language);
void plus_put_spell_names(int language);

/* ---- items ---- */
void plus_put_items(void);

/* ---- people and monsters ---- */
void plus_put_objects(void);

/* Steps behind the scripts of the spells; the place where they are. */
u16 plus_add_spell_script(const u8 *steps, u32 bytes);

#endif
